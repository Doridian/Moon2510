// The film on a texture that the console's commands show (src/film.h): its
// next picture, given by DirectShow on a DirectDraw surface.
#include <windows.h>
#include <ddraw.h>
#include <mmstream.h>
#include <ddstream.h>
#include <string.h>
#include "film.h"
#include "renderer.h"
#include "terrain.h"

// The pictures of 256 by 192 put in a texture: Glide's
extern "C" int __stdcall put_film_picture(TextureImage *image, const void *pixels);

template <class T>
static __forceinline void release(T *&object)
{
    if (object)
        object->Release();
    object = 0;
}

void ShownFilm::show_frame()
{
    texture->use(0, 0x1000);
    IDirectDrawStreamSample *sample = (IDirectDrawStreamSample *)picture_sample;
    if (!sample)
        return;
    if (sample->Update(0, 0, 0, 0) != 0) {
        if (is_running) {
            release(picture_surface);
            release(picture_sample);
            release(field_8);
            release(field_4);
            release(field_0);
            if (texture)
                texture->release_reference();
            texture = 0;
            if (second_texture)
                second_texture->release_reference();
            second_texture = 0;
            return;
        }
    } else if (is_running) {
        release(picture_surface);
        RECT place;
        if (((IDirectDrawStreamSample *)picture_sample)->GetSurface((IDirectDrawSurface **)&picture_surface,
                                                                    &place) != 0)
            return;
        DDSURFACEDESC picture;
        memset(&picture, 0, sizeof picture);
        picture.dwSize = sizeof picture;
        IDirectDrawSurface *&surface = (IDirectDrawSurface *&)picture_surface;
        if (surface->Lock(0, &picture, DDLOCK_WAIT, 0) != 0)
            return;
        texture->use(0, 0x1000);
        put_film_picture(texture->texture_images.elements, picture.lpSurface);
        surface->Unlock(0);
    }
    texture->use(0, 0x1000);
    if (shown_part[0] == shown_part[2] && shown_part[1] == shown_part[3])
        g_draw_rectangle(0.0f, g_screen_width_float, 80.0f, g_screen_height_float - 80.0f, 0.0f, 0.998046875f,
                         0.0f, 1.0f,
                         0xffffffff, 0.001f);
    else
        g_draw_rectangle(shown_part[0], shown_part[2], shown_part[1], shown_part[3], 0.0f, 1.0f, 0.0f, 1.0f,
                         0xffffffff, 0.001f);
}
