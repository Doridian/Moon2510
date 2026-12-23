// A geometry mesh drawn (src/mesh.h): its nodes, each moved and turned as its
// frame says, what's on its spots with them, and its spot lights' beams.
#include <windows.h>
#include <math.h>
#include "mesh.h"
#include "renderer.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"

// The matrices a node's was made from: how many are kept
extern "C" Type_00608380 DAT_009dc910[15];
extern "C" int DAT_009dcd7c;
extern "C" Type_00608380 DAT_009dccd0;  // the node's to the map
extern "C" Type_00608380 DAT_009dc800;  // the map's to the camera
extern "C" float DAT_009dcd88;          // pixels to a tile at a depth of 1
extern "C" float DAT_009dcd1c;          // the middle of the screen
extern "C" float DAT_009dcd20;

extern "C" int DAT_009dcd80;            // the direction it faces, and 0x40
extern "C" int DAT_009dcd98;            // its barrel's angle
extern "C" int DAT_009dcd9c;            // what a unit's slot 41 gives: another angle
extern "C" int DAT_009dcfe4;            // the frame, which is the clock the textures move by
extern "C" int DAT_009dc880;            // the camera's direction,
extern "C" int DAT_009dc88c;            // how far it looks down, 256 a turn both,
extern "C" float DAT_009dc8bc;          // and how near depths can be to each other
extern "C" int DAT_009dd098;            // an image drawn over all that has one's place, or 0
extern "C" int DAT_009dd088;            // whether a triangle's corners have a colour each

extern "C" Class_0073ae70 *DAT_009dc4f8;    // the snow over the meshes
extern "C" Class_0073ae70 *DAT_009dc4fc;    // a flare, white,
extern "C" Class_0073ae70 *DAT_009dc500;    // and in the light's colour
extern "C" Class_0073ae70 *DAT_009dc504;    // a beam as it is,
extern "C" Class_0073ae70 *DAT_009dc50c;    // and one for a colour

extern "C" float DAT_00750e48;          // how much nearer a flare is than its place
extern "C" float DAT_00750e50;          // how bright a beam is,
extern "C" float DAT_00750e58;          // and a flare
extern "C" float DAT_00751248;          // how bright textures that aren't lit are

static __forceinline void push_matrix()
{
    DAT_009dc910[DAT_009dcd7c++] = DAT_009dccd0;
}

static __forceinline void pop_matrix()
{
    DAT_009dccd0 = DAT_009dc910[--DAT_009dcd7c];
}

// A place in a node, on the map
#define TO_MAP(axis, x, y, z)                                                   \
    ((z) * DAT_009dccd0.field_0[2][axis] + (y) * DAT_009dccd0.field_0[1][axis]  \
     + (x) * DAT_009dccd0.field_0[0][axis] + DAT_009dccd0.field_0[3][axis])

// The node moved, in its own axes
static __forceinline void move(float x, float y, float z)
{
    DAT_009dccd0.field_0[3][0] = TO_MAP(0, x, y, z);
    DAT_009dccd0.field_0[3][1] = TO_MAP(1, x, y, z);
    DAT_009dccd0.field_0[3][2] = TO_MAP(2, x, y, z);
}

// A rotation from three angles' sines and cosines: how far it's tilted,
// where it faces, and how far it's rolled. down and along are -(tilt_sine *
// cosine) and tilt_sine * sine, rounded or not as the caller has them.
static __forceinline void rotation(Type_00608380 &matrix, double tilt_sine, float tilt_cosine,
                                   float sine, float cosine, float roll_sine, float roll_cosine,
                                   double down, double along)
{
    matrix.field_0[0][2] = (float)-tilt_sine;
    matrix.field_0[0][1] = -(tilt_cosine * cosine);
    matrix.field_0[0][0] = tilt_cosine * sine;
    matrix.field_0[1][2] = -(roll_sine * tilt_cosine);
    matrix.field_0[2][2] = roll_cosine * tilt_cosine;
    matrix.field_0[2][1] = (float)(roll_cosine * down + roll_sine * sine);
    matrix.field_0[1][1] = (float)(roll_cosine * sine - roll_sine * down);
    matrix.field_0[2][0] = (float)(roll_cosine * along + roll_sine * cosine);
    matrix.field_0[1][0] = (float)(roll_cosine * cosine - roll_sine * along);
}

static __forceinline void no_translation(Type_00608380 &matrix)
{
    matrix.field_0[3][0] = 0.0f;
    matrix.field_0[3][1] = 0.0f;
    matrix.field_0[3][2] = 0.0f;
}

#define PI 3.14159f

// The node turned to face the camera
static __forceinline void face_camera()
{
    double direction = (DAT_009dc880 - DAT_009dcd80) * (PI / 128) - PI / 2;
    double tilt = -(PI / 2 - DAT_009dc88c * (PI / 128));
    double roll = 0.0;
    float cosine = rounded(cos(direction));
    float sine = rounded(sin(direction));
    double tilt_sine = sin(tilt);
    Type_00608380 matrix;
    rotation(matrix, tilt_sine, rounded(cos(tilt)), sine, cosine, (float)sin(roll),
             (float)cos(roll), rounded(-(tilt_sine * cosine)), tilt_sine * sine);
    no_translation(matrix);
    DAT_009dccd0.FUN_005ee050(&matrix);
}

// An animation's current frame
static __forceinline unsigned frame_of(const Class_0073ae94 *mesh, int animation)
{
    return mesh->field_18 >> (24 - animation * 8) & 0xff;
}

// The animations' frames an object is at
static __forceinline DWORD frames_of(const Class_00730aec *object)
{
    return ((object->field_34[0] << 8 | object->field_34[1]) << 8 | object->field_34[2]) << 8
        | object->field_34[3];
}

// The node made a part's: put at a place in the one kept last, and turned as
// the part is
static __forceinline void turn_to(const Class_00730aec *part)
{
    DAT_009dcd80 = (BYTE)(part->field_2a + 0x40);
    DAT_009dcd98 = 0;
    // From the tables, 256 a turn
    float sine = DAT_00a69d00[DAT_009dcd80], cosine = DAT_00a69900[DAT_009dcd80];
    rotation(DAT_009dccd0, DAT_00a69d00[0], DAT_00a69900[0], sine, cosine, DAT_00a69d00[0],
             DAT_00a69900[0], -((double)DAT_00a69d00[0] * cosine), (double)DAT_00a69d00[0] * sine);
}

static __forceinline void from_the_last()
{
    Type_00608380 matrix = DAT_009dc910[DAT_009dcd7c - 1];
    matrix.FUN_005ee050(&DAT_009dccd0);
    DAT_009dccd0 = matrix;
}

static __forceinline void put_at(const float *place)
{
    DAT_009dccd0.field_0[3][0] = place[0];
    DAT_009dccd0.field_0[3][1] = place[1];
    DAT_009dccd0.field_0[3][2] = place[2];
    DAT_009dccd0.field_0[3][3] = 1.0f;
}

unsigned __stdcall Class_0073af5c::FUN_00604410(Class_00730aec *object)
{
    unsigned under_mouse = 0;
    Class_0073af84 *node = &field_5d8;
    if (field_5d8.field_58.field_8) {
        const Type_0073afb4 &moved = field_5d8.field_58.field_4[((BYTE *)&field_18)[3 - 1]];
        DAT_009dccd0.field_0[3][0] += moved.field_0[0];
        DAT_009dccd0.field_0[3][1] += moved.field_0[1];
        DAT_009dccd0.field_0[3][2] += moved.field_0[2];
        DAT_009dccd0.field_0[3][3] += 1.0f;
    }
    DAT_009dcfe4 = frame_of(this, field_5d8.field_80);
    do {
        for (int closed = node->field_28 & 0xff; closed; closed--)
            pop_matrix();
        if (node->field_28 & 0x800) {
            push_matrix();
            if (node->field_28 & 0x100) {
                move(node->field_84[0], node->field_84[1], node->field_84[2]);
                face_camera();
            } else {
                if (node->field_28 & 0x200) {
                    Type_00608380 matrix;
                    int barrel = -DAT_009dcd98 & 0xff;
                    float tilt_sine = DAT_00a69d00[barrel];
                    rotation(matrix, tilt_sine, DAT_00a69900[barrel], DAT_00a69d00[0x40],
                             DAT_00a69900[0x40], DAT_00a69d00[0], DAT_00a69900[0],
                             rounded(-((double)tilt_sine * DAT_00a69900[0x40])),
                             rounded((double)tilt_sine * DAT_00a69d00[0x40]));
                    no_translation(matrix);
                    DAT_009dccd0.FUN_005ee050(&matrix);
                }
                if (node->field_58.field_8) {
                    const Type_0073afb4 &moved =
                        node->field_58.field_4[frame_of(this, node->field_80)];
                    move(moved.field_0[0], moved.field_0[1], moved.field_0[2]);
                } else {
                    move(node->field_84[0], node->field_84[1], node->field_84[2]);
                }
                if (node->field_28 & 0x400) {
                    float cosine = DAT_00a69d00[DAT_009dcd9c];
                    float sine = DAT_00a69900[DAT_009dcd9c];
                    for (int axis = 0; axis < 3; axis++) {
                        double x = DAT_009dccd0.field_0[0][axis];
                        double y = DAT_009dccd0.field_0[1][axis];
                        DAT_009dccd0.field_0[0][axis] = x * cosine - y * sine;
                        DAT_009dccd0.field_0[1][axis] = x * sine + y * cosine;
                    }
                }
                if (node->field_6c.field_8)
                    DAT_009dccd0.FUN_005ee050(
                        &node->field_6c.field_4[frame_of(this, node->field_80)]);
            }
            if (node->field_44.field_8) {
                const Type_0073afb4 &scale = node->field_44.field_4[frame_of(this, node->field_80)];
                double x = scale.field_0[0], y = scale.field_0[1], z = scale.field_0[2];
                DAT_009dccd0.field_0[0][0] *= x;
                DAT_009dccd0.field_0[0][1] *= x;
                DAT_009dccd0.field_0[0][2] *= x;
                DAT_009dccd0.field_0[1][0] *= y;
                DAT_009dccd0.field_0[1][1] *= y;
                DAT_009dccd0.field_0[1][2] *= y;
                DAT_009dccd0.field_0[2][0] *= z;
                DAT_009dccd0.field_0[2][1] *= z;
                DAT_009dccd0.field_0[2][2] *= z;
            }
            DAT_009dcfe4 = frame_of(this, node->field_80);
        }

        if (DAT_009dd178(node))
            under_mouse |= DAT_009dd12c(&node->field_30);
        DAT_009dd128(node->field_2c, &node->field_30, 1);
        if (DAT_00750e44 && (unsigned)DAT_009dd098 > 0 && !(node->field_2c->field_44 & 0xa8)
            && !node->field_2c->field_10) {
            DAT_009dd18c(node, 0.0f, 1.0f, 0.0f, 1.0f);
            int image = DAT_009dd094;
            DAT_009dd094 = DAT_009dd098;
            DAT_009dd128(DAT_009dc4f8, &node->field_30, 2);
            DAT_009dd094 = image;
        }

        if (node->field_28 & 0xf000) {
            // What's on the node's spots, each with what's on it, two deep
            int snow = DAT_009dd098;
            DAT_009dd098 = 0;
            if (object) {
                for (int i = 0; i < 4; i++) {
                    short x = field_1e0[4 + i].field_0[0];
                    short y = field_1e0[4 + i].field_0[1];
                    short z = field_1e0[4 + i].field_0[2];
                    if (!(node->field_28 & 0x1000 << i))
                        continue;
                    Class_00730aec *part = object->FUN_005463a0_s33(i);
                    if (!part)
                        continue;
                    int image = DAT_009dd094;
                    unsigned most = part->FUN_005463b0_s49(), harm = 0;
                    if (most)
                        harm = (most - part->GetHP()) * 16 / (most + 1);
                    DAT_009dd094 = (part->FUN_0049bd90_s81() | harm << 12) << 12;
                    push_matrix();
                    Class_0073ae94 *mesh = part->field_14;
                    if (object->LS_00557310_s37()) {
                        // Held by a point of its own
                        Type_004127b0 held;
                        held.field_0 = held.field_2 = held.field_4 = 0;
                        mesh->FUN_005f0030(0x2c, (BYTE)(part->field_2a + 0x40), &held);
                        x -= held.field_0;
                        y -= held.field_2;
                        z -= held.field_4;
                    }
                    DAT_009dccd0.field_0[3][3] = 1.0f;
                    DAT_009dccd0.field_0[3][0] = x * (1 / 256.0f);
                    DAT_009dccd0.field_0[3][1] = y * (1 / 256.0f);
                    DAT_009dccd0.field_0[3][2] = z * (1 / 256.0f);
                    turn_to(part);
                    DAT_009dcd98 = part->field_2b;
                    DAT_009dcd9c = part->FUN_00546c40();
                    from_the_last();
                    mesh->field_18 = frames_of(part);
                    if (mesh->FUN_00604410(0))
                        under_mouse = 1;
                    for (int j = 0; j < 4; j++) {
                        Class_00730aec *second = part->FUN_005463a0(j);
                        if (!second)
                            continue;
                        push_matrix();
                        Class_0073ae94 *second_mesh = second->field_14;
                        put_at(mesh->field_1c[j]);
                        turn_to(second);
                        DAT_009dcd98 = second->field_2b;
                        from_the_last();
                        second_mesh->field_18 = frames_of(second);
                        if (second_mesh->FUN_00604410(second))
                            under_mouse = 1;
                        Class_00730aec *third = second->FUN_005463a0(0);
                        if (third) {
                            push_matrix();
                            Class_0073ae94 *third_mesh = third->field_14;
                            put_at(second_mesh->field_1c[0]);
                            turn_to(third);
                            DAT_009dcd98 = third->field_2b;
                            from_the_last();
                            // (the second's mesh again, not the third's)
                            second_mesh->field_18 = frames_of(third);
                            if (third_mesh->FUN_00604410(third))
                                under_mouse = 1;
                            DAT_009dcd7c--;
                        }
                        pop_matrix();
                    }
                    DAT_009dd094 = image;
                    pop_matrix();
                }
            }
            DAT_009dd098 = snow;
        }
        node = node->field_24;
    } while (node);
    for (int closed = field_5d4 - 1; closed; closed--)
        pop_matrix();
    return under_mouse;
}

// --- the beams ------------------------------------------------------------------

// A place on the map, on the screen: added up from z down, or from x up
#define PROJECT(point, map_x, map_y, map_z, SUM)                                \
    {                                                                           \
        float up = rounded(SUM(1, map_x, map_y, map_z)                          \
                           + DAT_009dc800.field_0[3][1]);                       \
        point.field_0[2] = (float)(SUM(2, map_x, map_y, map_z)                  \
                                   + DAT_009dc800.field_0[3][2]);               \
        float scale = DAT_009dcd88 / point.field_0[2];                          \
        point.field_0[0] = (float)((DAT_009dc800.field_0[1][0] * map_y          \
                                    + DAT_009dc800.field_0[0][0] * map_x        \
                                    + DAT_009dc800.field_0[3][0]) * scale + DAT_009dcd1c); \
        point.field_0[1] = scale * up + DAT_009dcd20;                           \
    }
#define FROM_Z(axis, x, y, z)                                                   \
    (DAT_009dc800.field_0[2][axis] * z + DAT_009dc800.field_0[1][axis] * y      \
     + DAT_009dc800.field_0[0][axis] * x)
#define FROM_X(axis, x, y, z)                                                   \
    (DAT_009dc800.field_0[1][axis] * y + DAT_009dc800.field_0[0][axis] * x      \
     + DAT_009dc800.field_0[2][axis] * z)

static __forceinline void to_screen(Type_005f12e0 &point)
{
    double x = TO_MAP(0, point.field_0[0], point.field_0[1], point.field_0[2]);
    double y = TO_MAP(1, point.field_0[0], point.field_0[1], point.field_0[2]);
    double z = TO_MAP(2, point.field_0[0], point.field_0[1], point.field_0[2]);
    PROJECT(point, x, y, z, FROM_Z);
}

// A corner of a flare, which is flat and faces the camera, a sixteenth of a
// tile from its middle each way. The four add up in orders of their own.
#define ACROSS(axis) (DAT_009dccd0.field_0[1][axis] * (double)(1 / 16.0f))
#define UP(axis) (DAT_009dccd0.field_0[2][axis] * (double)(1 / 16.0f))
#define MIDDLE(axis) DAT_009dccd0.field_0[3][axis]

static __forceinline void put_corners(Type_005f12e0 *corners)
{
    {
        double x = -ACROSS(0) - UP(0) + MIDDLE(0);
        double y = -ACROSS(1) - UP(1) + MIDDLE(1);
        double z = -ACROSS(2) - UP(2) + MIDDLE(2);
        PROJECT(corners[0], x, y, z, FROM_X);
    }
    {
        double x = UP(0) - ACROSS(0) + MIDDLE(0);
        double y = UP(1) - ACROSS(1) + MIDDLE(1);
        double z = MIDDLE(2) - ACROSS(2) + UP(2);
        PROJECT(corners[1], x, y, z, FROM_X);
    }
    {
        double x = MIDDLE(0) - UP(0) + ACROSS(0);
        double y = MIDDLE(1) - UP(1) + ACROSS(1);
        double z = ACROSS(2) - UP(2) + MIDDLE(2);
        PROJECT(corners[2], x, y, z, FROM_X);
    }
    {
        double x = UP(0) + MIDDLE(0) + ACROSS(0);
        double y = UP(1) + MIDDLE(1) + ACROSS(1);
        double z = ACROSS(2) + MIDDLE(2) + UP(2);
        PROJECT(corners[3], x, y, z, FROM_X);
    }
}

// A light's colour, as much of it
static __forceinline void scale_color(Type_00617880 &color, float by)
{
    color.field_0[0] *= by;
    color.field_0[1] *= by;
    color.field_0[2] *= by;
}

static __forceinline void draw_flare(const Type_005f12e0 corners[4], const Type_005f0a20 *color,
                                     float u, float v)
{
    DAT_009dd15c(&corners[0], color, 0.0f, v, &corners[2], color, u, v, &corners[1], color, 0.0f,
                 0.0f);
    DAT_009dd15c(&corners[1], color, 0.0f, 0.0f, &corners[2], color, u, v, &corners[3], color, u,
                 0.0f);
}

// Each spot that shines: its beam, a triangle, and where it's turned to the
// camera a flare
void Class_0073af5c::FUN_00606290(const Class_00730aec *object)
{
    BYTE on = object->field_38;
    if (!(on & 0xf))
        return;
    if (field_5d8.field_58.field_8)
        move(0.0f, 0.0f, field_5d8.field_58.field_4[((BYTE *)&field_18)[3 - 1]].field_0[2]);
    for (int i = 0; i < 4; i++) {
        if (!(on & 1 << i) || field_1e0[i + 12].field_0[0] == -0x8000)
            continue;
        const Type_00602340 &spot = field_4c[i];
        float reach = spot.field_18;
        if (view_layer())
            reach *= 0.25f;
        const Type_005f12e0 &place = (const Type_005f12e0 &)spot.field_0;
        Type_005f12e0 from = place, left = place, right = place;
        double rise = reach * spot.field_28;
        double x = DAT_00a69900[spot.field_1c] * reach;
        double y = -(DAT_00a69d00[spot.field_1c] * reach);
        double wide_x = -(y * spot.field_20);
        float wide_y = rounded(x * spot.field_20);
        left.field_0[0] = (float)(left.field_0[0] + wide_x + x);
        left.field_0[1] = (float)(left.field_0[1] + wide_y + y);
        right.field_0[0] = (float)(x - wide_x + right.field_0[0]);
        right.field_0[1] = (float)(y - wide_y + right.field_0[1]);
        left.field_0[2] = (float)(left.field_0[2] + rise);
        right.field_0[2] = (float)(right.field_0[2] + rise);
        to_screen(from);
        to_screen(left);
        to_screen(right);
        Type_00617880 color = spot.field_c;
        scale_color(color, DAT_00750e50);
        scale_color(color, DAT_009dd0bc);
        Class_0073ae70 *texture;
        if (!DAT_009dd088) {
            color.field_0[0] = DAT_009dd0bc;
            color.field_0[1] = DAT_009dd0bc;
            color.field_0[2] = DAT_009dd0bc;
            texture = DAT_009dc504;
        } else {
            texture = DAT_009dc50c;
        }
        texture->FUN_005ed240(0, 0x1000);
        DAT_009dd100();
        DAT_009dd110(0);
        DAT_009dd118(0);
        const Type_005f0a20 *corner_color = (const Type_005f0a20 *)&color;
        DAT_009dd15c(&from, corner_color, DAT_009dd0c0, 0.0f, &left, corner_color,
                     DAT_009dd0c0 * -0.25f, DAT_009dd0c0 * 0.25f, &right, corner_color,
                     DAT_009dd0c0 * 0.75f, DAT_009dd0c0 * 1.25f);
        DAT_009dd118(1);
        DAT_009dd110(1);
        DAT_009dd104();

        int away = (int)(DAT_009dcd80 - DAT_009dc880 - spot.field_1c - 0x80) & 0xff;
        if (away > 0x40 && away < 0xc0)
            continue;
        push_matrix();
        DAT_00751248 = 1.0f;
        move(spot.field_0[0], spot.field_0[1], spot.field_0[2]);
        face_camera();
        Type_005f12e0 corners[4];
        put_corners(corners);
        pop_matrix();
        float nearer = -(DAT_009dc8bc * DAT_00750e48);
        corners[0].field_0[2] += nearer;
        corners[1].field_0[2] += nearer;
        corners[2].field_0[2] += nearer;
        corners[3].field_0[2] += nearer;
        DAT_009dc500->FUN_005ed240(0, 0x1000);
        float u = DAT_009dd0c0, v = DAT_009dd0c0;
        color = spot.field_c;
        scale_color(color, DAT_00750e58);
        scale_color(color, DAT_009dd0bc);
        DAT_009dd110(0);
        draw_flare(corners, corner_color, u, v);
        color.field_0[0] = DAT_009dd0bc;
        color.field_0[1] = DAT_009dd0bc;
        color.field_0[2] = DAT_009dd0bc;
        DAT_009dc4fc->FUN_005ed240(0, 0x1000);
        draw_flare(corners, corner_color, u, v);
        DAT_009dd110(1);
    }
}
