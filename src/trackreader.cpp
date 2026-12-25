// What the reader of compressed tracks holds its things in. The reader is
// over DirectShow, which isn't decompiled.
#include <windows.h>
#include <string.h>
#include "string.h"

struct OwnedBlock {                     // some memory
    void set(BYTE *block);              // another in its place
    BYTE *at(int offset);

    BYTE *field_0;
};

struct HeldHandle {                     // a handle
    int is(HANDLE other);
    void set(HANDLE other);

    HANDLE field_0;
};

struct HeldInterface {                  // an interface
    IUnknown *ask_for(const IID &wanted);       // another of its interfaces, or 0

    IUnknown *field_0;
};

// Something of 21 words cleared
struct LSType_006861d0 {
    int field_0[21];
};

void OwnedBlock::set(BYTE *block)
{
    if (field_0) {
        deallocate(field_0);
        field_0 = block;
    } else {
        field_0 = block;
    }
}

BYTE *OwnedBlock::at(int offset)
{
    return field_0 + offset;
}

int HeldHandle::is(HANDLE other)
{
    return field_0 == other;
}

void HeldHandle::set(HANDLE other)
{
    field_0 = other;
}

IUnknown *HeldInterface::ask_for(const IID &wanted)
{
    IUnknown *found = 0;
    field_0->QueryInterface(wanted, (void **)&found);
    return found;
}

extern "C" void __stdcall clear_track_state(LSType_006861d0 *cleared)
{
    memset(cleared, 0, sizeof *cleared);
}
