/* The translated scripts against the original's code (tools/eco_c.py test).

   Built 32-bit for one script, with its translation (TRANSLATED) and the
   table eco_c.py writes (TABLE): the script's code with its relocations
   applied for CODE_BASE and STR_BASE, its natives' argument counts and its
   entry points. Runs every entry point both ways, from the same variables,
   with the same fake natives, and compares the natives' calls, the answer
   and the variables. Then the port's own way of running the same code
   (port/runtime/eco_machine.h) against the original's, likewise. Prints one line: the runs and calls compared, and
   the first difference if there is one. Our code; it reads only what
   eco_c.py hands it. */
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

static unsigned char hits[1 << 16];
#define ECO_HIT(n) (hits[n] = 1)
#include TRANSLATED
#include "../port/runtime/eco_machine.h"

#define CODE_BASE 0x13570000u
#define STR_BASE 0x24680000u
#define STUB_BASE 0x35790000u
#define STUB_SIZE 16u
#define REGION 0x00100000u
#define VARS_AT 0x468a0000u              /* the variables' address for the port's machine */

struct entry { uint32_t off; int argc; eco_entry fn; const char *what; int answer; };
#include TABLE

#define VARS_BEFORE 3
#define MAX_VARS 4096
#define MAX_CALLS 4096

struct call { int index, argc; int64_t argv[8]; };
struct run {
    int calls, fault;
    struct call call[MAX_CALLS];
    int64_t answer;
    int64_t vars[MAX_VARS];
};

static struct run runs[3];            /* the original's, the translation's, the port's */
static struct run *now;
static uint32_t seed, counter;
static eco_word var_block[VARS_BEFORE + MAX_VARS];
static sigjmp_buf out;

/* A pointer into the strings or the variables, by its offset, so that the
   original's and the translation's agree */
static int64_t normal(eco_word w, const char *strings)
{
    uintptr_t u = (uintptr_t)w;
    uintptr_t v = (uintptr_t)var_block;
    if (u >= (uintptr_t)strings && u < (uintptr_t)strings + STRINGS_SIZE + 1)
        return 0x5000000000LL + (int64_t)(u - (uintptr_t)strings);
    if (u >= VARS_AT && u < VARS_AT + VARIABLES)
        return 0x6000000000LL + VARS_BEFORE * (int64_t)sizeof(eco_word) + (int64_t)(u - VARS_AT);
    if (u >= v && u < v + sizeof var_block)
        return 0x6000000000LL + (int64_t)(u - v);
    return (int64_t)(int32_t)w;
}

/* Every native answers from the seed and how many came before: small
   numbers, so that the scripts' comparisons go both ways */
static eco_word fake(int index, int argc, const eco_word *argv, const char *strings)
{
    if (now->calls < MAX_CALLS) {
        struct call *c = &now->call[now->calls];
        c->index = index;
        c->argc = argc;
        for (int i = 0; i < argc && i < 8; i++)
            c->argv[i] = normal(argv[i], strings);
    }
    now->calls++;
    uint32_t h = (seed * 2654435761u) ^ (++counter * 40503u) ^ (uint32_t)index * 7919u;
    h ^= h >> 13;
    h *= 0x85EBCA6Bu;
    h ^= h >> 16;
    if (h % 4 == 0)       /* now and then a larger one */
        return (eco_word)((int32_t)(h % 4001u) - 1000);
    return (eco_word)((int32_t)(h % 7) - 2);
}

/* The translation's runtime */
eco_word eco_native(int index, int argc, const eco_word *argv)
{
    return fake(index, argc, argv, STR);
}

void eco_idiv(eco_word *eax, eco_word *edx, eco_word divisor)
{
    int64_t n = (int64_t)(((uint64_t)(uint32_t)*edx << 32) | (uint32_t)*eax);
    int32_t d = (int32_t)divisor;
    if (d == 0 || n / d > INT32_MAX || n / d < INT32_MIN)
        siglongjmp(out, 1);
    *eax = (eco_word)(int32_t)(n / d);
    *edx = (eco_word)(int32_t)(n % d);
}

void eco_div(eco_word *eax, eco_word *edx, eco_word divisor)
{
    uint64_t n = ((uint64_t)(uint32_t)*edx << 32) | (uint32_t)*eax;
    uint32_t d = (uint32_t)divisor;
    if (d == 0 || n / d > UINT32_MAX)
        siglongjmp(out, 1);
    *eax = (eco_word)(int32_t)(uint32_t)(n / d);
    *edx = (eco_word)(int32_t)(uint32_t)(n % d);
}

/* The original's side: its native calls land in a stub per native, which
   passes the index and the count to dispatch, which pops them stdcall's way */
int32_t native32(int32_t index, int32_t argc, const int32_t *argv);
__attribute__((force_align_arg_pointer, used))
int32_t native32(int32_t index, int32_t argc, const int32_t *argv)
{
    eco_word a[16];
    for (int i = 0; i < argc && i < 16; i++)
        a[i] = argv[i];
    return (int32_t)fake(index, argc, a, (const char *)(uintptr_t)STR_BASE);
}

__asm__(
    ".text\n"
    "dispatch:\n"
    "    mov %esp, %ecx\n"
    "    push %edx\n"
    "    lea 4(%ecx), %ecx\n"
    "    push %ecx\n"
    "    push %edx\n"
    "    push %eax\n"
    "    call native32\n"
    "    add $12, %esp\n"
    "    pop %edx\n"
    "    pop %ecx\n"
    "    lea (%esp,%edx,4), %esp\n"
    "    jmp *%ecx\n");
extern char dispatch[];

/* The port's machine: the same code, its texts at STR_BASE */
static int machine_native(EcoMachine *m, uint32_t index, const int32_t *argv, uint32_t available,
                          int32_t *answer)
{
    (void)m;
    if (index >= sizeof NATIVE_ARGS / sizeof NATIVE_ARGS[0] || (uint32_t)NATIVE_ARGS[index] > available)
        return -1;
    *answer = native32((int32_t)index, NATIVE_ARGS[index], argv);
    return NATIVE_ARGS[index];
}

static int32_t interpreted(const struct entry *e, eco_word *vars, const eco_word *a)
{
    int32_t args[8];
    EcoMachine m;
    memset(&m, 0, sizeof m);
    m.code = (const uint8_t *)(uintptr_t)CODE_BASE;
    m.code_size = CODE_SIZE;
    m.links = LINKS;
    m.link_count = sizeof LINKS / sizeof LINKS[0] - 1;
    m.variables = (int32_t *)vars;
    m.variables_size = VARIABLES;
    m.variables_at = VARS_AT;
    m.owner = (int32_t)vars[-3];
    m.native = machine_native;
    for (int i = 0; i < 8; i++)
        args[i] = (int32_t)a[i];
    int32_t answer = eco_run(&m, e->off, args, (uint32_t)e->argc);
    if (m.error) {
        if (!strstr(m.error, "division"))
            printf("the port's machine: %s at %#x\n", m.error, m.error_at);
        now->fault = 1;
    }
    return answer;
}

static void on_fault(int sig)
{
    (void)sig;
    siglongjmp(out, 1);
}

typedef int32_t __attribute__((stdcall)) (*f0)(eco_word *);
typedef int32_t __attribute__((stdcall)) (*f1)(eco_word *, int32_t);
typedef int32_t __attribute__((stdcall)) (*f2)(eco_word *, int32_t, int32_t);
typedef int32_t __attribute__((stdcall)) (*f3)(eco_word *, int32_t, int32_t, int32_t);
typedef int32_t __attribute__((stdcall)) (*f4)(eco_word *, int32_t, int32_t, int32_t, int32_t);
typedef int32_t __attribute__((stdcall)) (*f5)(eco_word *, int32_t, int32_t, int32_t, int32_t, int32_t);
typedef int32_t __attribute__((stdcall)) (*f6)(eco_word *, int32_t, int32_t, int32_t, int32_t, int32_t,
                                                int32_t);

static int32_t original(const struct entry *e, eco_word *vars, const eco_word *a)
{
    void *p = (void *)(uintptr_t)(CODE_BASE + e->off);
    switch (e->argc) {
    case 0: return ((f0)p)(vars);
    case 1: return ((f1)p)(vars, a[0]);
    case 2: return ((f2)p)(vars, a[0], a[1]);
    case 3: return ((f3)p)(vars, a[0], a[1], a[2]);
    case 4: return ((f4)p)(vars, a[0], a[1], a[2], a[3]);
    case 5: return ((f5)p)(vars, a[0], a[1], a[2], a[3], a[4]);
    case 6: return ((f6)p)(vars, a[0], a[1], a[2], a[3], a[4], a[5]);
    }
    fprintf(stderr, "harness: %d arguments\n", e->argc);
    exit(2);
}

static void *map_at(uint32_t base)
{
    void *p = mmap((void *)(uintptr_t)base, REGION, PROT_READ | PROT_WRITE | PROT_EXEC,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void *)(uintptr_t)base) {
        perror("harness: mmap");
        exit(2);
    }
    return p;
}

static void load(const char *path, void *to, size_t size)
{
    FILE *f = fopen(path, "rb");
    if (!f || fread(to, 1, size, f) != size) {
        fprintf(stderr, "harness: %s\n", path);
        exit(2);
    }
    fclose(f);
}

/* One entry point one way, from the seed's variables */
static void play(int which, const struct entry *e, const eco_word *args)
{
    struct run *r = &runs[which];
    memset(r, 0, sizeof *r);
    now = r;
    counter = 0;
    eco_word *vars = var_block + VARS_BEFORE;
    for (int i = 0; i < VARS_BEFORE + MAX_VARS; i++)
        var_block[i] = seed % 4 == 0 ? (eco_word)(int32_t)((seed * 2654435761u + (uint32_t)i * 40503u) % 4001u) - 1000
                                     : (eco_word)(int32_t)((seed * 31u + (uint32_t)i * 17u) % 5u) - 1;
    vars[-3] = 0x0BEEF0;                /* the owner */
    vars[0] = 0;                        /* the state */
    vars[1] = 200;                      /* the loop budget */
    if (sigsetjmp(out, 1)) {
        r->fault = 1;
    } else if (which == 0) {
        r->answer = original(e, vars, args);
    } else if (which == 2) {
        r->answer = interpreted(e, vars, args);
    } else {
        r->answer = (int32_t)e->fn(vars, args);
    }
    for (int i = 0; i < VARIABLES / 4 && i < MAX_VARS; i++)
        r->vars[i] = normal(vars[i], which == 1 ? STR : (const char *)(uintptr_t)STR_BASE);
}

static int compare(const struct entry *e, int which)
{
    struct run *a = &runs[0], *b = &runs[which];
    const char *what = 0;
    int at = -1;
    if (a->fault != b->fault)
        what = "a fault one way only";
    else if (a->calls != b->calls)
        what = "the number of native calls";
    else {
        for (int i = 0; i < a->calls && i < MAX_CALLS && !what; i++) {
            if (a->call[i].index != b->call[i].index || a->call[i].argc != b->call[i].argc
                || memcmp(a->call[i].argv, b->call[i].argv, sizeof a->call[i].argv)) {
                what = "a native call";
                at = i;
            }
        }
        if (!what && !a->fault && e->answer && (int32_t)a->answer != (int32_t)b->answer)
            what = "the answer";
        for (int i = 0; !what && i < VARIABLES / 4 && i < MAX_VARS; i++)
            if (a->vars[i] != b->vars[i]) {
                what = "a variable";
                at = i;
            }
    }
    if (what) {
        printf("%s: differ %s seed %u at %#x: %s (%d)\n", which == 1 ? "the translation" : "the port's machine", e->what, seed, e->off, what, at);
        if (at >= 0 && at < a->calls && at < MAX_CALLS)
            printf("  original native %d (%d args) %llx %llx, the other native %d (%d args) %llx %llx\n",
                   a->call[at].index, a->call[at].argc, (long long)a->call[at].argv[0],
                   (long long)a->call[at].argv[1], b->call[at].index, b->call[at].argc,
                   (long long)b->call[at].argv[0], (long long)b->call[at].argv[1]);
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: harness CODE.bin STRINGS.bin\n");
        return 2;
    }
    char *code = map_at(CODE_BASE);
    char *strings = map_at(STR_BASE);
    unsigned char *stubs = map_at(STUB_BASE);
    load(argv[1], code, CODE_SIZE);
    load(argv[2], strings, STRINGS_SIZE);
    /* mov eax, index; mov edx, argc; jmp dispatch */
    for (unsigned i = 0; i < sizeof NATIVE_ARGS / sizeof NATIVE_ARGS[0]; i++) {
        unsigned char *s = stubs + i * STUB_SIZE;
        int32_t rel = (int32_t)((uintptr_t)dispatch - (uintptr_t)(s + 15));
        s[0] = 0xB8;
        memcpy(s + 1, &i, 4);
        s[5] = 0xBA;
        memcpy(s + 6, &NATIVE_ARGS[i], 4);
        s[10] = 0xE9;
        memcpy(s + 11, &rel, 4);
    }
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_fault;
    sa.sa_flags = SA_NODEFER;
    sigaction(SIGFPE, &sa, 0);

    int n = sizeof ENTRIES / sizeof ENTRIES[0], runs_done = 0, differ = 0;
    long calls = 0;
    for (int i = 0; i < n; i++) {
        for (seed = 1; seed <= SEEDS; seed++) {
            eco_word args[8];
            for (int k = 0; k < 8; k++)
                args[k] = seed % 3 == 0 ? (eco_word)(int32_t)((seed * 40503u + (uint32_t)k * 7919u) % 4001u) - 1000
                                        : (eco_word)(int32_t)((seed * 7u + (uint32_t)k * 3u) % 6u) - 1;
            play(0, &ENTRIES[i], args);
            play(1, &ENTRIES[i], args);
            play(2, &ENTRIES[i], args);
            runs_done++;
            calls += runs[0].calls;
            if (compare(&ENTRIES[i], 1) + compare(&ENTRIES[i], 2)) {
                differ++;
                break;
            }
        }
    }
    int reached = 0;
    for (int i = 0; i < ECO_BLOCKS; i++) {
        reached += hits[i];
        if (!hits[i] && getenv("ECO_C_UNREACHED"))
            printf("unreached block %d\n", i);
    }
    printf("%d entries, %d runs, %ld native calls, %d differ, %d of %d blocks reached\n", n, runs_done,
           calls, differ, reached, (int)ECO_BLOCKS);
    return differ ? 1 : 0;
}
