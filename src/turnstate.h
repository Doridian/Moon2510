// What the turns of a network game (src/turns.h) go by: the globals their files
// share (src/turns.cpp, src/turnthread.cpp, src/turnqueue.cpp). Times are
// FILETIMEs, tenths of microseconds, but for those by the clock (game_clock).
#ifndef E2150_TURNSTATE_H
#define E2150_TURNSTATE_H

#include <windows.h>
#include "turns.h"

extern "C" int g_turn_flags;            // TURNS_* (src/turnflags.h)

// The machines
extern "C" SessionMachineArray g_session_players;
extern "C" DWORD g_own_player;          // DirectPlay's number of this one,
extern "C" DWORD g_deciding_player;     // and of the one that decides
extern "C" WORD g_places_without_machine;  // a bit for each number no machine has
extern "C" BYTE g_waited_player;        // the one waited for: 0xff none, 0xfe not known which,
                                        // 16 as the game starts
extern "C" BYTE g_lost_deciding_machine;  // the one that decided and is gone, 0xff for none

// The orders and the turns
extern "C" TurnOrdersArray g_orders_without_turn;  // given, and in no turn yet
extern "C" TurnOrdersArray g_turns;     // the turns there are
extern "C" int g_next_order_number;     // of this machine's orders
extern "C" int g_next_order_numbers[16];  // and by machine, the next that's to come
extern "C" int g_turn_number;           // the next to carry out, of one that follows,
extern "C" int g_next_turn;             // and of the one that decides

// The turns' length
extern "C" unsigned __int64 game_clock();
extern "C" int g_ticks_a_turn;          // in ticks,
extern "C" unsigned __int64 g_turn_length;  // and by the clock
extern "C" unsigned __int64 g_turn_length_set_time;  // when it was last set: nothing reads it
extern "C" int g_ticks_left_in_turn;    // of this one
extern "C" int g_ticks_allowed_late;    // how many ticks it may be late
extern "C" int g_ticks_start_now;       // the ticks' time is counted anew from here

// The thread that sends and receives (src/turnthread.cpp)
extern "C" HANDLE g_turn_thread;
extern "C" DWORD g_turn_thread_id;      // its id
extern "C" HANDLE g_turn_thread_wake_event;  // set as there's something to send
extern "C" HANDLE g_sender_end_event;   // set to end it
extern "C" HANDLE g_turns_mutex;        // held by who uses the turns

// When
extern "C" unsigned __int64 g_others_heard_at;  // the others were last heard of,
extern "C" unsigned __int64 g_wait_start_time;  // the waiting for them began, which the seconds
                                        // shown count from,
extern "C" unsigned __int64 g_last_message_time;  // this machine last sent any message,
extern "C" unsigned __int64 g_last_guaranteed_message_time;  // and one that must arrive

// How long
extern "C" __int64 g_message_interval;  // after one message the next is sent, at most
extern "C" int g_ticks_to_next_message;  // the same in ticks, counted down,
extern "C" int g_ticks_between_messages;  // from this
extern "C" __int64 g_new_order_wait_limit;  // a new order may wait to be sent
extern "C" unsigned __int64 g_wait_limit;   // a silent machine is waited for

// What the players say
extern "C" HANDLE g_lines_mutex;        // held by who uses them
extern "C" WideTextArray g_others_lines;

// The message to send next, by whether this machine decides (src/turnqueue.cpp);
// whether it must arrive
extern "C" int (__stdcall *g_write_turn_message)(BYTE **message, int *size, int *room);
// Sent through DirectPlay: to (0 for all), and whether it must arrive
extern "C" void __stdcall send_to_player(DWORD to, BYTE *message, int size, int sure);

// A text's characters written so that they mean nothing where it goes
// (src/coded.cpp): what is 2 for what's shown, 4 for the lobby
extern "C" ByteText *__stdcall coded_text(ByteText *out, const char *text, unsigned what);

#endif
