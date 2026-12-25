// DirectPlay's own messages, as it documents them, which come from player 0.
// The port's transport (src/turntransport.h) makes them of what its
// connection tells it.
#ifndef E2150_TURNMESSAGES_H
#define E2150_TURNMESSAGES_H

#include <windows.h>
#include "turntransport.h"

struct Message {
    DWORD type;
};
enum {
    MESSAGE_CREATED = 3,
    MESSAGE_DESTROYED = 5,
    MESSAGE_HOST = 0x101,           // this machine is the session's host from now on
    MESSAGE_DATA = 0x102,           // a machine's data was set
    MESSAGE_CHAT = 0x109,
    MESSAGE_SENT = 0x10d,           // one of the messages sent went, or failed
};
struct MachineMessage : Message {
    DWORD kind;                     // 1: a player, not a group
    DWORD id;
    int field_c[5];
    const WCHAR *name;              // when it's created
    int field_24[3];
    DWORD flags;                    // when it's destroyed: 0x100 for the server's player
};
struct DataMessage : Message {
    DWORD kind;
    DWORD id;
};
struct ChatMessage : Message {
    int field_4[4];
    const ChatText *chat;
};
struct SentMessage : Message {
    DWORD from;
    DWORD to;
    int field_c[4];
    int number;
    LONG result;
};

#endif
