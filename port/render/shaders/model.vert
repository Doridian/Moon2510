#version 450
// A corner of a model: put on the screen and lit as src/meshproject.cpp does it
// (project_node_near_lights). device.h's ModelScene, ModelPlace and ModelCell

layout(location = 0) in vec3 place;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 in_texture;

layout(set = 2, binding = 0) uniform Common {
    vec4 to_screen;                     // scale, offset
    vec4 fog_colour;
};

struct Scene {
    float tile_pixels, middle_x, middle_y;
    float light_share;
    float depth_scale, depth_offset;
    float unlit_brightness;
    uint first_cell;
    vec4 sun, sun_in_water, ambient_in_water;
    int first_column, first_row, cells_in_row, cell_count;
};

struct Place {
    vec4 across, up, away;
    vec4 map_x, map_y;
    vec4 sun_direction;                 // and the water above it
    vec4 ambient;                       // and how far the texture has moved
    uint scene;
    uint is_unlit, is_fogged;
    float away_rest;
};

struct Cell {
    float red, green, blue;
    float brightness;
    int alike_sides;
    float fog;
    float distance;
};

layout(std430, set = 3, binding = 0) readonly buffer Scenes { Scene scenes[]; };
layout(std430, set = 3, binding = 1) readonly buffer Places { Place places[]; };
layout(std430, set = 3, binding = 2) readonly buffer Cells { Cell cells[]; };

layout(location = 0) out vec4 out_colour;
layout(location = 1) out vec2 out_in_texture;
layout(location = 2) out float out_not_fog;

Scene scene;

// A cell's light and brightness; those over the end are the last
Cell cell_at(int at) { return cells[scene.first_cell + uint(clamp(at, 0, scene.cell_count - 1))]; }
vec4 light_of(Cell cell) { return vec4(cell.red, cell.green, cell.blue, cell.brightness); }

// (dot's own order of adding up is the card's affair)
float dot3(vec3 a, vec3 b)
{
    precise float sum = a.x * b.x + a.y * b.y + a.z * b.z;
    return sum;
}

void main()
{
    Place model = places[gl_InstanceIndex];
    scene = scenes[model.scene];
    vec4 from = vec4(place, 1.0);

    // On the picture: the depth isn't divided by itself, and textures aren't corrected
    // for perspective, as everything else is drawn
    // Nodes lie in one another's faces, lamps for one, and which is seen goes by the depth's
    // last bits: so the small numbers are added up first and the large one last, which rounds
    // once, as the processor's more exact way does
    precise vec3 near = vec3(dot3(model.across.xyz, place), dot3(model.up.xyz, place),
                             dot3(model.away.xyz, place) + model.away_rest);
    precise vec3 seen = near + vec3(model.across.w, model.up.w, model.away.w);
    float away = seen.z;
    float scale = scene.tile_pixels / away;
    vec2 pixel = seen.xy * scale + vec2(scene.middle_x, scene.middle_y);
    precise vec2 scaled = pixel * to_screen.xy;
    precise vec2 moved = scaled + to_screen.zw;
    precise float depth = away * scene.depth_scale + scene.depth_offset;
    gl_Position = vec4(moved, depth, 1.0);

    // The map's lights, brightness and fog, between the middles of the four cells about it
    vec2 on_map = vec2(dot(model.map_x, from), dot(model.map_y, from));
    vec2 cell = roundEven(on_map - 0.5);
    int column = clamp(int(cell.x) - scene.first_column, 0, scene.cells_in_row - 1);
    int row = clamp(int(cell.y) - scene.first_row, 0, scene.cell_count / scene.cells_in_row - 1);
    int at = row * scene.cells_in_row + column;
    Cell here = cell_at(at);
    vec2 part = on_map - cell;
    if ((here.alike_sides & 1) != 0)
        part.x = 0.0;
    if ((here.alike_sides & 2) != 0)
        part.y = 0.0;
    Cell beside = cell_at(at + 1), below = cell_at(at + scene.cells_in_row),
         across = cell_at(at + scene.cells_in_row + 1);
    vec4 look = mix(mix(light_of(here), light_of(beside), part.x), mix(light_of(below), light_of(across), part.x),
                    part.y);
    float fog = mix(mix(here.fog, beside.fog, part.x), mix(below.fog, across.fog, part.x), part.y);

    // The sun's light and the one everywhere, which change under the water
    float deep = max(model.sun_direction.w - place.z, 0.0);
    vec3 lit;
    if (model.is_unlit != 0u) {
        lit = vec3(max(1.0 - deep, 0.0) * scene.unlit_brightness);
    } else {
        float sun = max(dot(normal, model.sun_direction.xyz), 0.0);
        lit = mix(scene.sun.rgb, scene.sun_in_water.rgb, deep) * sun
            + mix(model.ambient.rgb, scene.ambient_in_water.rgb, deep) + look.rgb * scene.light_share;
        lit = clamp(lit, 0.0, 1.0);
    }
    out_colour = vec4(clamp(lit * look.a, 0.0, 1.0), 1.0);
    out_in_texture = vec2(in_texture.x + model.ambient.w, in_texture.y);
    out_not_fog = model.is_fogged != 0u ? fog / 255.0 : 1.0;
}
