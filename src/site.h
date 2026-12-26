// A wall or a bridge being built (ConstructionSite): what stands on its tiles
// until it's paid for, and then puts it there.
#ifndef E2150_SITE_H
#define E2150_SITE_H

#include "effects.h"

class PlayerPart;

// 0x9c bytes, kind 0x10201; made by a builder (src/builder.h). Its mesh's
// second animation raises it and takes it away again, the third goes with
// how far it is
class ConstructionSite : public Scenery {
public:
    static const Vftable vftable;

    ConstructionSite *construct();      // the constructor
    ConstructionSite *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void own_release_all();             // slot 14
    int own_put_at_tile(int x, int y, unsigned layer, int facing, int how);  // slot 13: at a tile
    void own_set_footprint_tiles(int what, int x, int y, int layer, int facing);  // slot 326: what
                                        // stands on its tiles set
    int own_tick(int a);                // slot 40: a tick
    int tick_building();                // of building: 1 once it's done
    void set_paying_part(PlayerPart *part);     // the part that pays,
    void set_bridge(int height, signed char kind);      // a bridge's height and kind
    void own_set_planned(CountedObject *object, const Position *, int, int, int);     // slot 322: told what it's to be

    PlayerPart *paying_part;            // the part that pays for it
    Scenery *planned;                   // what it's to be, held
    int ticks_left;                     // the ticks left,
    int all_ticks;                      // of these
    BYTE site_state;                    // its state: 0 it rises, 1 it's built, 2 it goes
    BYTE unknown_7d[3];
    int payment_ticks;                  // the ticks to the next payment, every 20
    int is_short_of_money;              // 1 while the part is short of money
    int payment;                        // what's paid each time
    int paid;                           // paid so far
    int cost;                           // and what it costs
    int bridge_height;                  // a bridge's height
    signed char bridge_kind;            // and its kind (Scenery::put_bridge_part)
    BYTE unknown_99[3];

    __forceinline int take(int amount);
};

#endif
