// The vehicles that repair, capture and paint (RepairVehicle, src/repair.h)
// and the part they do it with: the actions taken up, and the tick that does
// them, by state.
#include <windows.h>
#include "repair.h"
#include "building.h"
#include "mesh.h"
#include "player.h"
#include "production.h"
#include "serial.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const DAT_007355dc = 0;

// The tile slot 217 found, which 218 and 219 return the rest of
extern "C" Position DAT_00781468;

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(RepairPart *part, int frame)
{
    if (frame < part->mesh->frames(2))
        part->animation_frames[2] = (BYTE)frame;
}

// A unit or a building that's there: bits 1 and 2 of +4
static __forceinline int is_there(CActive *object)
{
    return (object->class_bits() & 0x101) == 0x101 && object->flags & 2
        && object->flags & 4;
}

static __forceinline int is_building(CountedObject *object)
{
    return (object->class_bits() & 0x10101) == 0x10101;
}

static __forceinline int is_vehicle(CountedObject *object)
{
    return (object->class_bits() & 0xc00101) == 0xc00101;
}

static __forceinline void hold(RepairPart *&slot, MapObject *object)
{
    CountedObject *old = slot;
    slot = (RepairPart *)object;
    if (object)
        ++object->references;
    if (old)
        old->give_up();
}

// --- the part ---------------------------------------------------------------

RepairPart *RepairPart::construct()
{
    Class_0072f50c::construct();
    set_vftable(this, &vftable);
    field_6c = 1;
    field_6d = 0;
    return this;
}

int RepairPart::FUN_0052e300()
{
    return entry_values[0x4c / 4] & 0x1;
}

int RepairPart::FUN_0052e310()
{
    return entry_values[0x4c / 4] & 0x2;
}

int RepairPart::FUN_0052e320()
{
    return entry_values[0x4c / 4] & 0x4;
}

int RepairPart::FUN_0052e330()
{
    return entry_values[0x4c / 4] & 0x8;
}

int RepairPart::LS_0052ee80()
{
    return entry_values[0x4c / 4] & 0x40;
}

int RepairPart::LS_0052ee90()
{
    return entry_values[0x4c / 4] & 0x80;
}

int RepairPart::FUN_0052e340()
{
    return entry_values[0x4c / 4] & 0x10;
}

RepairPart *RepairPart::FUN_0052e350(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int RepairPart::FUN_0052e380(Stream *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_68);
    read_value(stream, field_6c);
    read_value(stream, field_6d);
    return 1;
}

int RepairPart::FUN_0052e3e0(Stream *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_68);
    write_value(stream, field_6c);
    write_value(stream, field_6d);
    return 1;
}

int RepairPart::FUN_0052e450(int a)
{
    if (!FUN_0045e7d0(a))
        return 0;
    if (field_6d & 1 && FUN_0045e980())
        field_6d &= ~1;
    return 1;
}

void RepairPart::FUN_0052e490()
{
    field_68 = entry_values[0x7c / 4] - entry_values[0x78 / 4];
    show_frame(this, entry_values[0x78 / 4]);
    field_6c = 1;
    set_flags(0x10);
}

void RepairPart::FUN_0052e4d0()
{
    field_68 = entry_values[0x84 / 4] - entry_values[0x80 / 4];
    show_frame(this, entry_values[0x80 / 4]);
    field_6c = 1;
    set_flags(0x10);
}

void RepairPart::FUN_0052e510()
{
    int from = entry_values[0x88 / 4];
    int to = entry_values[0x8c / 4];
    show_frame(this, from);
    if (from < to) {
        field_6c = 1;
        field_68 = to - from;
    } else {
        field_6c = -1;
        field_68 = from - to;
    }
    set_flags(0x10);
}

void RepairPart::FUN_0052e560()
{
    field_68 = entry_values[0x94 / 4] - entry_values[0x90 / 4];
    show_frame(this, entry_values[0x90 / 4]);
    field_6c = 1;
    set_flags(0x10);
}

void RepairPart::FUN_0052e5b0()
{
    field_68 = entry_values[0x9c / 4] - entry_values[0x98 / 4];
    show_frame(this, entry_values[0x98 / 4]);
    field_6c = 1;
    set_flags(0x10);
}

void RepairPart::FUN_0052e600()
{
    int from = entry_values[0xa0 / 4];
    int to = entry_values[0xa4 / 4];
    show_frame(this, from);
    if (from < to) {
        field_6c = 1;
        field_68 = to - from;
    } else {
        field_6c = -1;
        field_68 = from - to;
    }
    set_flags(0x10);
}

void RepairPart::FUN_0052e660()
{
    field_68 = entry_values[0xac / 4] - entry_values[0xa8 / 4];
    show_frame(this, entry_values[0xa8 / 4]);
    field_6c = 1;
    set_flags(0x10);
}

void RepairPart::FUN_0052e6b0()
{
    field_68 = entry_values[0xb4 / 4] - entry_values[0xb0 / 4];
    show_frame(this, entry_values[0xb0 / 4]);
    field_6c = 1;
    set_flags(0x10);
}

void RepairPart::FUN_0052e700()
{
    int from = entry_values[0xb8 / 4];
    int to = entry_values[0xbc / 4];
    show_frame(this, from);
    if (from < to) {
        field_6c = 1;
        field_68 = to - from;
    } else {
        field_6c = -1;
        field_68 = from - to;
    }
    set_flags(0x10);
}

int RepairPart::FUN_0052e760()
{
    if (field_68 > 0) {
        field_68--;
        show_frame(this, animation_frames[2] + field_6c);
        return 1;
    }
    clear_flags(0x10);
    return 0;
}

int RepairPart::FUN_0052e7b0(int heading)
{
    if (!field_5c) {
        int turn = (BYTE)(heading - FUN_0045e660());
        signed char off = turn - field_56;
        return (BYTE)(off < 0 ? -off : off) <= field_58 - 3;
    }
    return 1;
}

int RepairPart::FUN_0052e800(int heading)
{
    Angles to;
    Angles from;
    to.heading = 0;
    to.field_1 = 0;
    to.field_2 = 0;
    from.heading = 0;
    from.field_1 = 0;
    from.field_2 = 0;
    field_6d &= ~1;
    to.heading = heading;
    from.heading = FUN_0045e640();
    return Class_0072f50c::FUN_0045e810(&from, &to);
}

void RepairPart::FUN_0052e850()
{
    field_6d |= 1;
}

// --- the vehicle ------------------------------------------------------------

extern "C" void __cdecl FUN_0052e860()
{
    DAT_00781468.copy(Position(0, 0, 0));
}

RepairVehicle *RepairVehicle::construct()
{
    Vehicle::construct();
    repair_part = 0;
    work_object = 0;
    field_1aa.copy(Position(0, 0, 0));
    set_vftable(this, &vftable);
    field_c2 |= 2;
    field_1a4 = 0;
    field_1b4 = 0;
    field_1b8 = 0;
    field_1a6 = 0;
    field_1b1 = 0;
    field_19c = 7;
    return this;
}

RepairVehicle *RepairVehicle::FUN_0052e8f0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(work_object);
    let_go(repair_part);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int RepairVehicle::FUN_0052e980(Stream *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    let_go(repair_part);
    repair_part = 0;
    stream->read_object((CountedObject **)&repair_part);
    read_value(stream, field_19c);
    let_go(work_object);
    work_object = 0;
    stream->read_object(&work_object);
    read_value(stream, field_1a4);
    int number;
    read_value(stream, number);
    field_1a6 = (short)number;
    read_value(stream, field_1a8);
    if (!field_1aa.read(stream))
        stream->status = 2;
    read_value(stream, field_1b0);
    read_value(stream, field_1b1);
    read_value(stream, field_1b4);
    read_value(stream, field_1b8);
    return 1;
}

int RepairVehicle::FUN_0052eaf0(Stream *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->write_object(repair_part);
    write_value(stream, field_19c);
    stream->write_object(work_object);
    write_value(stream, field_1a4);
    write_value(stream, (int)field_1a6);
    write_value(stream, field_1a8);
    if (!field_1aa.write(stream))
        stream->status = 2;
    write_value(stream, field_1b0);
    write_value(stream, field_1b1);
    write_value(stream, field_1b4);
    write_value(stream, field_1b8);
    return 1;
}

void RepairVehicle::FUN_0052ec20()
{
    clear(work_object, DAT_007355dc);
    FUN_004a6ef0();
}

void RepairVehicle::FUN_0052ec70(Level *level)
{
    FUN_004a6f70(level);
    if (work_object
        && ((MapObject *)work_object)->player_part()->get_level() == level)
        clear(work_object, DAT_007355dc);
}

void RepairVehicle::FUN_0052ece0()
{
    FUN_0052ed10();
    field_1a8 = (BYTE)FUN_0049bd90_s81();
    FUN_005358a0();
}

void RepairVehicle::FUN_0052ed10()
{
    for (int i = 0; i < 4; i++) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if ((mount->class_bits() & 0x202) == 0x202) {
            hold(repair_part, mount);
            return;
        }
        mount = mount->child(i);
        if (mount && (mount->class_bits() & 0x202) == 0x202) {
            hold(repair_part, mount);
            return;
        }
    }
}

void RepairVehicle::FUN_0052ede0(Class_0072eaac *cursors)
{
    FUN_004a9160(cursors);
    if (repair_part->FUN_0049bd90_s228()) {
        cursors->field_4.field_0[8] = 11;
        cursors->field_4.field_0[9] = 11;
        cursors->field_4.field_0[10] = 11;
        cursors->field_4.field_0[11] = 11;
    }
    if (repair_part->FUN_0049bd90_s230()) {
        cursors->field_4.field_0[18] = 12;
        cursors->field_4.field_0[19] = 12;
        cursors->field_4.field_0[20] = 12;
        cursors->field_4.field_0[21] = 12;
        cursors->field_4.field_0[14] = 12;
        cursors->field_4.field_0[15] = 12;
    }
    if (repair_part->FUN_0049bd90_s231()) {
        cursors->field_4.field_0[27] = 12;
        cursors->field_4.field_0[25] = 12;
    }
    if (repair_part->FUN_0049bd90_s229()) {
        cursors->field_4.field_0[23] = 11;
        cursors->field_4.field_0[30] = 11;
        cursors->field_4.field_0[31] = 11;
        cursors->field_4.field_0[34] = 11;
        cursors->field_4.field_0[36] = 11;
        cursors->field_4.field_0[38] = 11;
        cursors->field_4.field_0[40] = 11;
        cursors->field_4.field_0[42] = 11;
        cursors->field_4.field_0[44] = 11;
        cursors->field_4.field_0[46] = 11;
        cursors->field_4.field_0[48] = 11;
        cursors->field_4.field_0[50] = 11;
        cursors->field_4.field_0[52] = 11;
    }
    if (repair_part->LS_00557310_s244()) {
        cursors->field_4.field_0[16] = 12;
        cursors->field_4.field_0[17] = 12;
        cursors->field_4.field_0[12] = 12;
        cursors->field_4.field_0[13] = 12;
    }
    if (repair_part->LS_00557310_s245()) {
        cursors->field_4.field_0[26] = 12;
        cursors->field_4.field_0[24] = 12;
    }
}

void RepairVehicle::FUN_0052ee40(PlayerPart *part, int b)
{
    PlayerPart *own = player_part();
    if (!own->is_friend(part))
        FUN_00530850(1);
    FUN_004a7e20(part, b);
}

// A record's name put together: UTF-16, whatever src/production.h says of it yet
static __forceinline WideText *name_of(WideText *out, const ProductionRecord *record)
{
    return FUN_0052b650(out, record);
}

// The object made what its player could build now; if its name was the one put
// together of what it was, it's put together again
__forceinline void RepairVehicle::better(CActive *object)
{
    ProductionRecord before;
    before.FUN_004b92c0(object);
    if (field_19c & 2)
        ((CActive *)work_object)->FUN_00411ce0();
    if (field_19c & 4)
        ((CActive *)work_object)->FUN_00411b10();
    if (field_19c & 1)
        ((CActive *)work_object)->FUN_004113b0();
    if (field_19c & 3 && (work_object->class_bits() & 0x400101) == 0x400101) {
        const WCHAR *text = ((ScriptedUnit *)work_object)->field_118.buffer->text;
        WideText name;
        const WideText *made = name_of(&name, &before);
        int same = made->is(text);
        name.release();
        if (same) {
            ScriptedUnit *unit = (ScriptedUnit *)work_object;
            ProductionRecord now;
            WideText now_name;
            share(unit->field_118, *name_of(&now_name, now.FUN_004b92c0(unit)));
            now_name.release();
            now.FUN_004b9460();
        }
    }
    clear(work_object, DAT_007355dc);
    before.FUN_004b9460();
}

// Whether the object it works on is still there, with a player and in its level
__forceinline int RepairVehicle::has_object()
{
    CActive *object = (CActive *)work_object;
    if (!object || !(object->flags & 2) || !(object->flags & 4) || !object->player_part())
        return 0;
    CActive *same = (CActive *)work_object;
    Level *level = player_part()->get_level();
    return same->player_part()->get_level() == level;
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// Whether it's disabled or damaged
static __forceinline int needs_repair(CActive *object)
{
    return object->flags & 8 || object->hit_points < object->max_hp();
}

// Whether a position is still in the tile it works on
static __forceinline int in_tile(const Position &position, const Position &tile)
{
    return tile.x == position.x >> 8 && tile.y == position.y >> 8
        && tile.z == position.z >> 13;
}

// Whether it can work on an object from where it is
__forceinline int RepairVehicle::reaches(CActive *object)
{
    return (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
        && object->FUN_0054a3e0(tile_x(), tile_y(), layer());
}

// Whether its part can capture an object: a disabled one, or with two others of
// the part's values one that isn't
__forceinline int RepairVehicle::captures(CActive *object)
{
    if (object->flags & 8)
        return is_vehicle(object) && repair_part->FUN_0049bd90_s230()
            || is_building(object) && repair_part->FUN_0049bd90_s231();
    return is_vehicle(object) && repair_part->LS_00557310_s244()
        || is_building(object) && repair_part->LS_00557310_s245();
}

// The object moved: followed (field_1b4) if it can be worked on from here,
// or let go of
__forceinline void RepairVehicle::follow(CActive *object)
{
    if (reaches(object)) {
        field_1b4 = 1;
    } else {
        clear(work_object, DAT_007355dc);
        field_1b4 = 0;
    }
}

// The part's animation, by what it does, run back
__forceinline void RepairVehicle::draw_in()
{
    if (field_1a4 == 1 || field_1a4 == 4)
        repair_part->FUN_0052e510();
    else if (field_1a4 == 2)
        repair_part->FUN_0052e600();
    else
        repair_part->FUN_0052e700();
}

int RepairVehicle::advance_repairer()
{
    if (FUN_004a7ef0())
        return 1;
    switch (action_state) {
    case 42:
        if (has_object()) {
            if (field_1a4 == 1 || field_1a4 == 4)
                ((CActive *)work_object)->FUN_005463a0_s342(
                    (repair_part->entry_values[0x7c / 4] - repair_part->entry_values[0x78 / 4]) * 2 + 40);
            else if (field_1a4 == 3)
                ((CActive *)work_object)->FUN_005463a0_s342(
                    (repair_part->entry_values[0xac / 4] - repair_part->entry_values[0xa8 / 4]) * 2 + 40);
            Position position(0, 0, 0);
            position.assign(&((CActive *)work_object)->position);
            field_1aa.x = position.x >> 8;
            field_1aa.y = position.y >> 8;
            field_1aa.z = position.z >> 13;
            field_1b0 = ((CActive *)work_object)->FUN_0054b2a0(tile_x(), tile_y(), layer());
            if (repair_part->FUN_0052e7b0(field_1b0)) {
                set_action_state(45);
                return 1;
            }
            FUN_004a9070(field_1b0 - repair_part->field_57 & 0xe0);
            set_action_state(43);
            return 1;
        }
        clear(work_object, DAT_007355dc);
        field_1a4 = 0;
        repair_part->FUN_0052e850();
        set_done(1);
        set_action_state(0);
        return 1;
    case 43:
    case 44:
        if (FUN_004a90d0())
            return 1;
        if (action_state == 43) {
            set_action_state(45);
            return 1;
        }
    case 53:
        set_done(1);
        set_action_state(0);
        return 1;
    case 45:
        if (repair_part->FUN_0052e800(field_1b0)) {
            if (field_1a4 == 1 || field_1a4 == 4)
                repair_part->FUN_0052e490();
            else if (field_1a4 == 2)
                repair_part->FUN_0052e560();
            else
                repair_part->FUN_0052e660();
            set_action_state(46);
        } else {
            set_action_state(45);
        }
        return 1;
    case 46:
        if (repair_part->FUN_0052e760())
            return 1;
        if (field_1a4 == 1) {
            if (work_object)
                ((CActive *)work_object)->FUN_005463a0_s342(
                    repair_part->entry_values[0x84 / 4] - repair_part->entry_values[0x80 / 4] + 10);
            repair_part->FUN_0052e4d0();
            field_1a6 = (short)repair_part->entry_values[0x58 / 4];
            field_1b4 = 0;
            set_action_state(47);
        } else if (field_1a4 == 2) {
            repair_part->FUN_0052e5b0();
            if (work_object && !(work_object->flags >> 3 & 1)
                && (repair_part->LS_00557310_s245() || repair_part->LS_00557310_s244()))
                field_1a6 = (short)(is_building(work_object) ? repair_part->entry_values[0x68 / 4]
                                                           : repair_part->entry_values[0x64 / 4]);
            else
                field_1a6 = (short)(is_building(work_object) ? repair_part->entry_values[0x60 / 4]
                                                           : repair_part->entry_values[0x5c / 4]);
            set_action_state(48);
        } else if (field_1a4 == 3) {
            int time = work_object && is_building(work_object) ? repair_part->entry_values[0x70 / 4]
                                                           : repair_part->entry_values[0x6c / 4];
            if (work_object)
                ((CActive *)work_object)->FUN_005463a0_s342(
                    time
                    + magnitude(repair_part->entry_values[0xbc / 4] - repair_part->entry_values[0xb8 / 4]));
            repair_part->FUN_0052e6b0();
            field_1a6 = (short)time;
            field_1b4 = 0;
            set_action_state(49);
        } else {
            if (work_object)
                ((CActive *)work_object)->FUN_005463a0_s342(
                    repair_part->entry_values[0x74 / 4]
                    + magnitude(repair_part->entry_values[0x8c / 4] - repair_part->entry_values[0x88 / 4]));
            repair_part->FUN_0052e4d0();
            field_1a6 = (short)repair_part->entry_values[0x74 / 4];
            field_1b4 = 0;
            set_action_state(50);
        }
        return 1;
    case 47:                            // repairs it, a part of it each time
        if (!field_1b4 && --field_1a6 <= 0) {
            field_1a6 = (short)repair_part->entry_values[0x58 / 4];
            if (has_object()) {
                CActive *object = (CActive *)work_object;
                if (needs_repair(object)) {
                    object = (CActive *)work_object;
                    if (in_tile(object->position, field_1aa)) {
                        field_1b8 = !field_1b8;
                        if (object->FUN_0040ff20((WORD)repair_part->entry_values[0x50 / 4],
                                                 repair_part->entry_values[0x54 / 4], field_1b8))
                            clear(work_object, DAT_007355dc);
                    } else {
                        follow(object);
                    }
                } else {
                    clear(work_object, DAT_007355dc);
                }
            } else {
                clear(work_object, DAT_007355dc);
            }
        }
        if (repair_part->FUN_0052e760())
            return 1;
        if (!work_object) {
            repair_part->FUN_0052e510();
            set_action_state(51);
            return 1;
        }
        if (!field_1b4) {
            repair_part->FUN_0052e4d0();
            ((CActive *)work_object)->FUN_005463a0_s342(
                repair_part->entry_values[0x84 / 4] - repair_part->entry_values[0x80 / 4] + 10);
            set_action_state(47);
            return 1;
        }
        repair_part->FUN_0052e510();
        ((CActive *)work_object)->FUN_005463a0_s342(
            magnitude(repair_part->entry_values[0x8c / 4] - repair_part->entry_values[0x88 / 4]) * 2);
        set_action_state(52);
        return 1;
    case 48:                            // captures it
        if (has_object()) {
            CActive *object = (CActive *)work_object;
            if (object->flags & 8 || repair_part->LS_00557310_s244()
                || repair_part->LS_00557310_s245()) {
                if (field_1a6 > 0) {
                    field_1a6--;
                } else {
                    object->ChangePlayer(player_part(), 0);
                    if (work_object->flags & 8)
                        ((CActive *)work_object)->FUN_00410200();
                    clear(work_object, DAT_007355dc);
                }
            } else {
                clear(work_object, DAT_007355dc);
            }
        } else {
            clear(work_object, DAT_007355dc);
        }
        if (repair_part->FUN_0052e760())
            return 1;
        if (work_object) {
            repair_part->FUN_0052e5b0();
            set_action_state(48);
        } else {
            repair_part->FUN_0052e600();
            set_action_state(51);
        }
        return 1;
    case 49:                            // paints it
        if (!field_1b4) {
            if (has_object()) {
                CActive *object = (CActive *)work_object;
                if (in_tile(object->position, field_1aa)) {
                    if (field_1a6 > 0) {
                        field_1a6--;
                    } else {
                        object->FUN_0040deb0(field_1b1);
                        clear(work_object, DAT_007355dc);
                    }
                } else {
                    follow(object);
                }
            } else {
                clear(work_object, DAT_007355dc);
            }
        }
        if (repair_part->FUN_0052e760())
            return 1;
        if (!work_object) {
            repair_part->FUN_0052e700();
            set_action_state(51);
            return 1;
        }
        if (!field_1b4) {
            repair_part->FUN_0052e6b0();
            set_action_state(49);
            return 1;
        }
        repair_part->FUN_0052e700();
        ((CActive *)work_object)->FUN_005463a0_s342(
            magnitude(repair_part->entry_values[0xbc / 4] - repair_part->entry_values[0xb8 / 4]) * 2);
        set_action_state(52);
        return 1;
    case 50:                            // betters it
        if (!field_1b4) {
            if (has_object()) {
                CActive *object = (CActive *)work_object;
                if (in_tile(object->position, field_1aa)) {
                    if (field_1a6 > 0) {
                        field_1a6--;
                    } else {
                        better(object);
                    }
                } else {
                    follow(object);
                }
            } else {
                clear(work_object, DAT_007355dc);
            }
        }
        if (repair_part->FUN_0052e760())
            return 1;
        if (!work_object) {
            repair_part->FUN_0052e510();
            set_action_state(51);
            return 1;
        }
        if (!field_1b4) {
            repair_part->FUN_0052e4d0();
            set_action_state(50);
            return 1;
        }
        repair_part->FUN_0052e510();
        ((CActive *)work_object)->FUN_005463a0_s342(
            magnitude(repair_part->entry_values[0x8c / 4] - repair_part->entry_values[0x88 / 4]) * 2);
        set_action_state(52);
        return 1;
    case 51:
    case 52:
        if (repair_part->FUN_0052e760())
            return 1;
        repair_part->FUN_0052e850();
        if (action_state == 51) {
            set_done(1);
            set_action_state(0);
        } else {
            set_action_state(42);
        }
        return 1;
    }
    return 0;
}

void RepairVehicle::FUN_0052fea0()
{
    int action = asked_action.action;
    if (action >= 19 && action <= 22) {
        if (action_state == 0 || action_state > 41 && action_state <= 53)
            FUN_0052fef0();
        else
            FUN_004a8980();
    } else {
        if (action_state >= 42 && action_state <= 53)
            FUN_00530850(0);
        else
            FUN_004a8980();
    }
}

// Taken up on an object: its part drawn in first if it's out
__forceinline void RepairVehicle::take_up(CountedObject *object, BYTE what)
{
    set_done(0);
    if (is_out()) {
        draw_in();
        set_state(52);
    } else {
        set_state(42);
    }
    hold(work_object, object);
    field_1a4 = what;
}

// Or not: what it did ends
__forceinline void RepairVehicle::refuse()
{
    repair_part->FUN_0052e850();
    if (is_out()) {
        draw_in();
        set_done(0);
        set_state(51);
    } else {
        set_done(1);
        set_state(0);
    }
    field_1a4 = 0;
}

void RepairVehicle::FUN_0052fef0()
{
    UnitAction action;
    start(action.action_object.object, 0);
    action.FUN_0043bc50(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, DAT_007355dc);
    CActive *&object = (CActive *&)action.action_object.object;
    BYTE what = 0;
    switch (action.action) {
    case 19:
        if (object && (object->class_bits() & 0x101) == 0x101 && object != this
            && player_part()->is_friend(object->player_part())
            && needs_repair(object)
            && (is_building(object) && repair_part->FUN_0049bd90_s229()
                || repair_part->FUN_0049bd90_s228())
            && reaches(object))
            what = 1;
        break;
    case 20:
        if (object && (object->class_bits() & 0x101) == 0x101 && object != this
            && (player_part()->is_enemy(object->player_part())
                || player_part()->is_neutral(object->player_part()))
            && captures(object)
            && reaches(object))
            what = 2;
        break;
    case 21:
        if (object && (object->class_bits() & 0x101) == 0x101 && object != this
            && player_part()->is_friend(object->player_part())
            && repair_part->FUN_0049bd90_s232() && action.field_e < player_count()
            && reaches(object))
            what = 3;
        break;
    case 22:
        if (object && FUN_005463a0_s237(object) && reaches(object))
            what = 4;
        break;
    default:
        release(action.action_object.object);
        return;
    }
    if (what) {
        take_up(object, what);
        if (what == 3)
            field_1b1 = (BYTE)action.field_e;
    } else {
        refuse();
    }
    release(action.action_object.object);
}

void RepairVehicle::FUN_00530850(int done)
{
    repair_part->FUN_0052e850();
    switch (action_state) {
    case 42:
    case 45:
        set_state(53);
        break;
    case 43:
        set_state(44);
        break;
    case 46:
    case 47:
    case 48:
    case 49:
    case 50:
        if (field_1a4 == 1 || field_1a4 == 4)
            repair_part->FUN_0052e510();
        else if (field_1a4 == 2)
            repair_part->FUN_0052e600();
        else
            repair_part->FUN_0052e700();
    case 52:
        set_state(51);
        break;
    }
    if (done)
        field_1a4 = 0;
}

void RepairVehicle::FUN_00530900()
{
    FUN_004a8f40();
    FUN_00530850(1);
    clear(work_object, DAT_007355dc);
}

// --- what the scripts ask ---------------------------------------------------

void RepairVehicle::FUN_00530cc0(CountedObject *object)
{
    FUN_00535e80(19, object);
}

void RepairVehicle::FUN_00530d00(CountedObject *object)
{
    FUN_00535e80(20, object);
}

void RepairVehicle::FUN_00530d40(CountedObject *object, WORD color)
{
    FUN_00535eb0(21, object, color);
}

void RepairVehicle::FUN_00530d80(CountedObject *object)
{
    FUN_00535e80(22, object);
}

int RepairVehicle::FUN_00530dc0()
{
    return field_1a4 == 1 && (is_working() || action_state == 47 || is_ending());
}

int RepairVehicle::FUN_00530e20()
{
    return field_1a4 == 2 && (is_working() || action_state == 48 || is_ending());
}

int RepairVehicle::FUN_00530e80()
{
    return field_1a4 == 3 && (is_working() || action_state == 49 || is_ending());
}

int RepairVehicle::FUN_00530ee0()
{
    return field_1a4 == 4 && (is_working() || action_state == 50 || is_ending());
}

int RepairVehicle::FUN_00530f40()
{
    return repair_part->FUN_0049bd90_s228();
}

int RepairVehicle::FUN_00530f70()
{
    return repair_part->FUN_0049bd90_s229();
}

int RepairVehicle::FUN_00530fa0()
{
    return repair_part->FUN_0049bd90_s230();
}

int RepairVehicle::FUN_00530fd0()
{
    return repair_part->FUN_0049bd90_s231();
}

int RepairVehicle::FUN_00531000()
{
    return repair_part->FUN_0049bd90_s232();
}

int RepairVehicle::FUN_00531030()
{
    return repair_part->entry_values[0x4c / 4] & 0x20;
}

int RepairVehicle::FUN_00531060(CActive *object)
{
    if (!object || !is_there(object))
        return 0;
    PlayerPart *part = object->player_part();
    if (!player_part()->is_friend(part))
        return 0;
    if (object == this)
        return 0;
    if (!(object->flags & 8) && object->hit_points >= object->max_hp())
        return 0;
    if (is_building(object) && repair_part->FUN_0049bd90_s229()
        || repair_part->FUN_0049bd90_s228())
        return 1;
    return 0;
}

int RepairVehicle::FUN_00531160(CActive *object)
{
    if (!object || !is_there(object))
        return 0;
    PlayerPart *part = object->player_part();
    if (!player_part()->is_enemy(part)) {
        part = object->player_part();
        if (!player_part()->is_neutral(part))
            return 0;
    }
    if (object == this)
        return 0;
    if (captures(object))
        return 1;
    return 0;
}

int RepairVehicle::FUN_00531280(CActive *object)
{
    if (!object || !is_there(object))
        return 0;
    PlayerPart *part = object->player_part();
    if (!player_part()->is_friend(part))
        return 0;
    if (object != this && repair_part->FUN_0049bd90_s232())
        return 1;
    return 0;
}

int RepairVehicle::FUN_00531330(CActive *object)
{
    if (!(repair_part->entry_values[0x4c / 4] & 0x20) || !object || !is_there(object))
        return 0;
    WORD player = player_part()->player->player_bit;
    if (player != object->player_part()->player->player_bit)
        return 0;
    if (object == this)
        return 0;
    if (field_19c & 1 && object->FUN_00411280()
        || field_19c & 2 && object->FUN_00411330()
        || field_19c & 4 && object->FUN_00410c90())
        return 1;
    return 0;
}

int RepairVehicle::FUN_00531410(CActive *object)
{
    if (object && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46()))
        return object->FUN_0054a3e0(tile_x(), tile_y(), layer());
    return 0;
}

int RepairVehicle::FUN_005314a0(CActive *object, int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    if (!object || object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46())
        return 0;
    return object->FUN_0054a3e0(x, y, z);
}

int RepairVehicle::FUN_00531520(CActive *object)
{
    if (object) {
        int a, b, c, d;
        if (is_building(object))
            ((Building *)object)->FUN_00429e00(high_byte(object->position.x),
                high_byte(object->position.y), object->heading, &a, &b, &c, &d);
        else
            a = b = c = d = -1;
        if (!object->FUN_0054a610(&position, entry_values[0x98 / 4] >> 3 & 7, a, b, c, d,
                                  &DAT_00781468)) {
            DAT_00781468.copy(object->position);
            DAT_00781468.x = DAT_00781468.x >> 8;
            DAT_00781468.y = DAT_00781468.y >> 8;
            DAT_00781468.z = DAT_00781468.z >> 13;
        }
    } else {
        DAT_00781468.x = tile_x();
        DAT_00781468.y = tile_y();
        DAT_00781468.z = layer();
    }
    return DAT_00781468.x;
}

int RepairVehicle::FUN_00531670(CActive *object)
{
    return DAT_00781468.y;
}

int RepairVehicle::FUN_005316a0(CActive *object)
{
    return (WORD)DAT_00781468.z;
}

int RepairVehicle::FUN_005316d0(int color)
{
    if (!repair_part->FUN_0049bd90_s232() || color >= player_count())
        return 0;
    field_1a8 = (BYTE)color;
    return 1;
}

void RepairVehicle::FUN_00531750(int off)
{
    if (!off)
        field_19c |= 1;
    else
        field_19c &= ~1;
}

void RepairVehicle::FUN_005317a0(int off)
{
    if (!off)
        field_19c |= 2;
    else
        field_19c &= ~2;
}

void RepairVehicle::FUN_005317f0(int off)
{
    if (!off)
        field_19c |= 4;
    else
        field_19c &= ~4;
}
