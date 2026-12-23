// The frame's objects drawn: first those that hide what's behind, then those
// seen through, from the back to the front; and the lamps' beams.
#include <windows.h>
#include <stdlib.h>
#include "effects.h"
#include "globals.h"
#include "mesh.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"

extern "C" __int64 FUN_006f3060();      // the clock
extern "C" void __stdcall FUN_005fc0a0(float *x, float *y, float *z);   // where the camera is
extern "C" int DAT_009db7e0;            // where that was, in 1/256
extern "C" int DAT_009db7dc;
extern "C" int DAT_009db7d8;
extern "C" int DAT_007501c0;            // the lamps' beams are drawn (Graph.Mesh.Spots)
extern "C" int DAT_009dc90c;            // the current view

// A smoke, which is drawn with its puffs
static __forceinline void draw_smoke(Class_007367d0 *smoke)
{
    Class_0073ae94 *mesh = smoke->field_14;
    place_object(smoke, height_of(smoke));
    mesh->FUN_00604410(smoke);
    for (Type_00545c30 *puff = smoke->field_70; puff; puff = puff->field_10) {
        float z = puff->field_0.FUN_00544f40() * (1 / 256.0f);
        float y = puff->field_0.FUN_00544f30() * (1 / 256.0f);
        float x = puff->field_0.FUN_00544f20() * (1 / 256.0f);
        put_node(x, y, z);
        int direction = (puff->field_6 + 0x40) & 0xff;
        DAT_009dcd80 = direction;
        float cosine = DAT_00a69900[direction], sine = DAT_00a69d00[direction];
        DAT_009dccd0.field_0[2][2] = 1.0f;
        DAT_009dccd0.field_0[2][1] = 0.0f;
        DAT_009dccd0.field_0[2][0] = 0.0f;
        DAT_009dccd0.field_0[1][2] = 0.0f;
        DAT_009dccd0.field_0[0][2] = 0.0f;
        DAT_009dccd0.field_0[0][0] = sine;
        DAT_009dccd0.field_0[1][0] = cosine;
        DAT_009dccd0.field_0[0][1] = -cosine;
        DAT_009dccd0.field_0[1][1] = sine;
        ((Class_0073acf0 *)puff->field_8)->FUN_005c4070(puff);
    }
}

// Any other: how much it shakes the view
static __forceinline int draw_object(Class_00730aec *object)
{
    Class_0073ae94 *mesh = object->field_14;
    mesh->field_18 = frames_of(object);
    place_object(object, height_of(object));
    DAT_009dd094 = 0;
    mesh->FUN_00604410(object);
    return ((Class_0072eabc *)object)->FUN_0049bd90_s328();
}

extern "C" void FUN_005d38d0()
{
    srand((unsigned)FUN_006f3060());
    int most = 0;
    for (int i = 0; i < DAT_009db400.field_8; i++) {
        Class_00730aec *object = DAT_009db400.field_4[i];
        if ((object->FUN_00404110() & 0x80401) == 0x80401) {
            draw_smoke((Class_007367d0 *)object);
        } else {
            int shakes = draw_object(object);
            if (most < shakes)
                most = shakes;
        }
    }

    float x, y, z;
    FUN_005fc0a0(&x, &y, &z);
    DAT_009db7e0 = (int)(x * 256.0);
    DAT_009db7dc = (int)(y * 256.0);
    DAT_009db7d8 = (int)(z * 256.0);
    qsort(DAT_009db418.field_4, DAT_009db418.field_8, sizeof(Class_00730aec *), FUN_005d36d0);
    for (int j = 0; j < DAT_009db418.field_8; j++) {
        Class_00730aec *object = DAT_009db418.field_4[j];
        if ((object->FUN_00404110() & 0x80401) == 0x80401) {
            draw_smoke((Class_007367d0 *)object);
        } else {
            int shakes = draw_object(object);
            if (most < shakes)
                most = shakes;
        }
    }
    DAT_009dc7e0.field_4[DAT_009dcd6c[DAT_009dc90c].field_30].field_bc = (float)most;
}

// The beams of the lamps of the objects gathered
extern "C" void FUN_005d6050()
{
    if (!DAT_007501c0)
        return;
    for (int i = 0; i < DAT_009db430.field_8; i++) {
        Class_00730aec *object = DAT_009db430.field_4[i];
        place_object(object, height_of(object));
        Class_0073ae94 *mesh = object->field_14;
        mesh->field_18 = frames_of(object);
        mesh->FUN_00606290(object);
    }
}

// Their array let go of: it holds nothing of the objects'
Class_0073ad48 *Class_0073ad48::FUN_005d9d20(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
