// What the equipment does that a vehicle carries in a weapon's place
// (EquipmentMount, src/weapon.h). In a header of its own, for the few files that
// ask: how VC6 compiles others depends on how much their headers declare.
#ifndef E2150_EQUIPMENT_H
#define E2150_EQUIPMENT_H

// EquipmentMount::equipment_kinds
enum EquipmentKind {
    EQUIPMENT_RAISES_RANK = 1,
    EQUIPMENT_RADAR = 2,
    EQUIPMENT_JAMS = 4,                 // the others' radar
    EQUIPMENT_HIDES = 8,
    EQUIPMENT_REPAIRS_FASTER = 0x10,
    EQUIPMENT_SHIELDS_FASTER = 0x20
};

#endif
