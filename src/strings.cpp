// The game's table of strings by key (DAT_00a66d2c: the language table's
// texts, 0x6ee0e0, and the strings 0x6eda90 keeps): its hash.
#include <ctype.h>

// A key's hash, case blind: each character, lowercased, added to 33 times
// the hash so far. __stdcall: the original returns with ret 4.
extern "C" unsigned int __stdcall FUN_006ffde0(const char *key)
{
    unsigned int hash = 0;
    while (*key)
        hash = hash * 33 + tolower(*key++);
    return hash;
}
