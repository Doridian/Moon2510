// The meshes, kept by their names: DAT_009dc510 finds each, let go of with
// its last reference; DAT_009dc4e0 holds the ones loaded in a level. Their
// base: its header, its slots' places; and a rotation turned.
#include <windows.h>
#include <math.h>
#include <string.h>
#include "address.h"
#include "renderer.h"
#include "widgets.h"
#include "looks.h"
#include "pages.h"
#include "meshtext.h"
#include "terrain.h"
#include "names.h"
#include "console.h"
#include "serial.h"

#pragma inline_depth(255)

// The meshes by name (0x1c bytes)
class Class_0073ae84 : public NameMap<Class_0073ae84, Class_0073ae94> {
public:
    Class_0073ae84 *FUN_005f0220(unsigned flags);   // slot 3: the deleting destructor
    void FUN_005f02b0(Entry *entry);    // MFC's FreeAssoc
    __forceinline Entry *new_entry() { return make_entry(); }

    // MFC's FreeAssoc, inline
    __forceinline void free_entry(Entry *entry)
    {
        FUN_006ffd10(&entry->field_8, 1);
        entry->field_0 = field_10;
        field_10 = entry;
        if (--field_c == 0)
            remove_all();
    }
    // MFC's RemoveKey
    __forceinline void remove(const char *name)
    {
        if (!field_4)
            return;
        Entry **previous = &field_4[FUN_006ffde0(name) % field_8];
        for (Entry *entry = *previous; entry; entry = entry->field_0) {
            if (FUN_006ffdb0(&entry->field_8, &name)) {
                *previous = entry->field_0;
                free_entry(entry);
                return;
            }
            previous = &entry->field_0;
        }
    }

    static const Vftable vftable;
};

extern "C" Class_0073ae84 DAT_009dc510;
extern "C" Meshes DAT_009dc4e0;         // those of this level, held till it ends
extern "C" BYTE DAT_009dc508;           // a bit for each of the statics let go of
extern "C" Class_0073ae70 *DAT_009dc4f8;    // the snow (src/meshdraw.cpp)
extern "C" Class_0073ae70 *DAT_009dc4fc;
extern "C" Class_0073ae70 *DAT_009dc500;
extern "C" Class_0073ae70 *DAT_009dc504;
extern "C" Class_0073ae70 *DAT_009dc50c;
extern "C" char DAT_009dc3d8[256];      // a text source's line

extern "C" int DAT_009dc4f4;            // whether the variables below were added
extern "C" int DAT_00750e44;            // snow,
extern "C" float DAT_00750e48;          // the lights' distance,
extern "C" float DAT_00750e4c;          // how bright they are,
extern "C" float DAT_00750e50;          // the spots,
extern "C" float DAT_00750e54;          // the omnis,
extern "C" float DAT_00750e58;          // the flares,
extern "C" int DAT_00750e5c;            // and whether a level's meshes are held
extern "C" const char DAT_00750e60[];   // their names
extern "C" const char DAT_00750e74[];
extern "C" const char DAT_00750e90[];
extern "C" const char DAT_00750ea4[];
extern "C" const char DAT_00750eb8[];
extern "C" const char DAT_00750ed0[];
extern "C" const char DAT_00750eec[];
extern "C" const char DAT_00750efc[];   // the textures' names
extern "C" const char DAT_00750f10[];
extern "C" const char DAT_00750f24[];
extern "C" const char DAT_00750f38[];
extern "C" const char DAT_00750f54[];
extern "C" const char DAT_00750f6c[];   // the mesh for those that aren't there
extern "C" const char DAT_00750fd8[];
extern "C" const char DAT_0074f5f4[];   // a tree's first line
extern "C" int DAT_009dc55c;            // whether the command below was added
extern "C" void __stdcall FUN_005f6f20();

// The console's commands, destroyed by a call
struct Registered : public Type_006f0090 {
    __forceinline ~Registered() { FUN_004630c0(); }
};

// --- a rotation turned -------------------------------------------------------

// The sine is rounded to a float, the cosine isn't; nor, in two of them, is
// the sine in the first product
template <class First>
static __forceinline void turn(float &a, float &b, double c, First &first, volatile float &s)
{
    double turned = c * a - s * b;
    b = first * a + c * b;
    a = turned;
}

#define TURNED(name, from, to, first)                                                        \
    void Type_00608380::name(float angle)                                                   \
    {                                                                                       \
        double c = cos(angle);                                                              \
        double whole = sin(angle);                                                          \
        volatile float s = whole;                                                           \
        turn(field_0[from][0], field_0[to][0], c, first, s);                                \
        turn(field_0[from][1], field_0[to][1], c, s, s);                                    \
        turn(field_0[from][2], field_0[to][2], c, s, s);                                    \
        turn(field_0[from][3], field_0[to][3], c, s, s);                                    \
    }

TURNED(FUN_005ede80, 2, 1, whole)
TURNED(FUN_005edf20, 0, 2, s)
TURNED(FUN_005edfc0, 1, 0, whole)

void Type_00608380::FUN_005ee050(const Type_00608380 *other)
{
    Type_00608380 made;
    const float (*o)[4] = other->field_0;
    float (*m)[4] = field_0;
    for (int i = 0; i < 3; i++) {
        made.field_0[i][0] = o[i][0] * m[0][0] + o[i][2] * m[2][0] + o[i][1] * m[1][0];
        made.field_0[i][1] = o[i][2] * m[2][1] + o[i][1] * m[1][1] + o[i][0] * m[0][1];
        made.field_0[i][2] = o[i][0] * m[0][2] + m[2][2] * o[i][2] + m[1][2] * o[i][1];
        made.field_0[i][3] = 0.0f;
    }
    made.field_0[3][0] = o[3][0] * m[0][0] + o[3][2] * m[2][0] + o[3][1] * m[1][0] + m[3][0];
    made.field_0[3][1] = o[3][2] * m[2][1] + o[3][1] * m[1][1] + o[3][0] * m[0][1] + m[3][1];
    made.field_0[3][2] = o[3][0] * m[0][2] + m[2][2] * o[3][2] + m[1][2] * o[3][1] + m[3][2];
    made.field_0[3][3] = 1.0f;
    *this = made;
}

// --- the statics -------------------------------------------------------------

#define TEXTURE_SLOT(made, destroyed, slot, bit)                                            \
    extern "C" void __cdecl destroyed()                                                     \
    {                                                                                       \
        if (DAT_009dc508 & bit)                                                             \
            return;                                                                         \
        DAT_009dc508 |= bit;                                                                \
        if (slot)                                                                           \
            slot->FUN_005ed2c0();                                                           \
    }                                                                                       \
    extern "C" void made()                                                                  \
    {                                                                                       \
        slot = 0;                                                                           \
        atexit(destroyed);                                                                  \
    }

TEXTURE_SLOT(FUN_005ee1c0, FUN_005ee1e0, DAT_009dc50c, 1)
TEXTURE_SLOT(FUN_005ee210, FUN_005ee230, DAT_009dc504, 2)
TEXTURE_SLOT(FUN_005ee260, FUN_005ee280, DAT_009dc500, 4)
TEXTURE_SLOT(FUN_005ee2b0, FUN_005ee2d0, DAT_009dc4fc, 8)
TEXTURE_SLOT(FUN_005ee300, FUN_005ee320, DAT_009dc4f8, 0x10)

extern "C" void FUN_005ee350()
{
    DAT_009dc4f4 = TRUE
        && Command().FUN_006f0090(DAT_00750eec, DAT_00750e44)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
        && Registered().FUN_006f0430(DAT_00750ed0, DAT_00750e48)
            ->FUN_006f1410(0.0f, 1.0f)->FUN_006f1480()
        && Registered().FUN_006f0430(DAT_00750eb8, DAT_00750e4c)
            ->FUN_006f1410(0.0f, 10.0f)->FUN_006f1480()
        && Registered().FUN_006f0430(DAT_00750ea4, DAT_00750e50)
            ->FUN_006f1410(0.0f, 1.0f)->FUN_006f1480()
        && Registered().FUN_006f0430(DAT_00750e90, DAT_00750e54)
            ->FUN_006f1410(0.0f, 10.0f)->FUN_006f1480()
        && Registered().FUN_006f0430(DAT_00750e74, DAT_00750e58)
            ->FUN_006f1410(0.0f, 1.0f)->FUN_006f1480()
        && Registered().FUN_006f0090(DAT_00750e60, DAT_00750e5c)
            ->FUN_006f1410(0, 1)->FUN_006f1480();
}

extern "C" void __cdecl FUN_005ee620()
{
    if (DAT_009dc508 & 0x20)
        return;
    DAT_009dc508 |= 0x20;
    set_vftable(&DAT_009dc510, &Class_0073ae84::vftable);
    DAT_009dc510.remove_all();
    set_vftable(&DAT_009dc510, &Class_0072b394::vftable);
}

extern "C" void FUN_005ee5e0()
{
    set_vftable(&DAT_009dc510, &Class_0073ae84::vftable);
    DAT_009dc510.field_4 = 0;
    DAT_009dc510.field_8 = 17;
    DAT_009dc510.field_c = 0;
    DAT_009dc510.field_10 = 0;
    DAT_009dc510.field_14 = 0;
    DAT_009dc510.field_18 = 10;
    atexit(FUN_005ee620);
}

// A reference given up: with the last, the name's taken out of the table
static __forceinline int give_up(Class_0073ae94 *mesh)
{
    int left = --mesh->field_4;
    if (left == 0) {
        DAT_009dc510.remove(mesh->field_8.field_0->field_c);
        mesh->FUN_005ee9a0(1);
        left = 0;
    }
    return left;
}

extern "C" void __cdecl FUN_005ee700()
{
    if (DAT_009dc508 & 0x40)
        return;
    DAT_009dc508 |= 0x40;
    set_vftable(&DAT_009dc4e0, &Class_00733ec0::vftable);
    if (DAT_009dc4e0.field_4) {
        Class_0073ae94 **mesh = DAT_009dc4e0.field_4;
        for (int count = DAT_009dc4e0.field_8; count; count--, mesh++)
            if (*mesh)
                give_up(*mesh);
        FUN_0071e2bc(DAT_009dc4e0.field_4);
        DAT_009dc4e0.field_4 = 0;
    }
    set_vftable(&DAT_009dc4e0, &Class_0072b394::vftable);
}

extern "C" void FUN_005ee6d0()
{
    DAT_009dc4e0.construct();
    atexit(FUN_005ee700);
}

extern "C" void FUN_005f0350()
{
    DAT_009dc55c = Command().FUN_006f0600(DAT_00750fd8, FUN_005f6f20)->FUN_006f1480();
}

// --- the textures the lights and the snow are drawn with ----------------------

extern "C" int FUN_005eea20()
{
    set_texture(DAT_009dc50c, FUN_005ece90(DAT_00750f54));
    set_texture(DAT_009dc504, FUN_005ece90(DAT_00750f38));
    set_texture(DAT_009dc500, FUN_005ece90(DAT_00750f24));
    set_texture(DAT_009dc4fc, FUN_005ece90(DAT_00750f10));
    set_texture(DAT_009dc4f8, FUN_005ece90(DAT_00750efc));
    for (int i = 0; i < DAT_009dc504->field_1c.field_8; i++)
        DAT_009dc504->field_1c.field_4[i].field_4 |= 0x40;
    if (!DAT_009dc50c || !DAT_009dc504 || !DAT_009dc500 || !DAT_009dc4fc || !DAT_009dc4f8)
        return 0;
    return 1;
}

extern "C" void FUN_005eeb40()
{
    set_texture(DAT_009dc50c, 0);
    set_texture(DAT_009dc504, 0);
    set_texture(DAT_009dc500, 0);
    set_texture(DAT_009dc4fc, 0);
    set_texture(DAT_009dc4f8, 0);
}

// --- the base ----------------------------------------------------------------

Class_0073ae94 *Class_0073ae94::FUN_005ee8b0()
{
    set_vftable(this, &Class_0072b394::vftable);
    field_8.field_0 = 0;
    field_8.init();
    int i;
    for (i = 0; i < 49; i++) {
        field_1e0[i].field_0[0] = 0;
        field_1e0[i].field_0[1] = 0;
        field_1e0[i].field_0[2] = 0;
    }
    field_c = field_10 = field_14 = field_18 = 0;
    set_vftable(this, &vftable);
    field_4 = 1;
    memset(field_1c, 0, sizeof field_1c);
    memset(field_4c, 0, sizeof field_4c);
    memset(field_10c, 0, sizeof field_10c);
    memset(field_17c, 0, sizeof field_17c);
    memset(field_19c, 0, sizeof field_19c);
    memset(field_1ac, 0, sizeof field_1ac);
    memset(field_1c0, 0, sizeof field_1c0);
    for (i = 0; i < 49; i++) {
        field_1e0[i].field_0[0] = -0x8000;
        field_1e0[i].field_0[1] = -0x8000;
        field_1e0[i].field_0[2] = -0x8000;
    }
    memset(field_368, 0, sizeof field_368);
    return this;
}

void Class_0073ae94::FUN_005ee9f0()
{
    set_vftable(this, &vftable);
    field_8.release();
    field_8.field_0 = 0;
    set_vftable(this, &Class_0072b394::vftable);
}

Class_0073ae94 *Class_0073ae94::FUN_005ee9a0(unsigned flags)
{
    set_vftable(this, &vftable);
    field_8.release();
    field_8.field_0 = 0;
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

#define WRITTEN(data, size)                                                                 \
    if (!good_at_once(stream->FUN_006f4990(data, size)))                                    \
        return 0

int Class_0073ae94::FUN_005efdc0(Class_0073d078 *stream)
{
    DWORD magic = 0x4853454d;           // "MESH"
    WRITTEN(&magic, sizeof magic);
    DWORD version = 1;
    WRITTEN(&version, sizeof version);
    WRITTEN(&field_c, sizeof field_c);
    WRITTEN(&field_10, sizeof field_10);
    WRITTEN(&field_14, sizeof field_14);
    WRITTEN(&field_18, sizeof field_18);
    WRITTEN(field_1c, sizeof field_1c);
    WRITTEN(field_4c, sizeof field_4c);
    WRITTEN(field_10c, sizeof field_10c);
    WRITTEN(field_17c, sizeof field_17c);
    WRITTEN(field_19c, sizeof field_19c);
    WRITTEN(field_1ac, sizeof field_1ac);
    WRITTEN(field_1c0, sizeof field_1c0);
    WRITTEN(field_1e0, sizeof field_1e0);
    WRITTEN(field_368, sizeof field_368);
    return 1;
}

int Class_0073ae94::FUN_005f0030(int slot, int direction, Type_004127b0 *point)
{
    if (field_1e0[slot].field_0[0] == -0x8000) {
        point->field_0 = field_1e0[slot].field_0[0];
        point->field_2 = field_1e0[slot].field_0[1];
        point->field_4 = field_1e0[slot].field_0[2];
        return 0;
    }
    point->field_0 = (WORD)(int)(DAT_00a69d00[direction] * field_1e0[slot].field_0[0]
                                 + DAT_00a69900[direction] * field_1e0[slot].field_0[1]);
    point->field_2 = (WORD)(int)(DAT_00a69d00[direction] * field_1e0[slot].field_0[1]
                                 - DAT_00a69900[direction] * field_1e0[slot].field_0[0]);
    point->field_4 = field_1e0[slot].field_0[2];
    return 1;
}

int Class_0073ae94::FUN_005f0100(int slot, int direction, Type_004127b0 *point)
{
    if (field_1e0[slot].field_0[0] == -0x8000) {
        point->field_0 = field_1e0[slot].field_0[0];
        point->field_2 = field_1e0[slot].field_0[1];
        point->field_4 = field_1e0[slot].field_0[2];
        return 0;
    }
    if (direction == 0) {
        point->field_0 = field_1e0[slot].field_0[1];
        point->field_2 = -field_1e0[slot].field_0[0];
    } else if (direction == 0x40) {
        point->field_0 = field_1e0[slot].field_0[0];
        point->field_2 = field_1e0[slot].field_0[1];
    } else if (direction == 0x80) {
        point->field_0 = -field_1e0[slot].field_0[1];
        point->field_2 = field_1e0[slot].field_0[0];
    } else {
        point->field_0 = -field_1e0[slot].field_0[0];
        point->field_2 = -field_1e0[slot].field_0[1];
    }
    point->field_4 = field_1e0[slot].field_0[2];
    return 1;
}

// --- a text source's lines ----------------------------------------------------

static __forceinline void read_line(Class_0073d078 *stream)
{
    memset(DAT_009dc3d8, 0, sizeof DAT_009dc3d8);
    stream->FUN_006f4200(DAT_009dc3d8, sizeof DAT_009dc3d8, '\n');
    for (DAT_009dc4d8 = DAT_009dc3d8; *DAT_009dc4d8 == ' ' || *DAT_009dc4d8 == '\t'; DAT_009dc4d8++)
        ;
    for (int i = strlen(DAT_009dc3d8); i && DAT_009dc3d8[i - 1] < ' ' && DAT_009dc3d8[i - 1] > 0;
         i--)
        DAT_009dc3d8[i - 1] = 0;
}

extern "C" int __stdcall FUN_005ef9a0(Class_0073d078 *stream)
{
    read_line(stream);
    return 1;
}

// DestructElements for an array of words: there's nothing to do
extern "C" void __stdcall FUN_005f0340(int *words, int count)
{
}

// --- all of them ---------------------------------------------------------------

int Class_0073ae94::FUN_005efa20()
{
    return give_up(this);
}

Class_0073ae84 *Class_0073ae84::FUN_005f0220(unsigned flags)
{
    set_vftable(this, &vftable);
    remove_all();
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073ae84::FUN_005f02b0(Entry *entry)
{
    free_entry(entry);
}

extern "C" void FUN_005f01c0()
{
    if (DAT_009dc4e0.field_4) {
        destruct_meshes(DAT_009dc4e0.field_4, DAT_009dc4e0.field_8);
        FUN_0071e2bc(DAT_009dc4e0.field_4);
        DAT_009dc4e0.field_4 = 0;
    }
    DAT_009dc4e0.field_8 = DAT_009dc4e0.field_c = 0;
}

static __forceinline void destruct_elements(Class_0073ae94 **meshes, int count)
{
    destruct_meshes(meshes, count);
}

// Held till the level ends, if they're to be
static __forceinline void keep(Class_0073ae94 *mesh, bool grow_inline)
{
    if (!DAT_00750e5c)
        return;
    int index = DAT_009dc4e0.field_8;
    if (index >= DAT_009dc4e0.field_8) {
        if (grow_inline)
            DAT_009dc4e0.set_size(index + 1);
        else
            DAT_009dc4e0.FUN_005259a0(index + 1, -1, 1);
    }
    Class_0073ae94 *old = DAT_009dc4e0.field_4[index];
    DAT_009dc4e0.field_4[index] = mesh;
    mesh->field_4++;
    if (old)
        give_up(old);
}

static __forceinline Class_0073af5c *new_geometry()
{
    Class_0073af5c *made = (Class_0073af5c *)FUN_006f32e0(ROOM_OF(Class_0073af5c, 0x670));
    return made ? made->FUN_00600980() : 0;
}

static __forceinline Class_0073acf0 *new_tree()
{
    Class_0073acf0 *made = (Class_0073acf0 *)FUN_006f32e0(sizeof(Class_0073acf0));
    return made ? made->FUN_005c28c0() : 0;
}

// A name's file opened: the mesh, or its text source
static __forceinline int open_mesh(Class_0073d0b4 &file, unsigned number, const char *name,
                                   unsigned mode)
{
    Type_006fe590 path;
    int opened = file.FUN_006f59d0(FUN_00462c40(&path, number, 0, name)->field_0->field_c, mode);
    path.release();
    return opened;
}

// The kind the index has for a mesh: 0 geometry, else a tree
static __forceinline int kind_of(const char *name)
{
    Type_006fe590 path;
    FUN_00462c40(&path, 0x1201, 0, name);
    int kind = 0;
    {
        Type_006f67d0 entry;
        entry.FUN_006f67d0();
        if (DAT_00759f58.FUN_006f7530(path.field_0->field_c, &entry))
            kind = entry.field_10;
        if (entry.field_14)
            entry.field_14->less();
        entry.field_c.release();
        entry.field_c.field_0 = 0;
    }
    path.release();
    return kind;
}

extern "C" Class_0073ae94 *__stdcall FUN_005eebd0(const char *name)
{
    int is_text = 0;
    Class_0073d0b4 file;
    file.FUN_006f54f0();
    if (!open_mesh(file, 0x1201, name, 1)) {
        file.FUN_006f5bf0();
        open_mesh(file, 0x1202, name, 0x41);
        is_text = 1;
    }
    if (!file.good()) {
        file.FUN_006f5bf0();
        if (!open_mesh(file, 0x1201, DAT_00750f6c, 1)) {
            file.FUN_006f5bf0();
            open_mesh(file, 0x1202, DAT_00750f6c, 0x41);
        }
    }
    if (is_text) {
        read_line(&file);
        if (!_stricmp(DAT_009dc4d8, DAT_0074f5f4)) {
            Class_0073acf0 *tree = new_tree();
            tree->field_8.assign(name);
            tree->field_10 = 0;
            memset(tree->field_17c, 0, sizeof tree->field_17c);
            if (!tree->FUN_005c8610(&file)) {
                tree->FUN_005ee9a0(1);
                file.FUN_006f5910();
                return 0;
            }
            keep(tree, false);
            file.FUN_006f5910();
            return tree;
        }
        Class_0073af5c *geometry = new_geometry();
        geometry->field_10 = 0;
        memset(geometry->field_17c, 0, sizeof geometry->field_17c);
        geometry->field_8.assign(name);
        if (!geometry->FUN_00600c60(&file)) {
            geometry->FUN_005ee9a0(1);
            file.FUN_006f5910();
            return 0;
        }
        if (!geometry->field_10) {
            geometry->field_10 = 0x8000;
            geometry->field_17c[0] = (short)(int)(geometry->FUN_006041c0() * 256.0f);
            geometry->field_19c[0] = 0;
        } else
            geometry->FUN_00604010();
        geometry->FUN_004a7da0();
        geometry->FUN_00607220();
        keep(geometry, false);
        file.FUN_006f5910();
        return geometry;
    }
    Class_0073ae94 *mesh;
    if (kind_of(name) == 0)
        mesh = new_geometry();
    else
        mesh = new_tree();
    mesh->field_8.assign(name);
    if (!mesh->ReadMeshHeader(&file)) {
        mesh->FUN_005ee9a0(1);
        file.FUN_006f5910();
        return 0;
    }
    keep(mesh, true);
    file.FUN_006f5910();
    return mesh;
}

extern "C" Class_0073ae94 *__stdcall FUN_005ef7a0(const char *name)
{
    Class_0073ae84::Entry *found = DAT_009dc510.entry(name, FUN_006ffde0(name) % DAT_009dc510.field_8);
    if (found) {
        Class_0073ae94 *mesh = found->field_c;
        mesh->field_4++;
        return mesh;
    }
    Class_0073ae94 *mesh = FUN_005eebd0(name);
    if (!mesh)
        return 0;
    DAT_009dc510.at(name) = mesh;
    return mesh;
}
