// The button with a mesh in it (MeshButton, src/widgets.h): the picture of
// a design, a globe; and the meshes with it.
#include <windows.h>
#include <string.h>
#include "array.h"
#include "collection.h"
#include "controls.h"
#include "mesh.h"
#include "meshpicture.h"
#include "names.h"
#include "renderer.h"
#ifdef PORT
#include "../port/runtime/smooth.h"
#endif

extern "C" int g_nearer_is_smaller;
extern "C" int g_view_index;           // the current view, below 0 for the interface's
extern "C" unsigned g_world_tick;       // the game's tick
extern "C" DWORD g_frame_count;         // the interface's
extern "C" const float g_pi;            // pi

// A place filled with a colour, as far as it can be
static __forceinline void fill(float left, float right, float top, float bottom, DWORD color)
{
    if (g_nearer_is_smaller) {
        g_test_depth(0);
        g_draw_rectangle(left, right, top, bottom, 0.0f, 1.0f, 0.0f, 1.0f, color, g_depth_far - 0.001f);
        g_test_depth(1);
    } else {
        g_set_textured(0);
        g_draw_rectangle(left, right, top, bottom, 0.0f, 1.0f, 0.0f, 1.0f, color, g_depth_far - 0.001f);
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

__forceinline void HeldButtonMesh::set(ButtonMesh *mesh)
{
    ButtonMesh *old = this->mesh;
    this->mesh = mesh;
    if (mesh)
        ++mesh->references;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
}

// --- the meshes by their number ----------------------------------------------------------

__forceinline ControlTable::Entry *ControlTable::entry(unsigned number, unsigned &bucket) const
{
    bucket = (number >> 4) % bucket_count;
    if (!buckets)
        return 0;
    for (Entry *entry = buckets[bucket]; entry; entry = entry->next)
        if (entry->key == number)
            return entry;
    return 0;
}

// MFC's Lookup: held, or 0
__forceinline ButtonMesh *ControlTable::lookup(unsigned number) const
{
    ButtonMesh *mesh = 0;
    if (buckets)
        for (Entry *entry = buckets[(number >> 4) % bucket_count]; entry; entry = entry->next)
            if (entry->key == number) {
                mesh = entry->mesh.mesh;
                if (mesh)
                    ++mesh->references;
                break;
            }
    return mesh;
}

// MFC's NewAssoc
__forceinline ControlTable::Entry *ControlTable::new_entry()
{
    if (!free_entries) {
        Entry *entry = (Entry *)(add_pool_block(&blocks, block_size, sizeof(Entry)) + 1);
        entry += block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    Entry *entry = free_entries;
    free_entries = entry->next;
    count++;
    entry->key = 0;
    construct_elements(&entry->mesh, 1);
    return entry;
}

// MFC's operator []
__forceinline HeldButtonMesh &ControlTable::at(unsigned number)
{
    unsigned bucket;
    Entry *entry;
    if ((entry = this->entry(number, bucket)) == 0) {
        if (!buckets) {
            unsigned count = bucket_count;
            buckets = (Entry **)allocate_cleared(count * sizeof(Entry *));
            memset(buckets, 0, count * sizeof(Entry *));
            bucket_count = count;
        }
        entry = new_entry();
        entry->bucket = bucket;
        entry->key = number;
        entry->next = buckets[bucket];
        buckets[bucket] = entry;
    }
    return entry->mesh;
}

// MFC's RemoveAll
__forceinline void ControlTable::remove_all()
{
    if (buckets)
        for (unsigned i = 0; i < bucket_count; i++)
            for (Entry *entry = buckets[i]; entry; entry = entry->next)
                if (entry->mesh.mesh)
                    entry->mesh.mesh->less();
    if (buckets)
        deallocate(buckets);
    buckets = 0;
    count = 0;
    free_entries = 0;
    blocks->free_chain();
    blocks = 0;
}

ControlTable *ControlTable::construct(int block)
{
    buckets = 0;
    count = 0;
    free_entries = 0;
    blocks = 0;
    set_vftable(this, &vftable);
    bucket_count = 17;
    block_size = block;
    return this;
}

ControlTable *ControlTable::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// MFC's RemoveKey
__forceinline void ControlTable::remove(unsigned number)
{
    if (!buckets)
        return;
    Entry **link = &buckets[(number >> 4) % bucket_count];
    for (Entry *entry = *link; entry; entry = entry->next) {
        if (entry->key == number) {
            *link = entry->next;
            if (entry->mesh.mesh)
                entry->mesh.mesh->less();
            entry->next = free_entries;
            free_entries = entry;
            if (--count == 0)
                remove_all();
            return;
        }
        link = &entry->next;
    }
}

ButtonMesh *ButtonMesh::own_deleting_destructor(unsigned flags)
{
    if (mesh)
        mesh->release_reference();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

ControlTable::Entry *ControlTable::first_position() const
{
    return count == 0 ? 0 : (Entry *)-1;
}

void ControlTable::next_entry(Entry *&position, unsigned &number, HeldButtonMesh &mesh) const
{
    Entry *entry = position;
    if (entry == (Entry *)-1)
        for (unsigned i = 0; i < bucket_count; i++)
            if ((entry = buckets[i]) != 0)
                break;
    Entry *after;
    if ((after = entry->next) == 0)
        for (unsigned i = entry->bucket + 1; i < bucket_count; i++)
            if ((after = buckets[i]) != 0)
                break;
    position = after;
    number = entry->key;
    mesh.set(entry->mesh.mesh);
}

// --- made and gone -----------------------------------------------------------------------

MeshButton *MeshButton::construct()
{
    Control::construct();
    label.buffer = 0;
    label.init();
    inner_button = 0;
    button_parts[0] = 0;
    button_parts[1] = 0;
    button_parts[2] = 0;
    button_parts[3] = 0;
    mesh_window = 0;
    memset(meshes, 0, sizeof meshes);
    set_vftable(&added_meshes, &ControlTable::vftable);
    added_meshes.buckets = 0;
    added_meshes.bucket_count = 17;
    added_meshes.count = 0;
    added_meshes.free_entries = 0;
    added_meshes.blocks = 0;
    added_meshes.block_size = 10;
    set_vftable(this, &vftable);
    return this;
}

MeshButton *MeshButton::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    set_vftable(&added_meshes, &ControlTable::vftable);
    if (added_meshes.buckets)
        for (unsigned i = 0; i < added_meshes.bucket_count; i++)
            for (ControlTable::Entry *entry = added_meshes.buckets[i]; entry; entry = entry->next)
                entry->mesh.let_go();
    if (added_meshes.buckets)
        deallocate(added_meshes.buckets);
    added_meshes.buckets = 0;
    added_meshes.count = 0;
    added_meshes.free_entries = 0;
    added_meshes.blocks->free_chain();
    added_meshes.blocks = 0;
    set_vftable(&added_meshes, &ArrayRoot::vftable);
    Mesh **mesh = &meshes[9];
    int count = 9;
    do {
        mesh--;
        if (*mesh)
            (*mesh)->release_reference();
    } while (--count);
    if (mesh_window)
        mesh_window->less();
    keep_vftable(this, &Button::vftable);
    Window **end = &button_parts[4];
    count = 4;
    do {
        end--;
        if (*end)
            (*end)->less();
    } while (--count);
    if (inner_button)
        inner_button->less();
    keep_vftable(this, &LabelledControl::vftable);
    label.release();
    label.buffer = 0;
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int MeshButton::make_mesh_button(unsigned flags, const RECT *rect, Window *window, int id,
                                 Look *look)
{
    unsigned kind = flags & 0xf;
    if (kind == 7 || !(flags & 0x1000) && (kind == 2 || kind == 3 || kind == 4 || kind == 9))
        return 0;
    if (!look)
        look = g_looks[20];
    if (!make_extended(g_empty_wide_text, flags, 0, rect, window, id, look))
        return 0;
    MeshWindow *inside = (MeshWindow *)allocate_cleared(sizeof(MeshWindow));
    if (inside) {
        inside->construct_made(flags | 0x400001, rect, g_looks[2]);
        set_vftable(inside, &MeshWindow::vftable);
        inside->button = this;
    } else
        inside = 0;
    take(mesh_window, inside);
    turn[0] = 0.125f;
    turn[2] = 0;
    turn[1] = 0;
    if (!(flags & 0x4000))
        control_flags |= 0x100000;
    if (flags & 0x2000)
        control_flags |= 0x200000;
    field_d0 = 0;
    mesh_colour = 0;
    return 1;
}

Window *MeshButton::own_child_window(int index)
{
    if (index)
        return 0;
    return mesh_window;
}

unsigned Button::own_enable(int enable)
{
    int captured;
    if (parent()->focus_child(&captured) == this)
        parent()->set_focus_child(0, 0);
    control_flags &= ~4;
    if (inner_button)
        inner_button->enable(enable);
    unsigned was = control_flags & 1;
    set_bits(!enable ? control_flags | 1 : control_flags & ~1);
    return was;
}

// --- its meshes --------------------------------------------------------------------------

void MeshButton::set_meshes(Mesh **meshes, int colour, float distance, float right,
                            float down, float angle, float slope)
{
    for (int i = 0; i < 9; i++)
        set_mesh(this->meshes[i], meshes[i]);
    mesh_colour = colour;
    mesh_view[0] = distance;
    mesh_view[1] = right;
    field_d0 = 0;
    mesh_view[2] = down;
    mesh_view[3] = angle;
    mesh_view[4] = slope;
}

void MeshButton::set_turning(float about_x, float about_y, float about_z)
{
    turn[0] = g_pi * about_x * 0.1f;
    turn[1] = g_pi * about_y * 0.1f;
    turn[2] = g_pi * about_z * 0.1f;
}

void MeshButton::set_mesh_view(int colour, float distance, float right, float down, float angle,
                               float slope)
{
    mesh_colour = colour;
    mesh_view[0] = distance;
    mesh_view[1] = right;
    mesh_view[2] = down;
    field_d0 = 0;
    mesh_view[3] = angle;
    mesh_view[4] = slope;
}

void MeshButton::set_turn(float about_x, float about_y, float about_z)
{
    turn[0] = about_x;
    turn[1] = about_y;
    turn[2] = about_z;
}

void MeshButton::get_turn(float *about_x, float *about_y, float *about_z)
{
    *about_x = turn[0];
    *about_y = turn[1];
    *about_z = turn[2];
    if (control_flags & 0x100000) {
#ifdef PORT
        double ticks = g_world_tick + (double)moon_tick_part();
        *about_x *= ticks;
        *about_y *= ticks;
        *about_z *= ticks;
#else
        *about_x *= g_world_tick;
        *about_y *= g_world_tick;
        *about_z *= g_world_tick;
#endif
    }
}

void MeshButton::add_mesh(unsigned number, Mesh *mesh, float turn, float lean, float roll,
                          float x, float y, float z)
{
    ButtonMesh *made = (ButtonMesh *)allocate_cleared(sizeof(ButtonMesh));
    if (made) {
        made->construct();
        made->mesh = 0;
        set_vftable(made, &ButtonMesh::vftable);
    } else
        made = 0;
    set_mesh(made->mesh, mesh);
    made->turn = turn;                  // (its angle, not a place)
    made->lean = lean;
    made->roll = roll;
    made->offset_x = x;
    made->offset_y = y;
    made->offset_z = z;
    made->is_mouse_on = 0;
    added_meshes.at(number).set(made);
    made->less();
}

void MeshButton::remove_mesh(unsigned number)
{
    added_meshes.remove(number);
}

int MeshButton::is_mouse_on_mesh(unsigned number)
{
    if (added_meshes.buckets)
        for (ControlTable::Entry *entry = added_meshes.buckets[(number >> 4) % added_meshes.bucket_count];
             entry;
             entry = entry->next)
            if (entry->key == number) {
                ButtonMesh *mesh = entry->mesh.mesh;
                if (mesh)
                    ++mesh->references;
                int on = mesh->is_mouse_on;
                mesh->less();
                return on;
            }
    return 0;
}

void MeshButton::move_mesh(unsigned number, float turn, float lean, float roll)
{
    ButtonMesh *mesh = added_meshes.lookup(number);
    mesh->turn = turn;
    mesh->lean = lean;
    mesh->roll = roll;
    added_meshes.at(number).set(mesh);
    mesh->less();
}

// --- drawn -------------------------------------------------------------------------------

int PieceRect::width() const
{
    return right - left;
}

int PieceRect::height() const
{
    return bottom - top;
}

const PieceRect *Look::state_piece_rect(WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    const RECT *piece = &found.held->pieces[index];
    found.let_go();
    return (const PieceRect *)piece;
}

extern "C" DWORD frame_count_called()
{
    return g_frame_count;
}

// Its look, then its meshes in its place, unless it's hidden; what goes wrong
// in it is passed over
void MeshButton::own_draw_window(int how)
{
    DWORD back = 0xff000000;
    HeldButtonMesh more;
    __try {
        if (!(control_flags & 0x4000)) {
            draw_images(0);
            if (look->state_piece_rect(state(), 0)->width() > 0
                && look->state_piece_rect(state(), 0)->height() > 0)
                back = 0;
            else if (look->state_values(state(), 0))
                back = *look->state_values(state(), 0);
            RECT place = inner_place();
            g_set_textured(0);
            g_blend_alpha();
            fill(place.left + g_picture_edge_offset[1], place.right + g_picture_far_edge_offset[1],
                 place.top + g_picture_edge_offset[1], place.bottom + g_picture_far_edge_offset[1], back);
            const DWORD *light = (const DWORD *)look->state_values(state(), 4);
            light_button_scene(light[0], light[1], (float)light[2], (float)light[3], (float)light[4]);
            if (control_flags & 0x200000)
                g_test_depth(0);
            if (meshes[0]) {
                RECT place = inner_place();
                draw_button_design(meshes, &place, mesh_view[0], mesh_view[3], mesh_view[4],
                                   (control_flags & 0x100000 ? frame_count_called() : 1) * turn[0],
                                   (control_flags & 0x100000 ? frame_count_called() : 1) * turn[1],
                                   (control_flags & 0x100000 ? frame_count_called() : 1) * turn[2],
                                   mesh_view[1], mesh_view[2], mesh_colour);
            }
            ControlTable::Entry *position = added_meshes.first_position();
            while (position) {
                unsigned number;
                added_meshes.next_entry(position, number, more);
                ButtonMesh *mesh = more.mesh;
                mesh->is_mouse_on = draw_added_button_mesh(mesh->mesh, mesh->turn, mesh->lean,
                                                           mesh->roll, mesh->offset_x, mesh->offset_y,
                                                           mesh->offset_z);
            }
            RECT whole = inner_place();
            end_button_scene(&whole);
            if (control_flags & 0x200000)
                g_test_depth(1);
            draw_children(0);
        }
    } __except (1) {
        // a view that was begun is ended
        if (g_view_index < 0) {
            RECT whole = inner_place();
            end_button_scene(&whole);
            if (control_flags & 0x200000)
                g_test_depth(1);
        }
    }
    if (more.mesh)
        more.mesh->less();
}
