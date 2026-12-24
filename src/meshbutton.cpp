// The button with a mesh in it (MeshButton, src/widgets.h): the picture of
// a design, a globe; and the meshes with it.
#include <windows.h>
#include <string.h>
#include "array.h"
#include "collection.h"
#include "controls.h"
#include "mesh.h"
#include "names.h"
#include "renderer.h"

// The scene's (src/meshpicture.cpp): its light, everywhere and the sun's, with
// the sun's direction; a design's nine meshes drawn at a place on the screen,
// and one more from there, turned and moved: whether the mouse is on it; the
// last ends it
extern "C" void __stdcall FUN_005d6380(unsigned ambient, unsigned sun, float x, float y, float z);
extern "C" int __stdcall FUN_005d6480(Mesh **meshes, const RECT *place, float distance,
                                      float angle, float slope, float x, float y, float z,
                                      float right, float down, int image);
extern "C" int __stdcall FUN_005d6d60(Mesh *mesh, float turn, float lean, float roll,
                                      float x, float y, float z);
extern "C" void __stdcall FUN_005d6f30(const RECT *place);

extern "C" int DAT_00751230;
extern "C" int g_view_index;           // the current view, below 0 for the interface's
extern "C" float DAT_009dd0dc[2];       // what's added to a left and a top, and to a right and a
extern "C" float DAT_009dd0e4[2];       // bottom, by the filter (src/looks.cpp)
extern "C" unsigned g_world_tick;       // the game's tick
extern "C" DWORD g_frame_count;         // the interface's
extern "C" const float g_pi;            // pi

// A place filled with a colour, as far as it can be
static __forceinline void fill(float left, float right, float top, float bottom, DWORD color)
{
    if (DAT_00751230) {
        g_test_depth(0);
        DAT_009dd064(left, right, top, bottom, 0.0f, 1.0f, 0.0f, 1.0f, color, DAT_009dcfbc - 0.001f);
        g_test_depth(1);
    } else {
        DAT_009dd130(0);
        DAT_009dd064(left, right, top, bottom, 0.0f, 1.0f, 0.0f, 1.0f, color, DAT_009dcfbc - 0.001f);
    }
}

// A mesh's reference set
__forceinline void set_mesh(Mesh *&slot, Mesh *mesh)
{
    Mesh *old = slot;
    slot = mesh;
    if (mesh)
        ++mesh->references;
    if (old)
        old->release_reference();
}

__forceinline void LSType_0063c3c0::set(LSClass_007595ac *mesh)
{
    LSClass_007595ac *old = field_0;
    field_0 = mesh;
    if (mesh)
        ++mesh->references;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
}

// --- the meshes by their number ----------------------------------------------------------

__forceinline Class_0073be04::Entry *Class_0073be04::entry(unsigned number, unsigned &bucket) const
{
    bucket = (number >> 4) % field_8;
    if (!field_4)
        return 0;
    for (Entry *entry = field_4[bucket]; entry; entry = entry->field_0)
        if (entry->field_8 == number)
            return entry;
    return 0;
}

// MFC's Lookup: held, or 0
__forceinline LSClass_007595ac *Class_0073be04::lookup(unsigned number) const
{
    LSClass_007595ac *mesh = 0;
    if (field_4)
        for (Entry *entry = field_4[(number >> 4) % field_8]; entry; entry = entry->field_0)
            if (entry->field_8 == number) {
                mesh = entry->field_c.field_0;
                if (mesh)
                    ++mesh->references;
                break;
            }
    return mesh;
}

// MFC's NewAssoc
__forceinline Class_0073be04::Entry *Class_0073be04::new_entry()
{
    if (!field_10) {
        Entry *entry = (Entry *)(add_pool_block(&field_14, field_18, sizeof(Entry)) + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    entry->field_8 = 0;
    construct_elements(&entry->field_c, 1);
    return entry;
}

// MFC's operator []
__forceinline LSType_0063c3c0 &Class_0073be04::at(unsigned number)
{
    unsigned bucket;
    Entry *entry;
    if ((entry = this->entry(number, bucket)) == 0) {
        if (!field_4) {
            unsigned count = field_8;
            field_4 = (Entry **)allocate_cleared(count * sizeof(Entry *));
            memset(field_4, 0, count * sizeof(Entry *));
            field_8 = count;
        }
        entry = new_entry();
        entry->field_4 = bucket;
        entry->field_8 = number;
        entry->field_0 = field_4[bucket];
        field_4[bucket] = entry;
    }
    return entry->field_c;
}

// MFC's RemoveAll
__forceinline void Class_0073be04::remove_all()
{
    if (field_4)
        for (unsigned i = 0; i < field_8; i++)
            for (Entry *entry = field_4[i]; entry; entry = entry->field_0)
                if (entry->field_c.field_0)
                    entry->field_c.field_0->less();
    if (field_4)
        deallocate(field_4);
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14->free_chain();
    field_14 = 0;
}

Class_0073be04 *Class_0073be04::construct(int block)
{
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    set_vftable(this, &vftable);
    field_8 = 17;
    field_18 = block;
    return this;
}

Class_0073be04 *Class_0073be04::FUN_0063b080(unsigned flags)
{
    set_vftable(this, &vftable);
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// MFC's RemoveKey
__forceinline void Class_0073be04::remove(unsigned number)
{
    if (!field_4)
        return;
    Entry **link = &field_4[(number >> 4) % field_8];
    for (Entry *entry = *link; entry; entry = entry->field_0) {
        if (entry->field_8 == number) {
            *link = entry->field_0;
            if (entry->field_c.field_0)
                entry->field_c.field_0->less();
            entry->field_0 = field_10;
            field_10 = entry;
            if (--field_c == 0)
                remove_all();
            return;
        }
        link = &entry->field_0;
    }
}

LSClass_007595ac *LSClass_007595ac::LS_0063c580(unsigned flags)
{
    if (field_8)
        field_8->release_reference();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073be04::Entry *Class_0073be04::LS_0064a7b0() const
{
    return field_c == 0 ? 0 : (Entry *)-1;
}

void Class_0073be04::LS_0064a7c0(Entry *&position, unsigned &number, LSType_0063c3c0 &mesh) const
{
    Entry *entry = position;
    if (entry == (Entry *)-1)
        for (unsigned i = 0; i < field_8; i++)
            if ((entry = field_4[i]) != 0)
                break;
    Entry *after;
    if ((after = entry->field_0) == 0)
        for (unsigned i = entry->field_4 + 1; i < field_8; i++)
            if ((after = field_4[i]) != 0)
                break;
    position = after;
    number = entry->field_8;
    mesh.set(entry->field_c.field_0);
}

// --- made and gone -----------------------------------------------------------------------

MeshButton *MeshButton::construct()
{
    Control::construct();
    field_68.buffer = 0;
    field_68.init();
    field_6c = 0;
    field_70[0] = 0;
    field_70[1] = 0;
    field_70[2] = 0;
    field_70[3] = 0;
    field_84 = 0;
    memset(field_88, 0, sizeof field_88);
    set_vftable(&field_d4, &Class_0073be04::vftable);
    field_d4.field_4 = 0;
    field_d4.field_8 = 17;
    field_d4.field_c = 0;
    field_d4.field_10 = 0;
    field_d4.field_14 = 0;
    field_d4.field_18 = 10;
    set_vftable(this, &vftable);
    return this;
}

MeshButton *MeshButton::FUN_0062e2f0(unsigned flags)
{
    set_vftable(this, &vftable);
    set_vftable(&field_d4, &Class_0073be04::vftable);
    if (field_d4.field_4)
        for (unsigned i = 0; i < field_d4.field_8; i++)
            for (Class_0073be04::Entry *entry = field_d4.field_4[i]; entry; entry = entry->field_0)
                entry->field_c.FUN_006cde90();
    if (field_d4.field_4)
        deallocate(field_d4.field_4);
    field_d4.field_4 = 0;
    field_d4.field_c = 0;
    field_d4.field_10 = 0;
    field_d4.field_14->free_chain();
    field_d4.field_14 = 0;
    set_vftable(&field_d4, &ArrayRoot::vftable);
    Mesh **mesh = &field_88[9];
    int count = 9;
    do {
        mesh--;
        if (*mesh)
            (*mesh)->release_reference();
    } while (--count);
    if (field_84)
        field_84->less();
    keep_vftable(this, &Button::vftable);
    Window **end = &field_70[4];
    count = 4;
    do {
        end--;
        if (*end)
            (*end)->less();
    } while (--count);
    if (field_6c)
        field_6c->less();
    keep_vftable(this, &Class_0073ba34::vftable);
    field_68.release();
    field_68.buffer = 0;
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int MeshButton::FUN_0062e490(unsigned flags, const RECT *rect, Window *window, int id,
                             Look *look)
{
    unsigned kind = flags & 0xf;
    if (kind == 7 || !(flags & 0x1000) && (kind == 2 || kind == 3 || kind == 4 || kind == 9))
        return 0;
    if (!look)
        look = g_looks[20];
    if (!LS_00639840(g_empty_wide_text, flags, 0, rect, window, id, look))
        return 0;
    Class_0073be14 *inside = (Class_0073be14 *)allocate_cleared(sizeof(Class_0073be14));
    if (inside) {
        inside->FUN_00626e10(flags | 0x400001, rect, g_looks[2]);
        set_vftable(inside, &Class_0073be14::vftable);
        inside->field_90 = this;
    } else
        inside = 0;
    take(field_84, inside);
    field_c0[0] = 0.125f;
    field_c0[2] = 0;
    field_c0[1] = 0;
    if (!(flags & 0x4000))
        control_flags |= 0x100000;
    if (flags & 0x2000)
        control_flags |= 0x200000;
    field_d0 = 0;
    field_cc = 0;
    return 1;
}

Window *MeshButton::FUN_0062ee40(int index)
{
    if (index)
        return 0;
    return field_84;
}

unsigned Button::FUN_0062e150(int enable)
{
    int captured;
    if (parent()->FUN_005463a0_s28(&captured) == this)
        parent()->FUN_005e4480(0, 0);
    control_flags &= ~4;
    if (field_6c)
        field_6c->enable(enable);
    unsigned was = control_flags & 1;
    set_bits(!enable ? control_flags | 1 : control_flags & ~1);
    return was;
}

// --- its meshes --------------------------------------------------------------------------

void MeshButton::FUN_0062ec80(Mesh **meshes, int colour, float a, float b, float c,
                              float d, float e)
{
    for (int i = 0; i < 9; i++)
        set_mesh(field_88[i], meshes[i]);
    field_cc = colour;
    field_ac[0] = a;
    field_ac[1] = b;
    field_d0 = 0;
    field_ac[2] = c;
    field_ac[3] = d;
    field_ac[4] = e;
}

void MeshButton::FUN_0062ed00(float a, float b, float c)
{
    field_c0[0] = g_pi * a * 0.1f;
    field_c0[1] = g_pi * b * 0.1f;
    field_c0[2] = g_pi * c * 0.1f;
}

void MeshButton::FUN_0062ed50(int colour, float a, float b, float c, float d, float e)
{
    field_cc = colour;
    field_ac[0] = a;
    field_ac[1] = b;
    field_ac[2] = c;
    field_d0 = 0;
    field_ac[3] = d;
    field_ac[4] = e;
}

void MeshButton::FUN_0062ed90(float a, float b, float c)
{
    field_c0[0] = a;
    field_c0[1] = b;
    field_c0[2] = c;
}

void MeshButton::FUN_0062edc0(float *a, float *b, float *c)
{
    *a = field_c0[0];
    *b = field_c0[1];
    *c = field_c0[2];
    if (control_flags & 0x100000) {
        *a *= g_world_tick;
        *b *= g_world_tick;
        *c *= g_world_tick;
    }
}

void MeshButton::FUN_0062ee60(unsigned number, Mesh *mesh, float a, float b, float c,
                              float d, float e, float f)
{
    LSClass_007595ac *made = (LSClass_007595ac *)allocate_cleared(sizeof(LSClass_007595ac));
    if (made) {
        made->construct();
        made->field_8 = 0;
        set_vftable(made, &LSClass_007595ac::vftable);
    } else
        made = 0;
    set_mesh(made->field_8, mesh);
    made->field_c = a;
    made->field_10 = b;
    made->field_14 = c;
    made->field_18 = d;
    made->field_1c = e;
    made->field_20 = f;
    made->field_24 = 0;
    field_d4.at(number).set(made);
    made->less();
}

void MeshButton::FUN_0062f060(unsigned number)
{
    field_d4.remove(number);
}

int MeshButton::FUN_0062f1c0(unsigned number)
{
    if (field_d4.field_4)
        for (Class_0073be04::Entry *entry = field_d4.field_4[(number >> 4) % field_d4.field_8]; entry;
             entry = entry->field_0)
            if (entry->field_8 == number) {
                LSClass_007595ac *mesh = entry->field_c.field_0;
                if (mesh)
                    ++mesh->references;
                int on = mesh->field_24;
                mesh->less();
                return on;
            }
    return 0;
}

void MeshButton::FUN_0062f230(unsigned number, float a, float b, float c)
{
    LSClass_007595ac *mesh = field_d4.lookup(number);
    mesh->field_c = a;
    mesh->field_10 = b;
    mesh->field_14 = c;
    field_d4.at(number).set(mesh);
    mesh->less();
}

// --- drawn -------------------------------------------------------------------------------

int LSType_0063bbe0::LS_0063bbe0() const
{
    return right - left;
}

int LSType_0063bbe0::LS_0063bbf0() const
{
    return bottom - top;
}

const LSType_0063bbe0 *Look::FUN_006634e0(WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    const RECT *piece = &found.held->field_10[index];
    found.let_go();
    return (const LSType_0063bbe0 *)piece;
}

extern "C" DWORD LS_0063bc00()
{
    return g_frame_count;
}

// Its look, then its meshes in its place, unless it's hidden; what goes wrong
// in it is passed over
void MeshButton::FUN_0062e5b0(int how)
{
    DWORD back = 0xff000000;
    LSType_0063c3c0 more;
    __try {
        if (!(control_flags & 0x4000)) {
            LS_0063bc80(0);
            if (look->FUN_006634e0(state(), 0)->LS_0063bbe0() > 0
                && look->FUN_006634e0(state(), 0)->LS_0063bbf0() > 0)
                back = 0;
            else if (look->FUN_00629170(state(), 0))
                back = *look->FUN_00629170(state(), 0);
            RECT place = inner_place();
            DAT_009dd130(0);
            g_blend_alpha();
            fill(place.left + DAT_009dd0dc[1], place.right + DAT_009dd0e4[1],
                 place.top + DAT_009dd0dc[1], place.bottom + DAT_009dd0e4[1], back);
            const DWORD *light = (const DWORD *)look->FUN_00629170(state(), 4);
            FUN_005d6380(light[0], light[1], (float)light[2], (float)light[3], (float)light[4]);
            if (control_flags & 0x200000)
                g_test_depth(0);
            if (field_88[0]) {
                RECT place = inner_place();
                FUN_005d6480(field_88, &place, field_ac[0], field_ac[3], field_ac[4],
                             (control_flags & 0x100000 ? LS_0063bc00() : 1) * field_c0[0],
                             (control_flags & 0x100000 ? LS_0063bc00() : 1) * field_c0[1],
                             (control_flags & 0x100000 ? LS_0063bc00() : 1) * field_c0[2],
                             field_ac[1], field_ac[2], field_cc);
            }
            Class_0073be04::Entry *position = field_d4.LS_0064a7b0();
            while (position) {
                unsigned number;
                field_d4.LS_0064a7c0(position, number, more);
                LSClass_007595ac *mesh = more.field_0;
                mesh->field_24 = FUN_005d6d60(mesh->field_8, mesh->field_c, mesh->field_10,
                                              mesh->field_14, mesh->field_18, mesh->field_1c,
                                              mesh->field_20);
            }
            RECT whole = inner_place();
            FUN_005d6f30(&whole);
            if (control_flags & 0x200000)
                g_test_depth(1);
            LS_0063be50(0);
        }
    } __except (1) {
        // a view that was begun is ended
        if (g_view_index < 0) {
            RECT whole = inner_place();
            FUN_005d6f30(&whole);
            if (control_flags & 0x200000)
                g_test_depth(1);
        }
    }
    if (more.field_0)
        more.field_0->less();
}
