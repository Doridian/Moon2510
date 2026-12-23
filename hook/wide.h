#ifndef HOOK_WIDE_H
#define HOOK_WIDE_H

// Whether the interface is fitted to a wide screen (E2150_WIDE; src/wide.h):
// a line for hook.log if so, or 0. Its probe is on with it, trace or not.
const char *wide_install();
bool wide_probe(const char *name);

#endif
