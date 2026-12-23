// What the turns of a network game (src/turns.h) and the files sent beside
// them ask of the machines' connection: DirectPlay's interface in the
// original, a connector of ours in the port (docs/NETPLAY.md, "The seam").
#ifndef E2150_TURNLINK_H
#define E2150_TURNLINK_H

#include <windows.h>
#include <string.h>
#include "counted.h"
#include "string.h"
#include "stream.h"

struct ChatText {
    DWORD size;
    DWORD flags;
    const WCHAR *text;
};

// DirectPlay's interface, by the slots used (docs/ROADMAP.md, "Multiplayer")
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
    virtual LONG __stdcall slot_46() = 0;
    virtual LONG __stdcall slot_47() = 0;
    virtual LONG __stdcall slot_48() = 0;
    virtual LONG __stdcall SendEx(DWORD from, DWORD to, DWORD flags, const BYTE *data, DWORD size,
                                  DWORD priority, DWORD timeout, int *context, int *number) = 0;
    virtual LONG __stdcall GetMessageQueue(DWORD from, DWORD to, DWORD flags, int *count,
                                           DWORD *bytes) = 0;
    virtual LONG __stdcall CancelMessage(int number, DWORD flags) = 0;
};
extern "C" TurnTransport *DAT_00a3ea00;
#define TRANSPORT_NO_MESSAGES ((LONG)0x887700be)
#define TRANSPORT_TOO_SMALL ((LONG)0x8877001e)      // the buffer: the size is set

// A file sent among the machines (0x30 bytes, counted): there's one of these
// at each end
class Class_0073cd94 : public Class_0073d168 {
public:
    static const Vftable vftable;

    Class_0073cd94 *FUN_00697220(unsigned flags);   // slot 0, the deleting destructor
    __forceinline Class_0073cd94 *construct();

    Type_006fe590 field_8;          // where it's to go, when it's received,
    Type_006fe590 field_c;          // and where it's written until it's all there
    unsigned __int64 field_10;      // when it last went on
    int field_18;                   // its number
    int field_1c;                   // the message on its way, 0 for none, -1 when it's received
    Class_0073d08c *field_20;       // the file, open
    int field_24;                   // the parts so far, -1 when it's done (or, sent, not begun)
    DWORD field_28;                 // the machine
    int field_2c;
};

// Those there are, MFC's CArray of them
struct TransferArray {
    void FUN_0063b4f0(int size, int grow, int release);     // SetSize
    TransferArray *FUN_006a0570(unsigned flags);            // the deleting destructor

    const Vftable *field_0;
    Class_0073cd94 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
extern "C" TransferArray DAT_00a3e788;

// The next file to go on with, or 0; its next part sent: 0 nothing more, 1 sent, less when it failed
extern "C" Class_0073cd94 *__stdcall FUN_006973a0();
extern "C" int __stdcall FUN_006976e0(Class_0073cd94 *file);
// A part of one received; and one told of as over, whether it's all there
extern "C" int __stdcall FUN_006978a0(Class_0073cd94 *file, const BYTE *part, int size);
extern "C" int __stdcall FUN_00640f10(int number, DWORD machine, int done);

static __forceinline unsigned __int64 time_now()
{
    SYSTEMTIME time;
    unsigned __int64 now;
    GetSystemTime(&time);
    SystemTimeToFileTime(&time, (FILETIME *)&now);
    return now;
}

static __forceinline void remove_file(int index)
{
    int moved = DAT_00a3e788.field_8 - (index + 1);
    if (DAT_00a3e788.field_4[index])
        DAT_00a3e788.field_4[index]->less();
    if (moved)
        memcpy(&DAT_00a3e788.field_4[index], &DAT_00a3e788.field_4[index + 1],
               moved * sizeof(Class_0073cd94 *));
    DAT_00a3e788.field_8--;
}

#endif
