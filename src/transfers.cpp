// The files sent from machine to machine: maps and archives that a player
// lacks. A part goes with the turns' messages (PART_FILE, docs/NETPLAY.md);
// the next follows once the connection says that the last has gone. One
// machine is sent one file at a time.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "scripttypes.h"
#include "turnlink.h"
#include "setsize.h"
#include "index.h"
#include "port.h"

extern "C" Class_0068fbf0 DAT_00a3e9e8;     // the machines
extern "C" DWORD DAT_00a3ea14;              // this one
extern "C" int DAT_00a3e780;                // a part's most bytes
extern "C" DWORD DAT_00a3e7a8;              // how long one may take, in milliseconds
extern "C" unsigned __int64 DAT_00a3e7a0;   // and how long none may go, for the transfer to end
extern "C" HINSTANCE DAT_00a6a104;          // the texts' module
extern "C" const char DAT_00753ae4[];       // the temporary files' names begin so

enum { PART_FILE = -3 };
// A part of a file as it's sent
struct FilePart {
    int field_0;                    // the size, this counted
    int field_4;                    // PART_FILE
    int field_8;                    // the transfer's number
    int field_c;                    // the parts before it
    int field_10;                   // and with it, -1 with the last
};

__forceinline Class_0073cd94 *Class_0073cd94::construct()
{
    FUN_006ffc90();
    field_8.field_0 = 0;
    field_8.init();
    field_c.field_0 = 0;
    field_c.init();
    field_20 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0073cd94 *Class_0073cd94::FUN_00697220(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_20)
        field_20->FUN_006f71f0(1);
    field_20 = 0;
    field_c.destroy();
    field_8.destroy();
    FUN_006ffcd0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

__forceinline void destruct_elements(HeldObject<Class_0073cd94> *elements, int count)
{
    destroy_held(elements, count);
}
void TransferArray::FUN_0063b4f0(int size, int grow, int release)
{
    array_set_size((HeldObjects<Class_0073cd94, Class_0073cd94> *)this, size, grow, release);
}

class Class_0073cd00 { public: static const Vftable vftable; };
TransferArray *TransferArray::FUN_006a0570(unsigned flags)
{
    set_vftable(this, &Class_0073cd00::vftable);
    if (field_4) {
        for (int count = field_8, i = 0; count; count--, i++)
            if (field_4[i])
                field_4[i]->less();
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

static __forceinline Class_0073cd94 *new_transfer()
{
    Class_0073cd94 *file = (Class_0073cd94 *)FUN_006f32e0(sizeof(Class_0073cd94));
    return file ? file->construct() : 0;
}

// MFC's Add
static __forceinline void add_transfer(Class_0073cd94 *file)
{
    int index = DAT_00a3e788.field_8;
    if (index >= DAT_00a3e788.field_8)
        DAT_00a3e788.FUN_0063b4f0(index + 1, -1, 1);
    Class_0073cd94 **slot = &DAT_00a3e788.field_4[index];
    Class_0073cd94 *old = *slot;
    *slot = file;
    file->more();
    if (old)
        old->less();
}

extern "C" int __stdcall FUN_006970f0(Class_0073d08c *file, int player);

// A file, by its id, sent to a player, by its index: the transfer's number
extern "C" int __stdcall FUN_00697020(const GUID *id, int player)
{
    Type_006fe590 name;
    Type_006fe590 path;
    int made = 0;                   // which of the two there are
    Class_0073d08c *file = (Class_0073d08c *)FUN_006f32e0(SIZE_OF(Class_0073d08c, 0x38));
    if (file) {
        DAT_00759f58.FUN_006f7a70(&name, id);
        made = 3;
        file = file->FUN_006f4bf0(FUN_006f5fb0(&path, name.field_0->field_c)->field_0->field_c,
                                  MODE_READ, 0, -1);
    }
    if (made & 2)
        path.destroy();
    if (made & 1)
        name.destroy();
    if (!file)
        return -1;
    return FUN_006970f0(file, player);
}

// The same with the file open; player 0 is the host, less all
extern "C" int __stdcall FUN_006970f0(Class_0073d08c *file, int player)
{
    Class_0073cd94 *transfer = new_transfer();
    transfer->field_20 = file;
    transfer->field_28 = player < 0 ? 0 : player == 0 ? 1 : DAT_00a3e9e8.field_4[player].field_0;
    transfer->field_1c = 0;
    transfer->field_24 = -1;
    transfer->field_18 = 1;
    for (int i = DAT_00a3e788.field_8 - 1; i >= 0; i--) {
        if (DAT_00a3e788.field_4[i]->field_1c != -1) {
            transfer->field_18 = DAT_00a3e788.field_4[i]->field_18 + 1;
            break;
        }
    }
    add_transfer(transfer);
    int number = transfer->field_18;
    transfer->less();
    return number;
}

// One that was asked for begins: all that can go on do
extern "C" int __stdcall FUN_006972a0(int number)
{
    int i;
    for (i = 0; i < DAT_00a3e788.field_8; i++)
        if (DAT_00a3e788.field_4[i]->field_18 == number && DAT_00a3e788.field_4[i]->field_1c == 0)
            break;
    DAT_00a3e788.field_4[i]->field_24 = 0;
    while (Class_0073cd94 *file = FUN_006973a0()) {
        if (FUN_006976e0(file) <= 0) {
            FUN_00640f10(file->field_18, DAT_00a3ea14, 0);
            for (i = 0; i < DAT_00a3e788.field_8; i++) {
                if (DAT_00a3e788.field_4[i] == file) {
                    if (i < DAT_00a3e788.field_8)
                        remove_file(i);
                    break;
                }
            }
        }
    }
    return 1;
}

// A bit for a machine, by its index; all for none
static __forceinline WORD machine_bit(DWORD id)
{
    if (id == 0)
        return 0xffff;
    BYTE index = 0xff;
    for (int i = 0; i < DAT_00a3e9e8.field_8; i++) {
        if (DAT_00a3e9e8.field_4[i].field_0 == id) {
            index = (BYTE)i;
            break;
        }
    }
    return (WORD)(1 << (index & 0x1f));
}

extern "C" Class_0073cd94 *__stdcall FUN_006973a0()
{
    WORD busy = 0;
    int i;
    for (i = 0; i < DAT_00a3e788.field_8; i++) {
        Class_0073cd94 *file = DAT_00a3e788.field_4[i];
        if (file->field_1c != 0 && file->field_1c != -1)
            busy |= machine_bit(file->field_28);
    }
    for (i = DAT_00a3e9e8.field_8; i < 16; i++)
        busy |= 1 << i;
    if (busy == 0xffff)
        return 0;
    for (i = 0; i < DAT_00a3e788.field_8; i++) {
        Class_0073cd94 *file = DAT_00a3e788.field_4[i];
        if (file->field_1c == 0 && file->field_24 == 0 && !(machine_bit(file->field_28) & busy))
            return file;
    }
    return 0;
}

// A file from another player awaited under a transfer's number, by a name or 0
extern "C" int __stdcall FUN_006974e0(int number, int machine, const char *name)
{
    char directory[MAX_PATH];
    char path[MAX_PATH];
    GetTempPathA(MAX_PATH, directory);
    GetTempFileNameA(directory, DAT_00753ae4, 0, path);
    Class_0073cd94 *transfer = new_transfer();
    if (!name)
        name = DAT_00759e7c;
    transfer->field_8.assign(name);
    transfer->field_c.assign(path);
    Class_0073d08c *file = (Class_0073d08c *)FUN_006f32e0(SIZE_OF(Class_0073d08c, 0x38));
    transfer->field_20 = file ? file->FUN_006f4bf0(path, MODE_WRITE, 0, -1) : 0;
    transfer->field_28 = machine;
    transfer->field_1c = -1;
    transfer->field_18 = number;
    transfer->field_24 = 0;
    add_transfer(transfer);
    transfer->less();
    return 1;
}

extern "C" int __stdcall FUN_006976e0(Class_0073cd94 *file)
{
    if (file->field_24 == -1)
        return 0;
    int size = 0;
    BYTE *bytes = 0;
    Class_0073d0a0 memory;
    memory.FUN_006f5250(&bytes, &size, MODE_WRITE, -1, 0);
    char c;
    while (file->field_20 && file->field_20->good() && memory.good() && size <= DAT_00a3e780
           && file->field_20->FUN_006f4190(&c)->good())
        memory.FUN_006f4910(c);
    if (file->field_20
        && (file->field_20->good() || file->field_20->field_8 & STATUS_END)) {
        memory.FUN_006f53a0();
        FilePart *part = (FilePart *)FUN_006f32e0(size + sizeof(FilePart));
        part->field_0 = size + sizeof(FilePart);
        part->field_4 = PART_FILE;
        part->field_8 = file->field_18;
        part->field_c = file->field_24;
        part->field_10 = file->field_20->good() ? ++file->field_24 : (file->field_24 = -1);
        memcpy(part + 1, bytes, size);
        if (DAT_00a3ea00->SendEx(DAT_00a3ea14, file->field_28, 0x201, (const BYTE *)part,
                                 size + sizeof(FilePart), 0, DAT_00a3e7a8, 0, &file->field_1c)
            == (LONG)0x8000000a) {              // on its way
            if (part->field_10 == -1)
                file->field_20->FUN_006f3da0();
            FUN_0071e2bc(part);
            file->field_10 = time_now();
            memory.FUN_006f52f0();
            return 1;
        }
        FUN_0071e2bc(part);
    }
    memory.FUN_006f52f0();
    return -1;
}

// A part put in the file; with the last, that is put where it belongs and
// given to the index. 0 if it isn't good
extern "C" int __stdcall FUN_006978a0(Class_0073cd94 *file, const BYTE *part, int size)
{
    size -= 8;
    BYTE *bytes = (BYTE *)part + 8;
    Class_0073d0a0 memory;
    memory.FUN_006f5250(&bytes, &size, MODE_READ, -1, 0);
    char c;
    while (memory.good() && file->field_20->good() && memory.FUN_006f4190(&c)->good())
        file->field_20->FUN_006f4910(c);
    if (!file->field_20->good() || !(memory.field_8 & STATUS_END)) {
        memory.FUN_006f52f0();
        return 0;
    }
    file->field_24 = ((const int *)part)[1];
    if (file->field_24 == -1) {
        file->field_20->FUN_006f3da0();
        if (file->field_8.field_0->field_8 == 0) {
            // A new name of its own
            char text[255];
            char other[255];
            unsigned length = LoadStringA(DAT_00a6a104, 0x1e00, text, 255);
            Type_006fe590 directory;
            directory.make(text, length);
            length = LoadStringA(DAT_00a6a104, 0x1e01, other, 255);
            Type_006fe590 pattern;
            pattern.make(other, length);
            Type_006fe590 path;
            FUN_0051b160(&path, directory.field_0->field_c, pattern.field_0->field_c);
            pattern.destroy();
            directory.destroy();
            Type_006fe590 name;
            DAT_00759f58.FUN_006fd3c0(&name, path.field_0->field_c);
            file->field_8.ref(&name);
            name.destroy();
            path.destroy();
        }
        Type_006fe590 root;
        Type_006fe590 full;
        root.copy(&DAT_00759f58.field_60);
        FUN_006f5120(FUN_006ff5c0(&full, &root, &file->field_8)->field_0->field_c);
        full.destroy();
        root.destroy();
        root.copy(&DAT_00759f58.field_60);
        bool failed = !CopyFileA(file->field_c.field_0->field_c,
                                 FUN_006ff5c0(&full, &root, &file->field_8)->field_0->field_c, 0);
        full.destroy();
        root.destroy();
        if (failed) {
            file->field_24 = 0;
            memory.FUN_006f52f0();
            return 0;
        }
        DeleteFileA(file->field_c.field_0->field_c);
        root.copy(&DAT_00759f58.field_60);
        DAT_00759f58.FUN_006f8570(root.field_0->field_c, file->field_8.field_0->field_c);
        root.release();
    }
    memory.FUN_006f52f0();
    return 1;
}

extern "C" int __stdcall FUN_00697ce0(int number, int machine);

// Those that haven't gone on for too long given up; whether any was
extern "C" int __stdcall FUN_00697c20()
{
    int any = 0;
    for (int i = DAT_00a3e788.field_8 - 1; i >= 0; i--) {
        if (DAT_00a3e788.field_4[i]->field_1c != 0 && DAT_00a3e788.field_4[i]->field_1c != -1
            && time_now() - DAT_00a3e788.field_4[i]->field_10 > DAT_00a3e7a0) {
            FUN_00640f10(DAT_00a3e788.field_4[i]->field_18, DAT_00a3ea14, 0);
            any |= FUN_00697ce0(DAT_00a3e788.field_4[i]->field_18, DAT_00a3ea14);
        }
    }
    return any;
}

// A transfer from this machine, or from another, given up; whether there was one
extern "C" int __stdcall FUN_00697ce0(int number, int machine)
{
    int i;
    for (i = DAT_00a3e788.field_8 - 1; i >= 0; i--)
        if (DAT_00a3e788.field_4[i]->field_18 == number
            && (machine == (int)DAT_00a3ea14 ? DAT_00a3e788.field_4[i]->field_1c != -1
                                             : DAT_00a3e788.field_4[i]->field_1c == -1))
            break;
    if (i < 0)
        return 0;
    int sent = DAT_00a3e788.field_4[i]->field_1c;
    if (sent != 0 && sent != -1)
        DAT_00a3ea00->CancelMessage(sent, 0);
    if (i < DAT_00a3e788.field_8)
        remove_file(i);
    return 1;
}
