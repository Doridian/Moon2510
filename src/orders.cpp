// The commands the interface gives (GameInterface, src/game.h): each makes
// a command (src/command.h) of its type and hands it to 0x491770, which
// gives it to what's selected through the player's part, or in a game of
// several machines encodes it for all of them. The numbers of the objects a
// command names go in a message in full or as what changed since the last
// (0x492340); the sending itself is elsewhere.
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

// Bits of the game running; 2: it's one of several machines, 0: and not the
// one that decides (0x4865d0, 0x486640 and 0x486110 act only while it's clear)
extern "C" int g_turn_flags;
extern "C" int g_game_state;
extern "C" unsigned g_ticks_a_second;   // the ticks a second
extern "C" int DAT_0074570c;            // whether a change of speed is told

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall FUN_00699880(int a);
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" void FUN_0065a860();         // the speed, up, down and as at first
extern "C" void FUN_0065a890();
extern "C" void FUN_0065a8c0();
extern "C" int __stdcall show_message(const WCHAR *text);

// A part's player's number (0x5371e0), inline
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

NumberBlock *NumberBlock::FUN_00491420(const NumberBlock *from)
{
    if (from->field_4 > 0) {
        if (from->field_4 > field_0) {
            if (numbers)
                deallocate(numbers);
            field_0 = from->field_4;
            field_4 = from->field_4;
            numbers = (int *)allocate_cleared(field_0 * sizeof(int));
            memcpy(numbers, from->numbers, field_4 * sizeof(int));
        } else {
            field_4 = from->field_4;
            memcpy(numbers, from->numbers, field_4 * sizeof(int));
        }
    } else
        field_4 = from->field_4;
    return this;
}

void NumberBlock::FUN_004914b0(const int *from, int count)
{
    if (count > 0) {
        if (count > field_0) {
            if (numbers)
                deallocate(numbers);
            field_0 = count;
            field_4 = count;
            numbers = (int *)allocate_cleared(count * sizeof(int));
            memcpy(numbers, from, field_4 * sizeof(int));
        } else {
            field_4 = count;
            memcpy(numbers, from, field_4 * sizeof(int));
        }
    } else
        field_4 = count;
}

void NumberBlock::FUN_00491530(const int *from, int count)
{
    if (!from || !count)
        return;
    if (field_4 + count > field_0) {
        field_0 = field_4 + count;
        int *numbers = (int *)allocate_cleared(field_0 * sizeof(int));
        if (field_4 > 0)
            memcpy(numbers, this->numbers, field_4 * sizeof(int));
        if (this->numbers)
            deallocate(this->numbers);
        this->numbers = numbers;
    }
    memcpy(&numbers[field_4], from, count * sizeof(int));
    field_4 += count;
}

// The numbers to take out, copied: each found is replaced by the last
extern "C" int *DAT_0076cbbc;
extern "C" int DAT_0076cbc0;            // and how many there's room for

void NumberBlock::FUN_004915c0(const int *gone, int count)
{
    if (!gone || !count || !numbers || !field_4)
        return;
    if (DAT_0076cbc0 < count) {
        if (DAT_0076cbbc)
            deallocate(DAT_0076cbbc);
        DAT_0076cbc0 = count;
        DAT_0076cbbc = (int *)allocate_cleared(count * sizeof(int));
    }
    int *left = DAT_0076cbbc;
    memcpy(left, gone, count * sizeof(int));
    int kept = 0;
    int i = 0;
    int old_count = field_4;
    while (i < old_count) {
        int j;
        for (j = 0; j < count; j++)
            if (numbers[i] == left[j])
                break;
        if (j < count) {
            if (j < count - 1)
                left[j] = left[count - 1];
            count--;
            field_4--;
            i++;
        } else {
            if (i != kept)
                numbers[kept] = numbers[i];
            i++;
            kept++;
        }
    }
}

void NumberBlock::FUN_004916e0(int number)
{
    add(number);
}

// --- a command given --------------------------------------------------------

void GameInterface::give_command(UnitCommand *command, OrderArray *objects)
{
    if (!(g_turn_flags & TURNS_NETWORK)) {
        part->FUN_004c9fb0(command, &selected[level_index]);
        if (is_paused() && !(g_turn_flags & TURNS_NETWORK)) {
            field_338 = 0;
            pause_game(0);
        }
    } else if (command->type != 0x15f || field_86c) {
        if (command && g_interface && g_interface->part) {
            BYTE *message = 0;
            int size = FUN_00491f80(&message, command, objects);
            if (size > 0)
                FUN_00699610(message, size);
        }
    }
}

BYTE GameInterface::FUN_00492340(NumberBlock *last, NumberBlock *changed)
{
    NumberBlock *selected = &field_3cc;
    selected->field_4 = 0;
    {
        int index = -1;
        while (this->selected[level_index].next(&index))
            selected->FUN_004916e0(
                ((PlacedObject *)this->selected[level_index].array->elements[index])->LS_0054c0a0());
    }
    if (selected->field_4 == last->field_4
        && (!selected->field_4
            || !memcmp(selected->numbers, last->numbers, selected->field_4 * sizeof(int)))) {
        changed->field_4 = 0;
        return 1;
    }
    if (field_3cc.field_4 != last->field_4 && field_3cc.field_4 && last->field_4) {
        int more = field_3cc.field_4 - last->field_4;
        if ((more < 0 ? -more : more)
            < (field_3cc.field_4 < last->field_4 ? field_3cc.field_4 : last->field_4)) {
            if (field_3cc.field_4 > last->field_4) {
                if (!memcmp(field_3cc.numbers, last->numbers, last->field_4 * sizeof(int))) {
                    changed->FUN_004914b0(&field_3cc.numbers[last->field_4], more);
                    last->FUN_00491420(selected);
                    return 2;
                }
                last->FUN_00491420(selected);
                changed->FUN_00491420(selected);
                return 0;
            }
            changed->field_4 = 0;
            int kept = 0;
            int i = 0;
            while (kept < field_3cc.field_4 && i < last->field_4) {
                int number = last->numbers[i];
                if (field_3cc.numbers[kept] == number) {
                    kept++;
                    i++;
                } else {
                    changed->add(number);
                    i++;
                }
            }
            if (kept == field_3cc.field_4) {
                if (i < last->field_4)
                    changed->FUN_00491530(&last->numbers[i], last->field_4 - i);
                last->FUN_00491420(selected);
                return 3;
            }
            last->FUN_00491420(selected);
            changed->FUN_00491420(selected);
            return 0;
        }
    }
    last->FUN_00491420(selected);
    changed->FUN_00491420(selected);
    return 0;
}

int GameInterface::FUN_00491f80(BYTE **out, UnitCommand *command, OrderArray *objects)
{
    BYTE kind;
    if (objects) {
        field_3c0.field_4 = 0;
        for (int i = 0; i < objects->count; i++)
            field_3c0.add(((PlacedObject *)objects->elements[i])->LS_0054c0a0());
        kind = 4;
    } else
        kind = FUN_00492340(&field_3b4, &field_3c0);
    int size = kind == 1 ? 0x28 : 0x28 + field_3c0.count() * sizeof(int);
    if (size > field_3dc) {
        if (field_3d8)
            deallocate(field_3d8);
        field_3dc = size;
        field_3d8 = (BYTE *)allocate_cleared(size);
    }
    Type_00491f80 *message = (Type_00491f80 *)field_3d8;
    *out = field_3d8;
    if (!message || !command || !g_interface || !g_interface->part)
        return 0;
    message->field_0 = 0;
    message->field_4 = size;
    message->field_8 = player_number(part);
    message->field_c = command->type;
    message->field_e[0] = command->parameters[0];
    message->field_e[1] = command->parameters[1];
    message->field_e[2] = command->parameters[2];
    message->field_e[3] = command->parameters[3];
    message->field_e[4] = command->parameters[4];
    message->field_e[5] = command->parameters[5];
    message->field_14 = command->field_18;
    message->field_18 = command->field_1c;
    message->field_1c = command->field_20;
    if (message->field_c == 0x15f)
        *(Type_0048e120 *)message->field_e = *(Type_0048e120 *)command->parameters;
    if (command->target_object && (command->target_object->class_bits() & 1) == 1)
        message->field_20 = ((PlacedObject *)command->target_object)->LS_0054c0a0();
    else
        message->field_20 = 0;
    message->field_24 = kind;
    if (kind != 1) {
        message->field_26 = field_3c0.count();
        if (message->field_26 > 0) {
            memcpy(message->field_28, field_3c0.numbers, field_3c0.field_4 * sizeof(int));
            FUN_00494930(1, message->field_28, field_3c0.field_4);
        }
    } else
        message->field_26 = 0;
    return message->field_4;
}

// The numbers' low words before their high ones, or put together again
void GameInterface::FUN_00494930(int split, int *numbers, int count)
{
    if (!numbers || !count)
        return;
    int size = count * sizeof(int);
    if (field_3e4 < size) {
        if (field_3e0)
            deallocate(field_3e0);
        field_3e4 = size;
        field_3e0 = (BYTE *)allocate_cleared(size);
    }
    if (split) {
        WORD *low = (WORD *)field_3e0;
        WORD *high = low + count;
        for (int i = 0; i < count; i++) {
            low[i] = numbers[i];
            high[i] = numbers[i] >> 16;
        }
        memcpy(numbers, field_3e0, size);
    } else {
        memcpy(field_3e0, numbers, size);
        WORD *low = (WORD *)field_3e0;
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

void GameInterface::FUN_00489bd0()
{
    GIVE(0x11a);
}

void GameInterface::FUN_00489c30()
{
    GIVE(0x11b);
}

void GameInterface::FUN_00489c90()
{
    GIVE(0x11d);
}

void GameInterface::FUN_00489cf0()
{
    GIVE(0x11e);
}

void GameInterface::FUN_00489d50()
{
    GIVE(0x11f);
}

void GameInterface::FUN_00489db0()
{
    GIVE(0x11c);
}

void GameInterface::FUN_0048b0f0()
{
    if (field_28c) {
        GIVE(0x11f);
        field_28c = 0;
    }
}

void GameInterface::FUN_0048b160()
{
    GIVE(0x11c);
    field_28c = 0;
}

// The research queue's commands: an item queued, taken out and held (0x4c96e0)
void GameInterface::FUN_0048d330(int item)
{
    UnitCommand *command = make_command(COMMAND_RESEARCH_ITEM);
    command->field_18 = item;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048d390(int item)
{
    UnitCommand *command = make_command(0x153);
    command->field_18 = item;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048d3f0(int item)
{
    UnitCommand *command = make_command(0x154);
    command->field_18 = item;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048d450(int a, BYTE b)
{
    UnitCommand *command = make_command(COMMAND_PRODUCE);
    command->field_18 = a;
    command->parameters[0] = b;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048d4c0(int a)
{
    UnitCommand *command = make_command(0x19);
    command->parameters[0] = a;
    give_command(command, 0);
    release(command);
}

// Diplomacy's (src/diplomacy.cpp): the player shown and another
void GameInterface::FUN_0048de80(int other)
{
    UnitCommand *command = make_command(0x15b);
    command->parameters[0] = player_number(part);
    command->parameters[1] = other;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048def0(int other)
{
    UnitCommand *command = make_command(0x15a);
    command->parameters[0] = player_number(part);
    command->parameters[1] = other;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048df60(int other)
{
    UnitCommand *command = make_command(0x159);
    command->parameters[0] = player_number(part);
    command->parameters[1] = other;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048dfd0(int other, int accept)
{
    UnitCommand *command = make_command(0x15c);
    command->parameters[0] = other;
    command->parameters[1] = player_number(part);
    command->parameters[3] = accept;
    give_command(command, 0);
    field_280 = 5;
    release(command);
}

void GameInterface::FUN_0048e050(int a)
{
    UnitCommand *command = make_command(0x15d);
    command->parameters[0] = a;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048e0b0(int a, int b)
{
    UnitCommand *command = make_command(0x15e);
    command->parameters[0] = a;
    command->field_18 = b;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048e120(Type_0048e120 a)
{
    UnitCommand *command = make_command(0x15f);
    *(Type_0048e120 *)command->parameters = a;
    give_command(command, 0);
    field_288 = 1;
    release(command);
}

void GameInterface::FUN_0048e1a0(int a)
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
    command->field_1c = a;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048e240(int a, int b)
{
    UnitCommand *command = make_command(0x156);
    command->field_18 = a;
    command->parameters[0] = b;
    command->parameters[1] = b >> 8;
    command->parameters[2] = b >> 16;
    command->parameters[3] = b >> 24;
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048e2c0(int a)
{
    UnitCommand *command = make_command(0x155);
    command->field_18 = a;
    give_command(command, 0);
    release(command);
}

// For the machine that decides, of a game of several
void GameInterface::FUN_004865d0(int a)
{
    int bits = g_turn_flags;
    if (bits & 4 && ~bits & 1) {
        UnitCommand *command = make_command(0xac);
        command->field_18 = a;
        give_command(command, 0);
        release(command);
    }
}

void GameInterface::FUN_00486640(int a)
{
    int bits = g_turn_flags;
    if (bits & 4 && ~bits & 1) {
        UnitCommand *command = make_command(0xad);
        command->field_18 = a;
        give_command(command, 0);
        release(command);
    }
}

void GameInterface::FUN_004866b0(BYTE a)
{
    if (g_turn_flags & TURNS_NETWORK) {
        UnitCommand *command = make_command(0xae);
        command->parameters[0] = a;
        give_command(command, 0);
        release(command);
    }
}

extern "C" BYTE DAT_0076c150;
extern "C" BYTE DAT_0076c148;
extern "C" BYTE DAT_0076c140;
extern "C" BYTE DAT_0076c138;
STATIC_TEXT(DAT_0076c14c, FUN_00486270)
STATIC_TEXT(DAT_0076c144, FUN_00486380)
STATIC_TEXT(DAT_0076c13c, FUN_00486490)
STATIC_TEXT(DAT_0076c134, FUN_004865a0)

// The game faster, up to 50 ticks a second
void GameInterface::FUN_004862a0()
{
    if (g_turn_flags & TURNS_NETWORK) {
        if (g_ticks_a_second < 50) {
            GIVE(0xa9);
        }
    } else if (g_ticks_a_second < 50) {
        FUN_0065a860();
        if (DAT_0074570c) {
            START_STATIC(DAT_0076c144, DAT_0076c148, 1, FUN_00486380)
            if (!DAT_0076c144.buffer->length)
                look_up_text(&DAT_0076c144, "translateMessageSpeedUp");
            show_message(DAT_0076c144.buffer->text);
        }
    }
}

// Slower, down to 5
void GameInterface::FUN_004863b0()
{
    if (g_turn_flags & TURNS_NETWORK) {
        if (g_ticks_a_second > 5) {
            GIVE(0xaa);
        }
    } else if (g_ticks_a_second > 5) {
        FUN_0065a890();
        if (DAT_0074570c) {
            START_STATIC(DAT_0076c13c, DAT_0076c140, 1, FUN_00486490)
            if (!DAT_0076c13c.buffer->length)
                look_up_text(&DAT_0076c13c, "translateMessageSpeedDown");
            show_message(DAT_0076c13c.buffer->text);
        }
    }
}

// And at 20
void GameInterface::FUN_004864c0()
{
    if (g_turn_flags & TURNS_NETWORK) {
        if (g_ticks_a_second != 20) {
            GIVE(0xab);
        }
    } else if (g_ticks_a_second != 20) {
        FUN_0065a8c0();
        if (DAT_0074570c) {
            START_STATIC(DAT_0076c134, DAT_0076c138, 1, FUN_004865a0)
            if (!DAT_0076c134.buffer->length)
                look_up_text(&DAT_0076c134, "translateMessageSpeedDefault");
            show_message(DAT_0076c134.buffer->text);
        }
    }
}

// The game paused, or let go on. In a game of several machines each player
// can pause it 5 times, and only the one who did, or the one who decides,
// lets it go on.
void GameInterface::FUN_00486110()
{
    int bits = g_turn_flags;
    if (bits & 4) {
        if (is_paused()) {
            if (field_3b0 || (g_game_state == 2 && g_turn_flags & TURNS_NETWORK
                && ~g_turn_flags & TURNS_FOLLOWS))
                FUN_00699880(0);
        } else if (!field_3b0) {
            if (field_3ac < 5) {
                UnitCommand *command = make_command(COMMAND_PAUSE);
                command->parameters[0] = 1;
                give_command(command, 0);
                field_3b0 = 1;
                field_3ac++;
                release(command);
            } else {
                START_STATIC(DAT_0076c14c, DAT_0076c150, 1, FUN_00486270)
                if (!DAT_0076c14c.buffer->length)
                    look_up_text(&DAT_0076c14c, "translateNetMessagePauseLimitExeeded");
                show_message(DAT_0076c14c.buffer->text);
            }
        }
    } else {
        pause_game(!is_paused());
        if (!is_paused())
            field_338 = -1;
    }
}

// Escape or the right button: the order being given put off, by a command
// each kind of it has; the drag or the place given up; or nothing selected
void GameInterface::FUN_00487ac0()
{
    switch (mouse_state) {
    case 0:
        if (field_28c) {
            if (field_28c == 1) {
                {
                    GIVE(0x11b);
                }
                if (selection_page)
                    selection_page->FUN_004e2ae0(0);
            } else {
                {
                    GIVE(0x11e);
                }
                if (selection_page)
                    selection_page->FUN_004e2b20(0);
            }
            field_28c = 0;
        } else {
            FUN_00489e10(0);
            FUN_00480330(0);
            FUN_00489f80(1, 0, 0);
        }
        break;
    case 1:
        field_224 = -1;
        field_228 = -1;
        order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
        mouse_state = 0;
        click_command = 2;
        FUN_004834c0();
        break;
    case 2:
    case 3:
        mouse_state = 0;
        click_command = 2;
        FUN_004834c0();
        break;
    case 4:
        order_marks.FUN_0053b500();
        mouse_state = 0;
        click_command = 2;
        FUN_004834c0();
        break;
    }
}
