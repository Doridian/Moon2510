// The commands the interface gives (GameInterface, src/game.h): each makes
// a command (src/command.h) of its type and hands it to give_command, which
// gives it to what's selected through the player's part, or in a game of
// several machines encodes it for all of them. The numbers of the objects a
// command names go in a message in full or as what changed since the last
// (GameInterface::compare_with_last_command); the sending itself is elsewhere.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "player.h"
#include "command.h"
#include "interface.h"
#include "unit.h"
#include "pages.h"
#include "commandnumbers.h"
#include "turnflags.h"
#include "messages.h"

// Bits of the game running; 2: it's one of several machines, 0: and not the
// one that decides (what's said to every machine and GameInterface::switch_pause act only
// while it's clear)
extern "C" int g_turn_flags;
extern "C" int g_game_state;
extern "C" unsigned g_ticks_a_second;   // the ticks a second
extern "C" int g_interface_show_set_speed_text_in_single;  // whether a change of speed is told

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall pause_network_game(int pause);
extern "C" void __stdcall queue_order(BYTE *message, int size);     // a message sent
extern "C" void speed_own_game_up();    // the speed, up, down and as at first
extern "C" void slow_own_game_down();
extern "C" void set_own_first_speed();

// A part's player's number, inline
static inline int player_number(const PlayerPart *part)
{
    return part->player_number;
}

// --- the numbers ------------------------------------------------------------

void NumberBlock::destruct()
{
    if (numbers)
        deallocate(numbers);
}

NumberBlock *NumberBlock::assign(const NumberBlock *from)
{
    if (from->number_count > 0) {
        if (from->number_count > room) {
            if (numbers)
                deallocate(numbers);
            room = from->number_count;
            number_count = from->number_count;
            numbers = (int *)allocate_cleared(room * sizeof(int));
            memcpy(numbers, from->numbers, number_count * sizeof(int));
        } else {
            number_count = from->number_count;
            memcpy(numbers, from->numbers, number_count * sizeof(int));
        }
    } else
        number_count = from->number_count;
    return this;
}

void NumberBlock::set_numbers(const int *from, int count)
{
    if (count > 0) {
        if (count > room) {
            if (numbers)
                deallocate(numbers);
            room = count;
            number_count = count;
            numbers = (int *)allocate_cleared(count * sizeof(int));
            memcpy(numbers, from, number_count * sizeof(int));
        } else {
            number_count = count;
            memcpy(numbers, from, number_count * sizeof(int));
        }
    } else
        number_count = count;
}

void NumberBlock::add_numbers(const int *from, int count)
{
    if (!from || !count)
        return;
    if (number_count + count > room) {
        room = number_count + count;
        int *numbers = (int *)allocate_cleared(room * sizeof(int));
        if (number_count > 0)
            memcpy(numbers, this->numbers, number_count * sizeof(int));
        if (this->numbers)
            deallocate(this->numbers);
        this->numbers = numbers;
    }
    memcpy(&numbers[number_count], from, count * sizeof(int));
    number_count += count;
}

// The numbers to take out, copied: each found is replaced by the last
extern "C" int *g_command_objects;
extern "C" int g_command_objects_room;  // and how many there's room for

void NumberBlock::remove_numbers(const int *gone, int count)
{
    if (!gone || !count || !numbers || !number_count)
        return;
    if (g_command_objects_room < count) {
        if (g_command_objects)
            deallocate(g_command_objects);
        g_command_objects_room = count;
        g_command_objects = (int *)allocate_cleared(count * sizeof(int));
    }
    int *left = g_command_objects;
    memcpy(left, gone, count * sizeof(int));
    int kept = 0;
    int i = 0;
    int old_count = number_count;
    while (i < old_count) {
        int j;
        for (j = 0; j < count; j++)
            if (numbers[i] == left[j])
                break;
        if (j < count) {
            if (j < count - 1)
                left[j] = left[count - 1];
            count--;
            number_count--;
            i++;
        } else {
            if (i != kept)
                numbers[kept] = numbers[i];
            i++;
            kept++;
        }
    }
}

void NumberBlock::add_called(int number)
{
    add(number);
}

// --- a command given --------------------------------------------------------

void GameInterface::give_command(UnitCommand *command, OrderArray *objects)
{
    if (!(g_turn_flags & TURNS_NETWORK)) {
        part->order_command(command, &selected[level_index]);
        if (is_paused() && !(g_turn_flags & TURNS_NETWORK)) {
            ticks_to_first_refresh = 0;
            pause_game(0);
        }
    } else if (command->type != 0x15f || sends_commands) {
        if (command && g_interface && g_interface->part) {
            BYTE *message = 0;
            int size = encode_command(&message, command, objects);
            if (size > 0)
                queue_order(message, size);
        }
    }
}

BYTE GameInterface::compare_with_last_command(NumberBlock *last, NumberBlock *changed)
{
    NumberBlock *selected = &last_own_numbers;
    selected->number_count = 0;
    {
        int index = -1;
        while (this->selected[level_index].next(&index))
            selected->add_called(
                ((PlacedObject *)this->selected[level_index].array->elements[index])->get_object_number());
    }
    if (selected->number_count == last->number_count
        && (!selected->number_count
            || !memcmp(selected->numbers, last->numbers, selected->number_count * sizeof(int)))) {
        changed->number_count = 0;
        return 1;
    }
    if (last_own_numbers.number_count != last->number_count && last_own_numbers.number_count
        && last->number_count) {
        int more = last_own_numbers.number_count - last->number_count;
        if ((more < 0 ? -more : more)
            < (last_own_numbers.number_count < last->number_count
               ? last_own_numbers.number_count : last->number_count)) {
            if (last_own_numbers.number_count > last->number_count) {
                if (!memcmp(last_own_numbers.numbers, last->numbers, last->number_count * sizeof(int))) {
                    changed->set_numbers(&last_own_numbers.numbers[last->number_count], more);
                    last->assign(selected);
                    return 2;
                }
                last->assign(selected);
                changed->assign(selected);
                return 0;
            }
            changed->number_count = 0;
            int kept = 0;
            int i = 0;
            while (kept < last_own_numbers.number_count && i < last->number_count) {
                int number = last->numbers[i];
                if (last_own_numbers.numbers[kept] == number) {
                    kept++;
                    i++;
                } else {
                    changed->add(number);
                    i++;
                }
            }
            if (kept == last_own_numbers.number_count) {
                if (i < last->number_count)
                    changed->add_numbers(&last->numbers[i], last->number_count - i);
                last->assign(selected);
                return 3;
            }
            last->assign(selected);
            changed->assign(selected);
            return 0;
        }
    }
    last->assign(selected);
    changed->assign(selected);
    return 0;
}

int GameInterface::encode_command(BYTE **out, UnitCommand *command, OrderArray *objects)
{
    BYTE kind;
    if (objects) {
        changed_numbers.number_count = 0;
        for (int i = 0; i < objects->count; i++)
            changed_numbers.add(((PlacedObject *)objects->elements[i])->get_object_number());
        kind = 4;
    } else
        kind = compare_with_last_command(&last_sent_numbers, &changed_numbers);
    int size = kind == 1 ? 0x28 : 0x28 + changed_numbers.count() * sizeof(int);
    if (size > waiting_size) {
        if (waiting_bytes)
            deallocate(waiting_bytes);
        waiting_size = size;
        waiting_bytes = (BYTE *)allocate_cleared(size);
    }
    CommandMessage *message = (CommandMessage *)waiting_bytes;
    *out = waiting_bytes;
    if (!message || !command || !g_interface || !g_interface->part)
        return 0;
    message->kind = 0;
    message->size = size;
    message->player = player_number(part);
    message->command_type = command->type;
    message->parameters[0] = command->parameters[0];
    message->parameters[1] = command->parameters[1];
    message->parameters[2] = command->parameters[2];
    message->parameters[3] = command->parameters[3];
    message->parameters[4] = command->parameters[4];
    message->parameters[5] = command->parameters[5];
    message->parameter = command->parameter;
    message->field_18 = command->entry;
    message->field_1c = command->second_entry;
    if (message->command_type == 0x15f)
        *(TransportOrder *)message->parameters = *(TransportOrder *)command->parameters;
    if (command->target_object && (command->target_object->class_bits() & 1) == 1)
        message->target_number = ((PlacedObject *)command->target_object)->get_object_number();
    else
        message->target_number = 0;
    message->objects_change = kind;
    if (kind != 1) {
        message->number_count = changed_numbers.count();
        if (message->number_count > 0) {
            memcpy(message->numbers, changed_numbers.numbers, changed_numbers.number_count * sizeof(int));
            split_numbers(1, message->numbers, changed_numbers.number_count);
        }
    } else
        message->number_count = 0;
    return message->size;
}

// The numbers' low words before their high ones, or put together again
void GameInterface::split_numbers(int split, int *numbers, int count)
{
    if (!numbers || !count)
        return;
    int size = count * sizeof(int);
    if (encoded_room < size) {
        if (encoded)
            deallocate(encoded);
        encoded_room = size;
        encoded = (BYTE *)allocate_cleared(size);
    }
    if (split) {
        WORD *low = (WORD *)encoded;
        WORD *high = low + count;
        for (int i = 0; i < count; i++) {
            low[i] = numbers[i];
            high[i] = numbers[i] >> 16;
        }
        memcpy(numbers, encoded, size);
    } else {
        memcpy(encoded, numbers, size);
        WORD *low = (WORD *)encoded;
        WORD *high = low + count;
        for (int i = 0; i < count; i++)
            numbers[i] = (high[i] << 16) + low[i];
    }
}

// --- the commands by type ---------------------------------------------------

// A command of the type given, without parameters
#define GIVE(type)                                                              \
    UnitCommand *command = make_command(type);                                  \
    give_command(command, 0);                                                   \
    release(command)

void GameInterface::give_record_command()
{
    GIVE(0x11a);
}

void GameInterface::give_record_end_command()
{
    GIVE(0x11b);
}

void GameInterface::give_quick_record_command()
{
    GIVE(0x11d);
}

void GameInterface::give_quick_record_end_command()
{
    GIVE(0x11e);
}

void GameInterface::give_repeat_command()
{
    GIVE(0x11f);
}

void GameInterface::give_carry_out_command()
{
    GIVE(0x11c);
}

void GameInterface::repeat_recorded_orders()
{
    if (recording_state) {
        GIVE(0x11f);
        recording_state = 0;
    }
}

void GameInterface::carry_out_recorded_orders()
{
    GIVE(0x11c);
    recording_state = 0;
}

// The research queue's commands: an item queued, taken out and held (PlayerPart::carry_out_player_command)
void GameInterface::give_research_command(int item)
{
    UnitCommand *command = make_command(COMMAND_RESEARCH_ITEM);
    command->parameter = item;
    give_command(command, 0);
    release(command);
}

void GameInterface::give_research_out_command(int item)
{
    UnitCommand *command = make_command(0x153);
    command->parameter = item;
    give_command(command, 0);
    release(command);
}

void GameInterface::give_research_hold_command(int item)
{
    UnitCommand *command = make_command(0x154);
    command->parameter = item;
    give_command(command, 0);
    release(command);
}

void GameInterface::give_produce_command(int record_id, BYTE is_added)
{
    UnitCommand *command = make_command(COMMAND_PRODUCE);
    command->parameter = record_id;
    command->parameters[0] = is_added;
    give_command(command, 0);
    release(command);
}

void GameInterface::give_player_command(int player_number)
{
    UnitCommand *command = make_command(0x19);
    command->parameters[0] = player_number;
    give_command(command, 0);
    release(command);
}

// Diplomacy's (src/diplomacy.cpp): the player shown and another
void GameInterface::offer_alliance(int other)
{
    UnitCommand *command = make_command(0x15b);
    command->parameters[0] = player_number(part);
    command->parameters[1] = other;
    give_command(command, 0);
    release(command);
}

void GameInterface::make_neutral(int other)
{
    UnitCommand *command = make_command(0x15a);
    command->parameters[0] = player_number(part);
    command->parameters[1] = other;
    give_command(command, 0);
    release(command);
}

void GameInterface::make_enemy(int other)
{
    UnitCommand *command = make_command(0x159);
    command->parameters[0] = player_number(part);
    command->parameters[1] = other;
    give_command(command, 0);
    release(command);
}

void GameInterface::answer_alliance_offer(int other, int accept)
{
    UnitCommand *command = make_command(0x15c);
    command->parameters[0] = other;
    command->parameters[1] = player_number(part);
    command->parameters[3] = accept;
    give_command(command, 0);
    offer_ticks_left = 5;
    release(command);
}

void GameInterface::give_units_to(int player_number)
{
    UnitCommand *command = make_command(0x15d);
    command->parameters[0] = player_number;
    give_command(command, 0);
    release(command);
}

void GameInterface::give_money_to(int player_number, int amount)
{
    UnitCommand *command = make_command(0x15e);
    command->parameters[0] = player_number;
    command->parameter = amount;
    give_command(command, 0);
    release(command);
}

void GameInterface::give_script_to_units(TransportOrder script_id)
{
    UnitCommand *command = make_command(0x15f);
    *(TransportOrder *)command->parameters = script_id;
    give_command(command, 0);
    field_288 = 1;
    release(command);
}

void GameInterface::take_back_order(int entry_id)
{
    UnitCommand *command = make_command(0x162);
    PlayerPart *part = this->part;
    int level = 0;
    for (; level < 4; level++)
        if (g_levels[level] == part->get_level())
            goto found;
    level = -1;
found:
    command->parameters[0] = level;
    command->entry = entry_id;
    give_command(command, 0);
    release(command);
}

void GameInterface::move_design(int record_id, int other_id)
{
    UnitCommand *command = make_command(0x156);
    command->parameter = record_id;
    command->parameters[0] = other_id;
    command->parameters[1] = other_id >> 8;
    command->parameters[2] = other_id >> 16;
    command->parameters[3] = other_id >> 24;
    give_command(command, 0);
    release(command);
}

void GameInterface::remove_design(int record_id)
{
    UnitCommand *command = make_command(0x155);
    command->parameter = record_id;
    give_command(command, 0);
    release(command);
}

// For the machine that decides, of a game of several
void GameInterface::send_ticks_a_turn(int ticks)
{
    int bits = g_turn_flags;
    if (bits & 4 && ~bits & 1) {
        UnitCommand *command = make_command(0xac);
        command->parameter = ticks;
        give_command(command, 0);
        release(command);
    }
}

void GameInterface::send_ticks_between_messages(int ticks)
{
    int bits = g_turn_flags;
    if (bits & 4 && ~bits & 1) {
        UnitCommand *command = make_command(0xad);
        command->parameter = ticks;
        give_command(command, 0);
        release(command);
    }
}

void GameInterface::send_machine_gone(BYTE machine)
{
    if (g_turn_flags & TURNS_NETWORK) {
        UnitCommand *command = make_command(0xae);
        command->parameters[0] = machine;
        give_command(command, 0);
        release(command);
    }
}

extern "C" BYTE g_switch_pause_statics;
extern "C" BYTE g_make_game_faster_statics;
extern "C" BYTE g_make_game_slower_statics;
extern "C" BYTE g_make_game_normal_speed_statics;
STATIC_TEXT(g_net_message_pause_limit_exeeded_text, destruct_net_message_pause_limit_exeeded_text)
STATIC_TEXT(g_message_speed_up_text, destruct_message_speed_up_text)
STATIC_TEXT(g_message_speed_down_text, destruct_message_speed_down_text)
STATIC_TEXT(g_message_speed_default_text, destruct_message_speed_default_text)

// The game faster, up to 50 ticks a second
void GameInterface::make_game_faster()
{
    if (g_turn_flags & TURNS_NETWORK) {
        if (g_ticks_a_second < 50) {
            GIVE(0xa9);
        }
    } else if (g_ticks_a_second < 50) {
        speed_own_game_up();
        if (g_interface_show_set_speed_text_in_single) {
            START_STATIC(g_message_speed_up_text, g_make_game_faster_statics, 1,
                         destruct_message_speed_up_text)
            if (!g_message_speed_up_text.buffer->length)
                look_up_text(&g_message_speed_up_text, "translateMessageSpeedUp");
            show_message(g_message_speed_up_text.buffer->text);
        }
    }
}

// Slower, down to 5
void GameInterface::make_game_slower()
{
    if (g_turn_flags & TURNS_NETWORK) {
        if (g_ticks_a_second > 5) {
            GIVE(0xaa);
        }
    } else if (g_ticks_a_second > 5) {
        slow_own_game_down();
        if (g_interface_show_set_speed_text_in_single) {
            START_STATIC(g_message_speed_down_text, g_make_game_slower_statics, 1,
                         destruct_message_speed_down_text)
            if (!g_message_speed_down_text.buffer->length)
                look_up_text(&g_message_speed_down_text, "translateMessageSpeedDown");
            show_message(g_message_speed_down_text.buffer->text);
        }
    }
}

// And at 20
void GameInterface::make_game_normal_speed()
{
    if (g_turn_flags & TURNS_NETWORK) {
        if (g_ticks_a_second != 20) {
            GIVE(0xab);
        }
    } else if (g_ticks_a_second != 20) {
        set_own_first_speed();
        if (g_interface_show_set_speed_text_in_single) {
            START_STATIC(g_message_speed_default_text, g_make_game_normal_speed_statics, 1,
                         destruct_message_speed_default_text)
            if (!g_message_speed_default_text.buffer->length)
                look_up_text(&g_message_speed_default_text, "translateMessageSpeedDefault");
            show_message(g_message_speed_default_text.buffer->text);
        }
    }
}

// The game paused, or let go on. In a game of several machines each player
// can pause it 5 times, and only the one who did, or the one who decides,
// lets it go on.
void GameInterface::switch_pause()
{
    int bits = g_turn_flags;
    if (bits & 4) {
        if (is_paused()) {
            if (paused_by_own || (g_game_state == 2 && g_turn_flags & TURNS_NETWORK
                && ~g_turn_flags & TURNS_FOLLOWS))
                pause_network_game(0);
        } else if (!paused_by_own) {
            if (own_pause_count < 5) {
                UnitCommand *command = make_command(COMMAND_PAUSE);
                command->parameters[0] = 1;
                give_command(command, 0);
                paused_by_own = 1;
                own_pause_count++;
                release(command);
            } else {
                START_STATIC(g_net_message_pause_limit_exeeded_text, g_switch_pause_statics, 1,
                             destruct_net_message_pause_limit_exeeded_text)
                if (!g_net_message_pause_limit_exeeded_text.buffer->length)
                    look_up_text(&g_net_message_pause_limit_exeeded_text,
                                 "translateNetMessagePauseLimitExeeded");
                show_message(g_net_message_pause_limit_exeeded_text.buffer->text);
            }
        }
    } else {
        pause_game(!is_paused());
        if (!is_paused())
            ticks_to_first_refresh = -1;
    }
}

// Escape or the right button: the order being given put off, by a command
// each kind of it has; the drag or the place given up; or nothing selected
void GameInterface::cancel_mouse_action()
{
    switch (mouse_state) {
    case 0:
        if (recording_state) {
            if (recording_state == 1) {
                {
                    GIVE(0x11b);
                }
                if (selection_page)
                    selection_page->check_record_button(0);
            } else {
                {
                    GIVE(0x11e);
                }
                if (selection_page)
                    selection_page->check_quick_record_button(0);
            }
            recording_state = 0;
        } else {
            give_up_mouse_action(0);
            unselect(0);
            show_selection_again(1, 0, 0);
        }
        break;
    case 1:
        pressed_x = -1;
        pressed_y = -1;
        order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
        mouse_state = 0;
        click_command = 2;
        give_up_level();
        break;
    case 2:
    case 3:
        mouse_state = 0;
        click_command = 2;
        give_up_level();
        break;
    case 4:
        order_marks.hide_place();
        mouse_state = 0;
        click_command = 2;
        give_up_level();
        break;
    }
}
