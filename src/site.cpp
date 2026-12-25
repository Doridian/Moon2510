// A wall or a bridge being built (src/site.h)
#include <windows.h>
#include "site.h"
#include "building.h"
#include "lists.h"
#include "objects.h"
#include "player.h"
#include "serial.h"

// Of its entry's value 0x54 (src/scenery.cpp's)
enum {
    WALL = 2,
    BRIDGE = 0x100
};

extern "C" Level *g_current_level;              // the current level
extern "C" WORD g_ground_height[256][256];      // the ground's height,
extern "C" WORD g_heights_reached[2][256][256];  // by layer that of what's on it

// The player's part it's of, read and written
extern "C" int __stdcall FUN_00477350(Stream *stream, PlayerPart **part);
extern "C" int __stdcall FUN_004773e0(Stream *stream, PlayerPart *part);

extern "C" void __stdcall turned_footprint_rows(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);

// --- made, saved ------------------------------------------------------------

ConstructionSite *ConstructionSite::construct()
{
    Scenery::construct();
    planned = 0;
    paying_part = 0;
    ticks_left = 0;
    set_vftable(this, &vftable);
    return this;
}

ConstructionSite *ConstructionSite::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (planned)
        planned->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ConstructionSite::own_read(Stream *stream)
{
    if (!Scenery::own_read(stream))
        return 0;
    if (!FUN_00477350(stream, &paying_part))
        return 0;
    read_object(stream, planned);
    read_value(stream, ticks_left);
    read_value(stream, all_ticks);
    read_value(stream, site_state);
    read_value(stream, payment_ticks);
    read_value(stream, is_short_of_money);
    read_value(stream, payment);
    read_value(stream, paid);
    read_value(stream, cost);
    read_value(stream, bridge_height);
    read_value(stream, bridge_kind);
    return 1;
}

int ConstructionSite::own_write(Stream *stream)
{
    if (!Scenery::own_write(stream))
        return 0;
    if (!FUN_004773e0(stream, paying_part))
        return 0;
    stream->write_object(planned);
    write_value(stream, ticks_left);
    write_value(stream, all_ticks);
    write_value(stream, site_state);
    write_value(stream, payment_ticks);
    write_value(stream, is_short_of_money);
    write_value(stream, payment);
    write_value(stream, paid);
    write_value(stream, cost);
    write_value(stream, bridge_height);
    write_value(stream, bridge_kind);
    return 1;
}

void ConstructionSite::own_release_all()
{
    MapObject::FUN_004a7da0();
    clear(planned, 0);
}

// --- on the map -------------------------------------------------------------

int ConstructionSite::own_put_at_tile(int x, int y, unsigned layer, int facing, int a)
{
    PlacedObject::own_put_at_tile(x, y, layer, facing, a);
    if (!(entry_values[0x54 / 4] & BRIDGE)) {
        if (layer == 0)
            position.z = (layer << 13) + g_ground_height[y][x];
        else
            position.z = (layer << 13) + 0x800;
    } else {
        position.z = bridge_height;
    }
    if (a & 1)
        set_footprint_tiles(4, -1, -1, -1, -1);
    if (entry_values[0x54 / 4] & WALL)
        choose_wall_pieces_beside();
    return 1;
}

// The height of a cell of a mesh's footprint, turned
static __forceinline WORD cell_height(const Mesh *mesh, int turned, int column, int row)
{
    switch (turned) {
    case 0:
        return mesh->footprint_heights[column * 4 + 3 - row];
    case 1:
        return mesh->footprint_heights[row * 4 + column];
    case 2:
        return mesh->footprint_heights[12 - column * 4 + row];
    default:
        return mesh->footprint_heights[15 - row * 4 - column];
    }
}

void ConstructionSite::own_set_footprint_tiles(int what, int x, int y, int layer, int facing)
{
    if (what == 0 && site_state == 2)
        return;
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(position.x);
        y = high_byte(position.y);
        layer = position.z >> 13;
    }
    if (facing == -1)
        facing = heading;
    DWORD footprint = footprint_at(facing);
    int left = footprint >> 30;
    int top = footprint >> 28 & 3;
    footprint &= 0xffff;
    int cell = 0x8000;
    BYTE shown = shown_kind();
    if (what == 0) {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell) {
                    g_heights_reached[layer][row - top + y][column - left + x] =
                        layer == 0 ? g_ground_height[row - top + y][column - left + x] : 0x800;
                    show_on_tile(shown, column - left + x, row - top + y, layer, 0);
                }
                cell >>= 1;
            }
    } else {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell) {
                    if (entry_values[0x54 / 4] & BRIDGE)
                        g_heights_reached[layer][row - top + y][column - left + x] = position.z;
                    else
                        g_heights_reached[layer][row - top + y][column - left + x] =
                            (layer == 0 ? g_ground_height[row - top + y][column - left + x] : 0x800)
                            + cell_height(mesh, facing >> 6, column, row);
                    show_on_tile(shown, column - left + x, row - top + y, layer, 1);
                }
                cell >>= 1;
            }
    }
    unsigned __int64 rows;
    RECT edges;
    edges.left = 0;
    edges.top = 0;
    edges.right = 0;
    edges.bottom = 0;
    turned_footprint_rows(footprint, &rows);
    edges_of_bits(rows, x - left - 1, y - top - 1, &edges);
    edges.left--;
    edges.top--;
    edges.right++;
    edges.bottom++;
    g_current_level->ground_changed(&edges, layer);
}

// --- built --------------------------------------------------------------------

int ConstructionSite::own_tick(int a)
{
    if (!PlacedObject::FUN_004be0c0(a))
        return 0;
    int frame;
    switch (site_state) {
    case 0:
        frame = animation_frames[1] + 1;
        if (frame == 1 && entry_values[0x24 / 4] != -1) {
            GroundMark *mark = (GroundMark *)allocate_flash(sizeof(GroundMark));
            mark = mark ? mark->construct() : 0;
            mark->make_from_entry(entry_values[0x24 / 4]);
            mark->set_seen_by(players_seeing());
            mark->place_at(&position, &heading, 1);
            mark->mark_cell();
            mark->give_up();
        }
        if (frame >= mesh->frames(1)) {
            site_state = 1;
            set_flags(0x20);
        } else if (frame < mesh->frames(1)) {
            animation_frames[1] = frame;
        }
        break;
    case 1:
        tick_building();
        break;
    case 2:
        frame = animation_frames[1] - 1;
        if (frame < 0)
            leave_map(0);
        else if (frame < mesh->frames(1))
            animation_frames[1] = frame;
        break;
    }
    return 1;
}

// So much paid, or what the part has if that's less, with a message:
// whether it was all
__forceinline int ConstructionSite::take(int amount)
{
    int money = paying_part->money;
    if (money < amount) {
        paying_part->pay(money, 7);
        is_short_of_money = 1;
        paid += money;
        if (paying_part) {
            if (paying_part->is_base == 1)
                paying_part->say(5, 0);
            else
                paying_part->say(4, 0);
        }
        return 0;
    }
    is_short_of_money = 0;
    paying_part->pay(amount, 7);
    paid += amount;
    return 1;
}

int ConstructionSite::tick_building()
{
    if (payment_ticks-- <= 0) {
        payment_ticks = 0x14;
        if (paid < cost) {
            int amount = payment;
            if (paid + amount > cost)
                amount = cost - paid;
            if (!take(amount))
                return 0;
            if (ticks_left < payment_ticks - 1 && !take(cost - paid))
                return 0;
        } else {
            is_short_of_money = 0;
        }
    } else if (is_short_of_money) {
        return 0;
    }
    int left = --ticks_left;
    int frame = 0;
    if (all_ticks > 0)
        frame = (all_ticks - left) * (mesh->frames(2) - 1) / all_ticks;
    if (frame < mesh->frames(2))
        animation_frames[2] = frame;
    if (ticks_left <= 0) {
        if (paid >= cost) {
            Scenery *built = planned;
            built->set_seen_by(players_seeing());
            if (entry_values[0x54 / 4] & BRIDGE)
                planned->put_bridge_part(high_byte(position.x), high_byte(position.y),
                                         heading, bridge_height, bridge_kind);
            else
                ((MapObject *)planned)
                    ->put_at_tile(high_byte(position.x), high_byte(position.y),
                                  position.z >> 13, heading, 1);
            site_state = 2;
            animation_frames[2] = 0;
            clear_flags(0x20);
            set_timed_flags(4);
            return 1;
        }
        ticks_left = 0;
    }
    return 0;
}

void ConstructionSite::FUN_00439fc0(CountedObject *object, const Position *, int, int, int)
{
    hold(planned, (Scenery *)object);
    ticks_left = all_ticks = planned->entry_values[0x14 / 4];
    site_state = 0;
    if (mesh->frames(2) > 0)
        animation_frames[2] = 0;
    if (mesh->frames(1) > 0)
        animation_frames[1] = 0;
    set_timed_flags(2);
    payment_ticks = 0;
    paid = 0;
    cost = planned->entry_values[0x10 / 4];
    if (planned->entry_values[0x14 / 4] > 0)
        payment = cost / (planned->entry_values[0x14 / 4] / 20) + 1;
    else
        payment = 0;
}

// The part that pays, and a bridge's height and kind
void ConstructionSite::set_paying_part(PlayerPart *part)
{
    paying_part = part;
}

void ConstructionSite::FUN_0043a0b0(int height, signed char kind)
{
    bridge_height = height;
    bridge_kind = kind;
}
