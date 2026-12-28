/* Read the Rust test's bounded cases, using the existing C interpreter as
   the reference. The input never becomes executable memory. */
#include <stdio.h>
#include <stdlib.h>
#define ECO_LONGEST 100000
#include "../../../port/runtime/eco_machine.h"

static uint8_t arity[1346];
static uint32_t calls, trace, seed;

static uint32_t word(void)
{
    uint8_t bytes[4];
    if (fread(bytes, 1, 4, stdin) != 4)
        exit(2);
    return eco_word_at(bytes);
}

static int stub(EcoMachine *m, uint32_t id, const int32_t *args, uint32_t available,
                int32_t *result)
{
    (void)m;
    if (id >= sizeof(arity) || arity[id] > available)
        return -1;
    trace = (trace ^ id) * 16777619u;
    for (unsigned j = 0; j < arity[id]; j++)
        trace = (trace ^ (uint32_t)args[j]) * 16777619u;
    *result = (int32_t)((seed + (++calls * 3u) + id) % 7u) - 2;
    return arity[id];
}

int main(void)
{
    static uint8_t code[1024 * 1024];
    static EcoLink links[65536];
    static int32_t vars[16384];
    int32_t args[16];
    if (fread(arity, 1, sizeof(arity), stdin) != sizeof(arity))
        return 2;
    EcoMachine m = {0};
    m.variables_at = 0x7f000000;
    m.variables = vars;
    m.owner = 0xbeef0;
    m.native = stub;
    m.code = code;
    m.links = links;
    while ((m.code_size = word()) != 0) {
        if (m.code_size > sizeof(code) || fread(code, 1, m.code_size, stdin) != m.code_size)
            return 2;
        m.variables_size = word();
        m.link_count = word();
        if (m.variables_size > sizeof(vars) || m.variables_size % 4 || m.link_count > 65536)
            return 2;
        for (uint32_t i = 0; i < m.link_count; i++) {
            links[i].place = word();
            links[i].native = word();
        }
        for (uint32_t n = word(); n; n--) {
            uint32_t entry = word();
            seed = word();
            trace = calls = 0;
            for (uint32_t i = 0; i < m.variables_size / 4; i++)
                vars[i] = (int32_t)((seed + 3 * i) % 5) - 1;
            for (uint32_t i = 0; i < 16; i++)
                args[i] = (int32_t)((seed + 5 * i) % 6) - 1;
            int32_t answer = eco_run(&m, entry, args, 16);
            printf("%d %d %u %u", !!m.error, answer, calls, trace);
            for (uint32_t i = 0; i < m.variables_size / 4; i++)
                printf(" %d", vars[i]);
            printf("\n");
        }
    }
    return ferror(stdout) ? 2 : 0;
}
