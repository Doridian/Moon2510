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
class FileSending : public Counted {
public:
    static const Vftable vftable;

    FileSending *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    __forceinline FileSending *construct();

    ByteText path;                  // where it's to go, when it's received,
    ByteText temporary_path;        // and where it's written until it's all there
    unsigned __int64 last_progress_time;  // when it last went on
    int number;                     // the transfer's, the same at both ends
    int message_on_way;             // the message on its way, 0 for none, -1 when it's received
    FileStream *file;               // open for reading or writing
    int parts_done;                 // the parts so far, -1 when it's done (or, sent, not begun)
    DWORD machine;                  // the other end's, by DirectPlay's number
    int field_2c;                   // nothing seen uses it
};

// Those there are, MFC's CArray of them
struct TransferArray {
    void set_size(int size, int grow, int release);         // SetSize
    TransferArray *deleting_destructor(unsigned flags);     // the deleting destructor

    const Vftable *field_0;
    FileSending **elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" TransferArray g_transfers;

// The next file to go on with, or 0; its next part sent: 0 nothing more, 1 sent, less
// when it failed (all src/transfers.cpp)
extern "C" FileSending *__stdcall next_transfer_to_send();
extern "C" int __stdcall send_next_file_part(FileSending *file);
// A part of one received; and one told of as over, whether it's all there
extern "C" int __stdcall take_file_part(FileSending *file, const BYTE *part, int size);
extern "C" int __stdcall tell_transfer_progress(int number, DWORD machine, int done);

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
    int moved = g_transfers.count - (index + 1);
    if (g_transfers.elements[index])
        g_transfers.elements[index]->less();
    if (moved)
        memcpy(&g_transfers.elements[index], &g_transfers.elements[index + 1],
               moved * sizeof(FileSending *));
    g_transfers.count--;
}

#endif
