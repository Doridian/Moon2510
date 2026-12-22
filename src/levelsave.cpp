// A level read, written and destroyed (Class_0073a940): what isn't in its
// grid.
#include <windows.h>
#include "player.h"
#include "mission.h"
#include "names.h"
#include "position.h"
#include "serial.h"
#include "resize.h"
#include "region.h"
#include "levels.h"
#include "lists.h"
#include "mapview.h"

// The loading window's bar moved on by a step (src/playersave.cpp)
extern "C" void __stdcall FUN_0046a0d0(int step);

// An object that's part of another read or written through its vtable; what
// fails makes the stream fail
template <class T>
static __forceinline void read_part(Class_0073d078 *stream, T &part)
{
    if (!part.FUN_006ffb90(stream))
        stream->field_8 = STATUS_MISUSE;
}

template <class T>
static __forceinline void write_part(Class_0073d078 *stream, T &part)
{
    if (!part.FUN_006ffbb0(stream))
        stream->field_8 = STATUS_MISUSE;
}

// A text written: its length, then its characters
static __forceinline void write_name(Class_0073d078 *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

int Class_0073a940::FUN_0055d340(Class_0073d078 *stream)
{
    Type_006ffa90 *edges = (Type_006ffa90 *)&field_8;
    if (!edges->FUN_006ffa90(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_48.ReadMisHeader(stream, 0x7000000))
        return 0;
    Type_006fe590 name;
    name.init();
    FUN_006ff0e0(stream, &name);
    {
        Type_006fe590 file;
        field_48.field_4 = file_id(FUN_00462c40(&file, 0x1301, DAT_00759e7c,
                                                name.field_0->field_c)->field_0->field_c, false);
        file.release();
    }
    if (!FUN_0055d9a0(stream, name.field_0->field_c)) {
        name.release();
        return 0;
    }
    int left = field_8.left, top = field_8.top;
    int width = edges->right - edges->left, height = edges->bottom - edges->top;
    for (int y = top >> 2; y < (height + top) >> 2; y++) {
        for (int x = left >> 2; x < (width + left) >> 2; x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            BYTE there;
            read_value(stream, there);
            if (there) {
                Class_00733c70 *made = (Class_00733c70 *)FUN_006f32e0(sizeof(Class_00733c70));
                cell = made ? made->FUN_0056cbb0() : 0;
                cell->FUN_004159c0(stream);
            }
            FUN_0046a0d0(4);
        }
    }
    if (!FUN_0055dc00(stream)) {
        name.release();
        return 0;
    }
    name.release();
    return 1;
}

int Class_0073a940::FUN_0055dde0(Class_0073d078 *stream)
{
    Type_006fe590 name;
    DAT_00759f58.FUN_006f7a70(&name, &field_48.field_4);
    // The path and the extension taken off
    {
        Type_006fe590 part;
        int length = name.field_0->field_8;
        name.ref(name.FUN_006ff4c0(&part, length - name.FUN_006ff580('\\', -1) - 1));
        part.release();
    }
    {
        Type_006fe590 part;
        name.ref(name.FUN_006ff440(&part, name.FUN_006ff580('.', -1)));
        part.release();
    }
    Type_006ffa90 *edges = (Type_006ffa90 *)&field_8;
    if (!edges->FUN_006ffaf0(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_48.WriteMisHeader(stream, 0x7000000)) {
        name.release();
        return 0;
    }
    write_name(stream, name.field_0->field_c);
    if (!FUN_0055e070(stream, name.field_0->field_c)) {
        name.release();
        return 0;
    }
    int left = field_8.left, top = field_8.top;
    int width = edges->right - edges->left, height = edges->bottom - edges->top;
    for (int y = top >> 2; y < (height + top) >> 2; y++) {
        for (int x = left >> 2; x < (width + left) >> 2; x++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            BYTE there = *cell != 0;
            write_value(stream, there);
            if (*cell)
                (*cell)->FUN_00474150(stream);
        }
    }
    if (!FUN_0055e520(stream)) {
        name.release();
        return 0;
    }
    name.release();
    return 1;
}

int Class_0073a940::FUN_0055dc00(Class_0073d078 *stream)
{
    FUN_006ff0e0(stream, &field_18);
    LS_00716a40(stream, &field_1c);
    if (field_20)
        field_20->FUN_0046c620();
    field_20 = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_20);
    read_value(stream, field_24);
    read_value(stream, field_28);
    read_value(stream, field_2c);
    read_value(stream, field_30);
    read_value(stream, field_34);
    read_value(stream, field_38);
    read_value(stream, field_3c);
    read_value(stream, field_40);
    read_value(stream, field_44);
    read_value(stream, field_ec);
    read_value(stream, field_f0);
    read_value(stream, field_f4);
    read_value(stream, field_f8);
    read_value(stream, field_fc);
    read_value(stream, field_100);
    read_value(stream, field_104);
    read_part(stream, (Class_0073d138 &)field_108);
    read_part(stream, (Class_0073d138 &)field_178);
    read_part(stream, (Class_0073d138 &)field_194);
    read_part(stream, (Class_0073d138 &)field_1a8);
    read_value(stream, field_1bc);
    read_value(stream, field_1c0);
    return 1;
}

int Class_0073a940::FUN_0055e520(Class_0073d078 *stream)
{
    write_text(stream, field_18.field_0->field_c);
    write_length_text(stream, field_1c.field_0->field_c);
    stream->FUN_006ef0b0((Class_0073d150 *)field_20);
    write_value(stream, field_24);
    write_value(stream, field_28);
    write_value(stream, field_2c);
    write_value(stream, field_30);
    write_value(stream, field_34);
    write_value(stream, field_38);
    write_value(stream, field_3c);
    write_value(stream, field_40);
    write_value(stream, field_44);
    write_value(stream, field_ec);
    write_value(stream, field_f0);
    write_value(stream, field_f4);
    write_value(stream, field_f8);
    write_value(stream, field_fc);
    write_value(stream, field_100);
    write_value(stream, field_104);
    write_part(stream, (Class_0073d138 &)field_108);
    write_part(stream, (Class_0073d138 &)field_178);
    write_part(stream, (Class_0073d138 &)field_194);
    write_part(stream, (Class_0073d138 &)field_1a8);
    write_value(stream, field_1bc);
    write_value(stream, field_1c0);
    return 1;
}

// By tile, y first: bit 19 where a tunnel is dug; the tunnels' height, 0x200
// more where there's none; and the regions by kind (src/tiles.cpp)
extern "C" DWORD DAT_008dc8a0[256][256];
extern "C" WORD DAT_0097c8b8[256][256];
extern "C" BYTE DAT_0089c8a0[2][2][256][256];

// A tile of the map view drawn again (src/player.cpp)
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);

// The grid emptied: its objects, the regions its ways are found through,
// and what is kept by tile
void Class_0073a940::FUN_0055cdb0()
{
    int x, y;
    for (y = field_8.top >> 2; y < field_8.bottom >> 2; y++) {
        for (x = field_8.left >> 2; x < field_8.right >> 2; x++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                Class_00730aec *object = (Class_00730aec *)(*cell)->field_4[i];
                if (object)
                    object->field_8++;
                if ((object->FUN_00404110() & 0x80000000) == 0x80000000)
                    object->field_4 &= ~1;
                else
                    object->FUN_004a7da0_s14();
                release(object);
            }
            if (*cell) {
                ((Class_0072bcd4 *)*cell)->FUN_0056cee0(0, -1, 1);
                if (*cell)
                    (*cell)->FUN_004d0e60(1);
                *cell = 0;
            }
        }
    }
    for (int layer = 0; layer < 2; layer++)
        for (x = field_8.left / 16; x <= (field_8.right - 1) / 16; x++)
            for (y = field_8.top / 16; y <= (field_8.bottom - 1) / 16; y++) {
                Class_00732c54 *regions = &DAT_0089a0a0[y + layer * 16][x];
                for (int i = 0; i < regions->field_8; i++) {
                    Class_0073a9c8 *region = regions->field_4[i].field_0;
                    for (int n = region->field_28.field_8 - 1; n >= 0; n--) {
                        Class_0073a9c8 *other = region->field_28.field_4[n].field_0;
                        int back = other->find(region);
                        if (back >= 0)
                            other->unlink(back);
                        region->unlink(n);
                    }
                    regions->field_4[i].field_0->field_10 &= 0x7f;
                }
                regions->FUN_0063b4f0(0, -1, 1);
            }
    for (y = field_8.top; y < field_8.bottom; y++)
        for (x = field_8.left; x < field_8.right; x++)
            if (DAT_008dc8a0[y][x] & 0x80000) {
                DAT_008dc8a0[y][x] &= ~0x80000;
                if (DAT_00767abc == DAT_009d08c4)
                    FUN_0056a730(1, x, y, 1);
                if (DAT_00767abc == DAT_009d08c4)
                    FUN_0056a730(1, x, y, 1);
                DAT_0097c8b8[y][x] += 0x200;
            }
    for (layer = 0; layer < 2; layer++)
        for (int j = 0; j < 2; j++)
            for (y = field_8.top; y < field_8.bottom; y++)
                memset(&DAT_0089c8a0[layer][j][y][field_8.left], 0, field_8.right - field_8.left);
}

// The deleting destructor: the grid emptied, then what the level holds from
// the last to the first
void Class_0073a940::LS_0055ee30()
{
    set_vftable(this, &vftable);
    Class_0073a940::FUN_0055cdb0();
    destruct_array(&field_1a8, &Class_0073a9a8::vftable, (Type_00404820 *)0);
    destruct_array(&field_194, &Class_0073a998::vftable, (Type_00568470 *)0);
    destruct_map(&field_178, &Class_0073a988::vftable, (Class_0073a978::Entry *)0);
    field_108.FUN_0056d950();
    field_48.field_0.release();
    // Cleared where the destructor does it, not dropped or put off
    *(Type_006fe590::Buffer *volatile *)&field_48.field_0.field_0 = 0;
    if (field_20)
        field_20->give_up();
    field_1c.release();
    field_1c.field_0 = 0;
    field_18.release();
    field_18.field_0 = 0;
    set_vftable(this, &Class_0072b394::vftable);
}

Class_0073a940 *Class_0073a940::FUN_0055bdd0(unsigned flags)
{
    LS_0055ee30();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
