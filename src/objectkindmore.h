// The rest of the kinds of objects (src/objectkind.h has the first of them and says
// what they are; src/kinds.cpp makes each). Apart from them because with more
// constants in that one VC6 compiles SelectionPage's functions in src/pages.cpp
// otherwise than the game's.
#ifndef E2150_OBJECTKINDMORE_H
#define E2150_OBJECTKINDMORE_H

#include "objectkind.h"

enum MoreObjectKinds {
    // On another object, as OBJECT_WEAPON
    OBJECT_REPAIR_PART = 0x202,             // RepairPart: it repairs or captures
    OBJECT_WORKING_MOUNT = 0x402,           // WorkingMount: what a carrier carries with
    OBJECT_EQUIPMENT = 0x802,               // EquipmentMount: radars, screamers, shadows ...
    OBJECT_TRANSPORTER_MOUNT = 0x2002,      // TransporterMount

    OBJECT_WATCHING_SCENERY = 0x20201,      // WatchingScenery
    OBJECT_TIMED_EFFECT = 0x401,            // TimedEffect: gone after some ticks
    OBJECT_GROUND_MARK = 0x20401,           // GroundMark

    OBJECT_HARVESTER = 0x4c00101,           // HarvesterVehicle
    OBJECT_FLYING_TRANSPORT = 0x40101,      // FlyingTransport, and the two below
    OBJECT_MONEY_TRANSPORT = 0x2040101      // MoneyTransport; OBJECT_BUILDING_TRANSPORT
};

#endif
