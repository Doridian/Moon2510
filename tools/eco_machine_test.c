/* The port's machine for the scripts (port/runtime/eco_machine.h) with code
   of ours, so that nothing of the game is needed (tools/eco_machine_test.py
   builds and runs it; tools/eco_c_harness.c has the game's scripts).

   First the instructions that only players' mods have, inc and dec of eax
   and `and` and `or` of a register with a place, with every pair of some
   values: the result, and which way each conditional jump after it goes. In
   a 32-bit build the processor runs the same bytes and has to agree. Then
   code that tries to leave its stack, and code changed at random: the
   machine has to end each run, without touching anything outside. That is
   the compiler's checks' to see (-fsanitize=address,undefined). */
#define ECO_LONGEST 20000
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../port/runtime/eco_machine.h"
#ifdef __i386__
#include <sys/mman.h>
#endif

enum { VARIABLES_AT = 0x7f000000, VARIABLES = 4, MOST = 256 };

static const int32_t VALUES[] = {0, 1, -1, 5, -6, 0x0f0f, INT_MAX, INT_MIN, INT_MAX - 1, INT_MIN + 1};
enum { VALUE_COUNT = sizeof VALUES / sizeof VALUES[0] };

static int wrong, cases, natives_called;

/* Takes up to three arguments, reads each and answers with their sum */
static int native(EcoMachine *machine, uint32_t number, const int32_t *arguments, uint32_t available,
                  int32_t *answer)
{
    uint32_t i, sum = number;
    (void)machine;
    natives_called++;
    if (number > 3 || number > available)
        return -1;
    for (i = 0; i < number; i++)
        sum += (uint32_t)arguments[i];
    *answer = (int32_t)sum;
    return (int)number;
}

/* The code run from a block of exactly its size, so that a read past it shows */
static int32_t run(const uint8_t *code, uint32_t size, int32_t a, int32_t b, const char **error)
{
    static const EcoLink LINKS[] = {{12, 2}, {40, 1}, {60, 3}};
    uint8_t *own = (uint8_t *)malloc(size);
    int32_t *variables = (int32_t *)calloc(VARIABLES, 4);
    int32_t arguments[2], answer;
    EcoMachine machine;
    memset(&machine, 0, sizeof machine);
    memcpy(own, code, size);
    arguments[0] = a;
    arguments[1] = b;
    machine.code = own;
    machine.code_size = size;
    machine.links = LINKS;
    machine.link_count = sizeof LINKS / sizeof LINKS[0];
    machine.variables = variables;
    machine.variables_size = VARIABLES * 4;
    machine.variables_at = VARIABLES_AT;
    machine.owner = 77;
    machine.native = native;
    answer = eco_run(&machine, 0, arguments, 2);
    *error = machine.error;
    free(variables);
    free(own);
    return answer;
}

/* f(variables, a, b): eax = a; the instructions given; return eax */
static uint32_t function(uint8_t *code, const uint8_t *body, uint32_t size)
{
    static const uint8_t START[] = {0x55, 0x89, 0xe5, 0x83, 0xec, 0x04, 0x8b, 0x45, 0x0c};
    static const uint8_t END[] = {0x89, 0xec, 0x5d, 0xc2, 0x0c, 0x00};
    memcpy(code, START, sizeof START);
    memcpy(code + sizeof START, body, size);
    memcpy(code + sizeof START + size, END, sizeof END);
    return (uint32_t)(sizeof START + size + sizeof END);
}

static void expect(const char *what, const uint8_t *code, uint32_t size, int32_t a, int32_t b, int32_t want)
{
    const char *error;
    int32_t got = run(code, size, a, b, &error);
    cases++;
    if (error || got != want) {
        wrong++;
        printf("%s of %d and %d: %d, not %d%s%s\n", what, a, b, got, want, error ? ": " : "",
               error ? error : "");
    }
#ifdef __i386__
    {
        typedef int32_t __attribute__((stdcall)) (*Function)(void *, int32_t, int32_t);
        static uint8_t *room;
        if (!room) {
            void *made = mmap(0, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (made == MAP_FAILED) {
                perror("mmap");
                exit(2);
            }
            room = (uint8_t *)made;
        }
        memcpy(room, code, size);
        got = ((Function)room)(0, a, b);
        if (got != want) {
            wrong++;
            printf("%s of %d and %d: the processor says %d, not %d\n", what, a, b, got, want);
        }
    }
#endif
}

static void instructions(void)
{
    static const struct {
        const char *name;
        uint8_t bytes[4];
        uint32_t size;
    } ALL[] = {
        {"inc eax", {0x40}, 1},
        {"dec eax", {0x48}, 1},
        {"and eax, b", {0x23, 0x45, 0x10}, 3},
        {"or eax, b", {0x0b, 0x45, 0x10}, 3},
    };
    int which, i, j, jump;
    for (which = 0; which < 4; which++)
        for (i = 0; i < VALUE_COUNT; i++)
            for (j = 0; j < VALUE_COUNT; j++) {
                const int32_t a = VALUES[i], b = VALUES[j];
                uint8_t code[MOST], body[32];
                const uint32_t size = ALL[which].size;
                /* the result as the flags have it: with no bit lost */
                const int64_t whole = which == 0 ? (int64_t)a + 1 : which == 1 ? (int64_t)a - 1
                                      : which == 2 ? (a & b) : (a | b);
                const int32_t result = (int32_t)(uint32_t)(uint64_t)whole;
                expect(ALL[which].name, code, function(code, ALL[which].bytes, size), a, b, result);

                /* then: jcc over; eax = 0; jmp end; over: eax = 1; end */
                for (jump = 0x84; jump <= 0x8f; jump++) {
                    const uint8_t after[] = {0x0f, (uint8_t)jump, 10, 0, 0, 0, 0xb8, 0, 0, 0, 0,
                                             0xe9, 5, 0, 0, 0, 0xb8, 1, 0, 0, 0};
                    int taken;
                    switch (jump) {
                    case 0x84: taken = result == 0; break;
                    case 0x85: taken = result != 0; break;
                    case 0x8c: taken = whole < 0; break;
                    case 0x8d: taken = whole >= 0; break;
                    case 0x8e: taken = whole < 0 || result == 0; break;
                    case 0x8f: taken = whole >= 0 && result != 0; break;
                    default: continue;          /* the compiler makes no other */
                    }
                    memcpy(body, ALL[which].bytes, size);
                    memcpy(body + size, after, sizeof after);
                    expect(ALL[which].name, code, function(code, body, size + (uint32_t)sizeof after), a, b,
                           taken);
                }
            }
}

/* Code that takes the stack elsewhere, or reads and writes past what it has:
   each ends with a reason */
static void leaving(void)
{
    static const struct {
        const char *name;
        uint8_t bytes[24];
        uint32_t size;
    } ALL[] = {
        {"mov ebp, eax; mov esp, ebp", {0x89, 0xc5, 0x8b, 0xe5, 0x50}, 5},
        {"mov ebp, eax; mov esp, ebp, the other way", {0x89, 0xc5, 0x89, 0xec, 0x50}, 5},
        {"push eax; pop ebp; mov esp, ebp", {0x50, 0x5d, 0x8b, 0xe5, 0x50}, 5},
        {"mov esi, [ebp + 8]; lea esp, [esi + 8]", {0x8b, 0x75, 0x08, 0x8d, 0x66, 0x08, 0x50}, 7},
        {"mov esp, [ebp + 12]", {0x8b, 0x65, 0x0c, 0x50}, 4},
        {"or esp, eax", {0x0b, 0xe0, 0x50}, 3},
        {"and esp, [ebp + 12]", {0x23, 0x65, 0x0c, 0x50}, 4},
        {"sub esp, 0x7c, too often", {0x83, 0xec, 0x7c, 0xe9, 0xf8, 0xff, 0xff, 0xff}, 8},
        {"sub esp, -4", {0x83, 0xec, 0xfc, 0x50}, 4},
        {"mov [ebp - 0x7c], eax", {0x89, 0x45, 0x84}, 3},
        {"mov esi, eax; mov [esi], eax", {0x89, 0xc6, 0x89, 0x06}, 4},
        {"mov esi, [ebp + 8]; mov [esi + 16], eax", {0x8b, 0x75, 0x08, 0x89, 0x46, 0x10}, 6},
        {"mov esi, [ebp + 8]; mov [esi - 12], eax", {0x8b, 0x75, 0x08, 0x89, 0x46, 0xf4}, 6},
        {"mov ecx, [eax]", {0x8b, 0x08}, 2},
        {"jmp out", {0xe9, 0x00, 0x00, 0x00, 0x70}, 5},
        {"jmp back, for ever", {0xe9, 0xfb, 0xff, 0xff, 0xff}, 5},
        {"xor ecx, ecx; cdq; idiv ecx", {0x31, 0xc9, 0x99, 0xf7, 0xf9}, 5},
        {"int 0x80", {0xcd, 0x80}, 2},
        {"syscall", {0x0f, 0x05}, 2},
    };
    uint32_t i, j;
    for (i = 0; i < sizeof ALL / sizeof ALL[0]; i++)
        for (j = 0; j < VALUE_COUNT; j++) {
            uint8_t code[MOST];
            const char *error;
            uint32_t size = function(code, ALL[i].bytes, ALL[i].size);
            /* a number that is a place on the stack may be one: not this case */
            if (i < 3 && VALUES[j] >= 0 && VALUES[j] <= ECO_STACK_BYTES)
                continue;
            run(code, size, VALUES[j], 0, &error);
            cases++;
            if (!error) {
                wrong++;
                printf("%s with %d: went on\n", ALL[i].name, VALUES[j]);
            }
        }
}

static uint32_t drawn = 2510;
static uint32_t draw(uint32_t below)
{
    drawn ^= drawn << 13;
    drawn ^= drawn >> 17;
    drawn ^= drawn << 5;
    return drawn % below;
}

/* Every kind of instruction the machine takes, in pieces put together at
   random, some bytes changed */
static void at_random(long count)
{
    static const uint8_t PIECES[][9] = {    /* the length first */
        {3, 0x8b, 0x75, 0x08}, {3, 0x8b, 0x5e, 0xf4}, {3, 0x8b, 0x46, 0x08}, {3, 0x89, 0x46, 0x0c},
        {3, 0x8d, 0x46, 0x08}, {3, 0x8d, 0x4e, 0x04}, {1, 0x50}, {1, 0x51}, {1, 0x53}, {1, 0x56}, {1, 0x55},
        {1, 0x58}, {1, 0x59}, {1, 0x5a}, {1, 0x5b}, {1, 0x5d}, {1, 0x5e}, {1, 0x5f}, {1, 0x40}, {1, 0x48},
        {5, 0xb8, 5, 0, 0, 0}, {5, 0xb9, 0xff, 0xff, 0xff, 0x7f}, {5, 0xba, 0, 0, 0, 0x80}, {1, 0x99},
        {2, 0xf7, 0xf9}, {2, 0xf7, 0xe9}, {2, 0xf7, 0xd8}, {3, 0xf7, 0x7d, 0x0c}, {2, 0x01, 0xc8},
        {2, 0x03, 0xc1}, {2, 0x2b, 0xc1}, {2, 0x3b, 0xc1}, {2, 0x21, 0xc0}, {2, 0x31, 0xd2},
        {3, 0x23, 0x45, 0xfc}, {3, 0x0b, 0x45, 0xfc}, {3, 0x03, 0x45, 0x0c}, {3, 0x89, 0x45, 0xfc},
        {5, 0x3d, 1, 0, 0, 0}, {5, 0x05, 0, 0, 0, 0x40}, {5, 0x25, 0xff, 0, 0, 0}, {5, 0x0d, 1, 0, 0, 0},
        {3, 0x83, 0xec, 0x08}, {3, 0x83, 0xec, 0x7c}, {2, 0x89, 0xe5}, {2, 0x89, 0xec}, {2, 0x8b, 0xe5},
        {5, 0xe8, 0, 0, 0, 0}, {5, 0xe8, 0xf0, 0xff, 0xff, 0xff}, {5, 0xe9, 2, 0, 0, 0},
        {6, 0x0f, 0x84, 3, 0, 0, 0}, {6, 0x0f, 0x8c, 0xf0, 0xff, 0xff, 0xff}, {6, 0x0f, 0x8f, 1, 0, 0, 0},
        {3, 0xc2, 4, 0}, {3, 0xc2, 0xfc, 0xff}, {1, 0xc3},
    };
    enum { PIECE_COUNT = sizeof PIECES / sizeof PIECES[0] };
    long i, ended = 0;
    for (i = 0; i < count; i++) {
        uint8_t code[MOST];
        const char *error;
        uint32_t size = 0, k;
        if (draw(4)) {                          /* most start as functions do */
            memcpy(code, "\x55\x89\xe5\x83\xec\x08", 6);
            size = 6;
        }
        for (k = 4 + draw(40); k-- > 0;) {
            const uint8_t *piece = PIECES[draw(PIECE_COUNT)];
            memcpy(code + size, piece + 1, piece[0]);
            size += piece[0];
            if (size > MOST - 8)
                break;
        }
        for (k = draw(4); k-- > 0;)
            code[draw(size)] = (uint8_t)draw(256);
        run(code, size, (int32_t)draw(0xffffffffu), VALUES[draw(VALUE_COUNT)], &error);
        ended += !error;
    }
    printf("%ld runs at random, %ld to their end, %d natives called\n", count, ended, natives_called);
}

int main(int argc, char **argv)
{
    instructions();
    leaving();
    at_random(argc > 1 ? atol(argv[1]) : 200000);
    printf("%d of %d cases wrong\n", wrong, cases);
    return wrong != 0;
}
