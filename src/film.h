// The film on a texture that the console's Graph.Video.* commands show.
#ifndef E2150_FILM_H
#define E2150_FILM_H

#include <windows.h>
#include "mesh.h"

// A film shown on a texture, by DirectShow: its interfaces and its pictures
class ShownFilm {
public:
    int is_shown() const { return field_0 != 0; }       // whether one is shown
    void show_frame();                  // its next picture drawn
    void close();                       // let go of
    int open(const char *file); // one shown
    int set_place(float part);          // at a part of it, 0 to 1
    int set_running(int on);            // going on, or held still

    IUnknown *field_0;
    IUnknown *field_4;
    IUnknown *field_8;
    IUnknown *picture_sample;
    IUnknown *picture_surface;
    Texture *texture;
    Texture *second_texture;
    BYTE unknown_1c[4];
    __int64 duration;                   // how long it is
    int is_running;                     // whether it goes on
    float shown_part[4];                // where it's shown
};
extern "C" ShownFilm g_film_player;

#endif
