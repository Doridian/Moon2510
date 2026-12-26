// The rendering baseline (docs/HOOK.md, "Frames"): with the OpenGL renderer,
// the GL calls of chosen frames, and a picture of each.
//
// The game calls GL through g_OpenGLProcs, which LoadOpenGL fills through the
// executable's GetProcAddress slot. frames_install puts ours in that slot, so
// every entry the game gets for that table is a stub of ours: it says which
// call it is, then goes on to the real one with the registers and the stack
// as they were. All of them are wrapped; the ones the game uses have their
// arguments recorded.
//
// E2150_FRAMES=N[,N...]: the world ticks whose frames to record (a frame
// shows the world as the last tick left it). E2150_FRAMES_DIR: where to, a
// file per frame (frames.h) and a .bmp beside it. Both need E2150_TRACE,
// whose probe tells the ticks.
// E2150_FRAMES_BATCH=N: the values of that batch of the first of them (its place
// among the records, as tools/frames.py diff has it) into hook.log, as hex.
// E2150_FRAMES_PIN: what's pinned, of clock, pace and sse.
// E2150_CAMERA=X,Y,Z,A,B: the camera put there at the first world tick, as
// the script natives put it (native_put_camera: tiles, and 128ths of pi).
#include <windows.h>
#include "trace.h"
#include "frames.h"
#include "../src/globals.h"
#include "../src/view.h"
#include "../src/terrain.h"

struct GLProc {
    const char *name;
    void **slot;
};

const int GL_PROCS = 355;               // up to 0x76c6e4, where LoadOpenGL stops
extern "C" int g_has_sse;               // the processor has SSE
extern "C" const GLProc g_OpenGLProcs[GL_PROCS];
extern "C" HMODULE g_hOpenGL;
extern "C" DWORD g_world_tick;          // the world tick counter
extern "C" DWORD g_ticks_a_second;      // ticks a second
extern "C" DWORD g_last_frame_start;    // when the main thread's frame started, the low half
extern "C" HANDLE g_not_paused_event;   // set while the game isn't paused
extern "C" DWORD g_longest_frame_interval;  // the longest the tick thread goes on without a
extern "C" DWORD DAT_0077acec;          // frame, 64 bits; 0: a frame for every tick (run_ticks)
extern "C" DWORD g_frame_count;         // the frames drawn since the program started (run_frames)
extern "C" unsigned __int64 game_clock();       // the game's clock (src/clock.cpp)
extern "C" void __stdcall native_put_camera(int x, int y, int z, int a, int b, int c, int level);

// What the calls take: DWORDs of arguments, and for a pointer among them,
// which argument it is and how many DWORDs it points at (hashed). And each
// argument as the port needs it: i a number, f a float, d a double, p an address
struct Signature {
    const char *name;
    BYTE words;
    BYTE pointer;       // the argument's place, from 1; 0: none
    BYTE pointed;
    const char *takes;
};

static const Signature SIGNATURES[] = {
    { "glBegin", 1, 0, 0, "i" },
    { "glBindTexture", 2, 0, 0, "ii" },
    { "glBlendFunc", 2, 0, 0, "ii" },
    { "glClear", 1, 0, 0, "i" },
    { "glClearColor", 4, 0, 0, "ffff" },
    { "glClearDepth", 2, 0, 0, "d" },
    { "glColor3f", 3, 0, 0, "fff" },
    { "glColor3fv", 1, 1, 3, "p" },
    { "glColor4f", 4, 0, 0, "ffff" },
    { "glColor4fv", 1, 1, 4, "p" },
    { "glDeleteTextures", 2, 2, 1, "ip" },  // the game deletes them one by one (opengl_release_texture)
    { "glDepthFunc", 1, 0, 0, "i" },
    { "glDepthMask", 1, 0, 0, "i" },
    { "glDisable", 1, 0, 0, "i" },
    { "glEnable", 1, 0, 0, "i" },
    { "glEnd", 0, 0, 0, "" },
    { "glFinish", 0, 0, 0, "" },
    { "glFogfv", 2, 2, 4, "ip" },  // only GL_FOG_COLOR (opengl_set_fog_colour)
    { "glGenTextures", 1, 0, 0, "i" },  // how many; the names come back later
    { "glGetString", 1, 0, 0, "i" },
    { "glLoadIdentity", 0, 0, 0, "" },
    { "glMatrixMode", 1, 0, 0, "i" },
    { "glOrtho", 12, 0, 0, "dddddd" },
    { "glReadPixels", 6, 0, 0, "iiiiii" },
    { "glShadeModel", 1, 0, 0, "i" },
    { "glTexCoord2f", 2, 0, 0, "ff" },
    { "glTexCoord2fv", 1, 1, 2, "p" },
    { "glTexEnvf", 3, 0, 0, "iif" },
    { "glTexImage2D", 8, 0, 0, "iiiiiiiip" },  // and its image's hash
    { "glTexParameterf", 3, 0, 0, "iif" },
    { "glVertex3f", 3, 0, 0, "fff" },
    { "glVertex3fv", 1, 1, 3, "p" },
    { "wglSwapBuffers", 0, 0, 0, "" },  // a handle, not the same from run to run
};

// What a call means to the recorder, beyond its record
enum Kind { OTHER, BEGIN, END, VERTEX, COLOR, TEXCOORD, BIND, IMAGE, DELETED, SWAP };

typedef void (__stdcall *GetIntegerv)(DWORD, int *);
typedef void (__stdcall *GetFloatv)(DWORD, float *);
typedef BYTE (__stdcall *IsEnabled)(DWORD);
typedef void (__stdcall *GetTexEnviv)(DWORD, DWORD, int *);
typedef const char *(__stdcall *GetString)(DWORD);
typedef void (__stdcall *ReadPixels)(int, int, int, int, DWORD, DWORD, void *);

const DWORD STUB_SIZE = 10;             // push index; jmp gl_entry
// Where the pinned frame counter starts: past any the menus reach
const DWORD FRAME_COUNTER = 0x100000;
const DWORD FNV = 2166136261u;
const DWORD TEXTURES = 65536;
const int MAX_FRAMES = 64;

static void *g_real[GL_PROCS];
static BYTE g_kind[GL_PROCS];
static const Signature *g_signature[GL_PROCS];
static HANDLE (__stdcall *g_currentContext)();  // the real wglGetCurrentContext
static BYTE *g_stubs;
static FARPROC (WINAPI *g_getProcAddress)(HMODULE, LPCSTR);

static DWORD g_wanted[MAX_FRAMES];      // the ticks still to record
static int g_wantedCount;
static char g_dir[MAX_PATH];
static DWORD g_pins;
static bool g_cameraSet;
static int g_camera[5];

static DWORD *g_textures;               // by name: the hash of its images so far
static DWORD g_bound;
static bool g_frameOver = true;         // the next call starts a frame
static DWORD g_frames;
static DWORD g_ticks;
static volatile bool g_clockPinned;
static unsigned __int64 g_clock;
static DWORD g_pace;                    // the game's own time between frames (g_longest_frame_interval)

static HANDLE g_file = INVALID_HANDLE_VALUE;    // the frame being recorded
static DWORD g_tick;                    // and its tick
static BYTE g_buffer[65536];
static DWORD g_used;
static bool g_inBatch;
static int g_record;                    // the records so far, but the state's
static int g_told = -1;                 // the batch whose values are told
static BatchRecord g_batch;

static DWORD fnv(DWORD hash, const void *data, DWORD size)
{
    const BYTE *b = (const BYTE *)data;
    while (size--) {
        hash ^= *b++;
        hash *= 16777619;
    }
    return hash;
}

static int find(const char *name)
{
    for (int i = 0; i < GL_PROCS; i++)
        if (lstrcmpA(g_OpenGLProcs[i].name, name) == 0)
            return i;
    return -1;
}

// The real entry point of a call the recorder makes itself
static void *real(const char *name)
{
    int i = find(name);
    return i < 0 ? NULL : g_real[i];
}

static void flush()
{
    DWORD n;
    if (g_used)
        WriteFile(g_file, g_buffer, g_used, &n, NULL);
    g_used = 0;
}

static void put(const void *data, DWORD size)
{
    if (g_used + size > sizeof g_buffer)
        flush();
    BYTE *to = g_buffer + g_used;
    const BYTE *from = (const BYTE *)data;
    g_used += size;
    while (size--)
        *to++ = *from++;
}

static void put_record(WORD what, const DWORD *words, DWORD count)
{
    WORD head[2] = { what, (WORD)count };
    if (what != FRAME_STATE)
        g_record++;
    put(head, sizeof head);
    put(words, count * sizeof *words);
}

// --- a frame -------------------------------------------------------------------

// The state the game sets, which a frame starts with as the last one left it
static void put_state()
{
    static const DWORD enabled[] = {
        0xb44, 0xb50, 0xb57, 0xb60, 0xb71, 0xb90, 0xbc0, 0xbd0, 0xbe2, 0xc11, 0xde1,
    };
    // the enum, and how many values it has
    static const DWORD ints[][2] = {
        { 0xb54, 1 }, { 0xb65, 1 }, { 0xb72, 1 }, { 0xb74, 1 }, { 0xba0, 1 }, { 0xba2, 4 },
        { 0xbe0, 1 }, { 0xbe1, 1 },
    };
    static const DWORD floats[][2] = {
        { 0xb00, 4 }, { 0xb62, 1 }, { 0xb63, 1 }, { 0xb64, 1 }, { 0xb66, 4 }, { 0xb73, 1 },
        { 0xba6, 16 }, { 0xba7, 16 },
    };
    IsEnabled isEnabled = (IsEnabled)real("glIsEnabled");
    GetIntegerv getIntegerv = (GetIntegerv)real("glGetIntegerv");
    GetFloatv getFloatv = (GetFloatv)real("glGetFloatv");
    GetTexEnviv getTexEnviv = (GetTexEnviv)real("glGetTexEnviv");
    DWORD words[2 + 16];
    int i;
    for (i = 0; i < sizeof enabled / sizeof *enabled; i++) {
        words[0] = 0;
        words[1] = enabled[i];
        words[2] = isEnabled(enabled[i]);
        put_record(FRAME_STATE, words, 3);
    }
    for (i = 0; i < sizeof ints / sizeof *ints; i++) {
        words[0] = 1;
        words[1] = ints[i][0];
        getIntegerv(ints[i][0], (int *)(words + 2));
        put_record(FRAME_STATE, words, 2 + ints[i][1]);
    }
    for (i = 0; i < sizeof floats / sizeof *floats; i++) {
        words[0] = 2;
        words[1] = floats[i][0];
        getFloatv(floats[i][0], (float *)(words + 2));
        put_record(FRAME_STATE, words, 2 + floats[i][1]);
    }
    words[0] = 3;
    words[1] = 0x2200;          // GL_TEXTURE_ENV_MODE, of GL_TEXTURE_ENV
    getTexEnviv(0x2300, 0x2200, (int *)(words + 2));
    put_record(FRAME_STATE, words, 3);
}

static void frame_begin(DWORD tick)
{
    char path[MAX_PATH + 16];
    static bool said;
    if (!said) {                // whose OpenGL drew the pictures: GL_RENDERER, GL_VERSION
        GetString getString = (GetString)real("glGetString");
        said = true;
        say("hook: frames: ");
        say(getString(0x1f01));
        say(", OpenGL ");
        say(getString(0x1f02));
        WORD control = 0;       // the FPU's precision, as the game draws
#if defined(PORT) && !defined(__x86_64__) && !defined(__i386__)
        // (there's no x87)
#elif defined(PORT)
        __asm__ __volatile__("fnstcw %0" : "=m"(control));
#else
        __asm fnstcw control
#endif
        wsprintfA(path, ", FPU control word %04x\r\n", control);
        say(path);
    }
    if (g_pins & PIN_CLOCK && game_clock() != g_clock) {
        say("hook: frames: the clock isn't pinned, nothing recorded\r\n");
        return;
    }
    wsprintfA(path, "%s\\%lu.part", g_dir, tick);
    g_file = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                         FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_file == INVALID_HANDLE_VALUE)
        return;
    g_tick = tick;
    g_used = 0;
    FrameHeader h = { { 'E', '2', 'G', 'L' }, FRAME_VERSION };
    int viewport[4], i;
    ((GetIntegerv)real("glGetIntegerv"))(0xba2, viewport);
    h.tick = tick;
    h.frame = g_frames;
    h.ticks = g_ticks;
    h.width = viewport[2];
    h.height = viewport[3];
    h.pins = g_pins;
    unsigned __int64 now = game_clock();
    h.clock[0] = (DWORD)now;
    h.clock[1] = ((DWORD *)&now)[1];
    h.level = -1;
    const View *view = current_view();
    if (view) {
        const CameraRecord &c = g_camera_records.elements[view->cameras[view->camera_index]->record_index];
        h.camera[0] = c.look_at[0];
        h.camera[1] = c.look_at[1];
        h.camera[2] = c.look_at[2];
        h.camera[3] = c.angle;
        h.camera[4] = c.wanted_slope;
        h.level = c.level_index;
    }
    h.names = GL_PROCS;
    for (i = 0; i < GL_PROCS; i++)
        h.namesSize += lstrlenA(g_OpenGLProcs[i].name) + 1;
    DWORD pad = (4 - h.namesSize % 4) % 4, zero = 0;
    h.namesSize += pad;
    put(&h, sizeof h);
    for (i = 0; i < GL_PROCS; i++)
        put(g_OpenGLProcs[i].name, lstrlenA(g_OpenGLProcs[i].name) + 1);
    put(&zero, pad);
    put_state();
}

// The back buffer as the game is about to show it, as a .bmp: its rows
// bottom up, as GL reads them
static void picture()
{
    char path[MAX_PATH + 16];
    int viewport[4];
    ((GetIntegerv)real("glGetIntegerv"))(0xba2, viewport);
    DWORD size = (viewport[2] * 3 + 3) / 4 * 4 * viewport[3], n;
    void *pixels = VirtualAlloc(NULL, size, MEM_COMMIT, PAGE_READWRITE);
    if (!pixels)
        return;
    // GL_BGR_EXT, GL_UNSIGNED_BYTE; rows on 4 bytes, GL's default and a .bmp's
    ((ReadPixels)real("glReadPixels"))(0, 0, viewport[2], viewport[3], 0x80e0, 0x1401, pixels);
    BITMAPFILEHEADER f = { 0x4d42, sizeof f + sizeof(BITMAPINFOHEADER) + size, 0, 0,
                           sizeof f + sizeof(BITMAPINFOHEADER) };
    BITMAPINFOHEADER b = { sizeof b, viewport[2], viewport[3], 1, 24, BI_RGB, size };
    wsprintfA(path, "%s\\%lu.bmp", g_dir, g_tick);
    HANDLE out = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                             NULL);
    if (out != INVALID_HANDLE_VALUE) {
        WriteFile(out, &f, sizeof f, &n, NULL);
        WriteFile(out, &b, sizeof b, &n, NULL);
        WriteFile(out, pixels, size, &n, NULL);
        CloseHandle(out);
    }
    VirtualFree(pixels, 0, MEM_RELEASE);
}

static void frame_end()
{
    char part[MAX_PATH + 16], path[MAX_PATH + 16];
    picture();
    flush();
    CloseHandle(g_file);
    g_file = INVALID_HANDLE_VALUE;
    // under its own name once it's whole
    wsprintfA(part, "%s\\%lu.part", g_dir, g_tick);
    wsprintfA(path, "%s\\%lu.gl", g_dir, g_tick);
    MoveFileExA(part, path, MOVEFILE_REPLACE_EXISTING);
}

// --- a call --------------------------------------------------------------------

static void batch_vertex(const float *v)
{
    BatchRecord &b = g_batch;
    b.positions = fnv(b.positions, v, 3 * sizeof *v);
    for (int i = 0; i < 3; i++) {
        if (!b.vertices || v[i] < b.low[i])
            b.low[i] = v[i];
        if (!b.vertices || v[i] > b.high[i])
            b.high[i] = v[i];
    }
    b.vertices++;
}

// The bytes of a pixel, for the formats and types GL 1.1 and its packed
// pixels have; the game's own are all GL_RGBA, GL_UNSIGNED_BYTE
static DWORD pixel_size(DWORD format, DWORD type)
{
    if (type >= 0x8363 && type <= 0x8366 || type == 0x8033 || type == 0x8034)
        return 2;
    switch (format) {
    case 0x1908: case 0x80e1:   return 4;
    case 0x1907: case 0x80e0:   return 3;
    case 0x190a:                return 2;
    default:                    return 1;
    }
}

// A call's arguments are given on as the original's stack has them, 4 bytes
// each. The port's are gathered so (moon_gl_call), with the address among them,
// which a call has one of at most, in full behind them
#ifdef PORT
struct Arguments {
    DWORD words[16];
    const void *address;
};
#define ADDRESS_GIVEN(a, i) (((const Arguments *)(a))->address)
#else
#define ADDRESS_GIVEN(a, i) ((const void *)(a)[i])
#endif

// glTexImage2D's image, and it folded into its texture's hash
static DWORD image_hash(const DWORD *a)
{
    DWORD hash = FNV;
    const BYTE *row = (const BYTE *)ADDRESS_GIVEN(a, 8);
    if (row) {
        DWORD width = a[3] * pixel_size(a[6], a[7]);
        for (DWORD y = 0; y < a[4]; y++, row += (width + 3) / 4 * 4)
            hash = fnv(hash, row, width);
    }
    if (g_bound < TEXTURES) {
        DWORD &t = g_textures[g_bound];
        if (a[1] == 0 || !t)    // the first level: a new image
            t = FNV;
        t = fnv(t, a + 1, 4 * sizeof *a);       // the level, its format and size
        t = fnv(t, &hash, sizeof hash);
    }
    return hash;
}

// Each GL call of the game's comes here first, with its index and its
// arguments; returns the real one, which gl_entry goes on to
static void *__cdecl gl_call(DWORD index, const DWORD *a)
{
    BYTE kind = g_kind[index];
    // The tick thread deletes textures too, where no context is current: GL
    // ignores that, and so does the record
    if (!g_currentContext || !g_currentContext())
        return g_real[index];
    if (g_frameOver && g_ticks) {
        g_frameOver = false;
        g_frames++;
        for (int i = 0; i < g_wantedCount; i++)
            if (g_wanted[i] == g_world_tick) {
                g_wanted[i] = g_wanted[--g_wantedCount];
                frame_begin(g_world_tick);
                break;
            }
    }
    DWORD image = 0;
    if (kind == BIND)
        g_bound = a[1];
    else if (kind == IMAGE)
        image = image_hash(a);
    else if (kind == DELETED && a[0] == 1 && *(const DWORD *)ADDRESS_GIVEN(a, 1) < TEXTURES)
        g_textures[*(const DWORD *)ADDRESS_GIVEN(a, 1)] = 0;
    if (g_file != INVALID_HANDLE_VALUE) {
        const Signature *s = g_signature[index];
        const DWORD *values = a;
        if (s && s->pointer)
            values = (const DWORD *)ADDRESS_GIVEN(a, s->pointer - 1);
        if (g_inBatch && g_record == g_told && s) {
            char line[96];
            for (DWORD k = 0; k < (DWORD)(s->pointer ? s->pointed : s->words); k++) {
                wsprintfA(line, "%s%08lx", k ? " " : "", values[k]);
                say(line);
            }
            wsprintfA(line, " %s\r\n", s->name);
            say(line);
        }
        if (kind == BEGIN) {
            g_inBatch = true;
            ZeroMemory(&g_batch, sizeof g_batch);
            g_batch.mode = a[0];
            g_batch.texture = g_bound < TEXTURES ? g_textures[g_bound] : 0;
            g_batch.positions = g_batch.colors = g_batch.texcoords = FNV;
        } else if (g_inBatch && kind == VERTEX)
            batch_vertex((const float *)values);
        else if (g_inBatch && (kind == COLOR || kind == TEXCOORD)) {
            DWORD &hash = kind == COLOR ? g_batch.colors : g_batch.texcoords;
            hash = fnv(hash, values, (s->pointer ? s->pointed : s->words) * sizeof *values);
        } else if (g_inBatch && kind == END) {
            g_inBatch = false;
            put_record(FRAME_BATCH, (const DWORD *)&g_batch, sizeof g_batch / sizeof(DWORD));
        } else if (kind == SWAP)
            frame_end();
        else {
            DWORD words[16], count = 0;
            for (DWORD i = 0; s && i < s->words; i++)
                words[count++] = i + 1 == s->pointer
                                 ? fnv(FNV, values, s->pointed * sizeof *values) : a[i];
            if (kind == IMAGE)
                words[count++] = image;
            put_record((WORD)index, words, count);
        }
    }
    if (kind == SWAP)
        g_frameOver = true;
    return g_real[index];
}

// A stub pushed its call's index and jumped here: the index's place on the
// stack gets the real call's address, and ret goes there, with the
// registers and the arguments as the game left them
#ifdef PORT
// (the stubs are made here)
extern "C" __attribute__((visibility("hidden"))) BYTE moon_gl_stubs[];

// The registers that x86-64 gives arguments in, as moon_gl_entry keeps them
struct Registers {
    unsigned __int64 whole[6];
    union {
        float single;
        double full;
        char all[16];
    } broken[8];
};

extern "C" void *moon_gl_call(DWORD index, const Registers *registers, const unsigned __int64 *stack)
{
    Arguments given = {};
    DWORD *word = given.words;
    int whole = 0, broken = 0;
    // (no call that's recorded has more than eight floats)
    for (const char *take = g_signature[index] ? g_signature[index]->takes : ""; *take; take++)
        if (*take == 'f')
            memcpy(word++, &registers->broken[broken++].single, sizeof(float));
        else if (*take == 'd') {
            memcpy(word, &registers->broken[broken++].full, sizeof(double));
            word += 2;
        } else {
            unsigned __int64 value = whole < 6 ? registers->whole[whole] : stack[whole - 6];
            whole++;
            if (*take == 'p')
                given.address = (const void *)value;
            *word++ = (DWORD)value;
        }
    return gl_call(index, given.words);
}
#ifdef __x86_64__                       // (tools/port.py compiles it for i386 too, only to ask for sizes)
__asm__(".text\n"
        "moon_gl_entry:\n"              // the stack is on 16 bytes, by the index
        "subq $176, %rsp\n"
        "movq %rdi, (%rsp)\n"
        "movq %rsi, 8(%rsp)\n"
        "movq %rdx, 16(%rsp)\n"
        "movq %rcx, 24(%rsp)\n"
        "movq %r8, 32(%rsp)\n"
        "movq %r9, 40(%rsp)\n"
        ".irp n, 0, 1, 2, 3, 4, 5, 6, 7\n"
        "movaps %xmm\\n, 48 + 16 * \\n(%rsp)\n"
        ".endr\n"
        "movl 176(%rsp), %edi\n"
        "movq %rsp, %rsi\n"
        "leaq 192(%rsp), %rdx\n"        // past the index and the return address
        "call moon_gl_call\n"
        "movq %rax, 176(%rsp)\n"
        ".irp n, 0, 1, 2, 3, 4, 5, 6, 7\n"
        "movaps 48 + 16 * \\n(%rsp), %xmm\\n\n"
        ".endr\n"
        "movq (%rsp), %rdi\n"
        "movq 8(%rsp), %rsi\n"
        "movq 16(%rsp), %rdx\n"
        "movq 24(%rsp), %rcx\n"
        "movq 32(%rsp), %r8\n"
        "movq 40(%rsp), %r9\n"
        "addq $176, %rsp\n"
        "ret\n"
        ".globl moon_gl_stubs\n"
        "moon_gl_stubs:\n"
        ".set index, 0\n"
        ".rept 355\n"                  // GL_PROCS
        ".byte 0x68\n.long index\n"    // push imm32
        ".byte 0xe9\n.long moon_gl_entry - . - 4\n"    // jmp rel32
        ".set index, index + 1\n"
        ".endr\n");
#else                                   // no stubs for other processors yet: E2150_FRAMES can't record there
BYTE moon_gl_stubs[1];
#endif
#else
static __declspec(naked) void gl_entry()
{
    __asm {
        pushad
        lea     eax, [esp + 40]     // past pushad's 32 bytes, the index and the return address
        push    eax
        push    dword ptr [esp + 36]
        call    gl_call
        add     esp, 8
        mov     [esp + 32], eax
        popad
        ret
    }
}
#endif

// --- installing ----------------------------------------------------------------

static Kind kind_of(const char *name)
{
    static const struct { const char *name; Kind kind; } kinds[] = {
        { "glBegin", BEGIN }, { "glEnd", END }, { "glVertex3f", VERTEX }, { "glVertex3fv", VERTEX },
        { "glColor3f", COLOR }, { "glColor3fv", COLOR }, { "glColor4f", COLOR },
        { "glColor4fv", COLOR }, { "glTexCoord2f", TEXCOORD }, { "glTexCoord2fv", TEXCOORD },
        { "glBindTexture", BIND }, { "glTexImage2D", IMAGE }, { "glDeleteTextures", DELETED },
        { "wglSwapBuffers", SWAP },
    };
    for (int i = 0; i < sizeof kinds / sizeof *kinds; i++)
        if (lstrcmpA(kinds[i].name, name) == 0)
            return kinds[i].kind;
    return OTHER;
}

// The executable's GetProcAddress: for g_OpenGLProcs' names from OpenGL,
// their stubs
static FARPROC WINAPI get_proc_address(HMODULE module, LPCSTR name)
{
    FARPROC p = g_getProcAddress(module, name);
    if (p && module == g_hOpenGL)
        for (int i = 0; i < GL_PROCS; i++)
            if (g_OpenGLProcs[i].name == name) {
                g_real[i] = (void *)p;
                if (lstrcmpA(name, "wglGetCurrentContext") == 0)
                    g_currentContext = (HANDLE (__stdcall *)())p;
                return (FARPROC)(g_stubs + STUB_SIZE * i);
            }
    return p;
}

#ifdef PORT
// The linker sends the game's calls of the two here (tools/port.py, PROBED)
extern "C" FARPROC __real_GetProcAddress(HMODULE module, LPCSTR name);
extern "C" FARPROC __wrap_GetProcAddress(HMODULE module, LPCSTR name)
{
    if (g_getProcAddress)
        return get_proc_address(module, name);
    return __real_GetProcAddress(module, name);
}

static unsigned __int64 pinned_clock();
extern "C" unsigned __int64 __wrap_game_clock() { return pinned_clock(); }
#else
// The executable's import slot for a function of KERNEL32's
static DWORD *import_slot(const char *function)
{
    BYTE *image = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(image
        + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; d->Name; d++) {
        if (lstrcmpiA((const char *)image + d->Name, "KERNEL32.dll") || !d->OriginalFirstThunk)
            continue;
        IMAGE_THUNK_DATA *names = (IMAGE_THUNK_DATA *)(image + d->OriginalFirstThunk);
        DWORD *slots = (DWORD *)(image + d->FirstThunk);
        for (; names->u1.Ordinal; names++, slots++)
            if (!(names->u1.Ordinal & IMAGE_ORDINAL_FLAG)
                && !lstrcmpA((const char *)((IMAGE_IMPORT_BY_NAME *)(image
                             + (DWORD)names->u1.AddressOfData))->Name, function))
                return slots;
    }
    return NULL;
}
#endif

// The game's clock while the frames are pinned: the performance counter
// until the first world tick, then a time that moves only with the ticks,
// from the same start in every run
static unsigned __int64 __cdecl pinned_clock()
{
    // A frame for every tick, but while the game is paused (its event
    // g_not_paused_event reset), no tick comes: the main loop, which reads the clock
    // between a frame and its wait for the tick, would draw no more, and never
    // see the key that closes a briefing. So its own pace while it's paused.
    if (g_ticks && g_pins & PIN_PACE)
        g_longest_frame_interval = WaitForSingleObject(g_not_paused_event, 0) ? g_pace : 0;
    if (g_clockPinned && g_pins & PIN_CLOCK)
        return g_clock;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

static bool number(const char *&p, int &n)
{
    bool minus = *p == '-';
    if (minus)
        p++;
    if (*p < '0' || *p > '9')
        return false;
    for (n = 0; *p >= '0' && *p <= '9'; p++)
        n = n * 10 + (*p - '0');
    if (minus)
        n = -n;
    if (*p == ',')
        p++;
    return true;
}

// What's pinned and where the camera goes, with frames to record or without:
// the input by frame (hook/input.cpp) wants the clock's alone, and the port's
// pictures (port/harness/pictures.cpp) both
static void pins_install()
{
    char text[64];
    const char *p;
    int i;
    if (GetEnvironmentVariableA("E2150_FRAMES_PIN", text, sizeof text))
        for (p = text; *p; p++) {
            if (*p == 'c')
                g_pins |= PIN_CLOCK;
            else if (*p == 'p')
                g_pins |= PIN_PACE;
            else if (*p == 's')
                g_pins |= PIN_SSE;
            while (*p && p[1] && *p != ',')
                p++;
        }
    if (GetEnvironmentVariableA("E2150_CAMERA", text, sizeof text)) {
        p = text;
        for (i = 0; i < 5 && number(p, g_camera[i]); i++)
            ;
        g_cameraSet = i == 5;
    }
    // The clock at the game's address, for its callers, and ours, which our
    // functions call directly. game_clock here is neither: a thunk to the
    // game's address (tools/hook.py, through_original).
#ifndef PORT
    if (g_pins)
        for (i = 0; i < (int)g_hookCount; i++)
            if (lstrcmpA(g_hooks[i].name, "FUN_0070aa60") == 0) {
                patch(g_hooks[i].original, pinned_clock);
                patch((DWORD)g_hooks[i].ours, pinned_clock);
            }
#endif
}

void frames_install()
{
    char text[1024], line[96];
    int n = 0, i;
    pins_install();
    if (!GetEnvironmentVariableA("E2150_FRAMES", text, sizeof text))
        return;
    const char *p = text;
    while (g_wantedCount < MAX_FRAMES && number(p, n))
        g_wanted[g_wantedCount++] = (DWORD)n;
    if (!GetEnvironmentVariableA("E2150_FRAMES_DIR", g_dir, sizeof g_dir) || !g_wantedCount) {
        say("hook: frames: E2150_FRAMES wants ticks, and E2150_FRAMES_DIR\r\n");
        return;
    }
#ifndef PORT
    DWORD *slot = import_slot("GetProcAddress"), old;
    g_stubs = (BYTE *)VirtualAlloc(NULL, STUB_SIZE * GL_PROCS, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    g_textures = (DWORD *)VirtualAlloc(NULL, TEXTURES * sizeof(DWORD), MEM_COMMIT, PAGE_READWRITE);
    if (!slot || !g_stubs || !g_textures
        || !VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) {
        say("hook: frames: can't wrap OpenGL\r\n");
        return;
    }
#else
    g_stubs = moon_gl_stubs;
    g_textures = (DWORD *)calloc(TEXTURES, sizeof(DWORD));
#endif
    for (i = 0; i < GL_PROCS; i++) {
#ifndef PORT
        BYTE *s = g_stubs + STUB_SIZE * i;
        s[0] = 0x68;            // push imm32
        *(DWORD *)(s + 1) = i;
        s[5] = 0xE9;            // jmp rel32
        *(DWORD *)(s + 6) = (DWORD)gl_entry - (DWORD)(s + STUB_SIZE);
#endif
        g_kind[i] = (BYTE)kind_of(g_OpenGLProcs[i].name);
        for (int j = 0; j < sizeof SIGNATURES / sizeof *SIGNATURES; j++)
            if (lstrcmpA(SIGNATURES[j].name, g_OpenGLProcs[i].name) == 0)
                g_signature[i] = &SIGNATURES[j];
    }
#ifndef PORT
    g_getProcAddress = (FARPROC (WINAPI *)(HMODULE, LPCSTR))*slot;
    *slot = (DWORD)get_proc_address;
    VirtualProtect(slot, sizeof *slot, old, &old);
#else
    g_getProcAddress = __real_GetProcAddress;
#endif

    if (GetEnvironmentVariableA("E2150_FRAMES_BATCH", text, sizeof text)) {
        p = text;
        number(p, g_told);
    }
    wsprintfA(line, "hook: %d frames to record, pins %lu%s\r\n", g_wantedCount, g_pins,
              g_cameraSet ? ", the camera put" : "");
    say(line);
}

void clock_step()
{
    if (g_pins & PIN_CLOCK) {
        // past anything the performance counter shows, and each run's the same
        bool first = !g_clockPinned;
        if (first)
            ((DWORD *)&g_clock)[1] = 0x10000;
        g_clock += (DWORD)(g_clock_rate * 1000) / g_ticks_a_second;  // a tick's time, as run_ticks has it
        g_clockPinned = true;
        // The main thread, done with a frame, sleeps for what's left of its
        // time: the low halves of the clock then and now, subtracted. Between
        // a frame started by the real clock and an end by this one that's any
        // number, minutes maybe. So the frame started now.
        if (first)
            g_last_frame_start = (DWORD)g_clock;
    }
}

void frames_before_tick()
{
    if (g_pins & PIN_SSE)
        g_has_sse = 1;
    if (g_pins & PIN_PACE) {
        if (!g_ticks)
            g_pace = g_longest_frame_interval;
        g_longest_frame_interval = DAT_0077acec = 0;
        // the cursor's and other animations go by the frame counter, which
        // the menus have run up by some number or other
        g_frame_count = FRAME_COUNTER + g_ticks;
        // draw_screen draws less far after frames that took over a twelfth of a
        // second, the menus' and the level's first among them: from here as
        // far as it may (prepare_seen_cells and find_cell_fog cut it to that)
        if (!g_ticks)
            g_draw_distance = 1000.0f;
    }
    clock_step();
}

void frames_after_tick()
{
    if (!g_ticks++ && g_cameraSet)
        native_put_camera(g_camera[0], g_camera[1], g_camera[2], g_camera[3], g_camera[4], 0, 0);
}
