// A tree's own functions in a mesh's slots: drawn for an effect, by which it
// is, with its children; and its light on the ground.
#include <windows.h>
#include <stdlib.h>
#include "mesh.h"
#include "objects.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"

extern "C" unsigned DAT_00767a50;       // the game's tick
extern "C" int DAT_009dc3d0;            // 1: no image is taken for what's drawn

// What a colour is as the backend has them, with an alpha of 1
static __forceinline void take_color(Type_005f0a20 &color, const float *from)
{
    color.field_0[0] = from[0];
    color.field_0[1] = from[1];
    color.field_0[2] = from[2];
    color.field_0[3] = DAT_009dd0bc;
}

// An effect that's over before it began is nothing
static __forceinline int is_over(const Class_00730aec *object)
{
    return (((Class_00730aec *)object)->FUN_00404110() & 0x401) == 0x401
        && ((const Class_0072eabc *)object)->field_68 > ((const Class_0072eabc *)object)->field_6c;
}

unsigned __stdcall Class_0073acf0::FUN_005c4f00(Class_00730aec *object)
{
    if (object && is_over(object))
        return 0;
    const Class_0072eabc *effect = (const Class_0072eabc *)object;
    switch (field_370) {
    case 1:
        FUN_005c29c0(effect);
        break;
    case 2:
        FUN_005c3c90(effect);
        break;
    case 3:
        FUN_005c8370(effect);
        break;
    case 4:
        FUN_005c3870(effect);
        break;
    case 5:
        FUN_005c31a0(effect);
        break;
    case 6:
        FUN_005c5b70(effect);
        break;
    case 7:
        FUN_005c7a70(effect);
        break;
    case 10: {
        // A sphere in one colour, its picture by how far through it is
        float alpha = -1.0f;
        if (!field_40c) {
            Class_0073ae94 *sphere = FUN_005ef7a0("NEXSPHERE");
            if (field_40c)
                field_40c->FUN_005efa20();
            field_40c = sphere;
        }
        int image = (effect->field_6c - effect->field_68) * 16 / effect->field_6c;
        if (image > 15)
            image = 15;
        DAT_009dd094 = image;
        field_414->FUN_005ed240(image, 0x1000);
        Type_005f0a20 color;
        take_color(color, field_3d0);
        color.field_0[0] *= DAT_009dd0bc;
        color.field_0[1] *= DAT_009dd0bc;
        color.field_0[2] *= DAT_009dd0bc;
        color.field_0[3] = DAT_009dd0bc;
        DAT_009dd118(0);
        DAT_009dd110(0);
        if (field_3c0) {
            DAT_009dd100();
            alpha = 255.0f;
        }
        DAT_009dc3d0 = 1;
        DAT_009dd17c(&((Class_0073af5c *)field_40c)->field_5d8, &color, alpha);
        DAT_009dd128(field_414, &((Class_0073af5c *)field_40c)->field_5d8.field_30, 1);
        if (field_3c0)
            DAT_009dd104();
        DAT_009dd110(1);
        DAT_009dd118(1);
        DAT_009dc3d0 = 0;
        break;
    }
    case 11:
        FUN_005c6e10(effect);
        break;
    case 12:
        FUN_005c6160(effect);
        break;
    case 13:
        FUN_005c52e0(effect);
        break;
    }

    // Its children, each on its way between two places
    int count = field_418.field_8;
    if (!count)
        return 0;
    float done;
    if (field_388) {
        done = (float)(int)(DAT_00767a50 / field_388 % (unsigned)field_37c) / field_37c;
    } else {
        int ticks = effect->field_6c - effect->field_68;
        if (ticks == 0)
            ticks = 1;
        done = (float)((double)ticks / effect->field_6c);
    }
    float rest = 1.0f - done;
    for (int i = 0; i < count; i++) {
        push_matrix();
        Class_0073acf0 *child = field_418.field_4[i];
        double z = child->field_400[2] * done + child->field_3f4[2] * rest;
        double y = child->field_400[1] * done + child->field_3f4[1] * rest;
        double x = child->field_400[0] * done + child->field_3f4[0] * rest;
        DAT_009dccd0.field_0[3][0] = (float)added(z * DAT_009dccd0.field_0[2][0], y * DAT_009dccd0.field_0[1][0],
                                                  x * DAT_009dccd0.field_0[0][0], DAT_009dccd0.field_0[3][0]);
        DAT_009dccd0.field_0[3][1] = (float)added(z * DAT_009dccd0.field_0[2][1], y * DAT_009dccd0.field_0[1][1],
                                                  x * DAT_009dccd0.field_0[0][1], DAT_009dccd0.field_0[3][1]);
        DAT_009dccd0.field_0[3][2] = (float)added(z * DAT_009dccd0.field_0[2][2], y * DAT_009dccd0.field_0[1][2],
                                                  x * DAT_009dccd0.field_0[0][2], DAT_009dccd0.field_0[3][2]);
        ((Class_0073ae94 *)child)->FUN_00604410(object);
        pop_matrix();
    }
    return 0;
}

// By the kind of its light: 1 all the time, up and down again, the same with
// a while between, or by chance
float Class_0073acf0::FUN_005c82c0(const Class_0072eabc *effect)
{
    if (field_374 == 1) {
        int whole = effect->field_6c;
        int least = whole - effect->field_68;
        if (effect->field_68 < least)
            least = effect->field_68;
        least *= 2;
        if (least > whole)
            least = whole;
        return (float)least / whole;
    }
    if (field_374 == 2) {
        int whole = effect->field_6c;
        int least = whole - effect->field_68;
        if (effect->field_68 < least)
            least = effect->field_68;
        least *= 3;
        if (least > whole)
            least = whole;
        return (float)least / whole;
    }
    if (field_374 == 3)
        return rand() % 4000 * 0.0001f + 0.8f;
    return 1.0f;
}

void Class_0073acf0::FUN_005c8060(const Class_00730aec *object)
{
    if (is_over(object))
        return;
    switch (field_370) {
    case 1:
    case 3:
    case 4:
    case 5: {
        double bright = FUN_005c82c0((const Class_0072eabc *)object);
        FUN_00617610(object->field_24.field_0, object->field_24.field_2,
                     (object->field_24.field_4 & 0x1fff) + 0x100, (float)(field_3c4[0] * bright),
                     (float)(field_3c4[1] * bright), (float)(field_3c4[2] * bright));
        break;
    }
    case 6:
    case 12: {
        float bright = FUN_005c82c0((const Class_0072eabc *)object);
        Type_004127b0 end(0, 0, 0);
        ((Class_0072eabc *)object)->FUN_00547ac0_s321(&end);
        FUN_00617320(object->field_24.field_0, object->field_24.field_2, end.field_0, end.field_2,
                     field_3c4[0] * bright, field_3c4[1] * bright, field_3c4[2] * bright);
        break;
    }
    case 7: {
        Type_004127b0 end(0, 0, 0);
        ((Class_0072eabc *)object)->FUN_00547ac0_s321(&end);
        FUN_00617320(object->field_24.field_0, object->field_24.field_2, end.field_0, end.field_2,
                     field_3c4[0], field_3c4[1], field_3c4[2]);
        break;
    }
    }
    for (int i = 0; i < field_418.field_8; i++)
        ((Class_0073ae94 *)field_418.field_4[i])->FUN_00606fc0(object);
}
