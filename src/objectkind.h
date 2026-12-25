// The kinds of the objects in a level: what class_bits() returns, and value 0
// of an entry of the parameters, which says what the entry makes
// (docs/FORMATS.md, "Value 0 is the kind of object the entry makes"). A class
// has its base's bits, so an object is of a kind if all of the kind's bits are
// there. Named after our classes, by which each makes (src/kinds.cpp); those of what isn't understood are missing
// (0x4c00101, a vehicle: HarvesterVehicle).
#ifndef E2150_OBJECTKIND_H
#define E2150_OBJECTKIND_H

enum ObjectKind {
    OBJECT_ACTIVE = 0x101,                  // CActive: units, buildings and what's shown as one
    OBJECT_WEAPON = 0x102,                  // Weapon, on another object
    OBJECT_SCENERY = 0x201,                 // Scenery
    OBJECT_MINE = 0x801,                    // Mine: what a minelayer lays
    OBJECT_BUILDING = 0x10101,              // Building
    OBJECT_SHOT = 0x10401,                  // Shot
    OBJECT_UNIT_LIST = 0x20101,             // UnitList: units told what to do as one
    OBJECT_STARTING_POINT = 0x80101,        // a player's
    OBJECT_VEHICLE = 0xc00101,              // Vehicle, and all of the kinds below
    OBJECT_SUPPLY_VEHICLE = 0x1c00101,      // SupplyVehicle
    OBJECT_BUILDER = 0x2c00101,             // BuilderVehicle
    OBJECT_MINELAYER = 0x8c00101,           // MineLayer
    OBJECT_CARRIER = 0x10c00101,            // CarrierVehicle
    OBJECT_REPAIR_VEHICLE = 0x20c00101,     // RepairVehicle
    OBJECT_TRANSPORTER = 0x40c00101,        // Transporter: carries another vehicle
    OBJECT_BUILDING_TRANSPORT = 0x1040101,  // BuildingTransport
    OBJECT_TRANSPORT = 0x4040101            // Transport, a player's, between levels
};

// Whether an object, or what an entry of the parameters makes, is of a kind.
// A macro: as an inlined function it changes what VC6 makes of its callers
#define IS_A(object, kind) (((object)->class_bits() & (kind)) == (kind))
#define MAKES_A(values, kind) (((values)->word & (kind)) == (kind))

#endif
