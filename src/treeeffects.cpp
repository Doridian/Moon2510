// A tree's own functions in a mesh's slots: drawn for an effect, by which it
// is, with its children; and its light on the ground.
#include <windows.h>
#include <stdlib.h>
#include "mesh.h"
#include "objects.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"
#include "port.h"
#include "treepicture.h"

extern "C" int g_takes_no_images;       // 1: no image is taken for what's drawn

// What a colour is as the backend has them, with an alpha of 1
static inline void take_color(Colour &color, const float *from)
{
    color.parts[0] = from[0];
    color.parts[1] = from[1];
    color.parts[2] = from[2];
    color.parts[3] = g_colour_scale;
}

static inline bool is_timed(const MapObject *object)
{
    return (((MapObject *)object)->class_bits() & 0x401) == 0x401;
}

// Whether an object has what a tree is drawn by: how far through its ticks it is. One whose
// pictures go by the world's needs the object's direction at most
static inline bool can_draw(const TreeMesh *tree, const MapObject *object)
{
    if (object && is_timed(object) && ((const TimedEffect *)object)->all_ticks > 0)
        return true;
    switch (tree->effect) {
    case 6:
    case 7:
    case 10:
    case 11:
    case 12:
        return false;
    case 2:
    case 4:
        if (!object)
            return false;
    }
    return tree->ticks_per_frame && !tree->alpha_by_ticks;
}

// An effect that's over before it began is nothing
static inline int is_over(const MapObject *object)
{
    return is_timed(object)
        && ((const TimedEffect *)object)->ticks_left > ((const TimedEffect *)object)->all_ticks;
}

unsigned TreeMesh::draw_effect(MapObject *object)
{
    if (object && is_over(object) || !can_draw(this, object))
        return 0;
    const TimedEffect *effect = (const TimedEffect *)object;
    switch (this->effect) {
    case 1:
        draw_explosion(effect);
        break;
    case 2:
        draw_track(effect);
        break;
    case 3:
        draw_scaleable_object(effect);
        break;
    case 4:
        draw_mapped_explosion(effect);
        break;
    case 5:
        draw_flat_explosion(effect);
        break;
    case 6:
        draw_laser(effect);
        break;
    case 7:
        draw_laser_wall(effect);
        break;
    case 10: {
        // A sphere in one colour, its picture by how far through it is
        float alpha = -1.0f;
        if (!mesh) {
            Mesh *sphere = load_mesh("NEXSPHERE");
            if (mesh)
                mesh->release_reference();
            mesh = sphere;
        }
        if (!mesh || mesh->mesh_kind)
            break;
        int image = (effect->all_ticks - effect->ticks_left) * 16 / effect->all_ticks;
        if (image > 15)
            image = 15;
        g_texture_image_index = image;
        texture->use(image, 0x1000);
        Colour color;
        take_color(color, colour);
        color.parts[0] *= g_colour_scale;
        color.parts[1] *= g_colour_scale;
        color.parts[2] *= g_colour_scale;
        color.parts[3] = g_colour_scale;
        g_set_texture_repeat(0);
        g_write_depth(0);
        if (additive) {
            g_blend_adding();
            alpha = 255.0f;
        }
        g_takes_no_images = 1;
        g_project_one_colour(&((GeometryMesh *)mesh)->first_node, &color, alpha);
        g_draw_faces(texture, &((GeometryMesh *)mesh)->first_node.faces, 1);
        if (additive)
            g_blend_off();
        g_write_depth(1);
        g_set_texture_repeat(1);
        g_takes_no_images = 0;
        break;
    }
    case 11:
        draw_electrical_cannon(effect);
        break;
    case 12:
        draw_lightning(effect);
        break;
    case 13:
        draw_smoke(effect);
        break;
    }

    // Its children, each on its way between two places
    int count = children.count;
    if (!count)
        return 0;
    float done;
    if (ticks_per_frame) {
        done = (float)(int)(g_world_tick / ticks_per_frame % (unsigned)frame_count) / frame_count;
    } else {
        int ticks = effect->all_ticks - effect->ticks_left;
        if (ticks == 0)
            ticks = 1;
        done = (float)((double)ticks / effect->all_ticks);
    }
    float rest = 1.0f - done;
    for (int i = 0; i < count; i++) {
        push_matrix();
        TreeMesh *child = children.elements[i];
        double z = child->position2[2] * done + child->position[2] * rest;
        double y = child->position2[1] * done + child->position[1] * rest;
        double x = child->position2[0] * done + child->position[0] * rest;
        g_node_to_map.rows[3][0] = (float)added(z * g_node_to_map.rows[2][0], y * g_node_to_map.rows[1][0],
                                                x * g_node_to_map.rows[0][0], g_node_to_map.rows[3][0]);
        g_node_to_map.rows[3][1] = (float)added(z * g_node_to_map.rows[2][1], y * g_node_to_map.rows[1][1],
                                                x * g_node_to_map.rows[0][1], g_node_to_map.rows[3][1]);
        g_node_to_map.rows[3][2] = (float)added(z * g_node_to_map.rows[2][2], y * g_node_to_map.rows[1][2],
                                                x * g_node_to_map.rows[0][2], g_node_to_map.rows[3][2]);
        ((Mesh *)child)->draw(object);
        pop_matrix();
    }
    return 0;
}

// By the kind of its light: 1 all the time, up and down again, the same with
// a while between, or by chance
KeptFloat TreeMesh::light_now(const TimedEffect *effect)
{
    if (light_type == 1) {
        int whole = effect->all_ticks;
        int least = whole - effect->ticks_left;
        if (effect->ticks_left < least)
            least = effect->ticks_left;
        least *= 2;
        if (least > whole)
            least = whole;
        return (float)least / whole;
    }
    if (light_type == 2) {
        int whole = effect->all_ticks;
        int least = whole - effect->ticks_left;
        if (effect->ticks_left < least)
            least = effect->ticks_left;
        least *= 3;
        if (least > whole)
            least = whole;
        return (float)least / whole;
    }
    if (light_type == 3)
        return rand() % 4000 * 0.0001f + 0.8f;
    return 1.0f;
}

void TreeMesh::add_light(const MapObject *object)
{
    if (is_over(object) || !is_timed(object) || ((const TimedEffect *)object)->all_ticks <= 0)
        return;
    switch (effect) {
    case 1:
    case 3:
    case 4:
    case 5: {
        double bright = light_now((const TimedEffect *)object);
        add_light_from_height(object->position.x, object->position.y,
                              (object->position.z & 0x1fff) + 0x100, (float)(light[0] * bright),
                              (float)(light[1] * bright), (float)(light[2] * bright));
        break;
    }
    case 6:
    case 12: {
        float bright = light_now((const TimedEffect *)object);
        Position end(0, 0, 0);
        ((TimedEffect *)object)->get_far_end(&end);
        add_light_line(object->position.x, object->position.y, end.x, end.y,
                       light[0] * bright, light[1] * bright, light[2] * bright);
        break;
    }
    case 7: {
        Position end(0, 0, 0);
        ((TimedEffect *)object)->get_far_end(&end);
        add_light_line(object->position.x, object->position.y, end.x, end.y,
                       light[0], light[1], light[2]);
        break;
    }
    }
    for (int i = 0; i < children.count; i++)
        ((Mesh *)children.elements[i])->add_omni_lights(object);
}
