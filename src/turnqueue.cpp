// The turns of a network game (src/turns.h). One machine decides: the others
// send it their orders, it puts them in the turns and sends those to all, and
// each machine carries out a turn's orders at the same tick. Whatever is
// missing is asked for again. What's in a message comes after a size, the
// parts of one with several too: a turn's or an order's number, or one of the
// codes below, then its own.
#include <windows.h>
#include <string.h>
#include <limits.h>
#include "turns.h"
#include "array.h"
#include "state.h"
#include "game.h"
#include "player.h"
#include "collection.h"
#include "building.h"
#include "setsize.h"
#include "stream.h"
#include "turnlink.h"

#include "turnparts.h"
#ifdef PORT
#include "../port/runtime/turnsframe.h"
#endif

extern "C" int g_turn_flags;            // the game running (TURNS_FOLLOWS and so on)

// The clock (src/clock.cpp)
extern "C" unsigned __int64 game_clock();
extern "C" unsigned __int64 g_next_tick_time;  // when the next tick is due
extern "C" unsigned __int64 g_tick_length;  // and how long one is
extern "C" int g_ticks_start_now;       // the tick's time is taken anew
extern "C" HANDLE g_sender_end_event;   // set to end the thread that sends
extern "C" HANDLE g_turn_thread_wake_event;  // and to wake it
extern "C" int g_network_up;            // how much shorter a tick gets, to catch up
extern "C" int g_network_up_1;          // and at most
extern "C" int g_network_down;          // the same for longer ones
extern "C" int g_network_down_1;
extern "C" __int64 __stdcall adjust_tick_length(int change, int limit);

// The turns
extern "C" int g_ticks_a_turn;          // a turn's length in ticks
extern "C" int g_ticks_left_in_turn;    // the ticks left of this one
extern "C" int g_turn_number;           // the number of the turn being carried out
extern "C" int g_next_turn;             // the next to carry out: its place, or its number for the one that decides
extern "C" int g_turns_ahead_limit;     // how many are given out ahead
extern "C" int g_turns_asked_ahead;     // the most to ask for ahead, in turns
extern "C" int g_seconds_asked_ahead;   // and in seconds
extern "C" int g_ticks_allowed_late;    // the ticks one may be late
extern "C" int g_next_order_number;     // the next order's number
// The next order's number of each machine, INT_MIN for one not heard yet; of
// one that follows the first is the turn at which the others wait
extern "C" int g_next_order_numbers[16];
extern "C" TurnOrdersArray g_orders_without_turn;  // the orders in no turn yet
extern "C" TurnOrdersArray g_turns;          // the turns
extern "C" int g_ticks_until_lobby_told;  // the ticks after which the lobby is told that it goes on
extern "C" int __stdcall tell_lobby_of_game(int a);

// The machines
extern "C" SessionMachineArray g_session_players;
extern "C" int g_players_changed;       // whether they've changed
extern "C" DWORD g_own_player;          // this one
extern "C" DWORD g_deciding_player;     // the one that decides
extern "C" WORD g_places_without_machine;  // a bit for each that isn't there
extern "C" BYTE g_waited_player;        // the one waited for, 0xff for none, 0xfe not known, 16 at the start
extern "C" BYTE g_lost_deciding_machine;  // the one that decided until now, 0xff for none

// When, as FILETIMEs, and how long
extern "C" unsigned __int64 g_others_heard_at;  // the others were last heard of
extern "C" unsigned __int64 g_wait_start_time;  // and at first
extern "C" unsigned __int64 g_last_guaranteed_message_time;  // a message that must arrive was last sent
extern "C" unsigned __int64 g_last_message_time;  // any message was last sent
extern "C" int g_ticks_to_next_message;  // the ticks until the next
extern "C" __int64 g_missing_turn_wait_limit;  // how long a turn asked for again may wait
extern "C" __int64 g_missing_order_wait_limit;  // an order
extern "C" __int64 g_new_order_wait_limit;  // and a new one
extern "C" unsigned __int64 g_guaranteed_message_interval;  // the least between two messages that must arrive
extern "C" __int64 g_message_interval;  // and between any
extern "C" unsigned __int64 g_takeover_wait_limit;  // how long a new one to decide is waited for
extern "C" unsigned __int64 g_first_turn_wait_limit;  // the first turn
extern "C" unsigned __int64 g_wait_limit;   // and any other

extern "C" WideText g_turn_end_text;        // the text shown at the turn's end
extern "C" int __stdcall end_game_with_text(const WCHAR *text);  // a text that ends the game, 0 for none
extern "C" int __stdcall show_lasting_text(const WCHAR *text, int lasting);
extern "C" int __stdcall end_session(int a);

// Orders kept aside (src/turns.h has the queue), nothing put there any more
struct IntArray {
    void set_size(int size, int grow, int release);         // MFC's SetSize

    const Vftable *field_0;
    int *elements;                      // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
struct UnusedOrders {
    int field_0;
    int field_4;
    IntArray numbers;
};
__forceinline void construct_elements(UnusedOrders *elements, int count)
{
    memset(elements, 0, count * sizeof(UnusedOrders));
    for (; count; count--, elements++) {
        set_vftable(&elements->numbers, &NumberArrayBase::vftable);
        elements->numbers.elements = 0;
        elements->numbers.grow_by = 0;
        elements->numbers.room = 0;
        elements->numbers.count = 0;
        elements->field_0 = 0;
        elements->field_4 = 0;
        elements->numbers.set_size(0, -1, 1);
    }
}
__forceinline void destruct_elements(UnusedOrders *elements, int count)
{
    for (; count; count--, elements++) {
        set_vftable(&elements->numbers, &NumberArrayBase::vftable);
        if (elements->numbers.elements) {
            deallocate(elements->numbers.elements);
            elements->numbers.elements = 0;
        }
        set_vftable(&elements->numbers, &ArrayRoot::vftable);
    }
}
class UnusedOrdersArrayBase { public: static const Vftable vftable; };
class UnusedOrdersArray {
public:
    typedef UnusedOrders Element;

    void set_size(int size, int grow, int release);
    UnusedOrdersArray *deleting_destructor(unsigned flags);  // the deleting destructor

    const Vftable *field_0;
    UnusedOrders *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" UnusedOrdersArray g_unused_orders;

void UnusedOrdersArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

template <class Array>
static __forceinline Array *destroy_elements_array(Array *array, const Vftable *table, unsigned flags)
{
    set_vftable(array, table);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(array);
    return array;
}

UnusedOrdersArray *UnusedOrdersArray::deleting_destructor(unsigned flags)
{
    return destroy_elements_array(this, &UnusedOrdersArrayBase::vftable, flags);
}

// The machines'
class SessionMachineArrayBase { public: static const Vftable vftable; };
SessionMachineArray *SessionMachineArray::deleting_destructor(unsigned flags)
{
    return destroy_elements_array(this, &SessionMachineArrayBase::vftable, flags);
}

#include "turnmessages.h"

extern "C" unsigned __int64 g_host_last_heard;  // when the data was last set
extern "C" HANDLE g_lines_mutex;        // held by who uses the others' lines
extern "C" WideTextArray g_others_lines;
extern "C" void __stdcall FUN_005e4480(int machine, int value);  // does nothing

// What a turn does, set by whether this machine decides
extern "C" int (__stdcall *g_take_transport_message)(const Message *message, int size);  // DirectPlay's own messages
extern "C" int (__stdcall *g_take_turn_message)(const BYTE *message, int size, DWORD from);
extern "C" int (__stdcall *g_write_turn_message)(BYTE **message, int *size, int *room);
extern "C" int (__stdcall *g_make_turn)();
extern "C" int (__stdcall *g_carry_out_turn)();
extern "C" int (__stdcall *g_check_turn_tick)();
extern "C" int (__stdcall *g_check_lost_machines)(BYTE machine);
extern "C" int __stdcall take_transport_message_as_decider(const Message *message, int size);

// --- what all of it uses -----------------------------------------------------

static __forceinline int read_int(const BYTE *from) { return *(const int *)from; }
static __forceinline void write_int(BYTE *to, int value) { *(int *)to = value; }

// A number is kept as -1 less it while the orders are to be sent
static __forceinline int number_of(int number) { return number < 0 ? -1 - number : number; }

// How many ticks the game is behind
static __forceinline int ticks_late()
{
    if (game_clock() > g_next_tick_time)
        return (int)((game_clock() - g_next_tick_time) / g_tick_length);
    return 0;
}

static __forceinline BYTE machine_number(DWORD id)
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].number == id)
            return g_session_players.elements[i].machine_number;
    return 0xff;
}
static __forceinline BYTE own_number() { return machine_number(g_own_player); }

// The next message no later than so long after the last
#define SEND_WITHIN(wait)                                       \
    if (g_last_message_time > time_now() - g_message_interval + (wait)) \
        g_last_message_time = time_now() - g_message_interval + (wait);

static __forceinline void heard_now() { g_wait_start_time = g_others_heard_at = time_now(); }

static __forceinline bool goes_on() { return WaitForSingleObject(g_not_paused_event.handle, 0)
                                     == WAIT_OBJECT_0; }
static __forceinline void go_on() { SetEvent(g_not_paused_event.handle); }

#ifdef PORT                                 // mend: waited
// The game stood in a pause, which is over, and stands on until the others have
// every turn. The original doesn't count that as waiting for them: one that
// never comes isn't put out then, and the game stands for good
extern "C" void wait_for_others()
{
    if (!goes_on() && !(g_turn_flags & TURNS_WAITING)) {
        g_turn_flags |= TURNS_WAITING;
        heard_now();
    }
}
#endif

// MFC's RemoveAt and InsertAt
static __forceinline void remove_at(TurnOrdersArray *array, int index, int count)
{
    int moved = array->count - (index + count);
    if (moved)
        memcpy(&array->elements[index], &array->elements[index + count], moved * sizeof(TurnOrders));
    array->count -= count;
}
static __forceinline void insert_at(TurnOrdersArray *array, int index, const TurnOrders &one)
{
    if (index < array->count) {
        int size = array->count;
        array->set_size(size + 1, -1, 1);
        move_bytes(&array->elements[index + 1], &array->elements[index],
                (size - index) * sizeof(TurnOrders));
        memset(&array->elements[index], 0, sizeof(TurnOrders));
    } else {
        array->set_size(index + 1, -1, 1);
    }
    array->elements[index] = one;
}
static __forceinline void make_sizes(NumberArray *sizes)
{
    construct_array(sizes);
    set_vftable(sizes, &NumberArrayBase::vftable);
}
static __forceinline void free_sizes(NumberArray *sizes)
{
    set_vftable(sizes, &NumberArrayBase::vftable);
    if (sizes->elements)
        deallocate(sizes->elements);
}
static __forceinline void remove_machine(int index)
{
    int moved = g_session_players.count - (index + 1);
    g_session_players.elements[index].name.destroy();
    if (moved)
        memcpy(&g_session_players.elements[index], &g_session_players.elements[index + 1], moved * sizeof(SessionMachine));
    g_session_players.count--;
    g_players_changed = 1;
}

static __forceinline BYTE *copy_of(const BYTE *data, int size)
{
    BYTE *copy = (BYTE *)allocate_cleared(size);
    memcpy(copy, data, size);
    return copy;
}

// Which machines have a turn, for one who waits for the others
static __forceinline WORD reached_by(const TurnOrders &turn)
{
#ifdef PORT                                 // mend: behind
    return turn.reached | 1 << own_number();    // itself it needn't wait for
#else
    return turn.reached;
#endif
}

// The last turn that not all machines have, or -1
static __forceinline int last_missing()
{
    int i;
    for (i = g_turns.count - 1; i >= 0; i--)
        if (reached_by(g_turns.elements[i]) != 0xffff)
            break;
    return i;
}

// The next turn to be made: after those that were told to a new machine that
// decides
static __forceinline int next_made_turn()
{
#ifdef PORT                                 // mend: behind
    if (g_turns.count && number_of(g_turns.elements[g_turns.count - 1].turn) >= g_turn_number)
        return number_of(g_turns.elements[g_turns.count - 1].turn) + 1;
#endif
    return g_turn_number;
}

// The text at the turn's end shown
static __forceinline void show_text()
{
    if (g_turn_flags & TURNS_TEXT) {
        g_turn_flags &= ~TURNS_TEXT;
#ifdef PORT                                 // mend: drawn
        if (moon_leave_to_frame(SHOWS_TEXT))
            return;
#endif
        end_game_with_text(g_turn_end_text.buffer->text);
    }
}

// Room for so many bytes more in a message; where they go
static __forceinline int make_room(BYTE **message, int *size, int *room, int more)
{
    if ((unsigned)*room < (unsigned)(*size + more)) {
        BYTE *larger = (BYTE *)allocate_cleared(*size + more);
        if (*message) {
#ifdef PORT                                 // mend: room
            // The eight bytes at first may be more than the last message had
            memcpy(larger, *message, *size < *room ? *size : *room);
#else
            memcpy(larger, *message, *size);
#endif
            deallocate(*message);
        }
        *room = *size + more;
        *message = larger;
    }
    int at = *size;
    *size += more;
    return at;
}

// Orders and turns are sent in groups with one number: their sizes, less 0
// for those that were sent before
static __forceinline void group_sizes(TurnOrdersArray *array, int each, NumberArray *sizes,
                                      unsigned *total)
{
    int size = 0;
    int number = INT_MAX;
    for (int i = 0; i < array->count; i++) {
        if (array->elements[i].turn != number) {
            if (size)
                sizes->add_sized(number < 0 ? size : -size);
            if (number < 0)
                *total += size;
            number = array->elements[i].turn;
            size = 8;
        }
        size += each + array->elements[i].size;
    }
    if (size) {
        sizes->add_sized(number < 0 ? size : -size);
        if (number < 0)
            *total += size;
    }
}

// While a message is small, the last of them are sent again with it
static __forceinline void send_again(TurnOrdersArray *array, NumberArray *sizes, unsigned *total)
{
    int group;
    if (*total > 8 && (int)*total < 0x200) {
        int i = array->count - 1;
        for (group = sizes->count - 1; group >= 0; group--) {
            int again = sizes->elements[group] < 0 && (int)(*total - sizes->elements[group]) < 0x200;
            int number = array->elements[i].turn;
            for (; i >= 0 && number == array->elements[i].turn; i--)
                if (again)
                    array->elements[i].turn = -1 - array->elements[i].turn;
            if (again) {
                sizes->elements[group] = -sizes->elements[group];
                *total += sizes->elements[group];
            }
        }
    }
    for (group = sizes->count - 1; group >= 0; group--)
        if (sizes->elements[group] < 0)
            sizes->remove_at(group);
}

// The state's message with a number sent to all or one, and sure to arrive
static __forceinline void send_state(DWORD to, int state, int number)
{
    int message[4];
    message[0] = sizeof(message);
    message[1] = PART_STATE;
    message[2] = state;
    message[3] = number;
    g_turn_transport->Send(g_own_player, to, 1, (const BYTE *)message, sizeof(message));
}

// A part of a file, from a machine
static __forceinline void take_file(const BYTE *part, int size, DWORD from)
{
    int i;
    for (i = g_transfers.count - 1; i >= 0; i--)
        if (g_transfers.elements[i]->number == read_int(part) && g_transfers.elements[i]->machine == from
            && g_transfers.elements[i]->message_on_way == -1)
            break;
    if (i >= 0) {
        int more = take_file_part(g_transfers.elements[i], part + 4, size - 4);
        if (!more || g_transfers.elements[i]->parts_done == -1) {
            tell_transfer_progress(g_transfers.elements[i]->number, from, g_transfers.elements[i]->parts_done
                                   == -1);
            remove_file(i);
        }
    }
}

// --- who is waited for --------------------------------------------------------

extern "C" const DWORD g_player_name_colours[16];  // the colours the players are named in
extern "C" const char g_host_migration_key[];  // the texts' keys
extern "C" const char g_waiting_for_player_s_i_key[];
extern "C" const char g_waiting_for_initialisation_i_key[];
extern "C" void __cdecl format_language_text(WideText *out, const char *key, ...);

// The seconds left of a wait
static __forceinline int seconds_left(const unsigned __int64 &since, const unsigned __int64 &wait)
{
    if (time_now() >= since + wait)
        return 0;
    return (int)((since - time_now() + wait) / 10000000);
}

// Who is waited for, and how long yet, shown
extern "C" void show_waiting_for()
{
#ifdef PORT                                 // mend: drawn
    // Not by the thread that receives messages: the main one lays out texts
    // meanwhile, with the same buffers
    if (moon_leave_to_frame(SHOWS_WAITED_FOR))
        return;
#endif
    WideText text;
    text.init();
    if (g_turn_flags & TURNS_STOPPED || g_waited_player == 0xfe) {
        look_up_text(&text, g_host_migration_key);
    } else if (g_waited_player == 0xff) {
        text.assign(g_empty_wide_text);
    } else if (g_waited_player < 16) {
        if (g_players[g_waited_player]) {
            int left = seconds_left(g_wait_start_time, g_wait_limit);
            format_language_text(&text, g_waiting_for_player_s_i_key, g_player_name_colours[g_waited_player],
                                 g_players[g_waited_player]->name_characters(), left);
        }
    } else {
        format_language_text(&text, g_waiting_for_initialisation_i_key,
                             seconds_left(g_wait_start_time, g_first_turn_wait_limit));
    }
    show_lasting_text(text.buffer->text, 0);
    text.release();
}

// --- a machine that follows ----------------------------------------------------

extern "C" int __stdcall write_following_state(int turn);
extern "C" int __stdcall start_deciding();

// A message, or a part of one, received from a machine
extern "C" int __stdcall take_message_as_follower(const BYTE *message, int size, DWORD from)
{
    int code = read_int(message);
    message += 4;
    size -= 4;
    if (from != g_deciding_player && g_turn_flags & TURNS_STOPPED) {
        g_turn_flags |= TURNS_WAITING;
        g_deciding_player = from;
        heard_now();
    }
    if (code >= 0) {
        // A turn's orders
        int i;
        for (i = 0; i < g_turns.count; i++)
            if (code <= g_turns.elements[i].turn)
                break;
#ifdef PORT                                 // mend: old
        // A late copy of one that's been carried out: the original puts it
        // back before the others, and then finds none of those
        if (code < g_turn_number)
            size = 0;
#endif
        if ((i == g_turns.count && code >= g_turn_number
             || i < g_turns.count && code < g_turns.elements[i].turn)
            && size > 0) {
            TurnOrders orders;
            orders.turn = code;
            for (int at = 0; at < size; i++) {
                orders.size = read_int(message + at) - 9;
                orders.order = read_int(message + at + 4);
                orders.machine = message[at + 8];
                if (!(g_turn_flags & (TURNS_PAUSED | TURNS_WAITING)))
                    ticks_late();
                orders.machine &= 0xf;
                orders.bytes = orders.size
                                     ? copy_of(message + at + 9, orders.size) : 0;
                insert_at(&g_turns, i, orders);
                at += 9 + orders.size;
                if (orders.machine == own_number()) {
                    // Its own have come back
                    int own;
                    for (own = 0; own < g_orders_without_turn.count; own++)
                        if (number_of(g_orders_without_turn.elements[own].turn) == orders.order)
                            break;
                    if (own < g_orders_without_turn.count) {
                        if (g_orders_without_turn.elements[own].size)
                            deallocate(g_orders_without_turn.elements[own].bytes);
                        remove_at(&g_orders_without_turn, own, 1);
                    }
                }
            }
        }
        if (!goes_on() && g_next_turn < g_turns.count
            && g_turns.elements[g_next_turn].turn == g_turn_number) {
            go_on();
            ticks_late();
            adjust_tick_length(g_network_up, g_network_up_1);
        }
    } else if (code == PART_HAVE) {
        // The turns before one aren't needed any more
        int count;
        for (count = 0; count < g_turns.count; count++) {
            if (read_int(message) < g_turns.elements[count].turn)
                break;
            if (g_turns.elements[count].size)
                deallocate(g_turns.elements[count].bytes);
        }
        g_next_turn -= count;
        remove_at(&g_turns, 0, count);
        g_waited_player = message[4];
        show_waiting_for();
    } else if (code == PART_FILE) {
        take_file(message, size, from);
    } else if (code == PART_STATE) {
        switch (read_int(message)) {
        case STATE_NEW:
            g_turn_flags |= TURNS_STOPPED | TURNS_WAITING;
            g_deciding_player = from;
            heard_now();
            write_following_state(read_int(message + 4));
            break;
        case STATE_ALL:
            g_waited_player = 0xff;
            g_turn_flags &= ~(TURNS_STOPPED | TURNS_WAITS);
            show_waiting_for();
        case STATE_WAITS:
            if (!(g_turn_flags & TURNS_WAITING) || g_turn_flags & TURNS_WAITED_FOR
                || g_next_order_numbers[0] != read_int(message + 4)) {
                g_next_order_numbers[0] = read_int(message + 4);
                g_turn_flags &= ~(TURNS_WAITS | TURNS_WAITED_FOR);
                if (!(g_turn_flags & TURNS_WAITING))
                    heard_now();
                g_turn_flags |= TURNS_WAITING;
            }
            break;
        }
    } else if (code == PART_AGAIN) {
        // Orders of its own
        if (message[0] == own_number()) {
            const BYTE *wanted = message + 1;
            for (unsigned count = (unsigned)size >> 2; count; count--, wanted += 4) {
                for (int i = 0; i < g_orders_without_turn.count; i++) {
                    if (read_int(wanted) <= g_orders_without_turn.elements[i].turn) {
                        if (g_orders_without_turn.elements[i].turn != read_int(wanted))
                            break;
                        g_orders_without_turn.elements[i].turn = -1 - g_orders_without_turn.elements[i].turn;
                        SEND_WITHIN(g_missing_order_wait_limit)
                    }
                }
            }
        }
    } else if (code == PART_SEVERAL) {
        while (size) {
            int part = read_int(message);
            take_message_as_follower(message + 4, part - 4, from);
            message += part;
            size -= part;
        }
    }
    return 1;
}

// The next message to the one that decides, put after what's in one; whether
// it must arrive
extern "C" int __stdcall write_message_as_follower(BYTE **message, int *size, int *room)
{
    int sure = 0;
    unsigned more = 0;
    NumberArray sizes;
    make_sizes(&sizes);
    group_sizes(&g_orders_without_turn, 4, &sizes, &more);
    if (g_turn_flags & TURNS_WAITED_FOR)
        more += 12;
    if (g_turn_flags & TURNS_PAUSE_ASKED && !(g_turn_flags & TURNS_PAUSED)
        || !(g_turn_flags & TURNS_PAUSE_ASKED) && g_turn_flags & TURNS_PAUSED)
        more += 13;
    // The turns that should have come
    int ahead = ticks_late() - 2 + g_ticks_left_in_turn;
    if (g_ticks_allowed_late > g_ticks_a_turn)
        ahead += g_ticks_allowed_late / 2;
    int most = g_ticks_a_second * g_seconds_asked_ahead;
    if (most < g_turns_asked_ahead * g_ticks_a_turn)
        most = g_turns_asked_ahead * g_ticks_a_turn;
    if (ahead > most)
        ahead = most;
    ahead += g_turn_number * g_ticks_a_turn;
#ifdef PORT                                 // mend: asked
    // While the game stands, no turn after the one that's waited at is asked
    // for. That one may be long past: in a pause, or when a machine that isn't
    // as far takes over. The original asks for none then, and if the next turn
    // is lost the game stands, in the second case for good
    int last = g_next_order_numbers[0] > g_turn_number ? g_next_order_numbers[0] : g_turn_number;
    if (g_turn_flags & (TURNS_PAUSED | TURNS_WAITING) && ahead >= last * g_ticks_a_turn)
        ahead = (last + 1) * g_ticks_a_turn;
#else
    if (g_turn_flags & (TURNS_PAUSED | TURNS_WAITING) && ahead >= g_next_order_numbers[0] * g_ticks_a_turn)
        ahead = (g_next_order_numbers[0] + 1) * g_ticks_a_turn;
#endif
    int missing = 0;
    int turn = g_turn_number;
    int i;
    for (i = g_next_turn; turn < ahead / g_ticks_a_turn && i < g_turns.count; turn++, i++) {
        if (g_turns.elements[i].turn != turn) {
            missing++;
            i--;
        }
    }
    if (ahead / g_ticks_a_turn - turn > 0)
        missing += ahead / g_ticks_a_turn - turn;
    if (missing > 0)
        more += 8 + missing * 4;
    send_again(&g_orders_without_turn, &sizes, &more);
    more += 16;
    if (more == 8 + 16 && time_now() < g_last_message_time + g_message_interval) {
        free_sizes(&sizes);
        return 0;
    }
    int at = make_room(message, size, room, more);
    int number = 0;
    for (i = 0; i < g_orders_without_turn.count; i++) {
        if (g_orders_without_turn.elements[i].turn < 0) {
            if (g_orders_without_turn.elements[i].turn != number) {
                write_int(*message + at, sizes.elements[0]);
                write_int(*message + at + 4,
                          g_orders_without_turn.elements[i].turn == INT_MIN
                              ? g_next_order_number++ : -1 - g_orders_without_turn.elements[i].turn);
                at += 8;
                sizes.remove_at(0);
                number = g_orders_without_turn.elements[i].turn;
            }
            write_int(*message + at, g_orders_without_turn.elements[i].size + 4);
            memcpy(*message + at + 4, g_orders_without_turn.elements[i].bytes,
                   g_orders_without_turn.elements[i].size);
            at += 4 + g_orders_without_turn.elements[i].size;
            g_orders_without_turn.elements[i].turn = g_orders_without_turn.elements[i].turn == INT_MIN
                                              ? g_next_order_number - 1 : -1
                                              - g_orders_without_turn.elements[i].turn;
        }
    }
    if (g_turn_flags & TURNS_WAITED_FOR) {
        write_int(*message + at, 12);
        write_int(*message + at + 4, PART_STATE);
        write_int(*message + at + 8, STATE_WAITS);
        at += 12;
    }
    if (g_turn_flags & TURNS_PAUSE_ASKED && !(g_turn_flags & TURNS_PAUSED)
        || !(g_turn_flags & TURNS_PAUSE_ASKED) && g_turn_flags & TURNS_PAUSED) {
        write_int(*message + at, 13);
        write_int(*message + at + 4, PART_STATE);
        write_int(*message + at + 8, STATE_PAUSE);
        (*message)[at + 12] = (g_turn_flags & TURNS_PAUSE_ASKED) != 0;
        at += 13;
    }
    write_int(*message + at, 16);
    write_int(*message + at + 4, PART_HAVE);
    write_int(*message + at + 8, g_turn_number - 1);
    write_int(*message + at + 12, g_next_order_number - 1);
    at += 16;
    if (g_turn_flags & TURNS_WAITING && g_turn_number == g_next_order_numbers[0]) {
        sure = 1;
        g_turn_flags |= TURNS_WAITS;
    }
    if (at != *size) {
        write_int(*message + at, *size - at);
        write_int(*message + at + 4, PART_AGAIN);
        at += 8;
        turn = g_turn_number;
        for (i = g_next_turn; turn < ahead / g_ticks_a_turn && i < g_turns.count; turn++, i++) {
            if (g_turns.elements[i].turn != turn) {
                write_int(*message + at, turn);
                at += 4;
                i--;
            }
        }
        for (; turn < ahead / g_ticks_a_turn; turn++) {
            write_int(*message + at, turn);
            at += 4;
        }
    }
    if ((sure || g_waited_player != 0xff || g_turn_flags & (TURNS_PAUSED | TURNS_PAUSE_ASKED))
        && time_now() - g_last_guaranteed_message_time > g_guaranteed_message_interval) {
        free_sizes(&sizes);
        return 1;
    }
    free_sizes(&sizes);
    return 0;
}

// The next turn's orders carried out
extern "C" int __stdcall carry_out_turn_as_follower()
{
    if (g_turn_flags & TURNS_PAUSED) {
        if (g_interface)
            g_interface->resume_or_refresh(1);
        g_next_order_numbers[0] = g_turn_number;
        g_turn_flags &= ~(TURNS_PAUSED | TURNS_PAUSE_ASKED);
        if (!(g_turn_flags & TURNS_WAITING))
            heard_now();
        g_turn_flags |= TURNS_WAITING;
        g_unused_orders.set_size(0, -1, 1);
    }
    if (g_waited_player != 0xff) {
        g_waited_player = 0xff;
        show_waiting_for();
    }
    for (; g_next_turn < g_turns.count; g_next_turn++) {
        TurnOrders *orders = &g_turns.elements[g_next_turn];
        if (orders->turn != g_turn_number)
            break;
        if (orders->size && g_interface)
            g_interface->message_received(orders->bytes, orders->size, orders->machine & 0xf);
    }
    if (g_turn_flags & TURNS_WAITING && g_turn_number == g_next_order_numbers[0] - 1) {
        if (g_last_message_time > time_now() + (g_new_order_wait_limit - g_message_interval))
            g_last_message_time = time_now() + (g_new_order_wait_limit - g_message_interval);
    }
#ifdef PORT                                 // mend: behind
    // (it may be ahead of the one that decides now)
    if (g_turn_flags & TURNS_WAITING && g_turn_number >= g_next_order_numbers[0]) {
#else
    if (g_turn_flags & TURNS_WAITING && g_turn_number == g_next_order_numbers[0]) {
#endif
        g_turn_flags &= ~TURNS_WAITING;
        WaitForSingleObject(g_sender_end_event, g_ticks_allowed_late);
        g_ticks_start_now = 1;
    }
    g_turn_number++;
    return 1;
}

// A tick: the game stopped before a turn that hasn't come
extern "C" int __stdcall check_tick_as_follower()
{
    int turn = g_turn_number;
    int i;
    for (i = g_next_turn; i < g_turns.count; i++) {
        if (g_turns.elements[i].turn == turn)
            turn++;
        else if (g_turns.elements[i].turn >= turn)
            break;
    }
    if (turn > g_turn_number
        && (turn - g_turn_number - 1) * g_ticks_a_turn + g_ticks_left_in_turn > g_ticks_allowed_late + 2)
        adjust_tick_length(g_network_down, g_network_down_1);
    // How many should have come, which nothing uses
    int ahead = ticks_late() - 2 + (g_ticks_a_turn * g_turn_number - g_ticks_left_in_turn);
    if (g_ticks_allowed_late > g_ticks_a_turn)
        ahead += g_ticks_allowed_late / 2;
    if (g_turn_flags & (TURNS_PAUSED | TURNS_WAITING) && ahead >= g_next_order_numbers[0] * g_ticks_a_turn)
        ahead = (g_next_order_numbers[0] + 1) * g_ticks_a_turn;
    for (turn = g_turn_number, i = g_next_turn;
         turn < ahead / g_ticks_a_turn && i < g_turns.count; turn++, i++)
        if (g_turns.elements[i].turn != turn)
            i--;
    if (g_ticks_left_in_turn == 2
        && (g_next_turn >= g_turns.count
            || g_turns.elements[g_next_turn].turn != g_turn_number)) {
        ResetEvent(g_not_paused_event.handle);
        heard_now();
        g_ticks_to_next_message = 0;
        SetEvent(g_turn_thread_wake_event);
    }
    return 1;
}

// Whether the one that decides is still there: the game ends without it
extern "C" int __stdcall check_decider_is_there(int a)
{
    ByteText unused;
    unused.init();
    if ((g_turn_flags & 0xf) == 0xd) {
        unsigned __int64 wait = g_turn_number == 1 ? g_first_turn_wait_limit : g_wait_limit;
        if (time_now() - g_others_heard_at > wait / 100 && !(g_turn_flags & TURNS_PAUSED) && !goes_on()
            && g_waited_player == 0xff) {
            g_waited_player = machine_number(g_deciding_player);
            if (g_waited_player == 0xff)
                g_waited_player = 0xfe;
        }
        show_waiting_for();
        wait = g_turn_flags & TURNS_STOPPED ? g_takeover_wait_limit : g_turn_number == 1
            ? g_first_turn_wait_limit : g_wait_limit;
        if (time_now() - g_others_heard_at > wait && !(g_turn_flags & TURNS_PAUSED) && !goes_on()) {
            end_game_with_text(0);
            unused.release();
            return 0;
        }
    }
    unused.release();
    return 1;
}

// A line from another machine kept until the console takes it
static __forceinline void take_line(const ChatMessage *message)
{
    const WCHAR *text = message->chat->text;
    WaitForSingleObject(g_lines_mutex, INFINITE);
    int index = g_others_lines.count;
    if (index >= g_others_lines.count)
        g_others_lines.set_size(index + 1, -1, 1);
    g_others_lines.elements[index].assign(text);
    ReleaseSemaphore(g_lines_mutex, 1, 0);
}

// A part of a file went: the next one is sent, or another file's
static __forceinline void part_sent(const SentMessage *message)
{
    int i;
    for (i = g_transfers.count - 1; i >= 0; i--)
        if (message->number == g_transfers.elements[i]->message_on_way && g_transfers.elements[i]->machine == message->to)
            break;
    if (i < 0)
        return;
    if (message->result) {
        tell_transfer_progress(g_transfers.elements[i]->number, g_own_player, 0);
    } else {
        int more = send_next_file_part(g_transfers.elements[i]);
        if (more < 0)
            tell_transfer_progress(g_transfers.elements[i]->number, g_own_player, 0);
        else if (more == 0)
            tell_transfer_progress(g_transfers.elements[i]->number, g_own_player, 1);
        if (more > 0)
            return;
    }
    if (i < g_transfers.count)
        remove_file(i);
    while (FileSending *file = next_transfer_to_send()) {
        if (send_next_file_part(file) < 0) {
            tell_transfer_progress(file->number, g_own_player, 0);
            for (i = 0; i < g_transfers.count; i++) {
                if (g_transfers.elements[i] == file) {
                    if (i < g_transfers.count)
                        remove_file(i);
                    break;
                }
            }
        }
    }
}

// A machine's data, into 0x104 bytes; how many there are, or 0
static __forceinline DWORD machine_data(DWORD id, BYTE *data)
{
    DWORD size = 0x104;
    LONG result = g_turn_transport->GetPlayerData(id, data, &size, 0);
    time_now();
    return result == 0 || result == (LONG)0x8877001e ? size : 0;
}

// The data read: two numbers, and after 0x80 a third
static __forceinline BufferStream *memory_stream(BYTE *data, int size)
{
    BufferStream *memory = (BufferStream *)allocate_cleared(sizeof(BufferStream));
    if (memory)
        memory = memory->construct_opened(&data, &size, 0x6001, -1, 0);
    return memory;
}

// One of DirectPlay's own messages, to a machine that follows
extern "C" int __stdcall take_transport_message_as_follower(const Message *message, int size)
{
    ByteText unused;
    unused.init();
    int i;
    switch (message->type) {
    case MESSAGE_HOST:
        if (g_turn_flags & TURNS_RUNNING) {
            int result = start_deciding();
            unused.release();
            return result;
        }
        break;
    case MESSAGE_DESTROYED: {
        const MachineMessage *gone = (const MachineMessage *)message;
        if (gone->kind != 1)
            break;
        if (g_turn_flags & TURNS_RUNNING && machine_number(gone->id) != 0xff) {
            g_places_without_machine |= 1 << machine_number(gone->id);
            if (gone->id == g_deciding_player
                || gone->flags == 0x100 && machine_number(gone->id) != 0xff) {
                g_turn_flags |= TURNS_STOPPED;
                show_waiting_for();
            }
            for (i = g_session_players.count - 1; i >= 0; i--)
                if (g_session_players.elements[i].number == gone->id)
                    break;
            if (i >= 0) {
                if (gone->id == g_deciding_player)
                    g_lost_deciding_machine = g_session_players.elements[i].machine_number;
                remove_machine(i);
            }
        }
        if (g_own_player == gone->id)
            end_game_with_text(0);
        break;
    }
    case MESSAGE_DATA: {
        DWORD id = ((const DataMessage *)message)->id;
        BYTE data[0x104];
        int kind;
        int number;
        if (id != 1 && machine_number(id) != 0xff) {
            if (id == g_own_player)
                break;
            for (i = 0; i < g_session_players.count; i++) {
                if (g_session_players.elements[i].number == ((const DataMessage *)message)->id) {
                    DWORD count = machine_data(g_session_players.elements[i].number, data);
                    if (count) {
                        ObjectStream stream;
                        stream.construct_on(memory_stream(data, count));
                        stream.read(&number, sizeof number);
                        stream.read(&kind, sizeof kind);
                        if (kind == 0x80) {
                            int value = 0;
                            stream.read(&value, sizeof value);
                            FUN_005e4480(i, value);
                        }
                        stream.destruct_called();
                        break;
                    }
                }
            }
            break;
        }
        if (id == 1) {
            // The session's own, read and not used
            DWORD count = 0x104;
            if (g_turn_transport->GetPlayerData(1, data, &count, 0) == 0) {
                kind = -1;
                number = -1;
                ObjectStream stream;
                stream.construct_on(memory_stream(data, count));
                stream.read(&number, sizeof number);
                stream.read(&kind, sizeof kind);
                stream.destruct_called();
            }
        }
        g_players_changed = 1;
        g_host_last_heard = time_now();
        time_now();
        break;
    }
    case MESSAGE_CHAT:
        take_line((const ChatMessage *)message);
        break;
    case MESSAGE_SENT:
        part_sent((const SentMessage *)message);
        break;
    }
    unused.release();
    return 1;
}

// --- the machine that decides ---------------------------------------------------

// The game goes on for all, once every machine has told what it has
static __forceinline int all_heard()
{
    int i;
    for (i = 0; i < 16; i++)
        if (g_next_order_numbers[i] == INT_MIN)
            break;
    return i == 16;
}

// A turn that all machines have thrown away; the game may go on after the last
static __forceinline void turn_done(int index)
{
    if (g_turns.elements[index].bytes)
        deallocate(g_turns.elements[index].bytes);
    remove_at(&g_turns, index, 1);
    if (g_turn_flags & TURNS_WAITING) {
        int last = last_missing();
        if (last < 0) {
            show_text();
            if (!(g_turn_flags & TURNS_PAUSED)) {
                g_turn_flags &= ~TURNS_WAITED_FOR;
                go_on();
            }
        }
    }
}

#ifdef PORT                                 // mend: twice
// The number of a machine's last order that's in a turn, or -1
static int last_order_in_turns(BYTE machine)
{
    for (int i = g_turns.count - 1; i >= 0; i--)
        if ((g_turns.elements[i].machine & 0xf) == machine)
            return g_turns.elements[i].order;
    return -1;
}
#endif

// What a machine that followed another tells this one, which decides now: the
// turns it has, and its orders
extern "C" int __stdcall take_state_of_follower(const BYTE *message, int size, BYTE machine)
{
    TurnOrders orders;
    int part = read_int(message);
    int number = read_int(message + 4);
    size -= part;
    part -= 8;
    message += 8;
    while (number != -1) {
        int i;
        for (i = 0; i < g_turns.count; i++)
            if (number <= g_turns.elements[i].turn)
                break;
        if ((i == g_turns.count && number >= g_turn_number
             || i < g_turns.count && number < g_turns.elements[i].turn)
            && part > 0) {
            TurnOrders turn;
            turn.turn = number;
#ifdef PORT                                 // mend: reached
            turn.reached = g_places_without_machine;    // the original leaves it unset
#endif
            for (int at = 0; at < part;) {
                turn.size = read_int(message + at) - 9;
                turn.order = read_int(message + at + 4);
                turn.machine = message[at + 8] & 0xf;
                turn.bytes = turn.size ? copy_of(message + at + 9, turn.size) : 0;
                insert_at(&g_turns, i, turn);
                i++;
                int *next = &g_next_order_numbers[turn.machine];
                if (*next != INT_MIN && *next != 0) {
                    int j;
#ifdef PORT                                 // mend: again
                    // By its number. The original takes the player's first,
                    // and where there's none left what's past the array's end
                    for (j = 0; j < g_orders_without_turn.count; j++)
                        if (g_orders_without_turn.elements[j].machine == turn.machine
                            && g_orders_without_turn.elements[j].turn == turn.order)
                            break;
                    if (*next <= turn.order)
                        *next = turn.order + 1;
                    if (j < g_orders_without_turn.count) {
                        if (g_orders_without_turn.elements[j].bytes)
                            deallocate(g_orders_without_turn.elements[j].bytes);
                        remove_at(&g_orders_without_turn, j, 1);
                    }
                }
#else
                    for (j = 0; j < g_orders_without_turn.count; j++)
                        if (g_orders_without_turn.elements[j].machine == turn.machine)
                            break;
                    if (g_orders_without_turn.elements[j].bytes)
                        deallocate(g_orders_without_turn.elements[j].bytes);
                    remove_at(&g_orders_without_turn, j, 1);
                    (*next)++;
                }
#endif
                at += 9 + turn.size;
#ifndef PORT                                // mend: behind
                // From then on this one makes turns so many before it
                // carries them out, and in a pause waits for itself. The
                // port's goes through these first
                g_turn_number = number + 1;
#endif
            }
        }
        message += part;
        part = read_int(message);
        number = read_int(message + 4);
        size -= part;
        part -= 8;
        message += 8;
    }
    number = read_int(message);
    size -= 4;
    int at = 4;
    g_next_order_numbers[machine] = number;
    orders.machine = machine;
#ifdef PORT                                 // mend: twice
    // A machine behind this one has orders that are in a turn already, which
    // it hasn't seen. The original puts them in another as well
    int in_turns = last_order_in_turns(machine);
    if (g_next_order_numbers[machine] <= in_turns)
        g_next_order_numbers[machine] = in_turns + 1;
#endif
    while (size) {
        orders.turn = number++;
        orders.size = read_int(message + at) - 4;
#ifdef PORT                                 // mend: twice
        if (orders.turn <= in_turns) {
            size -= 4 + orders.size;
            at += 4 + orders.size;
            continue;
        }
#endif
        if (orders.size)
            orders.bytes = copy_of(message + at + 4, orders.size);
#ifdef PORT
        else
            orders.bytes = 0;            // the original leaves it unset, or the last one's, and frees that later
#endif
        g_orders_without_turn.add(orders);
        size -= 4 + orders.size;
        at += 4 + orders.size;
    }
    if (all_heard()) {
        g_turn_flags &= ~(TURNS_STOPPED | TURNS_NEW);
        g_others_heard_at = time_now();
        send_state(0, STATE_ALL, next_made_turn());
        g_waited_player = 0xff;
        show_waiting_for();
        if (!(g_turn_flags & TURNS_PAUSED))
            go_on();
    }
    return 1;
}

// A message, or a part of one, received from a machine
extern "C" int __stdcall take_message_as_decider(const BYTE *message, int size, DWORD from)
{
    TurnOrders orders;
    int code = read_int(message);
    BYTE machine = machine_number(from);
    if (machine == 0xff)
        return 0;
    orders.machine = machine;
    message += 4;
    size -= 4;
    if (code >= 0) {
        // Its orders
        if (code >= g_next_order_numbers[machine]) {
            int i;
            int at = 0;
            for (i = 0; i < g_orders_without_turn.count; i++)
                if (code <= g_orders_without_turn.elements[i].turn
                    && g_orders_without_turn.elements[i].machine == machine)
                    break;
            orders.turn = code;
            if (i != g_orders_without_turn.count && code >= g_orders_without_turn.elements[i].turn) {
                // Known to be missing
                if (i >= g_orders_without_turn.count || code != g_orders_without_turn.elements[i].turn
                    || g_orders_without_turn.elements[i].size)
                    return 1;
                g_orders_without_turn.elements[i].size = read_int(message) - 4;
                g_orders_without_turn.elements[i].bytes = (BYTE *)allocate_cleared(g_orders_without_turn.elements[i].size);
                memcpy(g_orders_without_turn.elements[i].bytes, message + 4,
                       g_orders_without_turn.elements[i].size);
                at = g_orders_without_turn.elements[i].size + 4;
                i++;
            }
            for (; at < size; i++) {
                orders.size = read_int(message + at) - 4;
                orders.bytes = copy_of(message + at + 4, orders.size);
                insert_at(&g_orders_without_turn, i, orders);
                at += 4 + orders.size;
            }
        }
    } else if (code == PART_HAVE) {
        // The turns it has, and the orders it has sent
        for (int i = 0; i < g_turns.count; i++) {
            if (read_int(message) < number_of(g_turns.elements[i].turn))
                break;
            g_turns.elements[i].reached |= 1 << machine;
            if (g_turns.elements[i].reached == 0xffff) {
                turn_done(i);
                i--;
            }
        }
#ifdef PORT                                 // mend: behind
        if (last_missing() < 0 && !(g_turn_flags & (TURNS_PAUSED | TURNS_STOPPED)) && !goes_on())
#else
        if (!g_turns.count && !(g_turn_flags & TURNS_PAUSED) && !goes_on())
#endif
            go_on();
        orders.turn = read_int(message + 4);
        if (orders.turn >= g_next_order_numbers[machine]) {
            int j;
            for (j = 0; j < g_orders_without_turn.count; j++)
                if (g_orders_without_turn.elements[j].machine == machine
                    && orders.turn <= g_orders_without_turn.elements[j].turn)
                    break;
            if (j == g_orders_without_turn.count) {
                orders.size = 0;
                orders.bytes = 0;
                g_orders_without_turn.set_size(j + 1, -1, 1);
                g_orders_without_turn.elements[j] = orders;
                SEND_WITHIN(g_missing_order_wait_limit)
            }
        }
    } else if (code == PART_FILE) {
        take_file(message, size, from);
    } else if (code == PART_STATE) {
        switch (read_int(message)) {
        case STATE_WAITS:
            g_turn_flags |= TURNS_WAITED_FOR;
            break;
        case STATE_PAUSE:
            // The state's own second byte, always 0, where what's sent is at 4.
            // That is only ever 0 as well: a machine that follows is paused
            // as soon as it asks for it, and tells only that it goes on
            if (message[1]) {
                g_turn_flags |= TURNS_PAUSED;
            } else if (g_turn_flags & TURNS_PAUSED) {
                g_turn_flags &= ~(TURNS_PAUSED | TURNS_PAUSE_ASKED);
                int last = last_missing();
                if (last < 0)
                    show_text();
                if (g_turn_flags & TURNS_WAITING || last >= 0) {
                    g_turn_flags |= TURNS_GO_ON;
#ifdef PORT                                 // mend: waited
                    wait_for_others();
#endif
                } else {
                    g_turn_flags &= ~TURNS_WAITED_FOR;
                    g_ticks_start_now = 1;
                    go_on();
#ifdef PORT                                 // mend: drawn
                    if (!moon_leave_to_frame(SHOWS_GOES_ON))
#endif
                    if (g_interface)
                        g_interface->resume_or_refresh(1);
                }
            }
            break;
        case STATE_HAS:
            take_state_of_follower(message + 4, size - 4, machine);
            break;
        }
    } else if (code == PART_AGAIN) {
        int i = 0;
        for (unsigned count = (unsigned)size >> 2; count; count--, message += 4) {
            for (; i < g_turns.count; i++) {
                if (number_of(g_turns.elements[i].turn) >= read_int(message)) {
                    if (number_of(g_turns.elements[i].turn) != read_int(message))
                        break;
                    if (g_turns.elements[i].turn >= 0)
                        g_turns.elements[i].turn = -1 - g_turns.elements[i].turn;
                    SEND_WITHIN(g_missing_turn_wait_limit)
                }
            }
        }
    } else if (code == PART_SEVERAL) {
        while (size) {
            int part = read_int(message);
            take_message_as_decider(message + 4, part - 4, from);
            message += part;
            size -= part;
        }
    }
    return 1;
}

// The next message to all the others, put after what's in one; whether it
// must arrive
extern "C" int __stdcall write_message_as_decider(BYTE **message, int *size, int *room)
{
    unsigned more = 0;
    NumberArray sizes;
    make_sizes(&sizes);
    group_sizes(&g_turns, 9, &sizes, &more);
    if (g_turn_flags & TURNS_WAITING)
        more += 16;
    // The orders that haven't come, by machine
    int missing[16];
    int next[16];
    memset(missing, 0, sizeof(missing));
    memcpy(next, g_next_order_numbers, sizeof(next));
    int i;
    for (i = 0; i < g_orders_without_turn.count; i++) {
        int machine = g_orders_without_turn.elements[i].machine & 0xf;
        if (number_of(g_orders_without_turn.elements[i].turn) > next[machine]) {
            i--;
            missing[machine]++;
            next[machine]++;
        } else {
            if (!g_orders_without_turn.elements[i].size)
                missing[machine]++;
            next[machine] = number_of(g_orders_without_turn.elements[i].turn) + 1;
        }
    }
    for (i = 0; i < 16; i++)
        if (missing[i])
            more += 9 + missing[i] * 4;
    send_again(&g_turns, &sizes, &more);
    if (more > 8
        && (g_turns.count ? number_of(g_turns.elements[0].turn) : g_turn_number) != 0)
        more += 13;
    int at = make_room(message, size, room, more);
    int number = 0;
    for (i = 0; i < g_turns.count; i++) {
        if (g_turns.elements[i].turn < 0) {
            if (g_turns.elements[i].turn != number) {
                write_int(*message + at, sizes.elements[0]);
                write_int(*message + at + 4, number_of(g_turns.elements[i].turn));
                at += 8;
                sizes.remove_at(0);
                number = g_turns.elements[i].turn;
            }
            write_int(*message + at, g_turns.elements[i].size + 9);
            write_int(*message + at + 4, g_turns.elements[i].order);
            (*message)[at + 8] = g_turns.elements[i].machine;
            memcpy(*message + at + 9, g_turns.elements[i].bytes, g_turns.elements[i].size);
            g_turns.elements[i].turn = number_of(g_turns.elements[i].turn);
            g_turns.elements[i].machine += 0x10;
            at += 9 + g_turns.elements[i].size;
        }
    }
    if (g_turn_flags & TURNS_WAITING) {
        write_int(*message + at, 16);
        write_int(*message + at + 4, PART_STATE);
        write_int(*message + at + 8, STATE_WAITS);
        write_int(*message + at + 12, g_turn_number);
        at += 16;
    }
    for (int machine = 0; machine < 16; machine++) {
        if (missing[machine]) {
            write_int(*message + at, 9 + missing[machine] * 4);
            write_int(*message + at + 4, PART_AGAIN);
            (*message)[at + 8] = machine;
            next[machine] = g_next_order_numbers[machine];
            at += 9;
            for (i = 0; i < g_orders_without_turn.count; i++) {
                if ((g_orders_without_turn.elements[i].machine & 0xf) == machine) {
                    if (number_of(g_orders_without_turn.elements[i].turn)
                        > next[g_orders_without_turn.elements[i].machine & 0xf]) {
                        write_int(*message + at, next[g_orders_without_turn.elements[i].machine & 0xf]);
                        next[g_orders_without_turn.elements[i].machine & 0xf]++;
                        i--;
                        at += 4;
                    } else if (!g_orders_without_turn.elements[i].size) {
                        write_int(*message + at, number_of(g_orders_without_turn.elements[i].turn));
                        next[g_orders_without_turn.elements[i].machine & 0xf]
                            = number_of(g_orders_without_turn.elements[i].turn) + 1;
                        at += 4;
                    } else {
                        next[g_orders_without_turn.elements[i].machine & 0xf]
                            = number_of(g_orders_without_turn.elements[i].turn) + 1;
                    }
                }
            }
        }
    }
    if ((unsigned)at > 8
        && (g_turns.count ? number_of(g_turns.elements[0].turn) : g_turn_number) - 1 != -1) {
        write_int(*message + at, 13);
        write_int(*message + at + 4, PART_HAVE);
        write_int(*message + at + 8,
                  (g_turns.count ? number_of(g_turns.elements[0].turn) : g_turn_number) - 1);
        (*message)[at + 12] = g_waited_player;
    }
    if (g_turn_flags & (TURNS_PAUSED | TURNS_PAUSE_ASKED) && time_now()
        - g_last_guaranteed_message_time > g_guaranteed_message_interval) {
        free_sizes(&sizes);
        return 1;
    }
    free_sizes(&sizes);
    return 0;
}

// The next turn made of the orders that have come
extern "C" int __stdcall make_turn()
{
    int i;
    for (i = 0; i < g_turns.count; i++) {
        if (number_of(g_turns.elements[i].turn) == g_turn_number) {
            g_turn_number++;
            return 1;
        }
    }
    int before = g_turns.count;
    TurnOrders orders;
    for (i = 0; i < g_orders_without_turn.count; i++) {
        if (g_orders_without_turn.elements[i].turn
            <= g_next_order_numbers[g_orders_without_turn.elements[i].machine & 0xf]
            && g_orders_without_turn.elements[i].size) {
            orders = g_orders_without_turn.elements[i];
            orders.order = orders.turn;
            orders.machine &= 0xf;
            orders.reached = g_places_without_machine;
            orders.turn = -1 - g_turn_number;
            g_turns.add(orders);
            g_next_order_numbers[g_orders_without_turn.elements[i].machine] = orders.order + 1;
            remove_at(&g_orders_without_turn, i, 1);
            i--;
        }
    }
    if (g_turns.count == before) {
        // None: an empty one of its own
        orders.turn = -1 - g_turn_number;
        orders.reached = g_places_without_machine;
        orders.order = g_next_order_numbers[own_number()]++;
        orders.machine = own_number();
        orders.size = 0;
        orders.bytes = 0;
        g_turns.add(orders);
        g_next_order_number++;
    }
    if (g_turn_flags & TURNS_WAITING && !(g_turn_flags & TURNS_WAITED_FOR)
        && number_of(g_turns.elements[0].turn) >= g_turn_number - g_turns_ahead_limit) {
        g_turn_flags &= ~TURNS_WAITING;
        g_ticks_start_now = 1;
    }
    g_turn_number++;
    if (g_turn_flags & TURNS_GO_ON) {
        g_turn_flags &= ~TURNS_GO_ON;
        if (g_interface)
            g_interface->resume_or_refresh(1);
    }
    if (g_turn_flags & TURNS_TEXT) {
        g_turn_flags |= TURNS_WAITING;
        heard_now();
    }
    return 1;
}

// The next turn's orders carried out
extern "C" int __stdcall carry_out_turn_as_decider()
{
    if (g_waited_player != 0xff && !(g_turn_flags & TURNS_WAITING)) {
        g_waited_player = 0xff;
        show_waiting_for();
    }
    int i;
    for (i = 0; i < g_turns.count; i++)
        if (number_of(g_turns.elements[i].turn) >= g_next_turn)
            break;
    for (; i < g_turns.count; i++) {
        if (number_of(g_turns.elements[i].turn) != g_next_turn)
            break;
        if (g_turns.elements[i].size && g_interface)
            g_interface->message_received(g_turns.elements[i].bytes,
                                          g_turns.elements[i].size,
#ifdef PORT                                 // mend: player
                                          // 0x10 more each time it was sent, which it
                                          // may be before this once it has taken over
                                          g_turns.elements[i].machine & 0xf);
#else
                                          g_turns.elements[i].machine);
#endif
        g_turns.elements[i].reached |= 1 << own_number();
        if (g_turns.elements[i].reached == 0xffff) {
            turn_done(i);
            i--;
        }
    }
    g_next_turn++;
    if (!(g_turn_flags & TURNS_TOLD) && g_next_turn > g_ticks_until_lobby_told / g_ticks_a_turn) {
        g_turn_flags |= TURNS_TOLD;
        tell_lobby_of_game(1);
    }
    return 1;
}

// A tick: the game stopped while a machine is too far behind
extern "C" int __stdcall check_tick_as_decider()
{
    ByteText unused;
    unused.init();
    int i;
    if (g_ticks_left_in_turn <= 1
        && (g_turn_flags & TURNS_WAITED_FOR
            || g_turns.count
                   && number_of(g_turns.elements[0].turn) < g_turn_number - g_turns_ahead_limit)) {
        if (!(g_turn_flags & TURNS_WAITING)) {
            if (!(g_turn_flags & TURNS_WAITED_FOR)) {
                for (i = 0; i < 16; i++) {
                    if (!(1 << i & reached_by(g_turns.elements[0]))) {
                        g_waited_player = i;
                        show_waiting_for();
                    }
                }
            }
            g_turn_flags |= TURNS_WAITING;
            heard_now();
            g_ticks_to_next_message = 0;
            SetEvent(g_turn_thread_wake_event);
        }
    }
    if (g_ticks_left_in_turn == 2) {
        if (g_turn_flags & (TURNS_PAUSED | TURNS_WAITING)) {
            int last = last_missing();
            if (last >= 0 || g_turn_flags & TURNS_PAUSED) {
                ResetEvent(g_not_paused_event.handle);
                heard_now();
            } else {
                g_turn_flags &= ~TURNS_WAITED_FOR;
            }
            if (last < 0)
                show_text();
        }
        if (g_ticks_left_in_turn == 2 && g_turn_flags & TURNS_STOPPED && goes_on()) {
            for (i = 0; i < g_turns.count; i++) {
                // Less the number, not -1 less it, as everywhere else
                int number = g_turns.elements[i].turn;
                if ((number < 0 ? -number : number) == g_turn_number)
                    break;
            }
            if (i == g_turns.count)
                ResetEvent(g_not_paused_event.handle);
        }
    }
    unused.release();
    return 1;
}

// A machine is gone, or with 0xff those that have been waited for too long;
// whether none is
extern "C" int __stdcall remove_lost_machines(BYTE machine)
{
    int removed = 0;
    BYTE gone = 0xff;
    int i;
    if ((g_turn_flags & 0xf) != 0xc)
        return 1;
    do {
        if (machine == 0xff) {
            if (g_turn_flags & TURNS_STOPPED) {
                if (time_now() - g_others_heard_at <= g_wait_limit)
                    break;
                for (i = 0; i < 16; i++)
                    if (g_next_order_numbers[i] == INT_MIN)
                        break;
                if (i == 16)
                    break;
                gone = i;
            } else {
                if (g_turns.count) {
                    for (i = 0; i < 16; i++) {
                        if (!(reached_by(g_turns.elements[0]) & 1 << i)) {
                            gone = i;
                            if (g_turn_number != 1 && g_turn_flags & TURNS_WAITING)
                                g_waited_player = i;
                            break;
                        }
                    }
                }
                show_waiting_for();
                if (!(g_turn_flags & TURNS_WAITING) || !g_turns.count)
                    break;
                unsigned __int64 wait = g_turn_number == 1 ? g_first_turn_wait_limit : g_wait_limit;
                if (time_now() - g_others_heard_at <= wait)
                    break;
            }
        } else {
            gone = machine;
        }
        if (gone == 0xff)
            break;
        for (i = 0; i < g_turns.count; i++) {
            g_turns.elements[i].reached |= 1 << gone;
            if (g_turns.elements[i].reached == 0xffff) {
                if (g_turns.elements[i].bytes)
                    deallocate(g_turns.elements[i].bytes);
                remove_at(&g_turns, i, 1);
                i--;
            }
        }
#ifdef PORT                                 // mend: behind
        if (last_missing() < 0 && g_turn_flags & TURNS_WAITING && !(g_turn_flags & TURNS_PAUSED)) {
#else
        if (!g_turns.count && g_turn_flags & TURNS_WAITING && !(g_turn_flags & TURNS_PAUSED)) {
#endif
            g_turn_flags &= ~TURNS_WAITED_FOR;
#ifdef PORT                                 // mend: stands
            // Not in a takeover, which ends with it. The original goes on here
            // too: one that stands before a turn it hasn't got, and takes over
            // as the next machine goes, then thinks that it has it, asks the
            // others only for those after it and makes this one of its own orders
            if (!(g_turn_flags & TURNS_STOPPED))
#endif
            go_on();
        }
        if (g_turn_flags & TURNS_NEW)
            g_next_order_numbers[gone] = 0;
        g_places_without_machine |= 1 << gone;
#ifdef PORT                                 // mend: gone
        // Its orders that wait for one that never came: the original asks for
        // that one as long as the game lasts
        for (i = g_orders_without_turn.count - 1; i >= 0; i--) {
            if ((g_orders_without_turn.elements[i].machine & 0xf) == gone) {
                if (g_orders_without_turn.elements[i].bytes)
                    deallocate(g_orders_without_turn.elements[i].bytes);
                remove_at(&g_orders_without_turn, i, 1);
            }
        }
#endif
#ifdef PORT                                 // mend: drawn
        if (!moon_leave_gone_to_frame(gone))
#endif
        if (g_interface)
            g_interface->send_machine_gone(gone);
        for (i = 0; i < g_session_players.count; i++)
            if (g_session_players.elements[i].machine_number == gone)
                break;
        if (i < g_session_players.count) {
            DWORD id = g_session_players.elements[i].number;
            if (g_own_player == id) {
                end_session(0);
            } else {
                remove_machine(i);
                g_turn_transport->DestroyPlayer(id);
            }
        }
        removed = 1;
    } while (machine == 0xff);
    if (g_turn_flags & TURNS_NEW && all_heard()) {
#ifdef PORT                                 // mend: over
        // The takeover is over, and a pause isn't for that. The original
        // tells all to go on again whenever another machine leaves
        g_turn_flags &= ~(TURNS_STOPPED | TURNS_NEW);
#else
        g_turn_flags &= ~TURNS_STOPPED;
#endif
        g_others_heard_at = time_now();
        send_state(0, STATE_ALL, next_made_turn());
        g_waited_player = 0xff;
        show_waiting_for();
#ifdef PORT                                 // mend: over
        if (!(g_turn_flags & TURNS_PAUSED))
#endif
        go_on();
    }
    if (g_turn_flags & TURNS_TEXT && last_missing() < 0) {
        g_turn_flags &= ~TURNS_TEXT;
#ifdef PORT                                 // mend: drawn
        if (!moon_leave_to_frame(SHOWS_TEXT))
#endif
        end_game_with_text(g_turn_end_text.buffer->text);
    }
    return !removed;
}

// --- another machine decides from now on ------------------------------------------

// The first turn that hasn't been carried out, and its place
static __forceinline void first_turn(int *turn, int *place)
{
    if (g_ticks_left_in_turn <= 1 && goes_on()) {
        *turn = g_turn_number + 1;
        for (*place = g_next_turn; *place < g_turns.count; (*place)++)
#ifdef PORT                                 // mend: turn
            // The original looks for the number after it, finds none, and
            // the turn that all others carry out is thrown away here
            if (number_of(g_turns.elements[*place].turn) != g_turn_number)
#else
            if (number_of(g_turns.elements[*place].turn) != *turn)
#endif
                break;
    } else {
        *turn = g_turn_number;
        *place = g_next_turn;
    }
}

// An order of its own taken back from a turn; its place among them
static __forceinline int take_back(int turn)
{
    TurnOrders orders;           // whose it is isn't set
#ifdef PORT                                 // mend: owner
    orders.machine = own_number();          // (a new one that decides reads it)
#endif
    orders.turn = g_turns.elements[turn].order;
    orders.bytes = g_turns.elements[turn].bytes;
    orders.size = g_turns.elements[turn].size;
    int i;
    for (i = 0; i < g_orders_without_turn.count; i++)
#ifdef PORT                                 // mend: place
        // One still to be sent has -1 less its number: the original puts
        // what was taken back behind it, though it was given before
        if (number_of(g_orders_without_turn.elements[i].turn) > orders.turn)
#else
        if (g_orders_without_turn.elements[i].turn > orders.turn)
#endif
            break;
    insert_at(&g_orders_without_turn, i, orders);
    return i;
}

// This machine decides from now on
extern "C" int __stdcall start_deciding()
{
    g_take_transport_message = take_transport_message_as_decider;
    g_take_turn_message = take_message_as_decider;
    g_write_turn_message = write_message_as_decider;
    g_make_turn = make_turn;
    g_carry_out_turn = carry_out_turn_as_decider;
    g_check_turn_tick = check_tick_as_decider;
    g_check_lost_machines = remove_lost_machines;
    g_turn_flags = g_turn_flags & ~3 | TURNS_STOPPED | TURNS_RUNNING | TURNS_NETWORK;
    show_waiting_for();
#ifdef PORT                                 // mend: drawn
    if (!moon_leave_to_frame(SHOWS_PAUSE))
#endif
    if (g_interface)
        g_interface->show_pause_if_paused(1);
    g_others_heard_at = time_now();
    if (g_lost_deciding_machine != 0xff)
        remove_lost_machines(g_lost_deciding_machine);
    g_lost_deciding_machine = 0xff;
    int turn;
    int i;
    first_turn(&turn, &i);
    int own = 0;
    for (; i < g_turns.count; i++) {
        if (number_of(g_turns.elements[i].turn) >= turn) {
            if (g_turns.elements[i].machine == own_number())
                own = take_back(i);
            else if (g_turns.elements[i].bytes)
                deallocate(g_turns.elements[i].bytes);
            remove_at(&g_turns, i, 1);
            i--;
        }
    }
    for (i = 0; i < g_turns.count; i++)
#ifdef PORT                                 // mend: own
        // The turn that's about to be carried out isn't yet: the original
        // counts it so, and throws it away before if all the others have it
        g_turns.elements[i].reached = (g_turns.elements[i].turn < g_turn_number ? 1 << own_number() : 0)
                                      | g_places_without_machine;
#else
        g_turns.elements[i].reached = 1 << own_number() | g_places_without_machine;
#endif
#ifdef PORT                                 // mend: numbers
    // Each has its number since it was given (src/turns.cpp). The original
    // gives new ones from the last taken back on, and any before it that was
    // never sent keeps INT_MIN: then it waits for all the numbers from there
    for (own = 0; own < g_orders_without_turn.count; own++)
        g_orders_without_turn.elements[own].turn = number_of(g_orders_without_turn.elements[own].turn);
#else
    for (; own < g_orders_without_turn.count; own++)
        g_orders_without_turn.elements[own].turn = g_next_order_number++;
#endif
    for (i = 0; i < 16; i++)
        g_next_order_numbers[i] = 1 << i & g_places_without_machine ? 0 : INT_MIN;
    g_next_order_numbers[own_number()] = g_orders_without_turn.count
        ? g_orders_without_turn.elements[0].turn : g_next_order_number;
    g_next_turn = g_turn_number;
    if ((1 << own_number() | g_places_without_machine) != 0xffff) {
        g_turn_flags |= TURNS_NEW;
        g_deciding_player = g_own_player;
        send_state(0, STATE_NEW, turn);
        return 1;
    }
    g_waited_player = 0xff;
    g_turn_flags &= ~TURNS_STOPPED;
    show_waiting_for();
    go_on();
    show_text();
    return 1;
}

// Another does: it's told the turns from one on that this one has, and its orders
extern "C" int __stdcall write_following_state(int from)
{
    NumberArray sizes;
    make_sizes(&sizes);
    g_others_heard_at = time_now();
    int turn;
    int place;
    first_turn(&turn, &place);
    int i;
    for (i = place; i < g_turns.count;) {
        if (g_turns.elements[i].machine == own_number())
            take_back(i);
        else if (g_turns.elements[i].size)
            deallocate(g_turns.elements[i].bytes);
        remove_at(&g_turns, i, 1);
    }
    for (i = 0; i < g_orders_without_turn.count; i++) {
        if (g_orders_without_turn.elements[i].turn == INT_MIN) {
            for (; i < g_orders_without_turn.count; i++)
                g_orders_without_turn.elements[i].turn = g_next_order_number++;
            break;
        }
        g_orders_without_turn.elements[i].turn = number_of(g_orders_without_turn.elements[i].turn);
    }
    int size = 12;
    for (i = 0; i < g_orders_without_turn.count; i++)
        size += 4 + g_orders_without_turn.elements[i].size;
    int number;
    if (from < turn) {
        for (i = 0; i < g_turns.count; i++)
            if (g_turns.elements[i].turn == from)
                break;
        int group = 0;
        number = -1;
        for (; i < place; i++) {
            if (g_turns.elements[i].turn != number) {
                if (group)
                    sizes.add_sized(group);
                number = g_turns.elements[i].turn;
                size += group;
                group = 8;
            }
            group += 9 + g_turns.elements[i].size;
        }
        if (group) {
            sizes.add_sized(group);
            size += group;
        }
    }
    size += 12;
    BYTE *message = (BYTE *)allocate_cleared(size);
    write_int(message, size);
    write_int(message + 4, PART_STATE);
    write_int(message + 8, STATE_HAS);
    int at = 12;
    if (from < turn) {
        for (i = 0; i < g_turns.count; i++)
            if (g_turns.elements[i].turn == from)
                break;
        number = -1;
#ifdef PORT                                 // mend: turn
        for (; i < place; i++) {            // that turn told too
#else
        for (; i < g_next_turn; i++) {
#endif
            if (g_turns.elements[i].turn != number) {
                write_int(message + at, sizes.elements[0]);
                write_int(message + at + 4, g_turns.elements[i].turn);
                at += 8;
                sizes.remove_at(0);
                number = g_turns.elements[i].turn;
            }
            write_int(message + at, g_turns.elements[i].size + 9);
            write_int(message + at + 4, g_turns.elements[i].order);
            message[at + 8] = g_turns.elements[i].machine & 0xf;
            memcpy(message + at + 9, g_turns.elements[i].bytes, g_turns.elements[i].size);
            at += 9 + g_turns.elements[i].size;
        }
    }
    write_int(message + at, 8);
    write_int(message + at + 4, -1);
    write_int(message + at + 8, g_orders_without_turn.count
              ? g_orders_without_turn.elements[0].turn : g_next_order_number);
    at += 12;
    for (i = 0; i < g_orders_without_turn.count; i++) {
        write_int(message + at, g_orders_without_turn.elements[i].size + 4);
        memcpy(message + at + 4, g_orders_without_turn.elements[i].bytes,
               g_orders_without_turn.elements[i].size);
        at += 4 + g_orders_without_turn.elements[i].size;
    }
    g_turn_transport->Send(g_own_player, g_deciding_player, 1, message, at);
    deallocate(message);
    free_sizes(&sizes);
    return 1;
}

// --- the machines -----------------------------------------------------------------

static __forceinline void construct_elements(SessionMachine *elements, int count)
{
    memset(elements, 0, count * sizeof(SessionMachine));
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}
static __forceinline void destruct_elements(SessionMachine *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// One of DirectPlay's own messages, to the machine that decides
extern "C" int __stdcall take_transport_message_as_decider(const Message *message, int size)
{
    ByteText unused;
    unused.init();
    int i;
    switch (message->type) {
    case MESSAGE_CREATED: {
        const MachineMessage *made = (const MachineMessage *)message;
        if (made->kind != 1)
            break;
        for (i = g_session_players.count - 1; i >= 0; i--)
            if (made->id == g_session_players.elements[i].number)
                break;
        if (i >= 0)
            break;
        array_set_size(&g_session_players, g_session_players.count + 1, -1, 1);
        WideText wide;
        wide.make(made->name);
        ByteText name;
        wide.to_bytes(&name);
        g_session_players.elements[g_session_players.count - 1].name.ref(&name);
        name.destroy();
        wide.destroy();
        g_session_players.elements[g_session_players.count - 1].number = made->id;
        g_session_players.elements[g_session_players.count - 1].last_heard = time_now();
        g_session_players.elements[g_session_players.count - 1].data_changed = 1;
        break;
    }
    case MESSAGE_DESTROYED: {
        const MachineMessage *gone = (const MachineMessage *)message;
        if (gone->kind != 1)
            break;
        BYTE number = machine_number(gone->id);
        for (i = g_session_players.count - 1; i >= 0; i--)
            if (g_session_players.elements[i].number == gone->id)
                break;
        if (i >= 0)
            remove_machine(i);
        if (g_turn_flags & TURNS_RUNNING && gone->kind == 1 && number != 0xff)
            remove_lost_machines(number);
        if (g_own_player == gone->id)
            end_game_with_text(0);
        break;
    }
    case MESSAGE_DATA: {
        const DataMessage *data = (const DataMessage *)message;
        if (data->id == g_own_player)
            break;
        for (i = g_session_players.count - 1; i >= 0; i--)
            if (g_session_players.elements[i].number == data->id)
                break;
        if (i >= 0) {
            g_session_players.elements[i].data_changed = 1;
            g_session_players.elements[i].last_heard = time_now();
            time_now();
        }
        break;
    }
    case MESSAGE_CHAT:
        take_line((const ChatMessage *)message);
        break;
    case MESSAGE_SENT:
        part_sent((const SentMessage *)message);
        break;
    }
    unused.release();
    return 1;
}
