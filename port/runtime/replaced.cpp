// Functions of the game's that the port does without or in another way, by
// their names in src/.
#include <windows.h>

// Tells Windows what to call at a crash, which writes the original's
// addresses into a file. The system's own dump says more.
struct Type_006f3310 {
    Type_006f3310 *FUN_006f3310(int);
};
Type_006f3310 *Type_006f3310::FUN_006f3310(int) { return this; }
