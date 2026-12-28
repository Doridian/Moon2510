// Files that aren't what they should be: a mod's, or damaged ones. What reads
// one says what's wrong with it, and what asked for it, which knows its
// name, that it isn't used
#ifndef MOON_FILEFAULTS_H
#define MOON_FILEFAULTS_H

// What's wrong, a text of the program's. The first one of a file counts. False
bool moon_fault(const char *why);

// A file, or a part of one, isn't used: a line in the log with what was wrong with it, for the
// first ones, and after them only in what's kept for a crash
void moon_file_refused(const char *name);
// A file is used although something is wrong with it: a line in the log
void moon_file_odd(const char *name, const char *what);
int moon_files_refused();               // how many so far

// Nothing's wrong so far: before a file is read whose faults are told
void moon_no_fault();

// Something can't be read without which the game can't go on: the player is told what, and what to do
// if a mod brought it, and the program ends
[[noreturn]] void moon_end_without(const char *what);

#endif
