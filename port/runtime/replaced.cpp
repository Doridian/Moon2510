// Functions of the game's that the port does without or in another way, by
// their names in src/.
#include <windows.h>

// Tells Windows what to call at a crash, which writes the original's
// addresses into a file. The system's own dump says more.
struct Type_006f3310 {
    Type_006f3310 *FUN_006f3310(int);
};
Type_006f3310 *Type_006f3310::FUN_006f3310(int) { return this; }

// What the processor can do, for the routines in assembler: there are none
// here, so nothing is said to be there
struct Type_006f2f30 {
    Type_006f2f30 *FUN_006f2f30();
};
Type_006f2f30 *Type_006f2f30::FUN_006f2f30() { return this; }

extern "C" {

// Windows is told not to put the machine to sleep, or that it may again:
// the platform's window sees to that
void FUN_00700ef0(unsigned) {}

// --- pictures in JPEG, by a library of Intel's ------------------------------------
// None yet: a picture in that format isn't read (docs/PORT.md, "Left to decide")

int FUN_005c2860(const char *) { return 0; }    // the library loaded,
int FUN_005c2850() { return 0; }                // whether it's there,
void FUN_005c2830() {}                          // and let go of

// --- the movies --------------------------------------------------------------------
// None yet: the game goes on as it does where they can't be shown

int FUN_005c24c0() { return 0; }                // whether they can,
int FUN_005c25a0(const char *) { return 0; }    // one shown,
int FUN_005c2570() { return 0; }                // and the window back

// --- the other renderers -------------------------------------------------------------
// Direct3D's and Glide's find no device: OpenGL's is the only one

int FUN_005c14b0() { return 0; }                // Direct3D started,
void FUN_005c1bf0() {}                          // its devices found,
void FUN_005c1540() {}                          // its objects let go of
void FUN_005e4490() {}                          // Glide's found

}

// --- the network -----------------------------------------------------------------------
// DirectPlay's side isn't ported (docs/ROADMAP.md, "Multiplayer"): the object
// WinMain keeps for it does nothing, and there's no session to end

struct Type_0067d410 {
    Type_0067d410 *FUN_0067d410();
    void FUN_0067d630();
};
Type_0067d410 *Type_0067d410::FUN_0067d410() { return this; }
void Type_0067d410::FUN_0067d630() {}
extern "C" int FUN_00695d70() { return 0; }
