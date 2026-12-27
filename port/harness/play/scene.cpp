// The harness's own orders that make something to draw (port/harness/play/scene.h).
#include "scene.h"
#include <stdio.h>
#include "../../../src/console.h"
#include "../../../src/objects.h"
#include "../../../src/player.h"
#include "../../../src/terrain.h"
#include "../../../src/view.h"
#include "../../../src/game.h"
#include "../../../src/lists.h"
#include "../../../src/unit.h"
#include "../../../src/shot.h"
#include "../../../src/objectflags.h"
#include "../../../src/objectkind.h"

extern "C" void native_put_camera(int x, int y, int height, int a, int b, int tunnels, int level);

extern "C" unsigned g_world_tick;    // the world tick counter

static void mark(int entry, int x, int y, BYTE turn)
{
    GroundMark *made = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
    if (!made)
        return;
    made->construct();
    Position at((WORD)(x << 8 | 0x80), (WORD)(y << 8 | 0x80), g_ground_height[y & 255][x & 255]);
    BYTE turned[4] = { turn, 0, 0, 0 };
    made->make_from_entry(entry);
    made->set_seen_by(0xffff);          // seen by every player
    made->place_at(&at, turned, 1);
    made->mark_cell();
    made->give_up();
}

extern "C" void *allocate_building_beam(unsigned size);            // the beams' pool
extern "C" void *allocate_shot(unsigned size);             // the shots'

static void join(int entry, MapObject *from, MapObject *to)
{
    BuildingBeam *made = (BuildingBeam *)allocate_building_beam(sizeof(BuildingBeam));
    if (!made)
        return;
    made->construct();
    made->make_from_entry(entry);
    made->link_objects(from, to);
    made->give_up();
}

static Position above(int x, int y, int height)
{
    return Position((WORD)(x << 8 | 0x80), (WORD)(y << 8 | 0x80),
                    (WORD)(g_ground_height[y & 255][x & 255] + height));
}

static void shoot(int entry, Position from, Position to)
{
    Shot *made = (Shot *)allocate_shot(sizeof(Shot));
    if (!made)
        return;
    BYTE turned[4] = { 0, 0, 0, 0 };
    made->construct();
    made->make_from_entry(entry);
    made->set_seen_by(0xffff);          // seen by every player
    made->set_shooter(0, 0x10, 0, 0, 0);
    made->place_at(&from, turned, 1);
    made->aim_at_position(&to);
    made->give_up();
}

extern "C" int g_shows_hit_points_bar, g_shows_shield_bar, g_shows_electronics_bar, g_shows_ammunition_bar,
    g_shows_experience_bar, g_shows_temperature_bar;
extern "C" int g_shows_bars_under_mouse, g_shows_damaged_selection, g_marks_other_leaders;

static void bars(WORD which)
{
    g_shows_hit_points_bar = (which & BAR_HP) != 0;
    g_shows_shield_bar = (which & BAR_SHIELD) != 0;
    g_shows_electronics_bar = (which & BAR_ELECTRONICS) != 0;
    g_shows_ammunition_bar = (which & BAR_AMMO) != 0;
    g_shows_experience_bar = (which & BAR_RANK) != 0;
    g_shows_temperature_bar = (which & BAR_TEMPERATURE) != 0;
    g_shows_bars_under_mouse = (which & BAR_UNDER_MOUSE) != 0;
    g_shows_damaged_selection = (which & BAR_HIT_LATELY) != 0;
    g_marks_other_leaders = (which & BAR_OTHERS_MARKS) != 0;
}

static void state(CActive *unit, int which, short value)
{
    switch (which) {
    case STATE_HP: unit->hit_points = value; break;
    case STATE_SHIELD_KIND: unit->own_fit_shield(value); break;
    case STATE_SHIELD: unit->shield = value; break;
    case STATE_ELECTRONICS: unit->electronics = value; break;
    case STATE_TEMPERATURE: unit->temperature = value; break;
    case STATE_RANK: unit->rank = (BYTE)value; break;
    case STATE_SEEN: unit->set_seen_by((WORD)value); break;
    case STATE_HIT_NOW: unit->last_hit_tick = g_world_tick; break;
    }
}

extern "C" BYTE g_tunnel_tile_looks[256][256];
extern "C" int g_draws_unseen_objects;  // a cheat's
const DWORD TUNNEL = 0x80000;           // of g_tiles

// Each is put on the tile it had, moved by so many
static void bury(const RECT &area, int across, int down, int layer)
{
    g_draws_unseen_objects = 0;         // (the battle's console has it on: who sees whom is to count)
    for (int y = area.top - 1 + down; y <= area.bottom + 1 + down; y++)
        for (int x = area.left - 1 + across; x <= area.right + 1 + across; x++) {
            g_tiles[y][x] |= TUNNEL;
            g_tunnel_tile_looks[y][x] = 0;
        }
    for (int y = area.top; y <= area.bottom; y++)
        for (int x = area.left; x <= area.right; x++) {
            CellArray *cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
            for (int i = 0; cell && i < cell->count; i++) {
                MapObject *there = (MapObject *)cell->elements[i];
                if (!there || (there->class_bits() & OBJECT_VEHICLE) != OBJECT_VEHICLE)
                    continue;
                PlacedObject *unit = (PlacedObject *)there->vehicle();
                if (unit && unit->position.z >> 13 == layer && unit->position.x >> 8 == x && unit->position.y >> 8 == y) {
                    unit->move_to_tile(x + across, y + down, 1, unit->heading);
                    unit->flags |= FLAG_EXISTS;     // (moved like this it counts as gone, which nothing in the
                                                    // game does to a unit that stays: its group would drop it
                                                    // and leave it pointing there)
                    break;              // (the cell has changed; one stands on a tile)
                }
            }
        }
}

// The console takes the name with its cheats on, which a game has to be told once
static void make_unit(int x, int y, int angle, const char *name)
{
    static bool can_cheat;
    if (!can_cheat)
        g_console.run_line("cheater");
    can_cheat = true;
    char line[64];
    snprintf(line, sizeof line, "NewOne %d, %d, %d %.14s", x, y, angle, name);
    g_console.run_line(line);
}

static bool unit_order(WORD type, const short *p, MapObject *const *objects, int count)
{
    int i;
    switch (type) {
    case BARRED:
        bars(p[0]);
        return true;
    case SELECTED:
        g_interface->unselect(0);
        for (i = 0; i < count; i++)
            g_interface->select(static_cast<CActive *>(objects[i]), 0,
                                g_interface->level_index);
        return true;
    case GROUPED:
        if (count) {
            OrderArray *list = (OrderArray *)new_array((OrderArray *)0);
            for (i = 0; i < count; i++)
                add(list, objects[i]);
            objects[0]->player_part()->make_group(list);
            ((ObjectArray *)list)->deleting_destructor(1);  // the deleting destructor
        }
        return true;
    case JOINED:
        if (count == 2)
            join(p[0] << 16 | p[1], objects[0], objects[1]);
        return true;
    case STATED:
        for (i = 0; i < count; i++)
            state(static_cast<CActive *>(objects[i]), p[0], p[1]);
        return true;
    }
    return false;
}

bool scene_order(WORD type, const BYTE *params, MapObject *const *objects, int count)
{
    const short *p = (const short *)params;
    Level *level;
    if (unit_order(type, p, objects, count))
        return true;
    switch (type) {
    case VIEWED:
        native_put_camera(p[0], p[1], p[2], p[3], p[4], p[5], p[6]);
        return true;
    case WEATHER:
        level = current_view_level();
        if (!level)
            return true;
        switch (p[0]) {
        case 0: level->add_rain(p[1], p[2], p[3], p[4], p[5], p[6], p[7]); break;
        case 1: level->add_snow(p[1], p[2], p[3], p[4], p[5], p[6], p[7]); break;
        case 2: level->add_rain_storm(p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9]); break;
        case 3: level->add_meteor_rain(p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], -1, -1); break;
        case 4: level->drop_meteor(p[1], p[2], p[3]); break;
        case 5: level->add_wind(p[1], p[2], p[3], p[4], p[5]); break;
        }
        return true;
    case WAITED:
        g_world_tick += *(const DWORD *)params;
        return true;
    case MARKED:
        mark(p[0] << 16 | p[1], p[2], p[3], (BYTE)p[4]);
        return true;
    case SHOT:
        shoot(p[0] << 16 | p[1], above(p[2], p[3], p[4]), above(p[5], p[6], 0));
        return true;
    case MADE:
        make_unit(p[0], p[1], p[2], (const char *)(p + 3));
        return true;
    case ALLIED:
        for (int i = 0; i < 2; i++) {
            const WORD other = (WORD)g_players[p[1 - i]]->player_bit;
            if (p[2])
                g_players[p[i]]->make_allies(other);
            else
                g_players[p[i]]->make_enemies(other);
        }
        return true;
    case BURIED: {
        RECT area = {p[0], p[1], p[2], p[3]};
        bury(area, p[4] - p[0], p[5] - p[1], p[6]);
        return true;
    }
    case SETTING:
        if (p[0] == FOG_OF_WAR)
            set_fog_mode(p[1]);
        else if (p[1])
            switch_graph_on(p[0]);
        else
            switch_graph_off(p[0]);
        return true;
    }
    return false;
}
