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
    virtual LONG __stdcall QueryInterface(const GUID &id, void **out) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
    virtual LONG __stdcall slot_3() = 0;
    virtual LONG __stdcall slot_4() = 0;
    virtual LONG __stdcall slot_5() = 0;
    virtual LONG __stdcall slot_6() = 0;
    virtual LONG __stdcall slot_7() = 0;
    virtual LONG __stdcall slot_8() = 0;
    virtual LONG __stdcall DestroyPlayer(DWORD id) = 0;
    virtual LONG __stdcall slot_10() = 0;
    virtual LONG __stdcall slot_11() = 0;
    virtual LONG __stdcall slot_12() = 0;
    virtual LONG __stdcall slot_13() = 0;
    virtual LONG __stdcall slot_14() = 0;
    virtual LONG __stdcall slot_15() = 0;
    virtual LONG __stdcall slot_16() = 0;
    virtual LONG __stdcall slot_17() = 0;
    virtual LONG __stdcall slot_18() = 0;
    virtual LONG __stdcall slot_19() = 0;
    virtual LONG __stdcall GetPlayerData(DWORD id, BYTE *data, DWORD *size, DWORD flags) = 0;
    virtual LONG __stdcall slot_21() = 0;
    virtual LONG __stdcall slot_22() = 0;
    virtual LONG __stdcall slot_23() = 0;
    virtual LONG __stdcall slot_24() = 0;
    virtual LONG __stdcall Receive(DWORD *from, DWORD *to, DWORD flags, BYTE *data, DWORD *size) = 0;
    virtual LONG __stdcall Send(DWORD from, DWORD to, DWORD flags, const BYTE *data, DWORD size) = 0;
    virtual LONG __stdcall slot_27() = 0;
    virtual LONG __stdcall slot_28() = 0;
    virtual LONG __stdcall slot_29() = 0;
    virtual LONG __stdcall slot_30() = 0;
    virtual LONG __stdcall slot_31() = 0;
    virtual LONG __stdcall slot_32() = 0;
    virtual LONG __stdcall slot_33() = 0;
    virtual LONG __stdcall slot_34() = 0;
    virtual LONG __stdcall slot_35() = 0;
    virtual LONG __stdcall slot_36() = 0;
    virtual LONG __stdcall slot_37() = 0;
    virtual LONG __stdcall slot_38() = 0;
    virtual LONG __stdcall slot_39() = 0;
    virtual LONG __stdcall SendChatMessage(DWORD from, DWORD to, DWORD flags, ChatText *chat) = 0;
    virtual LONG __stdcall slot_41() = 0;
    virtual LONG __stdcall slot_42() = 0;
    virtual LONG __stdcall slot_43() = 0;
    virtual LONG __stdcall slot_44() = 0;
    virtual LONG __stdcall slot_45() = 0;
    virtual LONG __stdcall GetPlayerFlags(DWORD id, DWORD *flags) = 0;
    virtual LONG __stdcall slot_47() = 0;
    virtual LONG __stdcall slot_48() = 0;
    virtual LONG __stdcall SendEx(DWORD from, DWORD to, DWORD flags, const BYTE *data, DWORD size,
                                  DWORD priority, DWORD timeout, int *context, int *number) = 0;
    virtual LONG __stdcall GetMessageQueue(DWORD from, DWORD to, DWORD flags, int *count,
                                           DWORD *bytes) = 0;
    virtual LONG __stdcall CancelMessage(int number, DWORD flags) = 0;
};
extern "C" TurnTransport *g_turn_transport;

#endif
