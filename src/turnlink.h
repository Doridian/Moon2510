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
#include "turntransport.h"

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
