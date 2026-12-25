// The marks on the map's tiles (src/marks.cpp): what the interface draws
// over the terrain where an order would go, where the builders and the
// buildings waiting will work, how far the buildings reach. A mark is 5 bits
// of a tile's word (g_tiles), from 22 on the surface and from 27 in
// the tunnels, that picks its picture from g_mark_pictures.
#ifndef E2150_MARKS_H
#define E2150_MARKS_H

#include <windows.h>
#include "array.h"
#include "position.h"

class PlayerPart;
class MapObject;
class Building;
class CActive;
class BuilderVehicle;
class MineLayer;
class Vehicle;
class UnitCommand;
class OrderedVehicle;

// The marks' pictures, by the mark
extern "C" int g_mark_pictures[63];     // by the mark; cleared with each level; OrderMarks::set_mark_pictures
                                        // and the editor fill it

// How far a building reaches (0x10 bytes; OrderMarks::find_reaches)
struct BuildingReach {
    Position tile;                      // the tile, and its layer
    int first_reach;                    // two distances, in tiles: BuildingValues's
    int second_reach;                   // field_e8 and field_ec
};

// Them (0x14 bytes)
class __declspec(novtable) BuildingReachArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual BuildingReachArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    typedef BuildingReach Element;

    BuildingReach *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Its base
class BuildingReachArrayBase { public: static const Vftable vftable; };

// What one order marks (0x6c bytes)
class __declspec(novtable) OrderMark {
public:
    virtual OrderMark *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderMark *construct_called();      // the constructor
    __forceinline void construct();     // and inline
    __forceinline void destroy();       // the destructor, inline
    void destruct();                    // the destructor
    OrderMark *assign(const OrderMark *from);                   // the assignment

    int mark_kind;                      // what it marks: 0 a building, 1 a tile a building's
                                        // vehicle goes to, 2 a work's place, 3 and on lists of points
                                        // (OrderMarks::show_mark)
    int place_owner;                    // whose place it is: 0 its own
    UnitCommand *command;               // the command, held
    MapObject *building;                // the building's entry, held
    int tile_x;                         // the tile,
    int tile_y;
    int tile_layer;                     // its layer,
    int direction;                      // the direction
    int placing_answer;                 // what Building::can_stand_at, Building::can_carry_at or
                                        // can_do_work_at says of it
    int mark_possible;                  // the marks: where it can be,
    int mark_impossible;                // and where it can't
    PositionArray tiles;                // the tiles; each one's third word how it is
    int is_area;
    BYTE ground_kinds;
    Position line_start;                // the two ends,
    Position second_tile;
    Position builder_place;             // and where the builder is,
    int builder_direction;              // its direction, or -1
    Position last_tile;                 // the tile marked last
    MapObject *target;                  // the target, held
};

// The marks (0x14 bytes)
class __declspec(novtable) OrderMarkArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual OrderMarkArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderMarkArray *FUN_0053f090();     // the constructor: empty
    void destruct();                    // the destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize
    __forceinline void remove_at(int index);

    typedef OrderMark Element;
    OrderMark *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Its base
class OrderMarkArrayBase { public: static const Vftable vftable; };

// One unit's, or the player's buildings ordered (0x30 bytes)
class __declspec(novtable) OrderedUnitMarks {
public:
    virtual OrderedUnitMarks *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderedUnitMarks *construct();      // the constructor
    OrderedUnitMarks *assign(const OrderedUnitMarks *from);        // the assignment

    int source;                         // 0 the player's, 1 a unit's commands', 2 where a
                                        // building's vehicles gather
    int current_count;                  // how many of the marks are of the unit's command
                                        // being carried out
    CActive *unit;                      // the unit, held
    int last_first_order;
    int last_order_count;
    int last_repeats;
    OrderMarkArray marks;
};

// Them all (0x14 bytes)
class __declspec(novtable) OrderedUnitMarksArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual OrderedUnitMarksArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    typedef OrderedUnitMarks Element;
    __forceinline void remove_at(int index);
    __forceinline void remove_all();

    OrderedUnitMarks *elements;         // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Its base
class OrderedUnitMarksArrayBase { public: static const Vftable vftable; };

// Where the interface shows an order's place: a building's to be put, a
// line's, an area's (0xac bytes; a member of the game's interface and of
// the map editor)
class __declspec(novtable) OrderMarks {
public:
    virtual OrderMarks *deleting_destructor(unsigned flags);  // the deleting destructor


    OrderMarks *construct();            // the constructor
    void destruct();                    // the destructor
    void let_go_of_level(Level *level);         // what's in a level let go of

    void remake();                      // all of them again, the pictures too
    void let_go();                      // nothing held any more
    void set_part(PlayerPart *part);            // another player's part's
    void FUN_00538cf0(Level *level);     // (not among what's decompiled)

    // An order's place begun: layers, the layers it can be in; command, its
    // type. One for each kind there is (src/orderplace.h):
    void begin_tile(BYTE layers, int shown, int command);
    void begin_area(BYTE layers, int command);          // a line, a tile wide
    void begin_second_area(BYTE layers, int command);   // or two
    void begin_wide_bridge(BYTE layers);
    void begin_narrow_bridge(BYTE layers);
    void FUN_00539450(BYTE layers);     // a tunnel two tiles wide,
    void FUN_00539490(BYTE layers);     // and one
    void begin_line(BYTE layers, int command);          // a rectangle
    void begin_building(int entry, BYTE layers);
    void begin_builder_building(MapObject *builder, BYTE layers);
    // A command's marks and which builders it's for
    void find_command_marks(int command, int *is_area, BYTE *kinds, int *mark, int *other,
                            MapObject *builder);

    int place_over_tile(int x, int y, int layer, int keys, int always, int player);
                                        // the cursor to show over a tile, for a player
                                        // (-1: the one shown); always: even if it's there
    // The marks where a building can be put, by its tile and layer: whether
    // it was given
    int give_place(int x, int y, int layer);
    void turn_building();               // the building turned
    void hide_place();                  // no longer shown
    // Where it is: the tile; the two; and with the entry and the direction
    void get_tile(Position *tile);
    void get_ends(Position *from, Position *to);
    void get_building_place(int *entry, Position *tile, int *direction);

    // Marked, or no longer
    void mark_tiles_by_sight(PositionArray *tiles, int layer, int mark, int other, int on);
    void mark_bridge_tiles(PositionArray *tiles, int layer, int on);
    void mark_tiles(PositionArray *tiles, int layer, int on);
    // The same where a mark needs a kind of ground: by kinds, bits
    void keep_possible_tiles(RECT edges, int border, PositionArray *tiles,
                             int layer, int is_area, int kinds);  // found, not marked
    void mark_order_tiles(RECT edges, int border, PositionArray *tiles,
                          int is_area, int kinds, int mark, int other, int on);
    void mark_area(RECT edges, int border,
                   const Position *from, const Position *to, int layer, int is_area,
                   int kinds, int other, int mark, int on);
    // The two rectangles left of one between two corners as the corner at tile moves by a side
    void resize_marked_area(RECT edges, int border, const Position *from, const Position *to,
                            int layer, const Position *tile, int side, int is_area, int kinds,
                            int other, int mark, int on);
    void mark_footprint(const RECT *edges, MapObject *building, const Position *tile,
                        int direction, int how, int on);
    void mark_tile(const Position *tile, int how, int on);
    void mark_target(MapObject *object, Position *tile, int mark, int on);
    void mark_bridge_starts(int on);    // the tiles in shown_tiles a bridge can begin at

    void show_place_again();            // the order's place again
    int has_place();                    // whether it has a place yet
    void forget_place();                // forgotten: placed again the next time
    void refresh();                     // every 10 or 15 calls: brought up to date
    void set_mark_pictures();           // the marks' pictures

    // The rectangle the player drags drawn, or taken away
    void draw_drag_rectangle(int drawn, const Position *from, const Position *to, int camera,
                             BYTE keys);
    void draw_straight_drag_rectangle(int drawn, const Position *from, const Position *to, BYTE keys);
    void draw_camera_drag_rectangle(int drawn, const Position *from, const Position *to, int camera,
                                    BYTE keys);

    void show_reaches();                // the buildings' reach shown or not,
    void refresh_reaches(int found);    // and again
    void find_reaches();                // and found
    void mark_reaches(int on);
    void mark_reach(const BuildingReach *source, int distance, int mark);
    void toggle_ground_marks();         // the marks of the ground's bit 19 shown or not
    void mark_ground_bits(int on);
    void switch_orders();               // the orders shown or not,
    void switch_all_orders();           // and every unit's
    void selection_changed();           // brought up to date, what's selected having changed
    void mark_ordered_buildings(OrderedUnitMarks *orders);
    void mark_own_work(CActive *unit, OrderedUnitMarks *orders);        // what it does of itself
    void set_building_mark(OrderMark *mark, const OrderedVehicle *ordered, int own);
    void mark_unit_orders(CActive *unit, OrderedUnitMarks *orders);
    int mark_command(MapObject *unit, UnitCommand *command, int now, OrderMark *mark);
    // A builder's command, and that of one that lays
    int mark_builder_order(BuilderVehicle *builder, UnitCommand *command, int now,
                           OrderMark *mark);
    int mark_layer_order(MineLayer *layer, UnitCommand *command, int now,
                         OrderMark *mark);
    void mark_gathering_point(CActive *unit, OrderedUnitMarks *orders);
    BYTE refresh_orders();              // the orders again: bit 0 one new, 1 one gone
    // One's: the player's orders from the orbit, and a unit's commands
    BYTE refresh_ordered_buildings(OrderedUnitMarks *orders);
    BYTE refresh_unit_orders(OrderedUnitMarks *orders);
    // A carrier's own target and tiles marked too
    void refresh_own_work(OrderedUnitMarks *orders, BYTE *found);
    int drop_done_builder_points(BuilderVehicle *builder, OrderMark *mark, BYTE *gone);
    int drop_done_layer_points(MineLayer *layer, OrderMark *mark, BYTE *gone);
    // The same for a unit that carries: its target, or the tiles it takes
    // from and brings to (marks 9, 10 and 11)
    int refresh_carrier_mark(Vehicle *unit, OrderMark *mark, BYTE *gone);
    BYTE refresh_gathering_point(OrderedUnitMarks *orders);
    void mark_orders_called(int on);
    void mark_one_called(OrderedUnitMarks *orders, int on);
    void show_mark(OrderMark *mark, int on);
    void show_changes(BYTE what);
    // Where a building of kind 7 can be, in the rectangle
    void mark_water_base_places(const RECT *tiles, int layer, int direction, int on);
    void follow_camera(int with_building);      // the places shown again where the camera is
                                        // now, and the building held

    __forceinline void mark_orders(int on);
    __forceinline void mark_all(int on);
    __forceinline void mark_building(int on);
    __forceinline void mark_between(int on);
    __forceinline void show();
    __forceinline int waits() const;
    __forceinline void clear_found();

    int calls_to_refresh;               // how many calls of refresh before it does its work
    BYTE place_kind;                    // the order's place's kind, from PLACE_TILE on
                                        // (src/orderplace.h)
    BYTE place_layers;                  // the layers it can be in: 1, 2 or 3 for both
    int place_shown;                    // whether PLACE_TILE's is shown
    int is_area;
    BYTE ground_kinds;
    int mark_possible;                  // the mark, where it can be
    int mark_impossible;                // and where it can't
    PlayerPart *marked_part;            // the part shown
    BYTE order_step;                    // how far the order's come, from STEP_NONE on
                                        // (src/orderplace.h)
    PositionArray tiles;                // the tiles; each one's third word how it is
    Position marked_tile;               // the tile, and its layer
    Position other_end;                 // the other end's
    BYTE tile_states;                   // what Building::can_stand_at and the like said of the tile
    int building_entry;                 // the entry of the building held
    int field_50;                       // saved, and not seen used
    MapObject *object;                  // one of it, held
    int building_direction;             // its direction, 0 to 3
    MapObject *builder;                 // PLACE_CARRIED_BUILDING's builder, held
    SavedRect shown_tiles;                     // the tiles the camera shows
    int reaches_shown;                  // whether the buildings' reach is shown
    BuildingReachArray reaches;
    int ground_marks_shown;             // and the ground's bit 19
    int orders_shown;                   // and the orders,
    int all_orders_shown;               // every unit's
    OrderedUnitMarksArray units;
    int ordered_building_count;         // how many of the player's buildings are ordered
};

// A mark and the lot of them written to a stream and read from one
extern "C" Stream *__stdcall write_order_mark(Stream *stream, OrderMark *mark);
extern "C" Stream *__stdcall read_order_mark(Stream *stream, OrderMark *mark);
extern "C" Stream *__stdcall write_order_marks(Stream *stream, OrderMarks *marks);
extern "C" Stream *__stdcall read_order_marks(Stream *stream, OrderMarks *marks);

#endif
