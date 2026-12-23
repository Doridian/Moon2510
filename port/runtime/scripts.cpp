// The scripts run (src/script.h): their code by eco_machine.h, their natives
// by the table that their registration fills (src/scriptregister.cpp).
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include "../../src/script.h"
#include "eco_machine.h"
#include "natives.h"

static_assert(sizeof(EcoLink) == sizeof(Type_00751d00), "a native call to link, as the script has it");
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
void complain(const Class_0073ceec *script, const EcoMachine &machine)
{
    struct Said {
        DWORD id;
        uint32_t at;
    };
    static std::vector<Said> said;
    for (size_t i = 0; i < said.size(); i++)
        if (said[i].id == script->field_c8.Data1 && said[i].at == machine.error_at)
            return;
    said.push_back({script->field_c8.Data1, machine.error_at});
    fprintf(stderr, "moon2510: the script %08x stops at %#x: %s\n", (unsigned)script->field_c8.Data1,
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

void script_text_linked(Class_00751cc0 *code, unsigned place)
{
    unsigned offset;
    if (code->field_8 < 4 || place > (unsigned)code->field_8 - 4)
        return;
    memcpy(&offset, code->field_4 + place, 4);
    offset += TEXTS_AT;
    memcpy(code->field_4 + place, &offset, 4);
}

// Every text a native takes is the script's own: none gives one
const char *cell_text(const ScriptCells &cells, int cell)
{
    unsigned offset = (unsigned)cell - TEXTS_AT;
    if (!cell)
        return 0;
    if (offset >= cells.strings_size) {
        fprintf(stderr, "moon2510: a native got %#x for a text\n", (unsigned)cell);
        return "";
    }
    return cells.strings + offset;
}

void *cell_variable(const ScriptCells &cells, int cell)
{
    unsigned offset = (unsigned)cell - cells.variables_at;
    static int none[2];
    if (offset >= cells.variables_size) {
        fprintf(stderr, "moon2510: a native got %#x for a variable's address\n", (unsigned)cell);
        return none;
    }
    return (char *)cells.variables + offset;
}

void moon_natives_print() { FILE *f = fopen(getenv("NP"), "w"); if (!f) return; for (size_t i = 0; i < natives().size(); i++) fprintf(f, "%d %d\n", (int)i, natives()[i].arguments); fclose(f); }
int run_script(Type_006ce670 *copy, Type_006ce670_f function, const int *arguments, int count)
{
    static bool np; if (!np && getenv("NP")) { np = true; moon_natives_print(); }
    const Class_0073ceec *script = copy->field_8.FUN_004a5110();
    ScriptCells cells;
    cells.strings = (const char *)script->field_48.field_4;
    cells.strings_size = (unsigned)script->field_48.field_8;
    cells.variables = &copy->field_c.field_0;
    cells.variables_size = script->field_c0 & ~3u;
    cells.variables_at = VARIABLES_AT;

    EcoMachine machine;
    machine.code = script->field_8.field_4;
    machine.code_size = (uint32_t)script->field_8.field_8;
    machine.links = (const EcoLink *)script->field_5c.field_4;
    machine.link_count = (uint32_t)script->field_5c.field_8;
    machine.variables = cells.variables;
    machine.variables_size = cells.variables_size;
    machine.variables_at = cells.variables_at;
    machine.owner = ADDRESS_WORD(copy->field_0.mission);
    machine.native = call_native;
    machine.user = &cells;
    int answer = eco_run(&machine, (uint32_t)function - 1, arguments, (uint32_t)count);
    if (machine.error)
        complain(script, machine);
    return answer;
}
