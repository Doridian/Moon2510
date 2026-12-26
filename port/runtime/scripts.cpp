// The scripts run (src/script.h): their code by eco_machine.h, their natives
// by the table that their registration fills (src/scriptregister.cpp).
#include "../platform/error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../../src/names.h"
#include "../../src/script.h"
#include "eco_machine.h"
#include "natives.h"
#include "runtime.h"

static_assert(sizeof(EcoLink) == sizeof(ScriptNativeCall), "a native call to link, as the script has it");
static_assert(sizeof(int) == 4, "a cell");

namespace {

// The cells that are the address of a script's first variable and of its
// first text. Which natives take one is known by their types, so that they
// can't be confused with an object's.
const unsigned VARIABLES_AT = 0x7f000000;
const unsigned TEXTS_AT = 0x7e000000;

struct Native {
    AnyFunction function;
    NativeCall call;
    int arguments;
};

std::vector<Native> &natives()
{
    static std::vector<Native> *made = new std::vector<Native>;
    return *made;
}

int call_native(EcoMachine *machine, uint32_t index, const int32_t *arguments, uint32_t available,
                int32_t *answer)
{
    const std::vector<Native> &all = natives();
    if (index >= all.size() || !all[index].call || (uint32_t)all[index].arguments > available)
        return -1;
    *answer = all[index].call(all[index].function, *(const ScriptCells *)machine->user, arguments);
    return all[index].arguments;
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

void moon_native(int index, AnyFunction native, NativeCall call, int arguments)
{
    std::vector<Native> &all = natives();
    if (index < 0)
        return;
    if ((size_t)index >= all.size())
        all.resize((size_t)index + 1);
    all[(size_t)index] = {native, call, arguments};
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
            memcpy(&text, image->data.elements + slot->descriptor_offset + head - 4 + key * 4, 4);
            if (text >= data - 4)
                wrong = "a slot's text";
        }
    }
    if (wrong)
        platform::log_line("a script not taken: %s", wrong);
    return !wrong;
}

// Every such text a native takes is the script's own: none gives one
const char *cell_text(const ScriptCells &cells, int cell)
{
    unsigned offset = (unsigned)cell - TEXTS_AT;
    if (!cell)
        return 0;
    if (offset >= cells.strings_size) {
        platform::log_line("a native got %#x for a text", (unsigned)cell);
        return "";
    }
    return cells.strings + offset;
}

// One of 16-bit characters is the script's own or what a native gave, a
// player's name (GetName), which is an address as an object's is
const WCHAR *cell_wide_text(const ScriptCells &cells, int cell)
{
    if ((unsigned)cell - TEXTS_AT < cells.strings_size)
        return (const WCHAR *)cell_text(cells, cell);
    return WORD_ADDRESS(const WCHAR *, cell);
}

void *cell_variable(const ScriptCells &cells, int cell)
{
    unsigned offset = (unsigned)cell - cells.variables_at;
    static int none[2];
    if (offset >= cells.variables_size) {
        platform::log_line("a native got %#x for a variable's address", (unsigned)cell);
        return none;
    }
    return (char *)cells.variables + offset;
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

int run_script(RunningScript *copy, ScriptFunction function, const int *arguments, int count)
{
    const LoadedScript *script = copy->script.get_script();
    ScriptCells cells;
    cells.strings = (const char *)script->data.elements;
    cells.strings_size = (unsigned)script->data.count;
    cells.variables = &copy->script_variables.state;
    cells.variables_size = script->variables_size & ~3u;
    cells.variables_at = VARIABLES_AT;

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
