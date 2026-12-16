// Watchpoints (hook/watch.cpp).
#ifndef E2150_WATCH_H
#define E2150_WATCH_H

const char *watch_install();    // from E2150_WATCH; a line for hook.log, or NULL
void watch_thread();            // in each new thread

#endif
