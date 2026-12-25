// The scripts run (src/script.h): their code by eco_machine.h, their natives
// by the table that their registration fills (src/scriptregister.cpp).
#include "../platform/error.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include "../../src/script.h"
#include "eco_machine.h"
#include "natives.h"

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

// Each place that stops a script, said once
void complain(const LoadedScript *script, const EcoMachine &machine)
{
    struct Said {
        DWORD id;
        uint32_t at;
    };
    static std::vector<Said> said;
    for (size_t i = 0; i < said.size(); i++)
        if (said[i].id == script->script_id.Data1 && said[i].at == machine.error_at)
            return;
    said.push_back({script->script_id.Data1, machine.error_at});
    platform::log_line("the script %08x stops at %#x: %s", (unsigned)script->script_id.Data1,
            (unsigned)machine.error_at, machine.error);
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
