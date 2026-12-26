// The scripts run (src/script.h): their code by eco_machine.h, their natives
// by the table that their registration fills (src/scriptregister.cpp).
#include "../platform/error.h"
#include <stdio.h>
#include <stdlib.h>
#include <link.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "../../src/names.h"
#include "../../src/script.h"
#include "../../src/address.h"
#include "../../src/objectkind.h"
#include "../../src/mission.h"
#include "../../src/player.h"
#include "../../src/stream.h"
#include "../../src/scriptnatives.h"
#include "eco_machine.h"
#include "natives.h"
#include "runtime.h"

static_assert(sizeof(EcoLink) == sizeof(ScriptNativeCall), "a native call to link, as the script has it");
static_assert(sizeof(int) == 4, "a cell");

extern "C" Stream *g_script_state_stream;

namespace {

// The cells that are the address of a script's first variable and of its
// first text. Which natives take one is known by their types, so that they
// can't be confused with an object's.
const unsigned VARIABLES_AT = 0x7f000000;
const unsigned TEXTS_AT = 0x7e000000;

struct Native {
    AnyFunction function;
    NativeCall call;
    NativeCheck check;
    const char *kinds;                  // of its arguments (natives.h)
    int arguments;
};

std::vector<Native> &natives()
{
    static std::vector<Native> *made = new std::vector<Native>;
    return *made;
}

// The address of a word that a native's caller or a script's variable has: 0 for a wrong
// or an old one, as address_of_word, but nothing is said
const void *known_address(int cell)
{
    return cell > 0xffff ? address_if_there(cell) : 0;
}

// Whether an object is of a class that comes from CountedObject: they all have its slot 4,
// and nothing else has. (Texts have words, too, so its first bytes may be anything)
bool is_counted(const void *object)
{
    enum { SAME_SLOT = 4 };
    struct Program {
        uintptr_t start = 0, end = 0;
        Program()
        {
            dl_iterate_phdr([](dl_phdr_info *file, size_t, void *program) {
                for (int i = 0; i < file->dlpi_phnum; i++) {        // (the first file is the program itself)
                    const auto &part = file->dlpi_phdr[i];
                    Program *all = (Program *)program;
                    if (part.p_type != PT_LOAD)
                        continue;
                    uintptr_t start = file->dlpi_addr + part.p_vaddr;
                    if (!all->start)
                        all->start = start;
                    all->end = start + part.p_filesz;
                }
                return 1;
            }, this);
        }
    };
    static const Program program;
    typedef const void *Slot;
    const Slot *table = *(const Slot *const *)object;
    if ((uintptr_t)table % sizeof(Slot) || (uintptr_t)table < program.start
        || (uintptr_t)(table + SAME_SLOT + 1) > program.end)
        return false;
    return table[SAME_SLOT] == ((const Slot *)&CountedObject::vftable)[SAME_SLOT];
}

// How many references to each object the scripts have taken and not given back, by the
// object's word: a script can't give back one that none took
std::unordered_map<int, int> &references_held()
{
    static auto *made = new std::unordered_map<int, int>;
    return *made;
}

void hold_for_scripts(int cell)
{
    if (cell)
        references_held()[cell]++;
}

bool gives_back(int cell)
{
    auto found = references_held().find(cell);
    if (!cell || found == references_held().end())
        return !cell;
    if (!--found->second)
        references_held().erase(found);
    return true;
}

typedef ADDRESS_FIELD(CountedObject) ScriptObject;

// The natives that keep a script's variables, whose types don't say all: the place of the
// first argument that can't be one, or -1
int check_helper(AnyFunction native, const ScriptCells &cells, const int *arguments)
{
    if (native == (AnyFunction)ScriptHelper_Release)
        return gives_back(arguments[0]) ? -1 : 0;
    if (native == (AnyFunction)(void (__stdcall *)(CActive *, PlayerPart *))ChangePlayer) {
        CountedObject *unit = (CountedObject *)known_address(arguments[0]);
        return unit && !IS_A(unit, OBJECT_ACTIVE) ? 0 : -1;
    }
    if (native == (AnyFunction)ScriptHelper_Hold)
        hold_for_scripts(arguments[0]);
    bool counted = native == (AnyFunction)ScriptHelper_SerializeCounted;
    if (counted || native == (AnyFunction)ScriptHelper_SerializePlayer) {
        // Only while the game saves or loads the script; what's in the variable is given
        // back before one is read into it
        int there = *(const int *)cell_variable(cells, arguments[0]);
        if (!g_script_state_stream || !(cell_is(KIND_COUNTED, there) || (!counted && cell_is(KIND_PLAYER_PART, there))))
            return 0;
        if (counted && g_script_state_stream->mode & MODE_READ && !gives_back(there))
            return 0;
    } else if (native == (AnyFunction)ScriptHelper_SerializeInt && !g_script_state_stream)
        return 0;
    return -1;
}

int call_native(EcoMachine *machine, uint32_t index, const int32_t *arguments, uint32_t available,
                int32_t *answer)
{
    const std::vector<Native> &all = natives();
    enum { MOST_ARGUMENTS = 32 };
    if (index >= all.size() || !all[index].call || (uint32_t)all[index].arguments > available
        || all[index].arguments > MOST_ARGUMENTS)
        return -1;
    const Native &native = all[index];
    const ScriptCells &cells = *(const ScriptCells *)machine->user;
    // An object that's gone is none: the game's own scripts hand on some that are
    int32_t taken[MOST_ARGUMENTS];
    for (int i = 0; i < native.arguments; i++) {
        bool is_object = strchr("mpabcu", native.kinds[i]) != 0;
        taken[i] = is_object && arguments[i] > 0xffff && !known_address(arguments[i]) ? 0 : arguments[i];
    }
    arguments = taken;
    int wrong = native.check(cells, arguments);
    if (wrong < 0)
        wrong = moon_wrong_number(native.function, arguments);
    if (wrong < 0)
        wrong = check_helper(native.function, cells, arguments);
    if (wrong == NUMBERS_NOWHERE) {
        *answer = 0;
        return native.arguments;
    }
    if (wrong >= 0) {
        static char said[80];
        if (wrong == NUMBERS_NOT_NOW)
            snprintf(said, sizeof said, "native %u can't be called now", (unsigned)index);
        else
            snprintf(said, sizeof said, "native %u can't take %#x as its argument %d", (unsigned)index,
                     (unsigned)arguments[wrong], wrong + 1);
        machine->error = said;
        return -1;
    }
    *answer = native.call(native.function, cells, arguments);
    if (native.function == (AnyFunction)ScriptHelper_SerializeCounted && g_script_state_stream->mode & MODE_READ)
        hold_for_scripts(*(const int *)cell_variable(cells, arguments[0]));
    return native.arguments;
}

std::vector<std::string> not_told;      // the scripts that the player hasn't been told of

// A script's file, without its directories; its number, where the index has none
std::string file_of(const GUID &id)
{
    ByteText path;
    std::string name = g_index.name_of_id(&path, &id)->chars();
    path.release();
    size_t start = name.find_last_of("\\/");
    if (start != std::string::npos)
        name.erase(0, start + 1);
    if (name.empty()) {
        char number[9];
        snprintf(number, sizeof number, "%08x", (unsigned)id.Data1);
        name = number;
    }
    return name;
}

// Each place that stops a script, said once; and each script, to the player
void complain(const LoadedScript *script, const EcoMachine &machine)
{
    struct Said {
        DWORD id;
        uint32_t at;
    };
    static std::vector<Said> said;
    bool told = false;
    for (size_t i = 0; i < said.size(); i++)
        if (said[i].id == script->script_id.Data1) {
            if (said[i].at == machine.error_at)
                return;
            told = true;
        }
    said.push_back({script->script_id.Data1, machine.error_at});
    std::string name = file_of(script->script_id);
    platform::log_line("the script %s (%08x) stops at %#x: %s", name.c_str(),
                       (unsigned)script->script_id.Data1, (unsigned)machine.error_at, machine.error);
    if (!told)
        not_told.push_back(name);
}

}

void moon_native(int index, AnyFunction native, NativeCall call, NativeCheck check, const char *kinds)
{
    std::vector<Native> &all = natives();
    if (index < 0)
        return;
    if ((size_t)index >= all.size())
        all.resize((size_t)index + 1);
    all[(size_t)index] = {native, call, check, kinds, (int)strlen(kinds)};
}

void moon_natives_exchanged(int one, int other)
{
    std::vector<Native> &all = natives();
    Native held = all[(size_t)one];
    all[(size_t)one] = all[(size_t)other];
    all[(size_t)other] = held;
}

void script_text_linked(ScriptByteArray *code, unsigned place)
{
    unsigned offset;
    if (code->count < 4 || place > (unsigned)code->count - 4)
        return;
    memcpy(&offset, code->elements + place, 4);
    offset += TEXTS_AT;
    memcpy(code->elements + place, &offset, 4);
}

// Whether a script's image holds what its places say: read_image asks, as the
// file can be a player's mod's. The data ends in a 0 byte, so that a text's
// start in it is enough to know (cell_text), and the calls are by their place,
// as the machine looks for them
bool script_image_sound(const LinkedScriptImage *image)
{
    const unsigned data = (unsigned)image->data.count, code = (unsigned)image->code.count;
    const unsigned variables = image->variables_size;
    const char *wrong = 0;
    int i;

    if (data && image->data.elements[data - 1])
        wrong = "its texts have no end";
    if (variables < sizeof(ScriptVariables) || variables > LARGEST_SCRIPT_BLOCK)
        wrong = "its variables' size";
    for (i = 0; i < image->string_relocations.count; i++) {
        unsigned place = image->string_relocations.elements[i], text;
        if (code < 4 || place > code - 4)
            wrong = "a text's place";
        else {
            memcpy(&text, image->code.elements + place, 4);
            if (text >= data)
                wrong = "a text's start";
        }
    }
    for (i = 1; i < image->native_calls.count; i++)
        if (image->native_calls.elements[i - 1].code_offset >= image->native_calls.elements[i].code_offset)
            wrong = "the calls' order";
    for (i = 0; i < image->handlers.count; i++) {
        const ScriptHandler *slot = &image->handlers.elements[i];
        if (!slot->function || !slot->descriptor_offset)
            continue;
        HandlerDescriptor about;
        const unsigned head = sizeof about;     // with the first of its texts' keys
        if (slot->descriptor_offset > data || data - slot->descriptor_offset < head) {
            wrong = "a slot's descriptor";
            continue;
        }
        memcpy(&about, image->data.elements + slot->descriptor_offset, head);
        if (about.state_count > (data - slot->descriptor_offset - head) / 4
            || about.description_key >= data - 4) {
            wrong = "a slot's texts";
            continue;
        }
        if ((about.state_count || about.state_variable) && about.state_variable > variables - 4)
            wrong = "a slot's variable";
        for (unsigned key = 0; key <= about.state_count; key++) {
            unsigned text;
            memcpy(&text, image->data.elements + slot->descriptor_offset + head - 4 + (size_t)key * 4, 4);
            if (text >= data - 4)
                wrong = "a slot's text";
        }
    }
    if (wrong)
        platform::log_line("a script not taken: %s", wrong);
    return !wrong;
}

// Whether a cell can be what a native takes it for: call_native asks before the native
// is called. An object that isn't there, 0, the natives look for themselves
bool cell_is(CellKind kind, int cell)
{
    if (!cell)
        return true;
    const void *object = known_address(cell);
    if (!object)
        return false;
    if (kind == KIND_MISSION)
        return *(const Vftable *const *)object == &Mission::vftable;
    if (kind == KIND_PLAYER_PART)
        return *(const Vftable *const *)object == &PlayerPart::vftable;
    if (!is_counted(object))
        return false;
    // (src/kinds.cpp: what isn't on a map has this bit)
    enum { NOT_ON_A_MAP = 4 };
    CountedObject *counted = (CountedObject *)object;
    if (kind == KIND_UNIT_LIST)
        return IS_A(counted, OBJECT_UNIT_LIST);
    // Where a unit is taken any object on the map is: the game's own scripts ask whether a
    // tree flies. The natives look for themselves (but one: check_helper)
    return kind == KIND_COUNTED || !(counted->class_bits() & NOT_ON_A_MAP);
}

// Every such text a native takes is the script's own: none gives one
bool cell_is_text(const ScriptCells &cells, int cell)
{
    return !cell || (unsigned)cell - TEXTS_AT < cells.strings_size;
}

const char *cell_text(const ScriptCells &cells, int cell)
{
    return cell ? cells.strings + ((unsigned)cell - TEXTS_AT) : 0;
}

// One of 16-bit characters is the script's own or what a native gave, a
// player's name (GetName), which is an address as an object's is
static std::unordered_set<int> &wide_texts()
{
    static auto *made = new std::unordered_set<int>;
    return *made;
}

void note_wide_text(int cell)
{
    if (cell)
        wide_texts().insert(cell);
}

bool cell_is_wide_text(const ScriptCells &cells, int cell)
{
    if (!cell)
        return true;
    unsigned offset = (unsigned)cell - TEXTS_AT;
    if (offset >= cells.strings_size)
        return wide_texts().count(cell) && known_address(cell);
    // Its end has to be there, too: the data ends in one 0 byte only
    for (; offset + 1 < cells.strings_size; offset += 2)
        if (!cells.strings[offset] && !cells.strings[offset + 1])
            return true;
    return false;
}

const WCHAR *cell_wide_text(const ScriptCells &cells, int cell)
{
    if ((unsigned)cell - TEXTS_AT < cells.strings_size)
        return (const WCHAR *)cell_text(cells, cell);
    return WORD_ADDRESS(const WCHAR *, cell);
}

bool cell_is_variable(const ScriptCells &cells, int cell)
{
    unsigned offset = (unsigned)cell - cells.variables_at;
    return !(offset % sizeof(int)) && offset < cells.variables_size;
}

void *cell_variable(const ScriptCells &cells, int cell)
{
    return (char *)cells.variables + ((unsigned)cell - cells.variables_at);
}

int g_scripts_stopped;

const char *moon_take_stopped_script()
{
    static std::string name;
    if (not_told.empty())
        return 0;
    name = not_told.front();
    not_told.erase(not_told.begin());
    return name.c_str();
}

static ScriptCells cells_of(RunningScript *copy)
{
    const LoadedScript *script = copy->script.get_script();
    ScriptCells cells;
    cells.strings = (const char *)script->data.elements;
    cells.strings_size = (unsigned)script->data.count;
    cells.variables = &copy->script_variables.state;
    cells.variables_size = script->variables_size & ~3u;
    cells.variables_at = VARIABLES_AT;
    return cells;
}

int moon_text_cell(unsigned offset) { return (int)(TEXTS_AT + offset); }
int moon_variable_cell(unsigned offset) { return (int)(VARIABLES_AT + offset); }

bool moon_native_known(int index, NativeKnown *native)
{
    if ((size_t)index >= natives().size())
        return false;
    *native = {natives()[(size_t)index].function, natives()[(size_t)index].kinds};
    return true;
}

bool moon_try_native(RunningScript *copy, int index, const int *arguments)
{
    ScriptCells cells = cells_of(copy);
    EcoMachine machine;
    machine.error = 0;
    machine.user = &cells;
    int answer;
    return call_native(&machine, (uint32_t)index, arguments, 0x1000, &answer) >= 0;
}

int run_script(RunningScript *copy, ScriptFunction function, const int *arguments, int count)
{
    const LoadedScript *script = copy->script.get_script();
    ScriptCells cells = cells_of(copy);
    EcoMachine machine;
    machine.code = script->code.elements;
    machine.code_size = (uint32_t)script->code.count;
    machine.links = (const EcoLink *)script->native_calls.elements;
    machine.link_count = (uint32_t)script->native_calls.count;
    machine.variables = cells.variables;
    machine.variables_size = cells.variables_size;
    machine.variables_at = cells.variables_at;
    machine.owner = ADDRESS_WORD(copy->owner.mission);
    machine.native = call_native;
    machine.user = &cells;
    int answer = eco_run(&machine, (uint32_t)function - 1, arguments, (uint32_t)count);
    if (machine.error) {
        g_scripts_stopped++;
        complain(script, machine);
    }
    return answer;
}
