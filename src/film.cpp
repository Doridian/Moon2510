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
extern "C" int __stdcall FUN_005e4b90(Type_0061a5b0 *image, const void *pixels);

template <class T>
static __forceinline void release(T *&object)
{
    if (object)
        object->Release();
    object = 0;
}

void Type_006790b0::FUN_00678e90()
{
    field_14->FUN_005ed240(0, 0x1000);
    IDirectDrawStreamSample *sample = (IDirectDrawStreamSample *)field_c;
    if (!sample)
        return;
    if (sample->Update(0, 0, 0, 0) != 0) {
        if (field_28) {
            release(field_10);
            release(field_c);
            release(field_8);
            release(field_4);
            release(field_0);
            if (field_14)
                field_14->FUN_005ed2c0();
            field_14 = 0;
            if (field_18)
                field_18->FUN_005ed2c0();
            field_18 = 0;
            return;
        }
    } else if (field_28) {
        release(field_10);
        RECT place;
        if (((IDirectDrawStreamSample *)field_c)->GetSurface((IDirectDrawSurface **)&field_10, &place) != 0)
            return;
        DDSURFACEDESC picture;
        memset(&picture, 0, sizeof picture);
        picture.dwSize = sizeof picture;
        IDirectDrawSurface *&surface = (IDirectDrawSurface *&)field_10;
        if (surface->Lock(0, &picture, DDLOCK_WAIT, 0) != 0)
            return;
        field_14->FUN_005ed240(0, 0x1000);
        FUN_005e4b90(field_14->field_1c.field_4, picture.lpSurface);
        surface->Unlock(0);
    }
    field_14->FUN_005ed240(0, 0x1000);
    if (field_2c[0] == field_2c[2] && field_2c[1] == field_2c[3])
        DAT_009dd064(0.0f, DAT_009dcfc8, 80.0f, DAT_009dcfc4 - 80.0f, 0.0f, 0.998046875f, 0.0f, 1.0f,
                     0xffffffff, 0.001f);
    else
        DAT_009dd064(field_2c[0], field_2c[2], field_2c[1], field_2c[3], 0.0f, 1.0f, 0.0f, 1.0f,
                     0xffffffff, 0.001f);
}
