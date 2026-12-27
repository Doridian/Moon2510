// What hublink.cpp asks the system about the program it's in: linux/around.cpp and
// windows/around.cpp
#pragma once
#include <string>

void around_start();                    // no core files or boxes for faults that are meant
void block_a_signal();                  // for this thread, where there are such
// What the system calls in this program for a fault, and what this thread keeps back, as text
std::string handlers_now();
int threads_now();
bool has_the_library();                 // the hub's, in this program
void tell_to_end();                     // as from outside, to end with a report
