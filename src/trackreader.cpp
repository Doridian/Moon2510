// What the reader of compressed tracks holds its things in. The reader is
// over DirectShow, which isn't decompiled.
#include <windows.h>
#include <string.h>
#include "string.h"

struct Type_00670fb0 {                  // some memory
    void FUN_00670fb0(BYTE *block);     // another in its place
    BYTE *LS_00686160(int offset);

    BYTE *field_0;
};

struct LSType_00686170 {                // a handle
    int LS_00686170(HANDLE other);
    void LS_00686190(HANDLE other);

    HANDLE field_0;
};

struct Type_00670fe0 {                  // an interface
    IUnknown *FUN_00670fe0(const IID &wanted);  // another of its interfaces, or 0

    IUnknown *field_0;
};

// Something of 21 words cleared
struct LSType_006861d0 {
    int field_0[21];
};

void Type_00670fb0::FUN_00670fb0(BYTE *block)
{
    if (field_0) {
        FUN_0071e2bc(field_0);
        field_0 = block;
    } else {
        field_0 = block;
    }
}

BYTE *Type_00670fb0::LS_00686160(int offset)
{
    return field_0 + offset;
}

int LSType_00686170::LS_00686170(HANDLE other)
{
    return field_0 == other;
}

void LSType_00686170::LS_00686190(HANDLE other)
{
    field_0 = other;
}

IUnknown *Type_00670fe0::FUN_00670fe0(const IID &wanted)
{
    IUnknown *found = 0;
    field_0->QueryInterface(wanted, (void **)&found);
    return found;
}

extern "C" void __stdcall LS_006861d0(LSType_006861d0 *cleared)
{
    memset(cleared, 0, sizeof *cleared);
}
