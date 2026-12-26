#include "machine.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../runtime/received.h"
#include "../../runtime/turnsframe.h"
#include "../../runtime/worldsum.h"
#include "../../../src/turns.h"
#include "../../../src/array.h"
#include "../../../src/building.h"
#include "../../../src/state.h"
#include "../../../src/game.h"
#include "../../../src/player.h"
#include "../../../src/turnflags.h"
#include "../../../src/turnlink.h"
#include "../../../src/turnmessages.h"

// --- the globals of the queue, one copy for each machine ------------------------

// They're all in one section of the program, whose start and end the linker
// knows, so that a machine's are taken and put back in one go.
#define KEPT __attribute__((section("machine")))
extern "C" char __start_machine[], __stop_machine[];

typedef unsigned __int64 Time;

extern "C" {
KEPT int g_turn_flags;
KEPT Time g_next_tick_time, g_tick_length;
KEPT int g_ticks_start_now;
KEPT HANDLE g_sender_end_event, g_turn_thread_wake_event, g_turn_thread, g_turns_mutex, g_lines_mutex;
KEPT DWORD g_turn_thread_id;
KEPT OwnedHandle g_not_paused_event;

KEPT int g_ticks_a_turn, g_ticks_left_in_turn, g_turn_number, g_next_turn;
KEPT int g_turns_ahead_limit, g_turns_asked_ahead, g_turns_ahead_divisor, g_seconds_asked_ahead,
    g_ticks_until_lobby_told;
KEPT int g_ticks_allowed_late, g_next_order_number, g_next_order_numbers[16];
KEPT TurnOrdersArray g_orders_without_turn, g_turns;

KEPT SessionMachineArray g_session_players;
KEPT int g_players_changed;
KEPT DWORD g_own_player, g_deciding_player;
KEPT WORD g_places_without_machine;
KEPT BYTE g_waited_player, g_lost_deciding_machine;

KEPT Time g_others_heard_at, g_wait_start_time, g_last_guaranteed_message_time, g_last_message_time,
    g_host_last_heard;
KEPT int g_ticks_to_next_message, g_ticks_between_messages;
KEPT __int64 g_missing_turn_wait_limit, g_missing_order_wait_limit, g_new_order_wait_limit,
    g_message_interval;
KEPT Time g_guaranteed_message_interval, g_takeover_wait_limit, g_first_turn_wait_limit, g_wait_limit,
    g_turn_length, g_turn_length_set_time;
KEPT int g_waiting_messages_limit;
KEPT DWORD g_unguaranteed_message_timeout;

KEPT WideText g_turn_end_text;
KEPT WideTextArray g_others_lines;
KEPT char g_unused_orders[64];              // the orders kept aside: nothing is put there
KEPT TransferArray g_transfers;
KEPT int g_file_part_size;
KEPT DWORD g_file_part_timeout;
KEPT Time g_stalled_transfer_limit;

KEPT int (__stdcall *g_check_lost_machines)(BYTE);
KEPT int (__stdcall *g_check_turn_tick)();
KEPT int (__stdcall *g_carry_out_turn)();
KEPT int (__stdcall *g_make_turn)();
KEPT int (__stdcall *g_write_turn_message)(BYTE **, int *, int *);
KEPT int (__stdcall *g_take_turn_message)(const BYTE *, int, DWORD);
KEPT int (__stdcall *g_take_transport_message)(const BYTE *, int);
}

KEPT static Time g_last_sure;               // g_last_guaranteed_message_time between the thread's rounds

// --- what all of them share -----------------------------------------------------

extern "C" {
int g_clock_rate = 1000000;                 // kHz: a nanosecond each
int g_ticks_a_second = 20;
int g_network_up = 50, g_network_down = -25;  // how much shorter or longer a tick gets,
int g_network_up_1 = 300, g_network_down_1 = 200; // and at most
int g_game_state = 1;
ByteText g_empty_byte_text;
WideText g_empty_wide_text_kept;
extern const char g_empty_text[] = "";
extern const WCHAR g_empty_wide_text[] = {0};
extern const DWORD g_player_name_colours[16] = {0};
extern const char g_host_migration_key[] = "";
extern const char g_waiting_for_player_s_i_key[] = "";
extern const char g_waiting_for_initialisation_i_key[] = "";
extern const char g_missing_character[] = "?";
Player *g_players[16];
GameInterface *g_interface;
TurnTransport *g_turn_transport;
}
static int no_text(ByteText *, const char *) { return 1; }
extern "C" int (__stdcall *g_look_up_function)(ByteText *, const char *) = no_text;

// The tables of classes that nothing here calls a slot of
struct Vftable {
    int none;
};
const Vftable NumberArrayBase::vftable = {};
const Vftable ArrayRoot::vftable = {};
const Vftable WideTextArrayBase::vftable = {};
const Vftable LSClass_0075ac44::vftable = {};

// --- the machine that's at work ---------------------------------------------------

static Machine *g_machine;
static int g_rounds;                        // how often the thread has waited
static bool g_receiving;                    // it's the receiving thread that's at work
static DWORD g_woken;                       // and what the first time gave

static __attribute__((noreturn)) void broken(const char *what)
{
    fprintf(stderr, "turns: %s\n", what);
    abort();
}

extern "C" void *allocate_cleared(unsigned size)
{
    if (size > 16 << 20)
        broken("asked for more than 16 MB");
    return calloc(size ? size : 1, 1);
}
extern "C" void __cdecl deallocate(void *block) { free(block); }
extern "C" void *move_bytes(void *to, const void *from, unsigned size) { return memmove(to, from, size); }

// Lost Souls' linker kept one of some functions for both kinds of texts and
// arrays; tools/port_link.py gives the program those. Here they're written out
void WideText::make_buffer(unsigned length)
{
    buffer = (Buffer *)allocate_cleared((length + 1) * sizeof(WCHAR) + sizeof(Buffer));
    buffer->room = buffer->length = length;
    buffer->references = 1;
}
void WideText::make_empty_buffer(unsigned room)
{
    release();
    make_buffer(room);
    buffer->length = 0;
}
static void construct_elements(WideText *elements, int count)
{
    for (; count; count--, elements++)
        elements->init();
}
static void destruct_elements(WideText *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}
void WideTextArray::set_size(int size, int, int)
{
    // (a string can be moved)
    WideText *larger = (WideText *)allocate_cleared(size * sizeof(WideText));
    for (int i = 0; i < size && i < count; i++)
        larger[i].buffer = elements[i].buffer;
    if (size > count)
        construct_elements(larger + count, size - count);
    else
        destruct_elements(elements + size, count - size);
    deallocate(elements);
    elements = larger;
    count = room = size;
}
extern "C" void empty_int_array(void *) asm("_ZN8IntArray8set_sizeEiii");
void empty_int_array(void *) {}             // IntArray::set_size, only ever of 0

// A player's data is read through these, and nobody has any here
BufferStream *BufferStream::construct_opened(BYTE **, int *, unsigned, int, int) { broken("a stream"); }
ObjectStream *ObjectStream::construct_on(Stream *) { broken("a stream"); }
void ObjectStream::destruct_called() { broken("a stream"); }
Stream *Stream::read(void *, unsigned) { broken("a stream"); }
int Stream::read_block(void *, int *, int) { broken("a stream"); }
int Stream::write_block(const void *, int *, int) { broken("a stream"); }
int Stream::flush_file() { broken("a stream"); }
StreamRoot *StreamRoot::deleting_destructor(unsigned) { broken("a stream"); }
int StreamRoot::finish() { broken("a stream"); }
const WCHAR *Player::name_characters() { broken("a player"); }

// The compiler's own tables, which it stores first and nobody uses
#define UNUSED_TABLE(name) extern const void *const name[8] asm(#name); const void *const name[8] = {}
UNUSED_TABLE(_ZTV13WideTextArray);
UNUSED_TABLE(_ZTV11NumberArray);
UNUSED_TABLE(_ZTV15ReadObjectArray);
UNUSED_TABLE(_ZTV17StreamObjectArray);

// --- Windows -----------------------------------------------------------------------

struct Event {
    bool set;
};
static HANDLE new_event(bool set)
{
    Event *event = new Event;
    event->set = set;
    return event;
}
extern "C" {
BOOL SetEvent(HANDLE event) { ((Event *)event)->set = true; return 1; }
BOOL ResetEvent(HANDLE event) { ((Event *)event)->set = false; return 1; }
HANDLE CreateSemaphoreA(void *, LONG, LONG, LPCSTR) { return new_event(true); }
BOOL ReleaseSemaphore(HANDLE, LONG, LONG *) { return 1; }
BOOL CloseHandle(HANDLE event) { delete (Event *)event; return 1; }
enum { GAME_THREAD = 1, RECEIVING_THREAD };
DWORD GetCurrentThreadId() { return g_receiving ? RECEIVING_THREAD : GAME_THREAD; }

DWORD WaitForSingleObject(HANDLE event, DWORD milliseconds)
{
    return milliseconds == INFINITE || event && ((Event *)event)->set ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}

// The thread's: first why it's woken, then that it's to end, so that each
// call of it goes round once. When the last sure message was sent, which it
// sets as it begins, is kept over its calls
DWORD WaitForMultipleObjects(DWORD, const HANDLE *, BOOL, DWORD)
{
    if (g_rounds++ == 0) {
        g_last_guaranteed_message_time = g_last_sure;
        return g_woken;
    }
    g_last_sure = g_last_guaranteed_message_time;
    SetEvent(g_sender_end_event);
    return WAIT_OBJECT_0 + 1;
}

void GetSystemTime(SYSTEMTIME *time)
{
    Time now = (Time)g_machine->network->now;
    memset(time, 0, sizeof *time);
    memcpy(time, &now, sizeof now);
}
BOOL SystemTimeToFileTime(const SYSTEMTIME *time, FILETIME *out)
{
    Time now;
    memcpy(&now, time, sizeof now);
    now = (0x1c00000000000000ull >> 4) + now * 10000;
    memcpy(out, &now, sizeof now);
    return 1;
}
int lstrlenW(LPCWSTR text)
{
    int length = 0;
    while (text[length])
        length++;
    return length;
}
int WideCharToMultiByte(UINT, DWORD, LPCWSTR from, int, LPSTR to, int size, LPCSTR, BOOL *)
{
    int length = lstrlenW(from) + 1;
    for (int i = 0; i < length && i < size; i++)
        to[i] = (char)from[i];
    return length;
}

unsigned __int64 game_clock() { return (Time)(g_machine->network->now * g_clock_rate); }
int measure_clock_rate() { return g_clock_rate; }
}

// --- the connection -------------------------------------------------------------------

#define UNUSED(slot) LONG __stdcall slot() override { broken(#slot " of the connection asked for"); }

class TestTransport : public TurnTransport {
public:
    LONG __stdcall QueryInterface(const GUID &, void **) override { return 0; }
    DWORD __stdcall AddRef() override { return 1; }
    DWORD __stdcall Release() override { return 1; }
    UNUSED(slot_3) UNUSED(slot_4) UNUSED(slot_5) UNUSED(slot_6) UNUSED(slot_7) UNUSED(slot_8)
    UNUSED(slot_10) UNUSED(slot_11) UNUSED(slot_12) UNUSED(slot_13) UNUSED(slot_14) UNUSED(slot_15)
    UNUSED(slot_16) UNUSED(slot_17) UNUSED(slot_18) UNUSED(slot_19) UNUSED(slot_21) UNUSED(slot_22)
    UNUSED(slot_23) UNUSED(slot_24) UNUSED(slot_27) UNUSED(slot_28) UNUSED(slot_29) UNUSED(slot_30)
    UNUSED(slot_31) UNUSED(slot_32) UNUSED(slot_33) UNUSED(slot_34) UNUSED(slot_35) UNUSED(slot_36)
    UNUSED(slot_37) UNUSED(slot_38) UNUSED(slot_39) UNUSED(slot_41) UNUSED(slot_42) UNUSED(slot_43)
    UNUSED(slot_44) UNUSED(slot_45) UNUSED(slot_47) UNUSED(slot_48)

    LONG __stdcall DestroyPlayer(DWORD id) override
    {
        g_machine->network->drop(id, g_machine);
        return 0;
    }
    LONG __stdcall GetPlayerData(DWORD, BYTE *, DWORD *, DWORD) override { return (LONG)0x80004005; }
    LONG __stdcall GetPlayerFlags(DWORD id, DWORD *flags) override
    {
        *flags = g_machine->network->is_host(id) ? 0x100 : 0;    // NETWORK_HOST
        return 0;
    }
    LONG __stdcall SendChatMessage(DWORD, DWORD, DWORD, ChatText *) override { return 0; }
    LONG __stdcall CancelMessage(int, DWORD) override { return 0; }

    LONG __stdcall Receive(DWORD *from, DWORD *to, DWORD, BYTE *data, DWORD *size) override
    {
        std::vector<Arriving> &all = g_machine->arriving;
        auto next = std::min_element(all.begin(), all.end());
        if (next == all.end() || next->when > g_machine->network->now)
            return TRANSPORT_NO_MESSAGES;
        DWORD room = data ? *size : 0;
        *size = (DWORD)next->bytes.size();
        if (room < *size)
            return TRANSPORT_TOO_SMALL;
        memcpy(data, next->bytes.data(), *size);
        *from = next->from;
        *to = g_machine->id;
        all.erase(next);
        return 0;
    }
    LONG __stdcall Send(DWORD, DWORD to, DWORD flags, const BYTE *data, DWORD size) override
    {
        send(to, flags, data, size);
        return 0;
    }
    LONG __stdcall SendEx(DWORD, DWORD to, DWORD flags, const BYTE *data, DWORD size, DWORD, DWORD, int *,
                          int *) override
    {
        send(to, flags, data, size);
        return 0;
    }
    LONG __stdcall GetMessageQueue(DWORD, DWORD, DWORD, int *count, DWORD *) override
    {
        *count = g_machine->network->queued;
        return 0;
    }

private:
    void send(DWORD to, DWORD flags, const BYTE *data, DWORD size)
    {
        Bytes bytes((const char *)data, size);
        g_machine->sent.push_back(bytes);
        g_machine->network->send(g_machine, to, bytes, flags & 1);
    }
};

extern "C" int __stdcall pause_network_game(int pause);

// What's told of a message that's refused (port/runtime/turncheck.cpp)
void moon_refused(const char *format, ...)
{
    g_machine->refused++;
    if (g_machine->network->tells()) {
        va_list arguments;
        va_start(arguments, format);
        fprintf(stderr, "%8.1f   machine %d: ", g_machine->network->now, g_machine->number);
        vfprintf(stderr, format, arguments);
        fprintf(stderr, "\n");
        va_end(arguments);
    }
}

// The world, as far as there's one: the orders carried out, and what's put wrong by the test
void moon_sum_world(WorldSums *sums)
{
    memset(sums, 0, sizeof *sums);
    DWORD sum = 2166136261u;
    for (const CarriedOut &order : g_machine->carried_out)
        for (unsigned char c : order.bytes)
            sum = (sum ^ c ^ order.player << 8) * 16777619u;
    sums->shared = sum;
    sums->levels[2] = g_machine->drift;
}
void moon_tell_worlds_differ(int index, int turn, const WorldSums &own, const WorldSums &other)
{
    if (g_turn_flags & TURNS_FOLLOWS)
        return;                             // the one that decides tells the others
    g_machine->told |= 1 << g_session_players.elements[index].machine_number;
    if (g_machine->network->tells())
        fprintf(stderr, "%8.1f   machine %d: %d's world is another from turn %d on, %x and %x\n", g_machine->network->now,
                g_machine->number, g_session_players.elements[index].machine_number, turn, own.levels[2], other.levels[2]);
}

// --- the rest of the game --------------------------------------------------------------

void GameInterface::message_received(const BYTE *bytes, int size, int player)
{
    int turn = g_turn_flags & TURNS_FOLLOWS ? g_turn_number : g_next_turn;
    g_machine->carried_out.push_back({turn, player, Bytes((const char *)bytes, size)});
    if (size == 10 && !memcmp(bytes + 5, Machine::PAUSE, 5))
        pause_network_game(1);
}
// What lays out texts, or gives an order: only the game's own threads may
static void shows() { g_machine->shown_by_thread += g_receiving; }
void GameInterface::send_machine_gone(BYTE) { shows(); }
void GameInterface::resume_or_refresh(int) { shows(); g_machine->pauses++; }
void GameInterface::show_pause_if_paused(int) { shows(); }

// The log of a game's course (port/runtime/pacelog.h), which a test has none of
void moon_pace_turn() {}

extern "C" {
int __stdcall end_game_with_text(const WCHAR *text) { if (text) shows(); return 1; }
int __stdcall show_lasting_text(const WCHAR *, int) { shows(); return 1; }
int __stdcall end_session(int) { return 1; }
int __stdcall tell_lobby_of_game(int) { return 1; }
void __stdcall FUN_005e4480(int, int) {}
void __cdecl format_language_text(WideText *, const char *, ...) {}
int __stdcall tell_transfer_progress(int, DWORD, int) { return 1; }

// The files have a test of their own
FileSending *__stdcall next_transfer_to_send() { return 0; }
int __stdcall send_next_file_part(FileSending *) { return -1; }
int __stdcall take_file_part(FileSending *, const BYTE *, int) { return 0; }
int __stdcall give_up_stalled_transfers() { return 0; }

// src/turns.cpp and src/turnthread.cpp
void __stdcall state_changes(int state);
int __stdcall queue_order(BYTE *message, int size);
int __stdcall pause_network_game(int pause);
int __stdcall show_text_at_turn_end(const WCHAR *text);
int __stdcall tick_turns(int a);
int __stdcall take_other_lines(WideTextArray *out);
void __stdcall set_ticks_a_turn(int ticks);
int __stdcall set_turn_length(__int64 interval);
DWORD __stdcall receive_and_send_messages(LPVOID);

// src/turnqueue.cpp: what a machine that follows does, and one that decides
int __stdcall take_transport_message_as_follower(const Message *, int);
int __stdcall take_message_as_follower(const BYTE *, int, DWORD);
int __stdcall write_message_as_follower(BYTE **, int *, int *);
int __stdcall carry_out_turn_as_follower();
int __stdcall check_tick_as_follower();
int __stdcall check_decider_is_there(int);
int __stdcall take_transport_message_as_decider(const Message *, int);
int __stdcall take_message_as_decider(const BYTE *, int, DWORD);
int __stdcall write_message_as_decider(BYTE **, int *, int *);
int __stdcall make_turn();
int __stdcall carry_out_turn_as_decider();
int __stdcall check_tick_as_decider();
int __stdcall remove_lost_machines(BYTE);
}
static int nothing() { return 1; }

// --- a machine ----------------------------------------------------------------------------

template <class To, class From>
static void set_callback(To *&to, From *from) { to = reinterpret_cast<To *>(from); }

static void share_once()
{
    static bool done;
    if (done)
        return;
    done = true;
    g_empty_byte_text.make("");
    g_empty_wide_text_kept.make(g_empty_wide_text);
    static TestTransport transport;
    g_turn_transport = &transport;
    static char interface_[sizeof(GameInterface)];
    g_interface = (GameInterface *)interface_;
}

void Machine::enter()
{
    if (g_machine == this)
        return;
    size_t size = __stop_machine - __start_machine;
    if (g_machine)
        g_machine->kept.assign(__start_machine, __stop_machine);
    kept.resize(size);
    memcpy(__start_machine, kept.data(), size);
    g_machine = this;
}

Machine::Machine(Network *network, int number, int count)
    : network(network), number(number), id(0x1000 + number * 7)
{
    share_once();
    enter();
    start(count);
}

// The state as the game's start leaves it (0x690ef0, 0x6ad4e0, 0x64c3a0 in
// Lost Souls), as tools/queuecheck.py has it
void Machine::start(int count)
{
    bool decides = number == 0;
    g_new_order_wait_limit = g_missing_order_wait_limit = 2000000;
    g_missing_turn_wait_limit = 1000000;
    g_guaranteed_message_interval = 100000000;
    g_message_interval = 20000000;
    g_wait_limit = 450000000;
    g_first_turn_wait_limit = 1800000000;
    g_takeover_wait_limit = 900000000;
    g_stalled_transfer_limit = 600000000;
    g_ticks_a_turn = g_seconds_asked_ahead = g_turns_ahead_divisor = g_waiting_messages_limit = 5;
    g_unguaranteed_message_timeout = g_file_part_timeout = 45000;
    g_ticks_between_messages = 0x28;
    g_turns_asked_ahead = 2;
    g_ticks_allowed_late = 10;
    g_ticks_until_lobby_told = 6000;
    g_ticks_to_next_message = 0;
    g_next_turn = g_turn_number = g_next_order_number = 1;
    g_ticks_left_in_turn = 2;
    for (int i = 0; i < 16; i++)
        g_next_order_numbers[i] = decides || i == 0;
    g_lost_deciding_machine = 0xff;
    g_own_player = id;
    g_deciding_player = 0x1000;
    g_turn_flags = TURNS_RUNNING | TURNS_NETWORK | TURNS_WAITING | (decides ? 0 : TURNS_FOLLOWS);
    set_callback(g_check_lost_machines, decides
                 ? (void *)remove_lost_machines : (void *)check_decider_is_there);
    set_callback(g_check_turn_tick, decides ? (void *)check_tick_as_decider : (void *)check_tick_as_follower);
    set_callback(g_carry_out_turn, decides ? (void *)carry_out_turn_as_decider : (void *)nothing);
    set_callback(g_make_turn, decides ? (void *)make_turn : (void *)carry_out_turn_as_follower);
    set_callback(g_write_turn_message, decides
                 ? (void *)write_message_as_decider : (void *)write_message_as_follower);
    set_callback(g_take_turn_message, decides
                 ? (void *)take_message_as_decider : (void *)take_message_as_follower);
    set_callback(g_take_transport_message, decides
                 ? (void *)take_transport_message_as_decider : (void *)take_transport_message_as_follower);
    g_turn_end_text.init();

    WORD absent = (WORD)~((1 << count) - 1);
    g_places_without_machine = absent;
    SessionMachineArray *players = &g_session_players;
    players->elements = (SessionMachine *)allocate_cleared(count * sizeof(SessionMachine));
    players->count = players->room = count;
    for (int i = 0; i < count; i++) {
        players->elements[i].number = 0x1000 + i * 7;
        players->elements[i].name.init();
        players->elements[i].machine_number = (BYTE)i;
    }
    TurnOrders first;
    memset(&first, 0, sizeof first);
    first.reached = 1 << number | absent;
    g_turns.add(first);

    g_turns_mutex = new_event(true);
    g_lines_mutex = new_event(true);
    g_turn_thread = new_event(true);         // the thread, by which the queue knows that there's one
    g_turn_thread_id = RECEIVING_THREAD;
    g_not_paused_event.handle = new_event(network->ticking);
    g_sender_end_event = new_event(false);
    g_turn_thread_wake_event = new_event(false);
    g_tick_length = (Time)g_clock_rate * 1000 / g_ticks_a_second;
    ::set_turn_length(g_tick_length);
    state_changes(2);
}

void Machine::tick()
{
    enter();
    moon_turns_frame();
    if (WaitForSingleObject(g_not_paused_event.handle, 0) != WAIT_OBJECT_0) {
        next_tick = network->now + 1;
        return;
    }
    if (!network->real_clock) {
        tick_turns(0);
        next_tick = std::max(next_tick, network->now - 100)
                    + std::max(1.0, (double)g_tick_length / g_clock_rate);
        return;
    }
    // As the ticks' thread does it (src/winmain.cpp)
    if (g_ticks_start_now) {
        g_next_tick_time = game_clock();
        g_ticks_start_now = 0;
    }
    tick_turns(0);
    g_next_tick_time += g_tick_length;
    next_tick = std::max(network->now, (double)g_next_tick_time / g_clock_rate);
}

void Machine::receive(bool woken)
{
    enter();
    g_rounds = 0;
    g_woken = woken ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
    // Its own, which it makes and closes
    CloseHandle(g_turns_mutex);
    CloseHandle(g_lines_mutex);
    ResetEvent(g_sender_end_event);
    g_receiving = true;
    receive_and_send_messages(this);
    g_receiving = false;
    ResetEvent(g_sender_end_event);
    g_turns_mutex = new_event(true);
    g_lines_mutex = new_event(true);
    next_thread = network->now + g_ticks_a_turn * 1000.0 / g_ticks_a_second;
}

void Machine::order(const Bytes &bytes)
{
    enter();
    given.push_back(bytes);
    queue_order((BYTE *)bytes.data(), (int)bytes.size());
}
const char Machine::PAUSE[] = "pause";
Bytes Machine::tag()
{
    int count = (int)given.size();
    return Bytes(1, (char)number) + Bytes((const char *)&count, 4);
}
void Machine::pause(int on)
{
    enter();
    pause_network_game(on);
}
void Machine::set_ticks_a_turn(int ticks)
{
    enter();
    ::set_ticks_a_turn(ticks);
}
void Machine::text()
{
    enter();
    const WCHAR text[] = {'t', 0};
    show_text_at_turn_end(text);
}
void Machine::take_lines()
{
    enter();
    WideTextArray lines;
    lines.construct_empty();
    take_other_lines(&lines);
    lines.set_size(0, -1, 1);
}

unsigned Machine::flags()
{
    enter();
    return g_turn_flags;
}
int Machine::turn()
{
    enter();
    return g_turn_number;
}
bool Machine::waits_for_none()
{
    enter();
    return !g_orders_without_turn.count;
}
