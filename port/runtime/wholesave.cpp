// What the original's saved games leave out (wholesave.h).
#include <string>
#include <unordered_map>
#include <vector>
#undef max
#undef min
#include <windows.h>
#include "filefaults.h"
#include "savenote.h"
#include "wholesave.h"
#include "../../src/ai.h"
#include "../../src/array.h"
#include "../../src/building.h"
#include "../../src/mean.h"
#include "../../src/objectkind.h"
#include "../../src/player.h"
#include "../../src/region.h"
#include "../../src/serial.h"
#include "../../src/stream.h"
#include "../../src/turnflags.h"
#include "../../src/vehicle.h"
#include "../../src/counted.h"

extern "C" int g_turn_flags;
extern "C" int g_random_state;          // the world's chance,
extern "C" int g_second_random_state;   // that of its looks,
extern "C" int g_land_random_state;     // and the ground's

// What's by tile and by cell. The original works these out again from the objects as it loads,
// all at once; in a game that's played they've been changed a few tiles at a time, which isn't
// always the same: how wide the ground is, for one, which the ways found go by.
extern "C" WORD g_ground_height[256][256];
extern "C" BYTE g_tunnel_tile_looks[256][256];
extern "C" BYTE g_terrain_kinds[256][256];
extern "C" BYTE g_resources[256][256];
extern "C" WORD g_water_height[256][256];
extern "C" WORD g_heights_reached[2][256][256];
extern "C" WORD g_heights_taken[256][256];
extern "C" WORD g_tunnel_heights[256][256];
extern "C" DWORD g_cell_tiles[256][256];
extern "C" BYTE g_tiles_with_mines[256][256];
extern "C" WORD g_player_stakes[GRID_WIDTH * GRID_WIDTH];
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];

bool moon_saves_whole;
std::string (*moon_about_game)(const char *file);

namespace {

const int MARK = 0x31575345;            // "ESW1"
enum { KIND_PLACED = 1, KIND_MOUNTED = 2 };     // bits of class_bits(): a PlacedObject, a Mount

// One list for writing and reading: what's written is what's read
struct Both {
    ObjectStream *stream;
    bool writes;

    template <class T> void operator()(T &value)
    {
        if (writes)
            write_value(stream, value);
        else
            read_value(stream, value);
    }
    void bytes(void *data, int size)
    {
        if (writes)
            stream->write(data, size);
        else
            stream->read(data, size);
    }
};

// The save is damaged, and nothing more is read of it
void refuse(ObjectStream *stream, const char *why)
{
    if (stream->good())
        moon_fault(why);
    stream->status = STATUS_MISUSE;
}

// A number read that has to be in a range
int read_number(ObjectStream *stream, int least, int most)
{
    int number = least;
    read_value(stream, number);
    if (stream->good() && number >= least && number <= most)
        return number;
    refuse(stream, "a number in it is of something that there isn't");
    return least;
}

// How many of something follow, each of so many bytes at least
int read_count(ObjectStream *stream, unsigned size)
{
    int count = 0;
    read_value(stream, count);
    if (count >= 0 && stream->holds((unsigned)count, size))
        return count;
    refuse(stream, "a count in it is of more than there is");
    return 0;
}

void random_numbers(Both &both)
{
    both(g_random_state);
    both(g_second_random_state);
    both(g_land_random_state);
}

void grids(Both &both)
{
    both.bytes(g_tiles, sizeof g_tiles);
    both.bytes(g_ground_height, sizeof g_ground_height);
    both.bytes(g_tunnel_tile_looks, sizeof g_tunnel_tile_looks);
    both.bytes(g_terrain_kinds, sizeof g_terrain_kinds);
    both.bytes(g_resources, sizeof g_resources);
    both.bytes(g_water_height, sizeof g_water_height);
    both.bytes(g_heights_reached, sizeof g_heights_reached);
    both.bytes(g_heights_taken, sizeof g_heights_taken);
    both.bytes(g_height_halves, sizeof g_height_halves);
    both.bytes(g_tunnel_heights, sizeof g_tunnel_heights);
    both.bytes(g_cell_tiles, sizeof g_cell_tiles);
    both.bytes(g_tiles_with_mines, sizeof g_tiles_with_mines);
    both.bytes(g_tile_nibbles, sizeof g_tile_nibbles);
    both.bytes(g_object_counts_by_cell, sizeof g_object_counts_by_cell);
    both.bytes(g_player_stakes, sizeof g_player_stakes);
    both.bytes(g_cell_darkness, sizeof g_cell_darkness);
    both.bytes(g_region_numbers, sizeof g_region_numbers);
}

// The last search's number: among the regions, each of which has that of the last that saw it, and
// among the vehicles, for room
extern "C" WORD g_region_search_number;
extern "C" WORD g_room_search_number;

// How many ways were looked for in the last ticks, which says how many may be in the next
void search_budgets(Both &both)
{
    for (int i = 0; i < 2; i++) {
        Mean &mean = g_flight_means[i];
        both(mean.sum);
        for (int at = 0; at < mean.numbers.count; at++)
            both(mean.numbers.elements[at]);
    }
}

// What a computer's research would cost: the original writes how fast a weapon fires twice in its
// place, and finds in it after a load what happened to be there
void research_costs(Both &both)
{
    for (int i = 0; i < 16; i++) {
        ResearchAi *ai = g_players[i] ? g_players[i]->get_research_ai() : 0;
        if (!ai)
            continue;
        for (int at = 0; at < ai->weapons_to_research.count; at++)
            both(ai->weapons_to_research.elements[at].research_cost);
        for (int at = 0; at < ai->ammunition_to_research.count; at++)
            both(ai->ammunition_to_research.elements[at].research_cost);
    }
}

// Where the clouds are. The original works out the cells they darken again as it loads, and that
// lets each drift on by a step, so that it rains in other places from then on
void clouds(Both &both)
{
    for (int i = 0; i < 4; i++) {
        const WeatherEffectArray *effects = g_levels[i] ? &g_levels[i]->weather.effects : 0;
        const int there = effects ? effects->count : 0;
        int count = there;
        if (both.writes)
            both(count);
        else
            count = read_count(both.stream, 5 * sizeof(int));
        for (int at = 0; at < count && both.stream->good(); at++) {
            WeatherEffect gone = {}, &effect = at < there ? effects->elements[at] : gone;
            both(effect.centre_x);
            both(effect.centre_y);
            both(effect.drift_x);
            both(effect.drift_y);
            both(effect.strength_now);
        }
    }
}

// The world's objects as they're written: those the levels and the players hold. What only this
// machine's interface still holds, such as a building that's gone, isn't sure to be there when
// what's left out is read
std::vector<CountedObject *> g_world_objects;

// Whether it's something on the map or carried there: a MapObject
bool has_place(CountedObject *object)
{
    return object->class_bits() & (KIND_PLACED | KIND_MOUNTED);
}

void place(Both &both, MapObject &object)
{
    both(object.position.x);
    both(object.position.y);
    both(object.position.z);
    both(object.heading);
    both(object.tilt);
    both(object.roll);
    if (IS_A(&object, OBJECT_BUILDING)) {
        Position &aimed_at = ((Building &)object).target_point;
        both(aimed_at.x);
        both(aimed_at.y);
        both(aimed_at.z);
    }
}

// An object's number, by which the orders of a network game name it (src/objectmap.h). The original
// gives them anew as it loads, which nobody would notice; but one that only a player's interface
// still holds would get one, too, and the next made would have other numbers on each machine
extern "C" int g_next_object_number;

struct Numbered {
    PlacedObject *object;
    DWORD number;
};

void number_again(ObjectStream *stream, const std::vector<Numbered> &all)
{
    if (!(g_turn_flags & TURNS_NETWORK))
        return;
    for (int i = 0; i < stream->read_objects.count; i++) {
        CountedObject *object = stream->read_objects.elements[i].object;
        if (object->class_bits() & KIND_PLACED) {
            ((PlacedObject *)object)->leave_numbered_objects();
            ((PlacedObject *)object)->object_number = 0xffffffff;
        }
    }
    for (size_t i = 0; i < all.size(); i++) {
        all[i].object->object_number = all[i].number;
        if (all[i].number != 0xffffffff)
            all[i].object->join_numbered_objects();
    }
}

// Where each object stands. The load puts them on the ground as it is by then; one that stood there
// while it was levelled, or dug away, is where it was in the game that goes on
void write_places(ObjectStream *stream)
{
    Both both = {stream, true};
    std::vector<MapObject *> objects;
    for (size_t i = 0; i < g_world_objects.size(); i++)
        if (has_place(g_world_objects[i]))
            objects.push_back((MapObject *)g_world_objects[i]);
    write_value(stream, (int)objects.size());
    for (size_t i = 0; i < objects.size(); i++) {
        stream->write_object(objects[i]);
        place(both, *objects[i]);
        if (objects[i]->class_bits() & KIND_PLACED)
            write_value(stream, ((PlacedObject *)objects[i])->object_number);
    }
    write_value(stream, g_next_object_number);
}

const int LEAST_OF_AN_OBJECT = 8;       // bytes: which it is, and its place or its way

void read_places(ObjectStream *stream)
{
    Both both = {stream, false};
    std::vector<Numbered> numbered;
    for (int left = read_count(stream, LEAST_OF_AN_OBJECT); left > 0 && stream->good(); left--) {
        CountedObject *object = stream->read_known_object();
        if (!object || !has_place(object))
            return refuse(stream, "it places an object that there isn't");
        place(both, *(MapObject *)object);
        if (object->class_bits() & KIND_PLACED && ((MapObject *)object)->position.layer() > 1)
            return refuse(stream, "an object is neither on the ground nor below it");
        if (object->class_bits() & KIND_PLACED) {
            Numbered one = {(PlacedObject *)object, 0};
            read_value(stream, one.number);
            numbered.push_back(one);
        }
    }
    int next = 0;
    read_value(stream, next);
    if (!stream->good())
        return;
    number_again(stream, numbered);
    if (g_turn_flags & TURNS_NETWORK)
        g_next_object_number = next;
}

// --- the regions the ways are found through -------------------------------------------

const int SECTORS = 2 * 16 * 16;

typedef std::vector<MapRegion *> Regions;

RegionArray &sector(int number) { return g_sector_regions[number / 16][number % 16]; }

// Which of them each is
typedef std::unordered_map<const MapRegion *, int> Numbers;

void add_region(Regions &regions, Numbers &numbers, MapRegion *region)
{
    if (numbers.insert(std::make_pair(region, (int)regions.size())).second)
        regions.push_back(region);
}

std::vector<Vehicle *> world_vehicles()
{
    std::vector<Vehicle *> found;
    for (size_t i = 0; i < g_world_objects.size(); i++)
        if (IS_A(g_world_objects[i], OBJECT_VEHICLE))
            found.push_back((Vehicle *)g_world_objects[i]);
    return found;
}

void one_region(Both &both, MapRegion &region)
{
    both(region.inner_x);
    both(region.inner_y);
    both(region.ground_kind);
    both(region.way_distance);
    both(region.last_search);
    both(region.edges);
}

bool is_on_map(const MapRegion &region)
{
    const RECT &edges = region.edges;
    return region.inner_x >= 0 && region.inner_x < 256 && region.inner_y >= 0 && region.inner_y < 256
        && edges.left >= 0 && edges.right <= 256 && edges.top >= 0 && edges.bottom <= 256;
}

void write_regions(ObjectStream *stream)
{
    Both both = {stream, true};
    both(g_region_search_number);
    both(g_room_search_number);
    Regions regions;
    Numbers numbers;
    for (int i = 0; i < SECTORS; i++) {
        write_value(stream, sector(i).count);
        for (int at = 0; at < sector(i).count; at++)
            add_region(regions, numbers, sector(i).elements[at].region);
    }
    // Those that are gone from the map, but that a vehicle's way still goes through, and theirs
    const std::vector<Vehicle *> vehicles = world_vehicles();
    const size_t on_map = regions.size();
    for (size_t i = 0; i < vehicles.size(); i++)
        for (int at = 0; at < vehicles[i]->route_regions.count; at++)
            add_region(regions, numbers, vehicles[i]->route_regions.elements[at].region);
    for (size_t i = 0; i < regions.size(); i++)
        for (int at = 0; at < regions[i]->neighbours.count; at++)
            add_region(regions, numbers, regions[i]->neighbours.elements[at].region);
    write_value(stream, (int)(regions.size() - on_map));
    for (size_t i = 0; i < regions.size(); i++)
        one_region(both, *regions[i]);
    for (size_t i = 0; i < regions.size(); i++) {
        const MapRegion &region = *regions[i];
        write_value(stream, region.neighbours.count);
        for (int at = 0; at < region.neighbours.count; at++) {
            write_value(stream, numbers.at(region.neighbours.elements[at].region));
            write_value(stream, region.neighbour_ways.elements[at]);
        }
    }
    write_value(stream, (int)vehicles.size());
    for (size_t i = 0; i < vehicles.size(); i++) {
        Vehicle &vehicle = *vehicles[i];
        stream->write_object(&vehicle);
        write_value(stream, vehicle.way);
        write_value(stream, vehicle.kept_way);
        write_value(stream, vehicle.route);
        write_value(stream, vehicle.room_search_number);
        write_value(stream, vehicle.route_regions.count);
        for (int at = 0; at < vehicle.route_regions.count; at++)
            write_value(stream, numbers.at(vehicle.route_regions.elements[at].region));
    }
}

// The regions the load has worked out are taken off the map
void forget_regions()
{
    for (int i = 0; i < SECTORS; i++)
        for (int at = 0; at < sector(i).count; at++) {
            MapRegion *region = sector(i).elements[at].region;
            region->neighbours.set_size(0, -1, 1);
            region->neighbour_ways.set_size(0, -1, 1);
        }
    for (int i = 0; i < SECTORS; i++)
        sector(i).set_size(0, -1, 1);
}

// The one whose number comes next, or 0: there's no such one, or none at all
MapRegion *read_region(ObjectStream *stream, const Regions &regions)
{
    const size_t number = (size_t)read_number(stream, 0, (int)regions.size() - 1);
    return stream->good() && number < regions.size() ? regions[number] : 0;
}

void read_vehicles_ways(ObjectStream *stream, const Regions &regions)
{
    for (int left = read_count(stream, LEAST_OF_AN_OBJECT); left > 0 && stream->good(); left--) {
        CountedObject *object = stream->read_known_object();
        if (!object || !IS_A(object, OBJECT_VEHICLE))
            return refuse(stream, "it has a way for a vehicle that there isn't");
        Vehicle *vehicle = (Vehicle *)object;
        read_value(stream, vehicle->way);
        read_value(stream, vehicle->kept_way);
        read_value(stream, vehicle->route);
        read_value(stream, vehicle->room_search_number);
        vehicle->route_regions.set_size(0, -1, 1);
        for (int count = read_count(stream, sizeof(int)); count > 0 && stream->good(); count--)
            if (MapRegion *region = read_region(stream, regions))
                vehicle->route_regions.add(region);
    }
}

void read_regions(ObjectStream *stream)
{
    Both both = {stream, false};
    int counts[SECTORS], total = 0;
    both(g_region_search_number);
    both(g_room_search_number);
    for (int i = 0; i < SECTORS; i++)
        total += counts[i] = read_number(stream, 0, 255);
    total += read_count(stream, sizeof(RECT));
    if (!stream->holds(total, sizeof(RECT)))
        return refuse(stream, "it has fewer regions than it says");
    forget_regions();
    Regions regions;
    const RECT nothing = {0, 0, 0, 0};
    for (int i = 0; i < total && stream->good(); i++) {
        regions.push_back(new MapRegion(0, 0, 0, nothing));
        one_region(both, *regions[i]);
        if (!is_on_map(*regions[i]))
            refuse(stream, "a region is off the map");
    }
    int next = 0;
    for (int i = 0; i < SECTORS; i++)
        for (int at = 0; at < counts[i] && next < (int)regions.size(); at++)
            sector(i).add(regions[next++]);
    for (size_t i = 0; i < regions.size() && stream->good(); i++)
        for (int count = read_count(stream, sizeof(int) + sizeof(short)); count > 0 && stream->good(); count--) {
            MapRegion *neighbour = read_region(stream, regions);
            short way = 0;
            read_value(stream, way);
            if (!neighbour)
                break;
            if (neighbour == regions[i])    // (never so, and it couldn't be taken apart)
                refuse(stream, "a region is next to itself");
            else
                regions[i]->link(neighbour, way);
        }
    read_vehicles_ways(stream, regions);
    for (size_t i = 0; i < regions.size(); i++)
        regions[i]->less();
}

}

bool moon_unpacks(Stream *stream)
{
    char some[4096];
    while (stream->good())
        stream->read(some, sizeof some);
    if (stream->status != STATUS_END || !stream->zlib)
        return false;
    // The file's end isn't the packed part's, if something is gone
    stream->zlib->next_out = (BYTE *)some;
    stream->zlib->avail_out = sizeof some;
    stream->zlib->avail_in = 0;
    return inflate(stream->zlib, Z_NO_FLUSH) == Z_STREAM_END;
}

void moon_world_written(ObjectStream *stream)
{
    g_world_objects.clear();
    if (moon_saves_whole)
        g_world_objects.assign(stream->written_objects.elements, stream->written_objects.elements + stream->written_objects.count);
}

void moon_write_left_out(ObjectStream *stream)
{
    if (!moon_saves_whole)
        return;
    write_value(stream, (int)MARK);
    Both both = {stream, true};
    random_numbers(both);
    grids(both);
    search_budgets(both);
    research_costs(both);
    clouds(both);
    write_places(stream);
    write_regions(stream);
    g_world_objects.clear();
}

void moon_note_game(const char *file)
{
    if (moon_saves_whole)
        moon_add_note(file, GAME_NOTE, moon_about_game ? moon_about_game(file) : "");
}

static std::vector<CountedObject *> g_held;

void moon_hold_what_was_read(const char *file, ObjectStream *stream)
{
    std::string about;
    if (!moon_read_note(file, GAME_NOTE, &about))
        return;
    for (int i = 0; i < stream->read_objects.count; i++) {
        CountedObject *object = stream->read_objects.elements[i].object;
        if (has_place(object)) {        // (the players and the levels aren't counted)
            object->add_reference();
            g_held.push_back(object);
        }
    }
}

static void let_go_of_held()
{
    for (size_t i = 0; i < g_held.size(); i++)
        g_held[i]->release_reference();
    g_held.clear();
}

static int read_left_out(ObjectStream *stream)
{
    int mark = 0;
    if (!stream->good() || !stream->can_read())
        return 1;
    read_value(stream, mark);
    if (!stream->good() || mark != MARK)
        return 1;
    Both both = {stream, false};
    random_numbers(both);
    grids(both);
    search_budgets(both);
    research_costs(both);
    clouds(both);
    read_places(stream);
    read_regions(stream);
    return stream->good();
}

int moon_read_left_out(const char *file, ObjectStream *stream)
{
    moon_no_fault();
    int read = read_left_out(stream);
    let_go_of_held();
    if (!read)
        moon_file_refused(file);
    return read;
}
