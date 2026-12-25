// The classes a saved game holds, by kind: for each a record in a list
// (g_object_kinds) that a static constructor puts there as the program
// starts, with a function that makes an empty object of the class. An object
// is saved as its kind (slot 0) and then its own fields (slot 2, write_by_kind);
// read_by_kind reads a kind, finds its record and has it make the object, whose
// slot 1 reads the fields back. The kinds are bits: 0x101 is a unit or a
// building, 0xc00101 a vehicle, 0x10101 a building.
#include <windows.h>
#include "address.h"
#include "string.h"
#include "player.h"
#include "mission.h"
#ifdef PORT                             // for the classes' sizes
#include "ai.h"
#include "artefact.h"
#include "building.h"
#include "builder.h"
#include "carrier.h"
#include "command.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "objects.h"
#include "repair.h"
#include "script.h"
#include "shot.h"
#include "site.h"
#include "transport.h"
#include "transporter.h"
#include "unit.h"
#include "unitbase.h"
#include "vehicle.h"
#include "vehicle731b44.h"
#include "weapon.h"
#endif

// Where the objects' room comes from: the heap (allocate_cleared), or a pool
// (src/pool.cpp)
#define HEAP(size) allocate_cleared(size)
#define FROM(pool) \
    extern "C" void *__stdcall pool(unsigned size)
FROM(allocate_shot);
FROM(allocate_ground_mark);
FROM(allocate_held_ground_mark);
FROM(allocate_debris);
FROM(allocate_puff_source);
FROM(allocate_building_beam);
FROM(allocate_link_beam);
FROM(allocate_timed_steps);
FROM(allocate_command);
FROM(allocate_mine);

// A class: the function that makes one, its constructor (without arguments;
// a __thiscall, which __fastcall with one argument is) and its record
#define MADE(kind, size, room, constructor, make, add_, record)                 \
    extern "C" CountedObject *__fastcall constructor(CountedObject *object);    \
    extern "C" ObjectMaker record;                                              \
    extern "C" CountedObject *make()                                            \
    {                                                                           \
        CountedObject *object = (CountedObject *)room(size);                    \
        return object ? constructor(object) : 0;                                \
    }                                                                           \
    extern "C" void add_()                                                      \
    {                                                                           \
        record.add(kind, size, make);                                           \
    }

// The same with the class's slot 0, which returns its kind and reads nothing
// of the object
#define KIND(kind, size, room, constructor, make, getter, add_, record)         \
    extern "C" unsigned getter()                                                \
    {                                                                           \
        return kind;                                                            \
    }                                                                           \
    MADE(kind, size, room, constructor, make, add_, record)

// MapObject
MADE(0x0, ROOM_OF(MapObject, 0x3c), HEAP, FUN_004767c0, make_empty_map_object, add_map_object_kind,
     g_map_object_kind)
// PlacedObject
MADE(0x1, ROOM_OF(PlacedObject, 0x68), HEAP, FUN_00546520, make_empty_placed_object, add_placed_object_kind,
     g_placed_object_kind)
// Mount
KIND(0x2, ROOM_OF(Mount, 0x68), HEAP, FUN_0045dac0, make_empty_mount,
     kind_of_mount, add_mount_kind, g_mount_kind)
// CActive
KIND(0x101, ROOM_OF(CActive, 0xf4), HEAP, FUN_0040bb80, make_empty_c_active,
     kind_of_c_active, add_c_active_kind, g_c_active_kind)
// TimedEffect
KIND(0x401, ROOM_OF(TimedEffect, 0x70), HEAP, FUN_0045c2d0, make_empty_timed_effect,
     kind_of_timed_effect, add_timed_effect_kind, g_timed_effect_kind)
// MarkedUnit
KIND(0x80101, ROOM_OF(MarkedUnit, 0xf4), HEAP, FUN_00546280, make_empty_marked_unit,
     kind_of_marked_unit, add_marked_unit_kind, g_marked_unit_kind)
// FlyingTransport
KIND(0x40101, ROOM_OF(FlyingTransport, 0x108), HEAP, FUN_00553f00, make_empty_flying_transport,
     kind_of_flying_transport, add_flying_transport_kind, g_flying_transport_kind)
// ScriptedUnit
KIND(0x400101, ROOM_OF(ScriptedUnit, 0x11c), HEAP, FUN_00535190, make_empty_scripted_unit,
     kind_of_scripted_unit, add_scripted_unit_kind, g_scripted_unit_kind)
// PlacedEffect
KIND(0x100401, ROOM_OF(PlacedEffect, 0x78), HEAP, FUN_0045c450, make_empty_placed_effect,
     kind_of_placed_effect, add_placed_effect_kind, g_placed_effect_kind)
// GameInterface
KIND(0x104, ROOM_OF(GameInterface, 0x870), HEAP, FUN_0047b4b0, make_empty_game_interface,
     kind_of_game_interface, add_game_interface_kind, g_game_interface_kind)
// Mission
int Mission::own_class_bits()
{
    return 0x2004;
}
MADE(0x2004, ROOM_OF(Mission, 0xb4), HEAP, FUN_00590150, make_empty_mission, add_mission_kind,
     g_mission_kind)
// Level
int Level::own_class_bits()
{
    return 0x4004;
}
// (its constructor takes two arguments, both 0 here)
extern "C" ObjectMaker g_level_kind;
extern "C" CountedObject *make_empty_level()
{
    Level *object = (Level *)HEAP(ROOM_OF(Level, 0x1c4));
    return (CountedObject *)(object ? object->construct(0, 0) : 0);
}
extern "C" void add_level_kind()
{
    g_level_kind.add(0x4004, ROOM_OF(Level, 0x1c4), make_empty_level);
}
// ResearchAi
int ResearchAi::own_class_bits()
{
    return 0x1004;
}
MADE(0x1004, ROOM_OF(ResearchAi, 0xe0), HEAP, FUN_005735f0, make_empty_research_ai, add_research_ai_kind,
     g_research_ai_kind)
// Player
int Player::own_class_bits()
{
    return 0x404;
}
MADE(0x404, ROOM_OF(Player, 0x2f0), HEAP, FUN_0046b990, make_empty_player, add_player_kind,
     g_player_kind)
// PartAi
int PartAi::own_class_bits()
{
    return 0x804;
}
MADE(0x804, ROOM_OF(PartAi, 0x2cc), HEAP, FUN_00578b10, make_empty_part_ai, add_part_ai_kind,
     g_part_ai_kind)
// PlayerPart
int PlayerPart::own_class_bits()
{
    return 0x204;
}
MADE(0x204, ROOM_OF(PlayerPart, 0x2cc), HEAP, FUN_004c73b0, make_empty_player_part, add_player_part_kind,
     g_player_part_kind)
// Transport
KIND(0x4040101, ROOM_OF(Transport, 0x154), HEAP, FUN_00556e70, make_empty_transport,
     kind_of_transport, add_transport_kind, g_transport_kind)
// MoneyTransport
KIND(0x2040101, ROOM_OF(MoneyTransport, 0x11c), HEAP, FUN_00556310, make_empty_money_transport,
     kind_of_money_transport, add_money_transport_kind, g_money_transport_kind)
// BuildingTransport
KIND(0x1040101, ROOM_OF(BuildingTransport, 0x14c), HEAP, FUN_005546e0, make_empty_building_transport,
     kind_of_building_transport, add_building_transport_kind, g_building_transport_kind)
// LoadedScript
KIND(0x20004, ROOM_OF(LoadedScript, 0x19c), HEAP, FUN_006ce8a0, make_empty_loaded_script,
     kind_of_loaded_script, add_loaded_script_kind, g_loaded_script_kind)
// Artefact
KIND(0x1020201, ROOM_OF(Artefact, 0x80), HEAP, FUN_004163d0, make_empty_artefact,
     kind_of_artefact, add_artefact_kind, g_artefact_kind)
// WeaponChange
KIND(0x1002, ROOM_OF(WeaponChange, 0x80), HEAP, FUN_005507a0, make_empty_weapon_change,
     kind_of_weapon_change, add_weapon_change_kind, g_weapon_change_kind)
// RepairPart
KIND(0x202, ROOM_OF(RepairPart, 0x70), HEAP, FUN_0052e2e0, make_empty_repair_part,
     kind_of_repair_part, add_repair_part_kind, g_repair_part_kind)
// WorkingMount
KIND(0x402, ROOM_OF(WorkingMount, 0x6c), HEAP, FUN_0045bef0, make_empty_working_mount,
     kind_of_working_mount, add_working_mount_kind, g_working_mount_kind)
// EquipmentMount
KIND(0x802, ROOM_OF(EquipmentMount, 0x74), HEAP, FUN_00497880, make_empty_equipment_mount,
     kind_of_equipment_mount, add_equipment_mount_kind, g_equipment_mount_kind)
// BuildingBeam
KIND(0x2100401, ROOM_OF(BuildingBeam, 0x90), allocate_building_beam, FUN_00416b80, make_empty_building_beam,
     kind_of_building_beam, add_building_beam_kind, g_building_beam_kind)
// ConstructionSite
KIND(0x10201, ROOM_OF(ConstructionSite, 0x9c), HEAP, FUN_00439470, make_empty_construction_site,
     kind_of_construction_site, add_construction_site_kind, g_construction_site_kind)
// UnitCommand
KIND(0x8004, ROOM_OF(UnitCommand, 0x28), allocate_command, FUN_00455a60, make_empty_unit_command,
     kind_of_unit_command, add_unit_command_kind, g_unit_command_kind)
// Mine
KIND(0x801, ROOM_OF(Mine, 0x74), allocate_mine, FUN_00497ec0, make_empty_mine,
     kind_of_mine, add_mine_kind, g_mine_kind)
// BuilderVehicle
KIND(0x2c00101, ROOM_OF(BuilderVehicle, 0x238), HEAP, FUN_0043a0d0, make_empty_builder_vehicle,
     kind_of_builder_vehicle, add_builder_vehicle_kind, g_builder_vehicle_kind)
// RepairVehicle
KIND(0x20c00101, ROOM_OF(RepairVehicle, 0x1c0), HEAP, FUN_0052e880, make_empty_repair_vehicle,
     kind_of_repair_vehicle, add_repair_vehicle_kind, g_repair_vehicle_kind)
// MineLayer
KIND(0x8c00101, ROOM_OF(MineLayer, 0x1d8), HEAP, FUN_00531f70, make_empty_mine_layer,
     kind_of_mine_layer, add_mine_layer_kind, g_mine_layer_kind)
// HarvesterVehicle
KIND(0x4c00101, ROOM_OF(HarvesterVehicle, 0x1d0), HEAP, FUN_00498c60, make_empty_harvester_vehicle,
     kind_of_harvester_vehicle, add_harvester_vehicle_kind, g_harvester_vehicle_kind)
// CarrierVehicle
KIND(0x10c00101, ROOM_OF(CarrierVehicle, 0x1c8), HEAP, FUN_00459380, make_empty_carrier_vehicle,
     kind_of_carrier_vehicle, add_carrier_vehicle_kind, g_carrier_vehicle_kind)
// SupplyVehicle
KIND(0x1c00101, ROOM_OF(SupplyVehicle, 0x1e0), HEAP, FUN_0054c4f0, make_empty_supply_vehicle,
     kind_of_supply_vehicle, add_supply_vehicle_kind, g_supply_vehicle_kind)
// UnitPart
KIND(0x80000000, ROOM_OF(UnitPart, 0x3c), HEAP, FUN_0055ae50, make_empty_unit_part,
     kind_of_unit_part, add_unit_part_kind, g_unit_part_kind)
// Building
KIND(0x10101, ROOM_OF(Building, 0x2f4), HEAP, FUN_004172e0, make_empty_building,
     kind_of_building, add_building_kind, g_building_kind)
// UnitList
KIND(0x20101, ROOM_OF(UnitList, 0x160), HEAP, FUN_004c12d0, make_empty_unit_list,
     kind_of_unit_list, add_unit_list_kind, g_unit_list_kind)
// Vehicle
KIND(0xc00101, ROOM_OF(Vehicle, 0x198), HEAP, FUN_004a59b0, make_empty_vehicle,
     kind_of_vehicle, add_vehicle_kind, g_vehicle_kind)
// LinkBeam
KIND(0x1100401, ROOM_OF(LinkBeam, 0x80), allocate_link_beam, FUN_0055b000, make_empty_link_beam,
     kind_of_link_beam, add_link_beam_kind, g_link_beam_kind)
// Debris
KIND(0x40401, ROOM_OF(Debris, 0x8c), allocate_debris, FUN_004620e0, make_empty_debris,
     kind_of_debris, add_debris_kind, g_debris_kind)
// HeldGroundMark
KIND(0x1020401, ROOM_OF(HeldGroundMark, 0x8c), allocate_held_ground_mark, FUN_0045f5a0,
     make_empty_held_ground_mark,
     kind_of_held_ground_mark, add_held_ground_mark_kind, g_held_ground_mark_kind)
// Shot
KIND(0x10401, ROOM_OF(Shot, 0x138), allocate_shot, FUN_0049ba30, make_empty_shot,
     kind_of_shot, add_shot_kind, g_shot_kind)
// WatchingScenery
KIND(0x20201, ROOM_OF(WatchingScenery, 0x70), HEAP, FUN_0054faf0, make_empty_watching_scenery,
     kind_of_watching_scenery, add_watching_scenery_kind, g_watching_scenery_kind)
// TimedSteps
KIND(0x10004, ROOM_OF(TimedSteps, 0x2c), allocate_timed_steps, FUN_004b7cd0, make_empty_timed_steps,
     kind_of_timed_steps, add_timed_steps_kind, g_timed_steps_kind)
// GroundMark
KIND(0x20401, ROOM_OF(GroundMark, 0x74), allocate_ground_mark, FUN_0045eaf0, make_empty_ground_mark,
     kind_of_ground_mark, add_ground_mark_kind, g_ground_mark_kind)
// Weapon
KIND(0x102, ROOM_OF(Weapon, 0x104), HEAP, FUN_0044c760, make_empty_weapon,
     kind_of_weapon, add_weapon_kind, g_weapon_kind)
// PuffSource
KIND(0x80401, ROOM_OF(PuffSource, 0xac), allocate_puff_source, FUN_00544f50, make_empty_puff_source,
     kind_of_puff_source, add_puff_source_kind, g_puff_source_kind)
// Scenery
KIND(0x201, ROOM_OF(Scenery, 0x6c), HEAP, FUN_004bdae0, make_empty_scenery,
     kind_of_scenery, add_scenery_kind, g_scenery_kind)
// TransporterMount
KIND(0x2002, ROOM_OF(TransporterMount, 0x6c), HEAP, LS_00550020, make_empty_transporter_mount,
     kind_of_transporter_mount, add_transporter_mount_kind, g_transporter_mount_kind)
// Transporter
KIND(0x40c00101, ROOM_OF(Transporter, 0x1c0), HEAP, LS_00550240, make_empty_transporter,
     kind_of_transporter, add_transporter_kind, g_transporter_kind)
