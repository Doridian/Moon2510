// The cameras' records (src/view.h, g_camera_records): moved, turned, brought
// nearer and kept above the ground; sent on their way step by step; and
// which of them each view (src/terrain.h, g_drawn_view_list) shows.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include "camera.h"
#include "game.h"
#include "levels.h"
#include "lists.h"
#include "resize.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"
#include "objectkind.h"
#include "port.h"
#ifdef PORT
#include "../port/runtime/smooth.h"
#endif

#define TWO_PI 6.28318f
#define KEEP (-1.0f)                    // leaves a value as it is

extern "C" Matrix g_map_to_camera;       // the map's to the camera
extern "C" int g_distance_follows_slope;  // the distance follows from the slope
extern "C" int g_cameras_move;          // the cameras move
extern "C" CameraRecordArray g_kept_camera_records; // the records put away (keep_camera)
extern "C" DrawnView g_current_view;    // the current view's, copied
extern "C" float g_map_side;            // 1, or -1 to draw the map upside down
extern "C" float g_tile_pixels;         // pixels to a tile at a depth of 1

extern "C" float g_camera_push_force;   // how much of a push is taken
extern "C" float g_camera_push_friction;  // and lost each time
extern "C" float g_camera_height_force;  // the same as the ground rises or falls
extern "C" float g_camera_height_friction;
extern "C" int g_limits_camera_slope;   // the slope is kept between these two
extern "C" int g_keeps_camera_in_border;  // and the place inside the level's border
extern "C" float g_greatest_camera_slope;  // the greatest slope
extern "C" float g_least_camera_slope;  // the least
extern "C" float g_greatest_camera_distance;  // the greatest distance
extern "C" float g_least_camera_distance;  // the least
extern "C" float g_distance_share;      // the distance's share of
extern "C" float g_slope_share;         // and the slope's
extern "C" float g_distance_slope_limit;  // this
extern "C" float g_ear_distance;        // how far the ears are beside the camera, below 0 the
                                        // other way round
extern "C" float g_full_volume_distance;  // how far off a sound is as loud as it gets

// --- a record --------------------------------------------------------------------------

__forceinline void CameraRecord::copy(const CameraRecord &other)
{
    offset[0] = other.offset[0];
    offset[1] = other.offset[1];
    offset[2] = other.offset[2];
    ground_height = other.ground_height;
    field_10 = other.field_10;
    look_at[0] = other.look_at[0];
    look_at[1] = other.look_at[1];
    distance = other.distance;
    push_speed[0] = other.push_speed[0];
    push_speed[1] = other.push_speed[1];
    field_28 = other.field_28;
    ground_height_speed = other.ground_height_speed;
    field_30 = other.field_30;
    turn_speed = other.turn_speed;
    tilt_speed = other.tilt_speed;
    angle = other.angle;
    angle_256 = other.angle_256;
    field_44 = other.field_44;
    field_48 = other.field_48;
    slope_256 = other.slope_256;
    slope = other.slope;
    wanted_slope = other.wanted_slope;
    scale = other.scale;
    screen_x_factors[0] = other.screen_x_factors[0];
    screen_x_factors[1] = other.screen_x_factors[1];
    row_factors[0] = other.row_factors[0];
    row_factors[1] = other.row_factors[1];
    depth_factors[0] = other.depth_factors[0];
    depth_factors[1] = other.depth_factors[1];
    screen_y_factors[0] = other.screen_y_factors[0];
    screen_y_factors[1] = other.screen_y_factors[1];
    inverse_far_depth = other.inverse_far_depth;
    field_80 = other.field_80;
    layer = other.layer;
    level_index = other.level_index;
    way_place[0] = other.way_place[0];
    way_place[1] = other.way_place[1];
    way_place[2] = other.way_place[2];
    way_angle = other.way_angle;
    way_slope = other.way_slope;
    step_place[0] = other.step_place[0];
    step_place[1] = other.step_place[1];
    step_place[2] = other.step_place[2];
    step_angle = other.step_angle;
    step_slope = other.step_slope;
    is_on_way = other.is_on_way;
    steps_left = other.steps_left;
    shaking = other.shaking;
    hold(followed, other.followed);
    turns_with_followed = other.turns_with_followed;
    height_at_once = other.height_at_once;
}

CameraRecord &CameraRecord::assign_called(const CameraRecord &other)
{
    copy(other);
    return *this;
}

static __forceinline KeptFloat absolute(const KeptFloat &value)
{
    return value < 0 ? -value : value;
}

// The highest cell between two columns and two rows, on the ground or the
// water: 8 tiles in the tunnels
static __forceinline int highest(int left, int right, int top, int bottom, int layer,
                                 const Level *level)
{
    int most = 0;
    if (left < level->edges.left)
        left = level->edges.left;
    if (right >= level->edges.right - 1)
        right = level->edges.right - 1;
    if (top < level->edges.top)
        top = level->edges.top;
    if (bottom >= level->edges.bottom - 1)
        bottom = level->edges.bottom - 1;
    for (int x = left; x < right; x++) {
        for (int y = top; y < bottom; y++) {
            int height;
            if (layer == 0) {
                height = g_water_height[y][x] & 0x1fff;
                if (g_ground_height[y][x] >= height)
                    height = g_ground_height[y][x];
            } else {
                height = 0x800;
            }
            if (most < height)
                most = height;
        }
    }
    return most;
}

// The same around a point, going over from cell to cell, in tiles
static __forceinline double height_around(float x, float y, int column, int row, int layer,
                                          const Level *level)
{
    float here = (float)highest(column - 2, column + 2, row - 2, row + 2, layer, level);
    float below = (float)highest(column - 2, column + 2, row - 1, row + 3, layer, level);
    float right = (float)highest(column - 1, column + 3, row - 2, row + 2, layer, level);
    float across = (float)highest(column - 1, column + 3, row - 1, row + 3, layer, level);
    double part = x - column;
    double upper = (right - here) * part + here;
    return ((y - row) * ((across - below) * part + below - upper) + upper) * 0.00390625f;
}

// Where the object it follows is, as long as the player sees that
static __forceinline void follow(CameraRecord *camera, float &x, float &y, float &angle)
{
    int followed = 0;
    if (camera->followed) {
        if ((camera->followed->flags & 4
            || IS_A(camera->followed, OBJECT_UNIT_LIST))
            && camera->followed->flags & 2) {
            if (((PlacedObject *)camera->followed)
                    ->is_seen_by(g_interface->get_part()->player->player_bit)) {
                x = ((PlacedObject *)camera->followed)->x_of_position() * 0.00390625f;
                y = ((PlacedObject *)camera->followed)->y_of_position() * 0.00390625f;
                if (camera->turns_with_followed)
                    angle = rounded(((PlacedObject *)camera->followed)->heading * 0.0245436728f);
                followed = 1;
            }
        }
        if (!followed && !(camera->followed->flags & 0x20000)) {
            camera->followed->give_up();
            camera->followed = 0;
        }
    }
}

// Inside the level, a border left out
static __forceinline void keep_inside(const Level *level, int border, float &x, float &y)
{
    if (x < level->edges.left + (float)border + 1.0f)
        x = level->edges.left + (float)border + 1.0f;
    if (x > level->edges.right - 2.0f - (float)border)
        x = level->edges.right - 2.0f - (float)border;
    if (y < level->edges.top + (float)border + 1.0f)
        y = level->edges.top + (float)border + 1.0f;
    if (y > level->edges.bottom - 2.0f - (float)border)
        y = level->edges.bottom - 2.0f - (float)border;
}

// The same angle, from nothing to a whole turn
static __forceinline void within_a_turn(float &angle)
{
    while (angle > TWO_PI)
        angle = rounded(angle - TWO_PI);
    while (angle < 0)
        angle = rounded(angle + TWO_PI);
}

void CameraRecord::set_view(float x, float y, float distance, float angle, float slope)
{
    Level *current = g_current_level;
    Level *level = 0;
    if (level_index >= 0)
        g_current_level = g_levels[level_index];
    if (x < 0)
        x = look_at[0];
    if (y < 0)
        y = look_at[1];
    if (angle < 0)
        angle = this->angle;
    if (slope < 0)
        slope = wanted_slope;
    else if (g_distance_share * this->distance + g_slope_share * slope > g_distance_slope_limit
             || g_distance_follows_slope)
        this->distance = (g_distance_slope_limit - g_slope_share * slope) / g_distance_share;
    if (distance < 0)
        distance = this->distance;
    else if (g_distance_share * this->distance + g_slope_share * slope > g_distance_slope_limit
             || g_distance_follows_slope)
        slope = (g_distance_slope_limit - g_distance_share * distance) / g_slope_share;

    if (level_index >= 0) {
        follow(this, x, y, angle);
        level = g_levels[level_index];
        int border = level->border;
        if (!g_keeps_camera_in_border)
            border = 0;
        keep_inside(level, border, x, y);
        if (g_limits_camera_slope) {
            if (slope > g_greatest_camera_slope)
                slope = g_greatest_camera_slope;
            if (slope < g_least_camera_slope)
                slope = g_least_camera_slope;
        } else if (slope > 1.55334175f) {
            slope = 1.55334175f;
        } else if (slope < 0) {
            slope = 0;
        }
        if (distance > g_greatest_camera_distance)
            distance = g_greatest_camera_distance;
        if (distance < g_least_camera_distance)
            distance = g_least_camera_distance;
        within_a_turn(angle);
    }

    double cosine = cos(angle);
    double sine = sin(angle);
    int turn = (int)(angle * 40.7436981f) & 0xff;
    screen_x_factors[0] = (float)cosine;
    angle_256 = turn;
    this->angle = angle;
    screen_x_factors[1] = (float)sine;
    row_factors[0] = (float)-sine;
    row_factors[1] = (float)cosine;

    double down = cos(slope);
    float ahead = rounded(sin(slope));
    turn = (int)(slope * 40.7436981f) & 0xff;
    depth_factors[0] = (float)down;
    screen_y_factors[0] = -ahead;
    slope_256 = turn;
    screen_y_factors[1] = (float)down;
    this->slope = slope;
    depth_factors[1] = ahead;

    int column = (int)x;
    int row = (int)y;
    double height = 0;
    if (level_index >= 0)
        height = height_around(x, y, column, row, layer, level);
    this->distance = distance;
    if (height_at_once) {
        ground_height = (float)height;
        height_at_once = 0;
    }
    if (down * distance + ground_height < g_least_camera_distance + height)
        ground_height = (float)height;
    double rise = height - ground_height;
    float way = rise > 0.3f ? 1.0f : rise < -0.3f ? -1.0f : 0.0f;
    ground_height_speed = g_camera_height_force * way - g_camera_height_friction * ground_height_speed;
    if (absolute(ground_height_speed) < g_camera_height_friction * 0.01f)
        ground_height_speed = 0;
#ifdef PORT
    float ground = rounded(ground_height + ground_height_speed * moon_frame_share);
#else
    float ground = rounded(ground_height + ground_height_speed);
#endif
    look_at[0] = x;
    ground_height = ground;
    look_at[1] = y;
    offset[2] = (float)(ground / down + distance);

    if (level_index >= 0) {
        wanted_slope = slope;
        double camera_z = rounded(down * distance) + ground;
        for (;;) {
            // What's under the camera itself: while that's in the way, it goes up
            float camera_x = rounded(x - multiplied(ahead, screen_x_factors[1], distance));
            float camera_y = rounded(multiplied(ahead, row_factors[1], distance) + y);
            column = (int)camera_x;
            row = (int)camera_y;
            if (column < level->edges.left + 1 || column > level->edges.right - 2
                || row < level->edges.top + 1 || row > level->edges.bottom - 2)
                break;
            if (height_around(camera_x, camera_y, column, row, layer, level) + 3.0f <= camera_z)
                break;
            slope = rounded(slope - 0.0174532793f);
            int last = 0;
            if (g_limits_camera_slope) {
                if (slope < g_least_camera_slope) {
                    slope = g_least_camera_slope;
                    last = 1;
                }
            } else if (slope < 0) {
                slope = 0;
                last = 1;
            }
            down = cos(slope);
            ahead = rounded(sin(slope));
            slope_256 = (int)(slope * 40.7436981f) & 0xff;
            this->slope = slope;
            wanted_slope = slope;
            if (g_distance_follows_slope)
                this->distance = (g_distance_slope_limit - g_slope_share * slope) / g_distance_share;
            depth_factors[0] = (float)down;
            screen_y_factors[0] = -ahead;
            screen_y_factors[1] = (float)down;
            depth_factors[1] = ahead;
            if (last)
                break;
            camera_z = down * distance + ground;
        }
    }

    if (level_index >= 0) {
        float camera_z = rounded(down * distance + ground);
        column = (int)(x - multiplied(ahead, screen_x_factors[1], distance));
        row = (int)(multiplied(ahead, row_factors[1], distance) + y);
        if (column >= level->edges.left + 1 && column <= level->edges.right - 2
            && row >= level->edges.top + 1 && row <= level->edges.bottom - 2) {
            float least = highest(column - 2, column + 2, row - 2, row + 2, layer, level)
                * 0.00390625f + 1.0f;
            if (camera_z < least) {
                float more = least - camera_z;
                offset[2] += more;
                ground_height = ground + more;
            }
        }
    }
    double along = -ahead * (ground_height / down);
    offset[0] = (float)(along * screen_x_factors[1] - x);
    offset[1] = (float)(-(along * row_factors[1]) - y);
    g_current_level = current;
}

// One value a step nearer to where it's to be: there if that's as near
static __forceinline int step_to(float &value, float step, float end)
{
    double next = value + step;
    double after = next - end;
    if (after < 0)
        after = -after;
    if (absolute(rounded(value - end)) <= after)
        value = end;
    else
        value = (float)next;
    return absolute(value - end) < 0.0001f;
}

void CameraRecord::step_on_way()
{
    if (is_on_way && steps_left > 0) {
        steps_left--;
        is_on_way &= step_to(look_at[0], step_place[0], way_place[0]);
        is_on_way &= step_to(look_at[1], step_place[1], way_place[1]);
        is_on_way &= step_to(distance, step_place[2], way_place[2]);
        double next = step_angle + angle;
        if (next >= way_angle && angle <= way_angle && step_angle >= 0)
            angle = way_angle;
        else if (next <= way_angle && angle >= way_angle && step_angle <= 0)
            angle = way_angle;
        else
            angle = (float)next;
        while (next < TWO_PI)
            next += TWO_PI;
        is_on_way &= absolute(angle - way_angle) < 0.0001f;
        is_on_way = !(step_to(wanted_slope, step_slope, way_slope) & is_on_way);
        set_view(KEEP, KEEP, KEEP, KEEP, KEEP);
    }
}

void CameraRecord::send_on_way(int steps, float x, float y, float distance, KeptFloat angle,
                               float slope, int up)
{
    if (x < 0)
        x = look_at[0];
    if (y < 0)
        y = look_at[1];
    if (distance < 0)
        distance = this->distance;
    if (angle < 0)
        angle = this->angle;
    if (slope < 0)
        slope = this->slope;
    while (angle >= TWO_PI)
        angle -= TWO_PI;
    while (angle < 0)
        angle += TWO_PI;
    steps_left = steps;
    way_place[0] = x;
    way_place[1] = y;
    way_place[2] = distance;
    step_place[0] = (x - look_at[0]) / steps;
    step_place[1] = (y - look_at[1]) / steps;
    step_place[2] = (distance - this->distance) / steps;
    way_angle = angle;
    if (up) {
        KeptFloat by = angle - this->angle;
        step_angle = by;
        if (by < 0)
            step_angle = by + TWO_PI;
    } else {
        KeptFloat by = -(this->angle - angle);
        step_angle = by;
        if (by > 0)
            step_angle = by - TWO_PI;
    }
    is_on_way = 1;
    way_slope = slope;
    step_angle /= steps;
    step_slope = (slope - this->slope) / steps;
}

// --- the views' ------------------------------------------------------------------------

// A view's record
static __forceinline CameraRecord *record_of(int view)
{
    return &g_camera_records.elements[g_drawn_view_list[view].camera_index];
}

// All of them a step on; the current level stays
extern "C" void step_cameras_on_way()
{
    if (!g_cameras_move)
        return;
    Level *current = g_current_level;
    for (int i = 0; i < g_camera_records.count; i++)
        g_camera_records.elements[i].step_on_way();
    g_current_level = current;
}

// Pushed ahead and aside
#ifdef PORT
// The same for a part of a frame: as many as make one push as much
static float pushed(float speed, float force)
{
    double friction = g_camera_push_friction, part = moon_frame_share;
    double most = friction > 0 ? force / friction : 0;
    speed = friction > 0 && friction < 1 ? (float)(most + (speed - most) * pow(1 - friction, part))
        : (float)(speed + (force - friction * speed) * part);
    return absolute(speed) < friction * 0.01f ? 0 : speed;
}
#endif

extern "C" void __stdcall scroll_view(int view, float ahead, float aside)
{
    CameraRecord *record = record_of(view);
#ifdef PORT
    if (moon_is_smooth()) {
        record->push_speed[0] = pushed(record->push_speed[0], g_camera_push_force * ahead);
        record->push_speed[1] = pushed(record->push_speed[1], g_camera_push_force * aside);
        return;
    }
#endif
    record->push_speed[0] += g_camera_push_force * ahead - g_camera_push_friction * record->push_speed[0];
    if (absolute(record->push_speed[0]) < g_camera_push_friction * 0.01f)
        record->push_speed[0] = 0;
    record = record_of(view);
    record->push_speed[1] += g_camera_push_force * aside - g_camera_push_friction * record->push_speed[1];
    if (absolute(record->push_speed[1]) < g_camera_push_friction * 0.01f)
        record->push_speed[1] = 0;
}

// Brought nearer or farther
extern "C" void __stdcall change_view_distance(int view, float more)
{
    if (g_cameras_move) {
        CameraRecord *record = record_of(view);
        record->set_view(KEEP, KEEP, more + record->distance, KEEP, KEEP);
    }
}

// Turned
extern "C" void __stdcall turn_view(int view, float by)
{
    if (g_cameras_move) {
        KeptFloat part = by * 0.2f;
        CameraRecord *record = record_of(view);
        record->turn_speed = part;
        KeptFloat angle = part * 0.4f + record->angle;
        while (angle < 0)
            angle += TWO_PI;
        while (angle > TWO_PI)
            angle -= TWO_PI;
        record->set_view(KEEP, KEEP, KEEP, angle, KEEP);
    }
}

// Tilted
extern "C" void __stdcall tilt_view(int view, float by)
{
    if (g_cameras_move) {
        KeptFloat part = by * 0.2f;
        CameraRecord *record = record_of(view);
        record->tilt_speed = part;
        part *= 0.1f;
        if (part != 0)
            record->set_view(KEEP, KEEP, KEEP, KEEP, part + record->wanted_slope);
    }
}

// The map's matrix, of the current camera
extern "C" void make_camera_matrix()
{
    // (a statement for each step: the last bit shows what is multiplied by what first)
    double across = g_half_screen_width * g_map_side;
    g_map_to_camera.rows[3][3] = g_camera_record.inverse_far_depth;
    g_map_to_camera.rows[0][0] = (float)(g_camera_record.screen_x_factors[0] * across);
    g_map_to_camera.rows[1][0] = (float)multiplied(g_half_screen_width, g_camera_record.screen_x_factors[1],
                                                   g_map_side);
    g_map_to_camera.rows[2][0] = (float)(across * 0.0f);
    double beside = g_camera_record.offset[1] * g_camera_record.screen_x_factors[1]
        + g_camera_record.offset[0] * g_camera_record.screen_x_factors[0];
    g_map_to_camera.rows[3][0] = (float)multiplied(beside, g_half_screen_width, g_map_side);
    double ahead = g_camera_record.row_factors[1] * g_camera_record.offset[1]
        + g_camera_record.row_factors[0] * g_camera_record.offset[0];
    g_map_to_camera.rows[0][1] = (float)-(multiplied(g_camera_record.screen_y_factors[1],
                                                     g_camera_record.row_factors[0],
                                                     g_projection_scale_y) * g_map_side);
    double leaned = g_projection_scale_y * g_camera_record.screen_y_factors[1];
    g_map_to_camera.rows[1][1] = (float)-multiplied(g_camera_record.row_factors[1], leaned, g_map_side);
    g_map_to_camera.rows[2][1] = (float)-multiplied(g_projection_scale_y, g_camera_record.screen_y_factors[0], g_map_side);
    g_map_to_camera.rows[3][1] = (float)-multiplied(leaned, g_map_side, ahead);
    double deep = g_camera_record.inverse_far_depth * g_camera_record.depth_factors[1];
    g_map_to_camera.rows[0][2] = (float)-(g_camera_record.row_factors[0] * deep);
    g_map_to_camera.rows[1][2] = (float)-(deep * g_camera_record.row_factors[1]);
    g_map_to_camera.rows[2][2] = -(g_camera_record.depth_factors[0] * g_camera_record.inverse_far_depth);
    g_map_to_camera.rows[3][2] = (float)((g_camera_record.offset[2]
        - g_camera_record.depth_factors[1] * ahead) * g_camera_record.inverse_far_depth);
    g_tile_pixels = (float)multiplied(g_current_view.screen_width_share, g_camera_record.scale, g_camera_record.inverse_far_depth);
}

// --- the speakers -----------------------------------------------------------------------

extern "C" int __stdcall are_speakers_straight(int setting)
{
    if (setting == 0 && g_ear_distance > 0)
        return 1;
    return 0;
}

extern "C" void __stdcall set_speakers_straight(int setting)
{
    if (setting == 0 && g_ear_distance < 0)
        g_ear_distance = -g_ear_distance;
}

extern "C" void __stdcall set_speakers_swapped(int setting)
{
    if (setting == 0)
        g_ear_distance = -absolute(g_ear_distance);
}

// How loud a sound at a place is in each ear, 0 to 1
extern "C" void __stdcall loudness_in_ears(float x, float y, float z, float *left, float *right)
{
    float camera_x = rounded(g_camera_record.look_at[0]
        - g_camera_record.distance * g_camera_record.depth_factors[1] * g_camera_record.screen_x_factors[1]);
    float camera_y = rounded(g_camera_record.distance * g_camera_record.depth_factors[1] * g_camera_record.row_factors[1]
        + g_camera_record.look_at[1]);
    double above = g_camera_record.distance * g_camera_record.depth_factors[0] + g_camera_record.ground_height
        - z;
    double beside_x = g_ear_distance * g_camera_record.screen_x_factors[0];
    double beside_y = g_ear_distance * g_camera_record.screen_x_factors[1];
    float right_x = rounded(x - (beside_x + camera_x));
    float right_y = rounded(y - (beside_y + camera_y));
    float left_x = rounded(x - (camera_x - rounded(beside_x)));
    float left_y = rounded(y - (camera_y - rounded(beside_y)));
    float kept = rounded(above);        // the second time from memory
    *left = (float)(g_full_volume_distance
                    / sqrt(added(above * above, right_y * right_y, right_x * right_x)));
    *right = (float)(g_full_volume_distance / sqrt(added(kept * kept, left_y * left_y, left_x * left_x)));
    *left = *left < 0 ? 0 : *left > 1.0f ? 1.0f : *left;
    *right = *right < 0 ? 0 : *right > 1.0f ? 1.0f : *right;
}

// --- a view ------------------------------------------------------------------------------

void DrawnView::set_place(const RECT *place, int camera)
{
    screen_place = *place;
    unsigned left = place->left;
    unsigned top = place->top;
    unsigned right = place->right;
    unsigned bottom = place->bottom;
    if (g_projection_scale_y > 0) {
        left_float = (float)left;
        top_float = g_screen_height_float - (float)top;
        right_float = (float)right;
        bottom_float = g_screen_height_float - (float)bottom;
    } else {
        left_float = (float)left;
        top_float = (float)top;
        right_float = (float)right;
        bottom_float = (float)bottom;
    }
    height_over_width = (float)(place->bottom - place->top) / (place->right - place->left);
    room.left = room.top = room.right = room.bottom = 0;
    middle_x = (right_float + left_float) * 0.5f;
    middle_y = (bottom_float + top_float) * 0.5f;
    screen_width_share = (place->right - place->left) / g_screen_width_float;
    if (camera >= 0)
        camera_index = camera;
}

extern "C" void __stdcall place_view_called(int view, const RECT *place, int camera)
{
    if (view < g_drawn_views.count)
        g_drawn_view_list[view].set_place(place, camera);
}

extern "C" void __stdcall set_view_camera(int view, int camera)
{
    if (camera >= 0)
        g_drawn_view_list[view].camera_index = camera;
}

extern "C" void __stdcall set_view_shown(int view, int shown)
{
    g_drawn_view_list[view].is_shown = shown;
}

// A record's level, place and layer, each -1 to leave it. What it followed is
// let go of
extern "C" void __stdcall move_camera(int camera, int level, int x, int y, int layer, int at_once)
{
    if (x >= 0 || y >= 0 || layer >= 0 || level >= 0)
        clear(g_camera_records.elements[camera].followed, 0);
    CameraRecord *record = &g_camera_records.elements[camera];
    if (level >= 0)
        record->level_index = level;
    if (layer >= 0)
        record->layer = layer;
    record->height_at_once = at_once;
    record->scale = 1.7f;
    record->set_view((float)x, (float)y, KEEP, KEEP, KEEP);
}

// A view made the current one, with its camera and its level. 0 if it isn't
// shown
extern "C" int __stdcall use_view(int view)
{
    if (!g_cameras_move)
        return 0;
    if (!g_drawn_view_list[view].is_shown)
        return 0;
    g_current_view = g_drawn_view_list[view];
    g_camera_record.copy(g_camera_records.elements[g_current_view.camera_index]);
    g_view_index = view;
    g_current_level = g_levels[g_camera_record.level_index];
    return 1;
}

// Where the current camera itself is
extern "C" void __stdcall camera_place(float *x, float *y, float *z)
{
    *x = g_camera_record.look_at[0]
        - g_camera_record.distance * g_camera_record.depth_factors[1] * g_camera_record.screen_x_factors[1];
    *y = g_camera_record.distance * g_camera_record.depth_factors[1] * g_camera_record.row_factors[1]
        + g_camera_record.look_at[1];
    *z = g_camera_record.distance * g_camera_record.depth_factors[0] + g_camera_record.ground_height;
}

// What a camera follows
extern "C" void __stdcall follow_with_camera(int camera, CountedObject *object)
{
    hold(g_camera_records.elements[camera].followed, object);
}

// The camera of a view, or of the current one (-1), put somewhere at once,
extern "C" void __stdcall put_camera(float x, float y, float distance, float angle, float slope,
                                     int view)
{
    if (view == -1) {
        record_of(g_view_index)->is_on_way = 0;
        record_of(g_view_index)->set_view(x, y, distance, angle, slope);
    } else {
        record_of(view)->is_on_way = 0;
        record_of(view)->set_view(x, y, distance, angle, slope);
    }
}

// where it is,
extern "C" void __stdcall get_camera_values(float *x, float *y, float *distance, float *angle,
                                            float *slope, int view)
{
    const CameraRecord *record;
    if (view == -1)
        record = record_of(g_view_index);
    else
        record = record_of(view);
    *x = record->look_at[0];
    *y = record->look_at[1];
    *angle = record->angle;
    *slope = record->wanted_slope;
    *distance = record->distance;
}

// and sent there in so many steps
extern "C" void __stdcall send_camera(int steps, float x, float y, float distance, float angle,
                                      float slope, int up, int view)
{
    CameraRecord *record;
    if (view == -1) {
        record_of(g_view_index)->is_on_way = 1;
        record = record_of(g_view_index);
    } else {
        record_of(view)->is_on_way = 1;
        record = record_of(view);
    }
    record->send_on_way(steps, x, y, distance, angle, slope, up);
}

// The angle round of a view's camera, 256 to a turn
extern "C" int __stdcall view_angle_256(int view)
{
    if (view == g_view_index)
        return g_camera_record.angle_256;
    return record_of(view)->angle_256;
}

// A view's camera (-1: the current one's) put away,
extern "C" void __stdcall keep_camera(int view)
{
    if (view == -1)
        view = g_view_index;
    int camera = g_drawn_view_list[view].camera_index;
    g_kept_camera_records.elements[camera].copy(g_camera_records.elements[camera]);
}

// and taken back
extern "C" void __stdcall restore_camera(int view)
{
    if (view == -1)
        view = g_view_index;
    int camera = g_drawn_view_list[view].camera_index;
    g_camera_records.elements[camera].copy(g_kept_camera_records.elements[camera]);
}

// The ground's height taken at once
extern "C" void __stdcall take_ground_height_at_once(int view)
{
    if (view == -1)
        view = g_view_index;
    record_of(view)->height_at_once = 1;
}

extern "C" MapObject *g_object_under_mouse;  // the object the mouse is over

// Every object they hold let go of
extern "C" void forget_camera_objects()
{
    clear(g_object_under_mouse, 0);
    int i;
    for (i = 0; i < g_camera_records.count; i++)
        clear(g_camera_records.elements[i].followed, 0);
    for (i = 0; i < g_kept_camera_records.count; i++)
        clear(g_kept_camera_records.elements[i].followed, 0);
    clear(g_camera_record.followed, 0);
}

extern "C" void forget_object_under_mouse()
{
    clear(g_object_under_mouse, 0);
}

extern "C" int distance_follows_slope()
{
    return g_distance_follows_slope;
}

extern "C" void __stdcall set_distance_follows_slope(int set)
{
    g_distance_follows_slope = set;
}

// The map drawn upside down, or not
extern "C" void __stdcall set_map_upside_down(int up)
{
    g_map_side = -1.0f;
    if (up == 0)
        g_map_side = 1.0f;
}

// --- the arrays ---------------------------------------------------------------------------

static __forceinline void destruct_elements(CameraRecord *elements, int count)
{
    for (; count; count--, elements++)
        let_go(elements->followed);
}

void CameraRecordArray::set_size(int size, int grow, int release)
{
    resize(this, elements, size, grow, release);
}

CameraRecordArray *CameraRecordArray::deleting_destructor(unsigned flags)
{
    destruct_array(this, &vftable, elements);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" float g_mouse_screen_x;      // the mouse, on the screen
extern "C" float g_mouse_screen_y;

// The cameras' end
extern "C" void end_cameras()
{
    g_cameras_move = 0;
    g_mouse_screen_x = -10000.0f;
    g_mouse_screen_y = -10000.0f;
    g_camera_records.set_size(0, -1, 1);
    if (g_drawn_views.elements) {
        deallocate(g_drawn_views.elements);
        g_drawn_views.elements = 0;
    }
    g_drawn_views.room = 0;
    g_drawn_views.count = 0;
}

// --- the console's commands -----------------------------------------------------------------

// The current camera made to follow the first of what's selected. 0 with
// nothing selected
static __forceinline int follow(int turning)
{
    clear(record_of(g_view_index)->followed, 0);
    ObjectArray **selected = (ObjectArray **)g_interface->selected_here();
    int i = -1;
    if (List<ByDestructor>::next_live(*selected, i)) {
        CountedObject *object;
        start(object, (*selected)->elements[0]);
        hold(record_of(g_view_index)->followed, object);
        record_of(g_view_index)->turns_with_followed = turning;
        let_go(object);
        return 1;
    }
    return 0;
}

extern "C" int __stdcall follow_command()
{
    return follow(0);
}

extern "C" int __stdcall follow_alpha_command()
{
    return follow(1);
}

extern "C" int __stdcall look_at_command(const char *text)
{
    float x, y, distance, angle, slope;
    if (sscanf(text, "%f,%f,%f,%f,%f", &x, &y, &distance, &angle, &slope) != 5)
        return 0;
    record_of(g_view_index)->set_view(x, y, distance, angle, slope);
    return 1;
}

extern "C" int __stdcall delayed_look_at_command(const char *text)
{
    int steps, up;
    float x, y, distance, angle, slope;
    if (sscanf(text, "%d,%f,%f,%f,%f,%f,%d", &steps, &x, &y, &distance, &angle, &slope, &up) != 7)
        return 0;
    send_camera(steps, x, y, distance, angle, slope, up, -1);
    return 1;
}
