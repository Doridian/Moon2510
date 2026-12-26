// The rendering baseline: the OpenGL calls of chosen frames (port/harness/play/frames.cpp;
// docs/REPLAY.md, "Frames").
#ifndef E2150_FRAMES_H
#define E2150_FRAMES_H

#include <windows.h>

// A frame's file: FrameHeader, the names of the calls (NUL-terminated, in the
// order of g_OpenGLProcs, padded to a DWORD), then the records, each a WORD
// saying what it is (a call's index, or one of the FRAME_ ones), a WORD count
// of DWORDs, and those DWORDs. All little-endian.
struct FrameHeader {
    char magic[4];      // "E2GL"
    DWORD version;
    DWORD tick;         // the world tick the frame shows (g_world_tick)
    DWORD frame;        // frames since the first world tick, this one included
    DWORD ticks;        // world ticks since the first, that one included
    DWORD width;        // the viewport's
    DWORD height;
    DWORD pins;         // PIN_ bits
    DWORD clock[2];     // the game's clock as the frame started, low half first
    float camera[5];    // the current camera: look_at, angle, wanted_slope
    int level;          // its level's index
    DWORD names;        // how many
    DWORD namesSize;    // their bytes, with the padding
};

#define FRAME_VERSION 1

const DWORD PIN_CLOCK = 1;      // the game's clock a function of the world tick
const DWORD PIN_PACE = 2;       // a frame for every tick, and the game's frame counter by it
const DWORD PIN_SSE = 4;        // the processor said to have SSE: the game asks Intel's only

// A state variable as the frame starts: its kind (0 glIsEnabled, 1
// glGetIntegerv, 2 glGetFloatv, 3 glGetTexEnviv), its enum, its values
const WORD FRAME_STATE = 0xFFFE;
// A glBegin to its glEnd, in one record: BatchRecord
const WORD FRAME_BATCH = 0xFFFF;

struct BatchRecord {
    DWORD mode;         // glBegin's
    DWORD vertices;
    DWORD texture;      // FNV-1a of the bound texture's images, 0 for none known
    DWORD positions;    // FNV-1a over the vertices' positions,
    DWORD colors;       // over the colour calls' values
    DWORD texcoords;    // and over the texture coordinates'
    float low[3];       // the smallest and largest x, y and z, in glVertex's units
    float high[3];      // (pixels, by the game's glOrtho)
};

void frames_install();          // from the environment, before the game runs
void frames_before_tick();      // on the tick thread, before each world tick
void frames_after_tick();
void clock_step();              // the pinned clock a tick further (port/harness/play/input.cpp: a paused frame too)

#endif
