// A player (Player) and its part in a level (PlayerPart, both
// src/player.h) written to a saved game and read from one, field by field.
#include <windows.h>
#include <string.h>
#include "address.h"
#include "player.h"
#include "widgets.h"
#include "unit.h"
#include "building.h"
#include "game.h"
#include "params.h"
#include "lists.h"
#include "arrays.h"
#include "serial.h"
#include "progress.h"
#include "race.h"

// The null voice a slot is set to: 0, in .rdata
static MessageSoundArray *const g_null_object_part = 0;

// Whether the saved game being read is of the version or a later one
extern "C" int __stdcall save_is_at_least(int major, int minor);

// A string of UTF-16 read, its length first
extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *string);

// The window shown while a level or a game loads moved on by a step (its
// number: how far is a table's)
extern "C" void __stdcall show_loading_step(int step);

// Every element destroyed: the array's RemoveAll, inline
static __forceinline void remove_all(OrderedVehicleArray *array)
{
    if (array->count > 0) {
        OrderedVehicle *gone = array->elements;
        for (int count = array->count; count; count--, gone++)
            gone->deleting_destructor(0);
        array->count = 0;
    }
}

// A part of it that couldn't be read or written marks the stream
static __forceinline void check(Stream *stream, int done)
{
    if (!done)
        stream->status = STATUS_MISUSE;
}

template <class A>
static __forceinline ListSlot *slot_of(A *&list)
{
    return (ListSlot *)&list;
}

template <class T>
static __forceinline CountedObject **object(T *&slot)
{
    return (CountedObject **)&slot;
}

// Whether there's a list, then its array
template <class A>
static __forceinline void write_list(Stream *stream, A *&list)
{
    write_value(stream, (BYTE)(list != 0));
    if (list)
        list->write(stream);
}

template <class A>
static __forceinline void read_list(Stream *stream, A *&list)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        list = new_array(list);
        list->read(stream);
    }
}

int PlayerPart::write(Stream *stream)
{
    if (!((SavedObject *)this)->SavedObject::write(stream))
        return 0;
    stream->write_object((CountedObject *)player);
    stream->write_object((CountedObject *)level);
    write_value(stream, level_index);
    stream->write_object((CountedObject *)game_interface);
    write_value(stream, player_bit);
    write_value(stream, player_number);
    write_value(stream, friends);
    write_value(stream, lent_view);
    write_value(stream, is_base);
    check(stream, slot_of(sources)->write(stream));
    check(stream, slot_of(buildings)->write(stream));
    check(stream, slot_of(carried_buildings)->write(stream));
    check(stream, slot_of(copulas)->write(stream));
    check(stream, slot_of(unit_lists)->write(stream));
    write_value(stream, field_3c);
    check(stream, slot_of(vehicles)->write(stream));
    // The sorted words: whether there's a first, and after each whether there's another
    write_value(stream, SAVED_LINK(sorted_values));
    for (SortedValues *numbers = sorted_values; numbers; numbers = numbers->next) {
        write_entry_id(stream, numbers->group_id);
        check(stream, (&numbers->values)->write(stream));
        write_value(stream, SAVED_LINK(numbers->next));
    }
    write_value(stream, money);
    write_value(stream, message_time);
    check(stream, (&message_times)->write(stream));
    write_value(stream, last_message_tick);
    check(stream, (&waiting_messages)->write(stream));
    check(stream, (&objects_to_supply)->write(stream));
    write_value(stream, has_waiting_order);
    check(stream, (&pending_orders)->write(stream));
    stream->write_object(transport_centre);
    write_value(stream, can_send_money);
    write_value(stream, headquarters_tasks);
    stream->write_object((CountedObject *)ai);
    write_value(stream, is_in_statistics);
    write_part_statistics(stream, &statistics);
    write_list(stream, laser_walls);
    write_value(stream, near_building_turn);
    check(stream, (&disabled_commands)->write(stream));
    for (int i = 0; i < 0x25; i++)
        write_value(stream, building_recycle_percents[i]);
    write_value(stream, unit_recycle_percent);
    write_value(stream, starting_place_distance);
    return 1;
}

// Sorted words made empty, for a parameter group's entry read next
static __forceinline SortedValues *new_numbers()
{
    SortedValues *numbers = (SortedValues *)allocate_cleared(sizeof(SortedValues));
    if (numbers) {
        numbers->values.construct_ascending();
        numbers->group_id = 0xffffffff;
        return numbers;
    }
    return 0;
}

static __forceinline void read_numbers(Stream *stream, SortedValues *numbers)
{
    read_entry_id(stream, (int *)&numbers->group_id);
    check(stream, (&numbers->values)->read(stream));
    // whether there's another: the next, once it's read
    int next;
    read_value(stream, next);
    numbers->next = (SortedValues *)(size_t)next;
}

static __forceinline void set_voice(MessageSoundArray *&slot, MessageSoundArray *voice)
{
    if (slot)
        slot->release_reference();
    slot = voice;
}

// MFC's RemoveAll: every element let go of, and their room given back
static __forceinline void remove_all(ObjectArray *list)
{
    if (list->elements) {
        destruct_elements(list->elements, list->count);
        deallocate(list->elements);
        list->elements = 0;
    }
    list->count = list->room = 0;
}

int PlayerPart::read(Stream *stream)
{
    if (!((SavedObject *)this)->SavedObject::read(stream))
        return 0;
    stream->read_object(object(player));
    stream->read_object(object(level));
    read_value(stream, level_index);
    stream->read_object(object(game_interface));
    read_value(stream, player_bit);
    read_value(stream, player_number);
    read_value(stream, friends);
    read_value(stream, lent_view);
    read_value(stream, is_base);
    check(stream, slot_of(sources)->read(stream));
    check(stream, slot_of(buildings)->read(stream));
    check(stream, slot_of(carried_buildings)->read(stream));
    check(stream, slot_of(copulas)->read(stream));
    check(stream, ((SavedUnitListList *)&unit_lists)->read(stream));
    read_value(stream, field_3c);
    check(stream, ((SavedVehicleList *)&vehicles)->read(stream));
    int first;
    read_value(stream, first);
    sorted_values = (SortedValues *)(size_t)first;
    if (sorted_values) {
        SortedValues *numbers = new_numbers();
        sorted_values = numbers;
        read_numbers(stream, numbers);
        SortedValues *last = sorted_values;
        while (last->next) {
            numbers = new_numbers();
            read_numbers(stream, numbers);
            last->next = numbers;
            last = numbers;
        }
    }
    read_value(stream, money);
    read_value(stream, message_time);
    check(stream, (&message_times)->read(stream));
    if (player->is_shown) {
        int entry = -1;
        switch (player->race) {
        case RACE_UCS:
            entry = g_parameters.special_entry_id(0xb);
            break;
        case RACE_ED:
            entry = g_parameters.special_entry_id(0xa);
            break;
        case RACE_LC:
            entry = g_parameters.special_entry_id(0xc);
            break;
        }
        if (entry != -1)
            set_voice(voice, load_message_sounds(entry));
        else
            set_voice(voice, g_null_object_part);
    } else
        set_voice(voice, g_null_object_part);
    read_value(stream, last_message_tick);
    check(stream, (&waiting_messages)->read(stream));
    check(stream, (&objects_to_supply)->read(stream));
    read_value(stream, has_waiting_order);
    check(stream, (&pending_orders)->read(stream));
    clear(transport_centre, 0);
    stream->read_object(object(transport_centre));
    read_value(stream, can_send_money);
    read_value(stream, headquarters_tasks);
    if (ai)
        ai->give_up();
    ai = 0;
    stream->read_object(object(ai));
    read_value(stream, is_in_statistics);
    read_part_statistics(stream, &statistics);
    read_list(stream, laser_walls);
    read_value(stream, near_building_turn);
    check(stream, (&disabled_commands)->read(stream));
    for (int i = 0; i < 0x25; i++)
        read_value(stream, building_recycle_percents[i]);
    read_value(stream, unit_recycle_percent);
    read_value(stream, starting_place_distance);
    return 1;
}

static __forceinline void read_bytes(Stream *stream, void *data, unsigned size)
{
    stream->read(data, size);
}

// Some words, one after another
template <class T>
static __forceinline void write_all(Stream *stream, const T *values, int count)
{
    for (int i = 0; i < count; i++)
        write_value(stream, values[i]);
}

template <class T>
static __forceinline void read_all(Stream *stream, T *values, int count)
{
    for (int i = 0; i < count; i++)
        read_value(stream, values[i]);
}

int Player::write(Stream *stream)
{
    int i;
    if (!((SavedObject *)this)->SavedObject::write(stream))
        return 0;
    write_length_text(stream, name_text.buffer->text);
    write_bytes(stream, &picture, sizeof picture);
    write_value(stream, race);
    write_value(stream, player_bit);
    write_value(stream, number_in_game);
    write_value(stream, colour);
    write_value(stream, allies);
    write_value(stream, lent_views);
    write_value(stream, views_not_lent);
    write_value(stream, friends);
    write_value(stream, not_friends);
    write_value(stream, neutrals);
    write_value(stream, enemies);
    write_value(stream, control);
    write_value(stream, outlives_level);
    write_value(stream, is_shown);
    for (i = 0; i < 4; i++)
        stream->write_object((CountedObject *)parts[i]);
    check(stream, research->own_write(stream));
    stream->write_object((CountedObject *)research_ai);
    write_value(stream, is_before_first_tick);
    write_value(stream, has_units_limit_set);
    write_value(stream, units_limit);
    write_value(stream, units_limit_used);
    write_value(stream, alliances_offered);
    write_value(stream, alliances_received);
    check(stream, (&alliance_offer_numbers)->write(stream));
    write_unseen_cells(stream);
    write_value(stream, money_sent_to_orbit);
    write_value(stream, orbit_send_count);
    write_value(stream, orbit_send_count_told);
    write_value(stream, orbit_messages_told);
    stream->write_object(orbit_building);
    check(stream, slot_of(buildings_waiting_for_transport)->write(stream));
    check(stream, slot_of(buildings_being_served)->write(stream));
    write_value(stream, building_transports_out);
    write_all(stream, building_transports_by_level, 4);
    write_value(stream, money_transport_out);
    write_list(stream, waiting_money_transports);
    write_value(stream, orbit_transport_out);
    check(stream, (&money_on_its_way)->write(stream));
    check(stream, (&ordered_vehicles)->write(stream));
    check(stream, (&orders_on_their_way)->write(stream));
    write_value(stream, vehicles_awaited);
    write_all(stream, vehicles_awaited_by_level, 4);
    write_value(stream, field_128);
    check(stream, (&research_queue)->write(stream));
    write_value(stream, research_index);
    write_list(stream, labs);
    write_value(stream, lab_count);
    write_all(stream, labs_by_level, 4);
    write_value(stream, research_rate);
    write_value(stream, ticks_to_research_payment);
    write_value(stream, research_payment_short);
    write_value(stream, research_payment);
    write_value(stream, pays_from_first_level);
    stream->write_object((CountedObject *)transport);
    write_list(stream, transports_from_orbit);
    for (i = 0; i < 3; i++)
        check(stream, event_positions[i].write(stream));
    write_all(stream, event_position_ticks, 3);
    write_value(stream, next_event_position);
    write_all(stream, script_data, 20);
    for (i = 0; i < 20; i++)
        stream->write_object(script_units[i]);
    write_all(stream, script_unit_may_be_off_map, 20);
    write_value(stream, can_give_units);
    write_value(stream, can_give_money);
    write_value(stream, is_research_paused);
    write_value(stream, is_production_paused);
    check(stream, ((NumberArray *)&special_tab_units)->write(stream));
    write_all(stream, lent_view_ticks, 16);
    check(stream, (&orders_on_their_way_up)->write(stream));
    return 1;
}

// An array of held objects (the money transports that wait) read: whether there
// are any, then their array
int WaitingVehicleSlot::read(Stream *stream)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        array = new_array(array);
        array->read(stream);
    }
    return 1;
}

// read_list, where the array's constructor is called
static __forceinline void read_labs(Stream *stream, ObjectArray *&list)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        ObjectArray *made = (ObjectArray *)allocate_cleared(sizeof(ObjectArray));
        list = made ? made->construct() : 0;
        list->read(stream);
    }
}

int Player::read(Stream *stream)
{
    int i;
    if (!((SavedObject *)this)->SavedObject::read(stream))
        return 0;
    read_wide_string(stream, &name_text);
    read_bytes(stream, &picture, sizeof picture);
    read_value(stream, race);
    read_value(stream, player_bit);
    read_value(stream, number_in_game);
    read_value(stream, colour);
    read_value(stream, allies);
    read_value(stream, lent_views);
    read_value(stream, views_not_lent);
    read_value(stream, friends);
    read_value(stream, not_friends);
    read_value(stream, neutrals);
    read_value(stream, enemies);
    read_value(stream, control);
    read_value(stream, outlives_level);
    read_value(stream, is_shown);
    for (i = 0; i < 4; i++)
        stream->read_object(object(parts[i]));
    check(stream, research->own_read(stream));
    if (research_ai)
        research_ai->release_reference();
    research_ai = 0;
    stream->read_object(object(research_ai));
    read_value(stream, is_before_first_tick);
    read_value(stream, has_units_limit_set);
    read_value(stream, units_limit);
    read_value(stream, units_limit_used);
    read_value(stream, alliances_offered);
    read_value(stream, alliances_received);
    check(stream, (&alliance_offer_numbers)->read(stream));
    read_unseen_cells(stream);
    read_value(stream, money_sent_to_orbit);
    read_value(stream, orbit_send_count);
    read_value(stream, orbit_send_count_told);
    read_value(stream, orbit_messages_told);
    clear(orbit_building, 0);
    stream->read_object(object(orbit_building));
    check(stream, slot_of(buildings_waiting_for_transport)->read(stream));
    check(stream, slot_of(buildings_being_served)->read(stream));
    read_value(stream, building_transports_out);
    read_all(stream, building_transports_by_level, 4);
    read_value(stream, money_transport_out);
    check(stream, ((WaitingVehicleSlot *)&waiting_money_transports)->read(stream));
    read_value(stream, orbit_transport_out);
    check(stream, (&money_on_its_way)->read(stream));
    check(stream, (&ordered_vehicles)->read(stream));
    check(stream, (&orders_on_their_way)->read(stream));
    read_value(stream, vehicles_awaited);
    read_all(stream, vehicles_awaited_by_level, 4);
    read_value(stream, field_128);
    check(stream, (&research_queue)->read(stream));
    read_value(stream, research_index);
    read_labs(stream, labs);
    read_value(stream, lab_count);
    read_all(stream, labs_by_level, 4);
    read_value(stream, research_rate);
    read_value(stream, ticks_to_research_payment);
    read_value(stream, research_payment_short);
    read_value(stream, research_payment);
    read_value(stream, pays_from_first_level);
    clear(transport, 0);
    stream->read_object(object(transport));
    read_list(stream, transports_from_orbit);
    for (i = 0; i < 3; i++)
        check(stream, event_positions[i].read(stream));
    read_all(stream, event_position_ticks, 3);
    read_value(stream, next_event_position);
    read_all(stream, script_data, 20);
    for (i = 0; i < 20; i++) {
        clear(script_units[i], 0);
        stream->read_object(object(script_units[i]));
    }
    read_all(stream, script_unit_may_be_off_map, 20);
    read_value(stream, can_give_units);
    read_value(stream, can_give_money);
    read_value(stream, is_research_paused);
    read_value(stream, is_production_paused);
    check(stream, ((NumberArray *)&special_tab_units)->read(stream));
    read_all(stream, lent_view_ticks, 16);
    // None in the older saves
    if (save_is_at_least(10, 1))
        check(stream, (&orders_on_their_way_up)->read(stream));
    else
        remove_all(&orders_on_their_way_up);
    show_loading_step(5);
    return 1;
}

// --- the bar while a level or a saved game loads -----------------------------

extern "C" void __stdcall draw_screen(int a);    // the screen drawn

extern "C" void __stdcall show_loading_step(int step)
{
    Dialog *window = g_progress_window;
    if (!window)
        return;
    float before = g_progress_done;
    g_progress_done += g_progress_shares[step];
    int percent = (int)g_progress_done;
    if (percent == (int)before)
        return;
    if (percent > 100)
        percent = 100;
    ((ProgressBar *)window->control(0x56c))->set_value(percent);
    draw_screen(0);
}
