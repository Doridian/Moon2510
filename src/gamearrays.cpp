// The game object's arrays (src/interface.h): the groups, the buildings and
// the groups their vehicles go to, the commands what's selected can be given.
// How each is made, resized, saved, read and let go of, out of line; and what
// the linker left here of the functions every file shares: the arrays of
// words, a held object let go of, a look's states.
#include <windows.h>
#include <string.h>
#include "found.h"
#include "game.h"
#include "window.h"
#include "production.h"
#include "resize.h"
#include "setsize.h"
#include "script.h"
#include "pages.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "objectkind.h"

#pragma inline_depth(255)

// The arrays' bases, by their vtables, which their destructors store
class __declspec(novtable) Class_00731054 {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual Class_00731054 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    UnitGroup *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
class __declspec(novtable) Class_00731074 {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual Class_00731074 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    BuildingGroups *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
class Class_00731158 { public: static const Vftable vftable; };
class Class_00731168 { public: static const Vftable vftable; };

template <class A, class T>
static __forceinline A *delete_array(A *array, const Vftable *base, T *elements, unsigned flags)
{
    destruct_array(array, base, elements);
    if (flags & 1)
        deallocate(array);
    return array;
}

// Objects held as their holders let go of them: by CountedObject::release_reference, and by the
// holder's destructor
struct ReleasedOutside {
    CountedObject *field_0;
};
struct Destructed {
    CountedObject *field_0;
};

static __forceinline void destruct_elements(ReleasedOutside *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->release_reference();
}

static __forceinline void destruct_elements(Destructed *elements, int count)
{
    for (; count; count--, elements++)
        FUN_00497010(&elements->field_0);
}

// What the elements are let go of by
static __forceinline void destruct_elements(UnitGroup *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(BuildingGroups *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(MenuCommand *elements, int count)
{
    for (; count; count--, elements++)
        elements->~MenuCommand();
}

// The same inline
struct InlineEntry : BuildingGroups {
};

// And with the array's destructor alone out of line
struct OutsideEntry : BuildingGroups {
    __forceinline void destroy()
    {
        group_buttons.destruct();
        if (building)
            building->give_up();
    }
};

static __forceinline void destruct_elements(OutsideEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(InlineEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

// An element added as MFC's CArray::Add does
static __forceinline void add(GroupButtonArray *array, GroupButton pair)
{
    int index = array->count;
    array->set_size(index + 1, -1, 1);
    array->elements[index] = pair;
}

// An array read by its slot; where it can't be, the stream's status says so
static __forceinline void read_array(Stream *stream, GroupButtonArray &array)
{
    GroupButtonArray *slots = &array;
    if (!slots->read(stream))
        stream->status = STATUS_MISUSE;
}

static __forceinline void read_array(Stream *stream, OrderArray &array)
{
    OrderArray *slots = &array;
    if (!slots->read(stream))
        stream->status = STATUS_MISUSE;
}

// An object held in place of another, asked for again once it's stored
static __forceinline void hold_from(CountedObject *&slot, CountedObject *const &object)
{
    CountedObject *old = slot;
    slot = object;
    if (object)
        ++object->references;
    release(old);
}

// MFC's CopyElements, and the same of objects, which are held
static __forceinline void copy_elements(GroupButton *to, const GroupButton *from, int count)
{
    for (; count; count--, to++, from++)
        *to = *from;
}

static __forceinline void hold_elements(CountedObject **to, CountedObject **from, int count)
{
    for (; count; count--)
        hold(*to++, *from++);
}

// An array set to another's elements
static __forceinline void copy_array(GroupButtonArray *to, const GroupButtonArray *from)
{
    to->set_size(from->count, -1, 1);
    copy_elements(to->elements, from->elements, from->count);
}

static __forceinline void copy_array(OrderArray *to, const OrderArray *from)
{
    to->set_size(from->count, -1, 1);
    hold_elements(to->elements, from->elements, from->count);
}

// --- a building's groups --------------------------------------------------------

GroupButtonArray *GroupButtonArray::construct()
{
    construct_array(this);
    return this;
}

void GroupButtonArray::destruct()
{
    destroy();
}

GroupButtonArray *GroupButtonArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &GroupButtonArrayBase::vftable, elements, flags);
}

void GroupButtonArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

int GroupButtonArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        GroupButton pair;
        read_value(stream, pair.group);
        read_value(stream, pair.field_4);
        add(this, pair);
    }
    return 1;
}

// --- the buildings and their groups ---------------------------------------------

void BuildingGroups::destruct()
{
    destroy();
}

BuildingGroups *BuildingGroups::deleting_destructor(unsigned flags)
{
    destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

BuildingGroupsArray *BuildingGroupsArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00731074::vftable, (InlineEntry *)0, flags);
}

Class_00731074 *Class_00731074::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (InlineEntry *)0, flags);
}

void BuildingGroupsArray::destruct()
{
    destruct_array(this, &Class_00731074::vftable, (InlineEntry *)0);
}

void BuildingGroupsArray::set_size(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        remove_all(this, *(OutsideEntry **)&elements);
        return;
    }
    resize(this, *(InlineEntry **)&elements, size, -1, 0);
}

int BuildingGroupsArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        BuildingGroups entry;
        stream->read_object(&entry.building);
        read_array(stream, entry.group_buttons);
        int index = this->count;
        set_size(index + 1, -1, 1);
        BuildingGroups *to = &elements[index];
        hold_from(to->building, entry.building);
        copy_array(&to->group_buttons, &entry.group_buttons);
        entry.destroy();
    }
    return 1;
}

int BuildingGroupsArray::write(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        BuildingGroups *entry = &elements[i];
        stream->write_object(entry->building);
        if (!entry->group_buttons.write(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

// --- the groups -----------------------------------------------------------------

UnitGroup *UnitGroup::deleting_destructor(unsigned flags)
{
    destruct_array(&objects, &OrderArrayBase::vftable, objects.elements);
    if (flags & 1)
        deallocate(this);
    return this;
}

// A group let go of, its objects by their holders' deleting destructor, by
// the release out of line, and by the holders' destructor
struct GroupByDeleting : UnitGroup {
    __forceinline void destroy()
    {
        destruct_array(&objects, &OrderArrayBase::vftable, (ArrayElement *)0);
    }
};
struct GroupByRelease : UnitGroup {
    __forceinline void destroy()
    {
        destruct_array(&objects, &OrderArrayBase::vftable, (ReleasedOutside *)0);
    }
};
struct GroupByDestructor : UnitGroup {
    __forceinline void destroy()
    {
        destruct_array(&objects, &OrderArrayBase::vftable, (Destructed *)0);
    }
};

static __forceinline void destruct_elements(GroupByDeleting *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(GroupByRelease *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(GroupByDestructor *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

UnitGroupArray *UnitGroupArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00731054::vftable, (GroupByDeleting *)0, flags);
}

void UnitGroupArray::destruct()
{
    destruct_array(this, &Class_00731054::vftable, (GroupByRelease *)0);
}

Class_00731054 *Class_00731054::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (GroupByDestructor *)0, flags);
}

void UnitGroupArray::set_size(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        remove_all(this, *(GroupByDeleting **)&elements);
        return;
    }
    resize(this, *(GroupByRelease **)&elements, size, -1, 0);
}

int UnitGroupArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        UnitGroup group;
        read_value(stream, group.level_index);
        read_array(stream, group.objects);
        int index = this->count;
        set_size(index + 1, -1, 1);
        UnitGroup *to = &elements[index];
        to->level_index = group.level_index;
        copy_array(&to->objects, &group.objects);
        destruct_array(&group.objects, &OrderArrayBase::vftable, group.objects.elements);
    }
    return 1;
}

int UnitGroupArray::write(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const UnitGroup &group = elements[i];
        write_value(stream, group.level_index);
        if (!((OrderArray &)group.objects).write(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// The level a vehicle's part is in
static __forceinline int level_of(CActive *vehicle)
{
    return vehicle->player_part()->get_level_index();
}

// A group emptied: its objects let go of, its room kept
template <class Release>
static __forceinline void forget(OrderArray *objects, Release *)
{
    if (objects->count > 0) {
        CountedObject **gone = (CountedObject **)objects->elements;
        for (int count = objects->count; count; count--, gone++)
            Release::let_go(gone);
        objects->count = 0;
    }
}

// A group as this function has it made and let go of: by calls
struct GroupByCalls {
    __forceinline GroupByCalls()
    {
        field_4.construct_called();
        field_0 = -1;
    }

    int field_0;
    OrderArray field_4;
};

static __forceinline void destruct_elements(GroupByCalls *elements, int count)
{
    for (; count; count--, elements++)
        ((UnitGroup *)elements)->deleting_destructor(0);
}

// A vehicle a building made put in the group its kind goes to; a group in
// another level or of buildings starts again
void GameInterface::put_in_building_group(CActive *vehicle, Building *building)
{
    if (!vehicle || !building)
        return;
    int kind = vehicle->FUN_004769d0();
    int place = index_in_building_groups(building);
    if (place == -1)
        return;
    int entry = index_of_group_button(kind, &building_groups.elements[place]);
    if (entry == -1)
        return;
    int group = building_groups.elements[place].group_buttons.elements[entry].field_4;
    if (group == -1)
        return;
    if (group >= groups.count) {
        resize(&groups, *(GroupByCalls **)&groups.elements, group + 1, -1, 1);
        int &level = groups.elements[group].level_index;
        level = level_of(vehicle);
    }
    UnitGroup *now = &groups.elements[group];
    if (now->level_index != level_of(vehicle)) {
        forget(&now->objects, (ByDeleting *)0);
        int &level = groups.elements[group].level_index;
        level = level_of(vehicle);
        if ((chosen_group & 0xffff) == group)
            chosen_group = -1;
    }
    if (groups.elements[group].objects.count > 0
        && (is_kind(groups.elements[group].objects.elements[0], OBJECT_BUILDING)
            || is_kind(groups.elements[group].objects.elements[0], 0x40101))) {
        forget(&groups.elements[group].objects, (ByDestructor *)0);
        if ((chosen_group & 0xffff) == group)
            chosen_group = -1;
    }
    add(&groups.elements[group].objects, vehicle);
    if ((chosen_group & 0xffff) == group && groups.elements[group].objects.count > 1
        && ((CActive *)groups.elements[group].objects.elements[0])->is_selected()) {
        if (level_of(vehicle) == level_index) {
            give_up_mouse_action(0);
            PlayerPart *own = part;
            if (vehicle->player_part() == own)
                select(vehicle, 1, level_index);
            show_selection_again(1, 0, 0);
            chosen_group = group - 0x10000;
        } else
            select(vehicle, 0, level_of(vehicle));
    }
}

// --- the commands ---------------------------------------------------------------

MenuCommand *MenuCommand::deleting_destructor(unsigned flags)
{
    this->~MenuCommand();
    if (flags & 1)
        deallocate(this);
    return this;
}

SelectionCommandArray *SelectionCommandArray::construct(Order order)
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &Class_00731168::vftable);
    this->order = order;
    return this;
}

void SelectionCommandArray::destruct()
{
    destruct_array(this, &Class_00731158::vftable, elements);
}

SelectionCommandArray *SelectionCommandArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00731158::vftable, elements, flags);
}

int SelectionCommandArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        MenuCommand *gone = elements;
        for (int left = this->count; left; left--, gone++)
            gone->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        MenuCommand command;
        command.command_type = 2;
        command.has_second_name = 0;
        command.field_8 = 0;
        command.field_c = 0;
        command.field_10 = 0;
        command.parameter = 0;
        command.key = -1;
        read_value(stream, command.command_type);
        read_value(stream, command.has_second_name);
        read_value(stream, command.field_8);
        read_value(stream, command.field_c);
        read_value(stream, command.field_10);
        read_wide_string(stream, &command.command_name);
        read_value(stream, command.parameter);
        read_wide_string(stream, &command.second_name);
        read_value(stream, command.key);
        read_wide_string(stream, &command.description);
        int index = this->count;
        set_size(index + 1, -1, 1);
        MenuCommand *to = &elements[index];
        to->command_type = command.command_type;
        to->has_second_name = command.has_second_name;
        to->field_8 = command.field_8;
        to->field_c = command.field_c;
        to->field_10 = command.field_10;
        share(to->command_name, command.command_name);
        to->parameter = command.parameter;
        share(to->second_name, command.second_name);
        to->key = command.key;
        share(to->description, command.description);
    }
    return 1;
}

// A text written: its length and its characters, 0 without any
static __forceinline void write_name(Stream *stream, const WCHAR *text)
{
    if (text) {
        int length = wcslen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length * sizeof(WCHAR));
    } else
        write_value(stream, 0);
}

int SelectionCommandArray::read_commands(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const MenuCommand &command = elements[i];
        write_value(stream, command.command_type);
        write_value(stream, command.has_second_name);
        write_value(stream, command.field_8);
        write_value(stream, command.field_c);
        write_value(stream, command.field_10);
        write_name(stream, command.command_name.buffer->text);
        write_value(stream, command.parameter);
        write_name(stream, command.second_name.buffer->text);
        write_value(stream, command.key);
        write_name(stream, command.description.buffer->text);
    }
    return 1;
}

extern "C" int __stdcall is_command_before(const MenuCommand *a, const MenuCommand *b)
{
    if (a->command_type == b->command_type && a->key == b->key)
        return a->parameter < b->parameter;
    return a->key < b->key;
}

// --- the voices -----------------------------------------------------------------

struct VoiceInline : WaitingVoice {
};

static __forceinline void destruct_elements(VoiceInline *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->voice)
            elements->voice->release_reference();
}

WaitingVoice *WaitingVoice::deleting_destructor(unsigned flags)
{
    if (voice)
        voice->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

VoiceArray *VoiceArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (VoiceInline *)0, flags);
}

void VoiceArray::set_size(int size, int grow, int release)
{
    resize(this, *(VoiceInline **)&elements, size, grow, release);
}

// --- the commands put together --------------------------------------------------

// Let go of: the array's destructor out of line, and its objects by their
// holders' deleting destructor, their destructor or inline
struct SentOutside : QueuedCommand {
    __forceinline void destroy()
    {
        objects.destruct();
        if (command)
            command->give_up();
    }
};
struct SentByDeleting : QueuedCommand {
    __forceinline void destroy()
    {
        destruct_array(&objects, &HeldObjectArrayBase::vftable, (ArrayElement *)0);
        if (command)
            command->give_up();
    }
};
struct SentByDestructor : QueuedCommand {
    __forceinline void destroy()
    {
        destruct_array(&objects, &HeldObjectArrayBase::vftable, (Destructed *)0);
        if (command)
            command->give_up();
    }
};

static __forceinline void destruct_elements(SentOutside *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(SentByDeleting *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(SentByDestructor *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

QueuedCommand *QueuedCommand::deleting_destructor(unsigned flags)
{
    destruct_array(&objects, &HeldObjectArrayBase::vftable, objects.elements);
    let_go(command);
    if (flags & 1)
        deallocate(this);
    return this;
}

QueuedCommandArray *QueuedCommandArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (SentByDeleting *)0, flags);
}

QueuedCommand *QueuedCommandArray::at_called(int index)
{
    return &elements[index];
}

void QueuedCommandArray::set_size(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        remove_all(this, *(SentOutside **)&elements);
        return;
    }
    resize(this, *(SentByDestructor **)&elements, size, -1, 0);
}

// The commands themselves: an element, as every array of pointers has it
UnitCommand **CommandArray::FUN_004961d0(int index)
{
    return &elements[index];
}

// --- an object's panel (src/pages.h) --------------------------------------------

PagePlace *PagePlace::deleting_destructor(unsigned flags)
{
    destruct_array(&first_items, &NumberArrayBase::vftable, first_items.elements);
    let_go(object);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- words ----------------------------------------------------------------------

WordArray *WordArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

void WordArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

static __forceinline void add(SavedIntArray *array, int word)
{
    int index = array->count;
    array->FUN_00496090(index + 1, -1, 1);
    array->elements[index] = word;
}

SavedIntArray *SavedIntArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

SavedIntArray *SavedIntArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &WordArray::vftable, elements, flags);
}

int SavedIntArray::FUN_00495cd0(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        int word;
        read_value(stream, word);
        add(this, word);
    }
    return 1;
}

int SavedIntArray::FUN_00495d90(Stream *stream)
{
    write_word(stream, count);
    write_word(stream, grow_by);
    for (int i = 0; i < count; i++)
        write_word(stream, elements[i]);
    return 1;
}

// --- a list's slot --------------------------------------------------------------

int ListSlot::FUN_00497040(Stream *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        OrderArray *made = new_array((OrderArray *)0);
        array = (ObjectArray *)made;
        made->read(stream);
    }
    return 1;
}

int ListSlot::write(Stream *stream)
{
    write_value(stream, (BYTE)(array != 0));
    if (array)
        array->write(stream);
    return 1;
}

// --- a held object ----------------------------------------------------------------

extern "C" void __fastcall FUN_00497010(CountedObject **element)
{
    let_go(*element);
}

// --- a look's states (src/window.h) ------------------------------------------------

int LookValues::first_called()
{
    if (!values)
        return -1;
    return *values;
}

int LookStateTable::find_state(WORD state, LookState **out)
{
    Entry *entry = this->entry(state);
    if (!entry)
        return 0;
    LookState *old = *out;
    *out = entry->look;
    if (*out)
        (*out)->more();
    if (old)
        old->less();
    return 1;
}

// A command as the array has it made: of the type 2, without a key
static __forceinline void construct_elements(MenuCommand *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->command_name.buffer = 0;
            elements->command_name.init();
            elements->second_name.buffer = 0;
            elements->second_name.init();
            elements->description.buffer = 0;
            elements->description.init();
            elements->command_type = 2;
            elements->has_second_name = 0;
            elements->field_8 = 0;
            elements->field_c = 0;
            elements->field_10 = 0;
            elements->parameter = 0;
            elements->key = -1;
        }
}

void SelectionCommandArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}
