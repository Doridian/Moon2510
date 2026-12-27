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

extern "C" __int64 game_clock();        // the clock
extern "C" void camera_place(float *x, float *y, float *z);             // where the camera is
extern "C" int g_camera_map_x;          // where that was, in 1/256
extern "C" int g_camera_map_y;
extern "C" int g_camera_map_z;
extern "C" int g_draws_lamp_spots;      // the lamps' beams are drawn (Graph.Mesh.Spots)
extern "C" int g_view_index;            // the current view

// A smoke, which is drawn with its puffs
static inline void draw_smoke(PuffSource *smoke, Mesh *mesh)
{
    place_object(smoke, height_of(smoke));
    mesh->draw(smoke);
    for (Puff *puff = smoke->last_puff; puff; puff = puff->previous) {
        float z = puff->place.height_in_layer() * (1 / 256.0f);
        float y = puff->place.y_called() * (1 / 256.0f);
        float x = puff->place.x_called() * (1 / 256.0f);
        put_node(x, y, z);
        int direction = (puff->direction + 0x40) & 0xff;
        g_node_direction = direction;
        float cosine = g_cosines[direction], sine = g_sines[direction];
        g_node_to_map.rows[2][2] = 1.0f;
        g_node_to_map.rows[2][1] = 0.0f;
        g_node_to_map.rows[2][0] = 0.0f;
        g_node_to_map.rows[1][2] = 0.0f;
        g_node_to_map.rows[0][2] = 0.0f;
        g_node_to_map.rows[0][0] = sine;
        g_node_to_map.rows[1][0] = cosine;
        g_node_to_map.rows[0][1] = -cosine;
        g_node_to_map.rows[1][1] = sine;
        if (puff->mesh && puff->mesh->mesh_kind)
            ((TreeMesh *)puff->mesh)->draw_puff(puff);
    }
}

// Any other: how much it shakes the view
static inline int draw_object(MapObject *object, Mesh *mesh)
{
    mesh->animation_places = frames_of(object);
    place_object(object, height_of(object));
    g_texture_image_index = 0;
    mesh->draw(object);
    return ((TimedEffect *)object)->get_shaking();
}

extern "C" void draw_effects()
{
    srand((unsigned)game_clock());
    int most = 0;
    for (int i = 0; i < g_seen_first_effects.count; i++) {
        MapObject *object = g_seen_first_effects.elements[i];
        Mesh *mesh = object->mesh;
        if ((object->class_bits() & 0x80401) == 0x80401) {
            draw_smoke((PuffSource *)object, mesh);
        } else {
            int shakes = draw_object(object, mesh);
            if (most < shakes)
                most = shakes;
        }
    }

    float x, y, z;
    camera_place(&x, &y, &z);
    g_camera_map_x = (int)(x * 256.0);
    g_camera_map_y = (int)(y * 256.0);
    g_camera_map_z = (int)(z * 256.0);
    qsort(g_seen_effects.elements, g_seen_effects.count, sizeof(MapObject *), nearer_first);
    for (int j = 0; j < g_seen_effects.count; j++) {
        MapObject *object = g_seen_effects.elements[j];
        Mesh *mesh = object->mesh;
        if ((object->class_bits() & 0x80401) == 0x80401) {
            draw_smoke((PuffSource *)object, mesh);
        } else {
            int shakes = draw_object(object, mesh);
            if (most < shakes)
                most = shakes;
        }
    }
    g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].shaking = (float)most;
}

// The beams of the lamps of the objects gathered
extern "C" void draw_lamp_beams()
{
    if (!g_draws_lamp_spots)
        return;
    for (int i = 0; i < g_seen_objects.count; i++) {
        MapObject *object = g_seen_objects.elements[i];
        place_object(object, height_of(object));
        Mesh *mesh = object->mesh;
        mesh->animation_places = frames_of(object);
        mesh->draw_spot_beams(object);
    }
}

// Their array let go of: it holds nothing of the objects'
DrawnObjectArray *DrawnObjectArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}
