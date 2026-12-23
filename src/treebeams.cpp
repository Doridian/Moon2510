// The trees that go from one place to another (src/mesh.h): a laser's beam, a
// lightning from the sky, an electrical cannon's and a laser wall; and the
// one that is a mesh growing. A strip of rectangles with a picture of the
// tree's texture, which changes as time goes by.
#include <windows.h>
#include <stdlib.h>
#include "mesh.h"
#include "objects.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"

extern "C" unsigned DAT_00767a50;       // the game's tick
extern "C" int DAT_009dc3d0;            // 1: no image is taken for what's drawn
extern "C" float DAT_00751248;          // how bright textures that aren't lit are
extern "C" __int64 FUN_006f3060();      // the clock

enum { ALONG = 31 };                   // along a lightning, on each of its sides

// How far through its pictures a tree is, by its effect's ticks or by the
// clock: the picture, and the part done and left
struct Progress {
    int frame;
    float done;
    float rest;
};

// How far through its ticks an effect is, one at least
static __forceinline int ticks_done(const Class_0072eabc *effect)
{
    int done = effect->field_6c - effect->field_68;
    return done ? done : 1;
}

static __forceinline void take_progress(const Class_0073acf0 *tree, const Class_0072eabc *effect,
                                        Progress &progress)
{
    if (!tree->field_388) {
        int whole = effect->field_6c;
        int done = whole - effect->field_68;
        if (done == 0)
            done = 1;
        progress.done = (float)((double)done / whole);
        progress.frame = tree->field_37c * done / whole + tree->field_378;
    } else {
        int whole = tree->field_37c;
        int done = DAT_00767a50 / tree->field_388 % (unsigned)whole;
        progress.frame = tree->field_378 + done;
        progress.done = (float)((double)done / whole);
    }
    progress.rest = 1.0f - progress.done;
}

// Where that picture is in the texture
struct Picture {
    float left;
    float top;
    float right;
    float bottom;
};

static __forceinline void take_picture(const Class_0073acf0 *tree, int frame, Picture &picture)
{
    int row = frame / tree->field_380, column = frame % tree->field_380;
    double width = (double)DAT_009dd0c0 * tree->field_38c;
    double height = (double)DAT_009dd0c0 * tree->field_390;
    picture.left = (float)(column * width);
    picture.top = (float)(row * height);
    picture.right = (float)(picture.left + width);
    picture.bottom = (float)(picture.top + height);
}

// Its colour, and the alpha between its two: by the same time, or with
// field_3e0 by the effect's ticks in any case
static __forceinline void take_color(const Class_0073acf0 *tree, const Class_0072eabc *effect,
                                     const Progress &progress, Type_005f0a20 &color)
{
    color.field_0[0] = tree->field_3d0[0];
    color.field_0[1] = tree->field_3d0[1];
    color.field_0[2] = tree->field_3d0[2];
    color.field_0[0] *= DAT_009dd0bc;
    color.field_0[1] *= DAT_009dd0bc;
    color.field_0[2] *= DAT_009dd0bc;
    double alpha = progress.rest * tree->field_3e8 + progress.done * tree->field_3e4;
    if (tree->field_3e0) {
        double done = (double)ticks_done(effect) / effect->field_6c;
        alpha = done * tree->field_3e4 + (1.0f - done) * tree->field_3e8;
    }
    color.field_0[3] = (float)(alpha * DAT_009dd0bc);
}

// How foggy it is where the node is
static __forceinline float node_fog()
{
    int y = (int)DAT_009dccd0.field_0[3][1];
    int x = (int)DAT_009dccd0.field_0[3][0];
    if (x > DAT_007518fc)
        x = DAT_007518fc;
    if (y > DAT_00751904)
        y = DAT_00751904;
    if (x < DAT_007518f8)
        x = DAT_007518f8;
    if (y < DAT_00751900)
        y = DAT_00751900;
    return DAT_00a20408.field_4[(y - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + x].field_14;
}

static __forceinline void set_point(Type_005f12e0 &point, double x, double y, double z)
{
    point.field_0[0] = rounded(x);
    point.field_0[1] = rounded(y);
    point.field_0[2] = rounded(z);
}

// The camera's numbers. What's computed of them below is seen to its last bit
// (docs/HOOK.md, "Frames"): so which of three products the original adds last,
// and what it rounds on the way, is said for each point.
#define CAMERA(row, column) (double)DAT_009dc800.field_0[row][column]
enum Last { X_LAST, Y_LAST, Z_LAST };

// A statement each, or VC6 adds them in its own order
static __forceinline double added(double a, double b, double c)
{
    double sum = a;
    sum += b;
    sum += c;
    return sum;
}

static __forceinline double summed(double x, double y, double z, double rest, Last last)
{
    double sum = last == Z_LAST ? x : z;
    sum += last == Y_LAST ? x : y;
    sum += last == X_LAST ? x : last == Y_LAST ? y : z;
    sum += rest;
    return sum;
}

static __forceinline double depth_of(double x, double y, double z, Last last)
{
    return summed(CAMERA(0, 2) * x, CAMERA(1, 2) * y, CAMERA(2, 2) * z, CAMERA(3, 2), last);
}

static __forceinline double across_of(double x, double y)
{
    // The camera never leans to a side
    return CAMERA(1, 0) * y + CAMERA(0, 0) * x + CAMERA(3, 0);
}

static __forceinline double down_of(double x, double y, double z, Last last)
{
    return summed(CAMERA(0, 1) * x, CAMERA(1, 1) * y, CAMERA(2, 1) * z, CAMERA(3, 1), last);
}

// A place on the screen: its depth as stored, and as it's divided by
static __forceinline void put_on_screen(Type_005f12e0 &point, double across, double down,
                                        float depth, double divisor)
{
    double scale = DAT_009dcd88 / divisor;
    point.field_0[0] = rounded(scale * across + DAT_009dcd1c);
    point.field_0[1] = rounded(scale * down + DAT_009dcd20);
    point.field_0[2] = depth;
}

// A point of the map on the screen
static __forceinline void project(Type_005f12e0 &point, Last last)
{
    double x = point.field_0[0], y = point.field_0[1], z = point.field_0[2];
    float depth = rounded(depth_of(x, y, z, last));
    put_on_screen(point, across_of(x, y), down_of(x, y, z, last), depth, depth);
}

// The same, divided by the depth before it's rounded
static __forceinline void project_kept(Type_005f12e0 &point, Last last)
{
    double x = point.field_0[0], y = point.field_0[1], z = point.field_0[2];
    double depth = depth_of(x, y, z, last);
    put_on_screen(point, across_of(x, y), down_of(x, y, z, last), rounded(depth), depth);
}

// A place in 1/256ths of a tile, in tiles
struct Place {
    float x;
    float y;
    float z;
};
static __forceinline void take_place(Place &place, const Type_004127b0 &position)
{
    place.x = position.field_0 * (1 / 256.0f);
    place.y = position.field_2 * (1 / 256.0f);
    place.z = (position.field_4 & 0x1fff) * (1 / 256.0f);
}

// The picture between the two sides at a point and at the next
static __forceinline void draw_piece(const Type_005f12e0 *right, const Type_005f12e0 *left,
                                     const Type_005f0a20 &color, const Picture &picture, float fog)
{
    DAT_009dd170(&right[0], &color, picture.left, picture.bottom, fog, &right[1], &color,
                 picture.left, picture.top, fog, &left[0], &color, picture.right, picture.bottom, fog);
    DAT_009dd170(&left[0], &color, picture.right, picture.bottom, fog, &right[1], &color,
                 picture.left, picture.top, fog, &left[1], &color, picture.right, picture.top, fog);
}

// How wide it is to its right, as it faces: across and down
static __forceinline void take_width(const Class_0073acf0 *tree, int direction, float &across, float &down)
{
    across = DAT_00a69900[direction] * tree->field_3b8;
    down = -(DAT_00a69d00[direction] * tree->field_3b8);
}

// The four corners between two places, on the screen
static __forceinline void put_corners(Type_005f12e0 *right, Type_005f12e0 *left, const Place &from,
                                      const Place &to, float across, float down)
{
    // The first isn't rounded before it's on the screen
    double x = (double)from.x + across, y = (double)from.y - down;
    float depth = rounded(depth_of(x, y, from.z, X_LAST));
    put_on_screen(right[0], rounded(across_of(x, y)), rounded(down_of(x, y, from.z, X_LAST)), depth,
                  depth);
    set_point(left[0], (double)from.x - across, (double)from.y + down, from.z);
    set_point(right[1], (double)to.x + across, (double)to.y - down, to.z);
    set_point(left[1], (double)to.x - across, (double)to.y + down, to.z);
    project(left[0], X_LAST);
    project(right[1], X_LAST);
    project(left[1], X_LAST);
}

// 6: a laser, from the effect to where it goes
int Class_0073acf0::FUN_005c5b70(const Class_0072eabc *effect)
{
    if (!effect)
        return 0;
    DAT_00751248 = 1.0f;
    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);
    field_414->FUN_005ed240(0, 0x1000);
    Type_005f0a20 color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (field_3c0) {
        DAT_009dd100();
        fog = 255.0f;
    }

    Type_004127b0 end(0, 0, 0);
    ((Class_0072eabc *)effect)->FUN_00547ac0_s321(&end);
    float across, down;
    take_width(this, effect->field_2a, across, down);
    Place from, to;
    take_place(from, effect->field_24);
    take_place(to, end);
    Type_005f12e0 right[2], left[2];
    put_corners(right, left, from, to, across, down);
    DAT_009dd110(0);
    draw_piece(right, left, color, picture, fog);
    if (field_3c0)
        DAT_009dd104();
    DAT_009dd110(1);
    return 0;
}

// 7: a laser wall, the same
int Class_0073acf0::FUN_005c7a70(const Class_0072eabc *effect)
{
    DAT_00751248 = 1.0f;
    Type_004127b0 end(0, 0, 0);
    if (!effect)
        return 0;
    ((Class_0072eabc *)effect)->FUN_00547ac0_s321(&end);
    float across, down;
    take_width(this, effect->field_2a, across, down);
    Place from, to;
    take_place(from, effect->field_24);
    take_place(to, end);
    Type_005f12e0 right[2], left[2];
    put_corners(right, left, from, to, across, down);

    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);
    field_414->FUN_005ed240(0, 0x1000);
    Type_005f0a20 color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (field_3c0) {
        DAT_009dd100();
        fog = 255.0f;
    }
    DAT_009dd110(0);
    draw_piece(right, left, color, picture, fog);
    if (field_3c0)
        DAT_009dd104();
    DAT_009dd110(1);
    return 0;
}

// How far aside a flash goes at each point of its first half, by chance: a
// step more to one side than to the other, across it. Its second half goes
// back over the same
struct Aside {
    float x[ALONG / 2 + 1];
    float y[ALONG / 2 + 1];
};
static __forceinline void go_aside(Aside &aside, int i, float along_x, float along_y, double &x,
                                   float &y)
{
    double step = ((rand() & 0x3f) - 0x10) * 0.0625;
    x = along_x * step + aside.x[i - 1];
    y = rounded(aside.y[i - 1] - step * along_y);
    aside.x[i] = (float)x;
    aside.y[i] = y;
}

// The flash's two sides about a point of its first half
static __forceinline void put_sides(Type_005f12e0 &right, Type_005f12e0 &left, double x, double y,
                                    float z, double aside_x, float aside_y, float across, float down)
{
    set_point(right, added(x, aside_x, across), added(y, -down, aside_y), z);
    set_point(left, added(x, -across, aside_x), added(aside_y, y, down), z);
}

// 12: a lightning, from 12 tiles above where the effect goes
int Class_0073acf0::FUN_005c6160(const Class_0072eabc *effect)
{
    put_node(effect->field_24.field_0 * (1 / 256.0f), effect->field_24.field_2 * (1 / 256.0f),
             height_of(effect) * (1 / 256.0f));
    turn_node(DAT_009dc880 & 0xff, -effect->field_2b & 0xff, effect->field_2c);
    DAT_00751248 = 1.0f;
    Type_004127b0 end(0, 0, 0);
    ((Class_0072eabc *)effect)->FUN_00547ac0_s321(&end);
    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);

    float across, down;
    take_width(this, DAT_009dc880 & 0xff, across, down);
    Place at;
    take_place(at, end);
    float sky = at.z + 12.0f;
    Type_005f12e0 right[ALONG], left[ALONG];
    set_point(right[0], (double)at.x + across, (double)at.y - down, sky);
    set_point(left[0], (double)at.x - across, (double)at.y + down, sky);
    set_point(right[ALONG - 1], (double)at.x + across, (double)at.y - down, at.z);
    set_point(left[ALONG - 1], (double)at.x - across, (double)at.y + down, at.z);
    srand((unsigned)FUN_006f3060());
    float fall = at.z - sky;
    Aside aside;
    aside.x[0] = 0.0f;
    aside.y[0] = 0.0f;
    int i;
    for (i = 1; i <= ALONG / 2; i++) {
        float z = rounded((double)fall * i * (1 / 31.0f) + sky);
        double aside_x;
        float aside_y;
        go_aside(aside, i, across, down, aside_x, aside_y);
        put_sides(right[i], left[i], at.x, at.y, z, aside_x, aside_y, across, down);
        project_kept(right[i], X_LAST);
        project_kept(left[i], Y_LAST);
    }
    for (; i < ALONG - 1; i++) {
        float z = rounded((double)fall * i * (1 / 31.0f) + sky);
        put_sides(right[i], left[i], at.x, at.y, z, aside.x[ALONG - 1 - i], aside.y[ALONG - 1 - i],
                  across, down);
        project_kept(right[i], X_LAST);
        project_kept(left[i], Y_LAST);
    }
    project(right[0], Y_LAST);
    project(left[0], Y_LAST);
    project(right[ALONG - 1], X_LAST);
    project(left[ALONG - 1], X_LAST);

    field_414->FUN_005ed240(0, 0x1000);
    Type_005f0a20 color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (field_3c0) {
        fog = 255.0f;
        DAT_009dd100();
    }
    DAT_009dd110(0);
    for (i = 0; i < ALONG - 1; i++)
        draw_piece(&right[i], &left[i], color, picture, fog);
    if (field_3c0)
        DAT_009dd104();
    DAT_009dd110(1);
    return 0;
}

// 11: an electrical cannon's flash, in more pieces the farther it goes
int Class_0073acf0::FUN_005c6e10(const Class_0072eabc *effect)
{
    DAT_00751248 = 1.0f;
    Type_004127b0 end(0, 0, 0);
    if (!effect)
        return 0;
    ((Class_0072eabc *)effect)->FUN_00547ac0_s321(&end);
    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);

    float across, down;
    take_width(this, effect->field_2a, across, down);
    Place from, to;
    take_place(from, effect->field_24);
    take_place(to, end);
    int count = abs(effect->field_24.field_2 - end.field_2) / 64
        + abs(effect->field_24.field_0 - end.field_0) / 64;
    count = count < 5 ? 5 : count > ALONG / 2 ? ALONG / 2 : count;
    count = count * 2 + 1;
    Type_005f12e0 right[ALONG], left[ALONG];
    set_point(right[0], (double)from.x + across, (double)from.y - down, from.z);
    set_point(left[0], (double)from.x - across, (double)from.y + down, from.z);
    set_point(right[count - 1], (double)to.x + across, (double)to.y - down, to.z);
    set_point(left[count - 1], (double)to.x - across, (double)to.y + down, to.z);
    srand((unsigned)FUN_006f3060());
    float way_x = to.x - from.x, way_y = to.y - from.y, way_z = to.z - from.z;
    float pieces = (float)count;
    float step_x = rounded((double)way_x * 0.5f / pieces);
    float step_y = rounded((double)way_y * 0.5f / pieces);
    Aside aside;
    aside.x[0] = 0.0f;
    aside.y[0] = 0.0f;
    int i;
    for (i = 1; i <= count / 2; i++) {
        float x = rounded((double)way_x * i / pieces + from.x);
        float y = rounded((double)way_y * i / pieces + from.y);
        float z = rounded((double)way_z * i / pieces + from.z);
        double aside_x;
        float aside_y;
        go_aside(aside, i, step_y, step_x, aside_x, aside_y);
        put_sides(right[i], left[i], x, y, z, aside_x, aside_y, across, down);
        project_kept(right[i], Y_LAST);
        project_kept(left[i], X_LAST);
    }
    for (; i < count - 1; i++) {
        float x = rounded((double)way_x * i / pieces + from.x);
        float y = rounded((double)way_y * i / pieces + from.y);
        float z = rounded((double)way_z * i / pieces + from.z);
        double aside_x = aside.x[count - 1 - i], aside_y = aside.y[count - 1 - i];
        set_point(right[i], added(x, across, aside_x), added(y, -down, aside_y), z);
        set_point(left[i], added(x, -across, aside_x), added(y, down, aside_y), z);
        project_kept(right[i], X_LAST);
        project_kept(left[i], Z_LAST);
    }
    project(right[0], X_LAST);
    project(left[0], X_LAST);
    project_kept(right[count - 1], X_LAST);
    project_kept(left[count - 1], X_LAST);

    field_414->FUN_005ed240(0, 0x1000);
    Type_005f0a20 color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (field_3c0) {
        fog = 255.0f;
        DAT_009dd100();
    }
    DAT_009dd110(0);
    for (i = 0; i < count - 1; i++)
        draw_piece(&right[i], &left[i], color, picture, fog);
    if (field_3c0)
        DAT_009dd104();
    DAT_009dd110(1);
    return 0;
}

// 3: its mesh, from one scale to another, all in its colour
void Class_0073acf0::FUN_005c8370(const Class_0072eabc *effect)
{
    if (!field_40c) {
        Class_0073ae94 *mesh = FUN_005ef7a0(field_410.chars());
        if (field_40c)
            field_40c->FUN_005efa20();
        field_40c = mesh;
    }
    float alone = -1.0f;
    Progress progress;
    take_progress(this, effect, progress);
    DAT_009dd094 = progress.frame;
    field_414->FUN_005ed240(progress.frame, 0x1000);
    float scale = rounded((double)progress.done * field_3ec + (double)progress.rest * field_3f0);
    Type_005f0a20 color;
    take_color(this, effect, progress, color);
    for (int row = 0; row < 3; row++) {
        DAT_009dccd0.field_0[row][0] *= scale;
        DAT_009dccd0.field_0[row][1] *= scale;
        DAT_009dccd0.field_0[row][2] *= scale;
    }
    DAT_009dd118(0);
    DAT_009dd110(0);
    if (field_3c0) {
        DAT_009dd100();
        alone = 255.0f;
    }
    DAT_009dc3d0 = 1;
    DAT_009dd17c(&((Class_0073af5c *)field_40c)->field_5d8, &color, alone);
    DAT_009dd128(field_414, &((Class_0073af5c *)field_40c)->field_5d8.field_30, 1);
    if (field_3c0)
        DAT_009dd104();
    DAT_009dd110(1);
    DAT_009dd118(1);
    DAT_009dc3d0 = 0;
}
