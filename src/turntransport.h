// What carries a network game's messages between the machines (src/network.h,
// src/turnqueue.cpp; docs/ROADMAP.md, "Multiplayer").
#ifndef E2150_TURNTRANSPORT_H
#define E2150_TURNTRANSPORT_H

#include <windows.h>

// A line of chat
struct ChatText {
    DWORD size;
    DWORD flags;
    const WCHAR *text;
};

// The session, whose layout is DirectPlay's (IDirectPlay4's slots, those used
// by their names). The port gives one of its own.
class TurnTransport {
public:
    virtual LONG QueryInterface(const GUID &id, void **out) = 0;
    virtual DWORD AddRef() = 0;
    virtual DWORD Release() = 0;
    virtual LONG slot_3() = 0;
    virtual LONG slot_4() = 0;
    virtual LONG slot_5() = 0;
    virtual LONG slot_6() = 0;
    virtual LONG slot_7() = 0;
    virtual LONG slot_8() = 0;
    virtual LONG DestroyPlayer(DWORD id) = 0;
    virtual LONG slot_10() = 0;
    virtual LONG slot_11() = 0;
    virtual LONG slot_12() = 0;
    virtual LONG slot_13() = 0;
    virtual LONG slot_14() = 0;
    virtual LONG slot_15() = 0;
    virtual LONG slot_16() = 0;
    virtual LONG slot_17() = 0;
    virtual LONG slot_18() = 0;
    virtual LONG slot_19() = 0;
    virtual LONG GetPlayerData(DWORD id, BYTE *data, DWORD *size, DWORD flags) = 0;
    virtual LONG slot_21() = 0;
    virtual LONG slot_22() = 0;
    virtual LONG slot_23() = 0;
    virtual LONG slot_24() = 0;
    virtual LONG Receive(DWORD *from, DWORD *to, DWORD flags, BYTE *data, DWORD *size) = 0;
    virtual LONG Send(DWORD from, DWORD to, DWORD flags, const BYTE *data, DWORD size) = 0;
    virtual LONG slot_27() = 0;
    virtual LONG slot_28() = 0;
    virtual LONG slot_29() = 0;
    virtual LONG slot_30() = 0;
    virtual LONG slot_31() = 0;
    virtual LONG slot_32() = 0;
    virtual LONG slot_33() = 0;
    virtual LONG slot_34() = 0;
    virtual LONG slot_35() = 0;
    virtual LONG slot_36() = 0;
    virtual LONG slot_37() = 0;
    virtual LONG slot_38() = 0;
    virtual LONG slot_39() = 0;
    virtual LONG SendChatMessage(DWORD from, DWORD to, DWORD flags, ChatText *chat) = 0;
    virtual LONG slot_41() = 0;
    virtual LONG slot_42() = 0;
    virtual LONG slot_43() = 0;
    virtual LONG slot_44() = 0;
    virtual LONG slot_45() = 0;
    virtual LONG GetPlayerFlags(DWORD id, DWORD *flags) = 0;
    virtual LONG slot_47() = 0;
    virtual LONG slot_48() = 0;
    virtual LONG SendEx(DWORD from, DWORD to, DWORD flags, const BYTE *data, DWORD size,
                        DWORD priority, DWORD timeout, int *context, int *number) = 0;
    virtual LONG GetMessageQueue(DWORD from, DWORD to, DWORD flags, int *count,
                                 DWORD *bytes) = 0;
    virtual LONG CancelMessage(int number, DWORD flags) = 0;
};
extern "C" TurnTransport *g_turn_transport;

#endif
