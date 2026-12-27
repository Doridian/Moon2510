#version 450
// A pixel of the water (port/render/water.cpp): the ground shows through by how deep it is,
// waves by their slopes, and in them the sky and the sun

layout(set = 0, binding = 0) uniform texture2D waves;   // waves.h's
layout(set = 1, binding = 0) uniform sampler sampling;
layout(set = 2, binding = 0) uniform Common {
    vec4 to_screen;
    vec4 fog_colour;
    // device.h's WaterLook
    vec4 camera;                        // its place on the map, in tiles; how far the waves' round is, 0 to 1
    vec4 across, up, ahead;             // what a pixel looks along
    vec4 sun, sun_colour;               // its colour's alpha: how much of a glint there is
    vec4 sky_above, sky_beside;
    vec4 own_colour;                    // the game's picture of it, and how much of it that covers
    vec4 level_light;                   // the hour's on it, without lamps
};

layout(location = 0) in vec4 light;     // on the water; its alpha is the fog of war's brightness
layout(location = 1) in vec2 water;     // how deep it is here, and how high, in tiles
layout(location = 2) in float not_fog;

layout(location = 0) out vec4 drawn;

const float PIXEL_MIDDLE = 63.0 / 128.0;        // renderer.cpp's

// The waves' picture laid on the map: turned (a cosine and a sine), so many tiles large, and moved by so
// many of itself in a round. Its slopes on the map, its height and its foam
vec4 waves_at(vec2 place, vec2 turn, float tiles, vec2 moves)
{
    vec2 turned = vec2(dot(place, turn), dot(place, vec2(-turn.y, turn.x)));
    vec4 found = texture(sampler2D(waves, sampling), turned / tiles + moves * camera.w) * 2.0 - 1.0;
    return vec4(found.x * turn - found.y * vec2(turn.y, -turn.x), found.zw);
}

// To the 8th and to the 32nd power
float to_8(float x) { x *= x; x *= x; return x * x; }
float to_32(float x) { x = to_8(x); x *= x; return x * x; }

// One over the other: a colour and how much it covers
vec4 lay(vec4 over, vec4 under)
{
    float covers = over.a + under.a * (1.0 - over.a);
    return vec4((over.rgb * over.a + under.rgb * under.a * (1.0 - over.a)) / max(covers, 0.0001), covers);
}

void main()
{
    // Where on the map it is: not from the corners, between which it'd not be right in perspective
    vec2 at = gl_FragCoord.xy - PIXEL_MIDDLE;
    vec3 ray = across.xyz * at.x + up.xyz * at.y + ahead.xyz;
    vec2 place = camera.xy + ray.xy * ((water.y - camera.z) / min(ray.z, -0.0001));
    vec3 to_us = -normalize(ray);

    // All three go about 45 tiles in a round, each another way: together they'd look like a current
    vec4 wide = waves_at(place, vec2(0.921, 0.390), 11.0, vec2(4.0, 1.0));
    vec4 small = waves_at(place, vec2(0.454, -0.891), 5.9, vec2(-3.0, -7.0));
    vec4 tiny = waves_at(place, vec2(-0.707, 0.707), 3.1, vec2(-12.0, 8.0));
    float deep = water.x + 0.012 * wide.z;
    float shore = smoothstep(0.0, 0.3, deep);
    vec2 slope = (wide.xy * 0.24 + small.xy * 0.26 + tiny.xy * 0.22) * mix(0.35, 1.0, shore);
    vec3 normal = normalize(vec3(-slope, 1.0));

    vec3 lamps = max(light.rgb - level_light.rgb * light.a, 0.0);

    // The water itself: at the shore there's nothing of it. Shallow it's lighter and greener, deep darker and bluer
    float covers = own_colour.a * 0.92 * (0.22 * smoothstep(0.0, 0.05, deep) + 0.78 * (1.0 - exp(-4.0 * max(deep, 0.0))));
    vec3 tint = mix(vec3(1.15, 1.45, 1.35), vec3(0.72, 0.90, 1.18), smoothstep(0.05, 1.3, deep));
    vec3 own = own_colour.rgb * tint * (1.0 + 1.3 * dot(slope, vec2(0.6, 0.8)));
    vec4 seen = vec4(own * light.rgb, covers);

    // The sky, the more the flatter one looks
    float facing = clamp(dot(normal, to_us), 0.0, 1.0);
    float upwards = clamp(2.0 * facing * normal.z - to_us.z, 0.0, 1.0);         // of where it's mirrored from
    float mirrors = min(0.05 + 0.85 * (1.0 - facing) * (1.0 - facing), 0.4) * shore;    // (what's under water is to be seen)
    seen = lay(vec4(mix(sky_beside.rgb, sky_above.rgb, upwards) * light.a, mirrors), seen);

    // The sun or the moon, wide and faint, and small and brighter; and lamps, as if from above:
    // what they add to the hour's light
    float wide_glint = to_32(max(dot(normalize(sun.xyz + to_us), normal), 0.0));
    float glint = (0.07 * wide_glint + 0.35 * to_8(wide_glint)) * sun_colour.a * shore;
    seen = lay(vec4(sun_colour.rgb * light.a, glint), seen);
    float brightest_lamp = max(max(lamps.r, lamps.g), max(lamps.b, 0.001));
    float from_lamps = 0.35 * to_8(to_32(max(dot(normalize(vec3(0.0, 0.0, 1.0) + to_us), normal), 0.0))) * shore;
    seen = lay(vec4(lamps / brightest_lamp, from_lamps * min(brightest_lamp, 1.0)), seen);

    // Foam: a thin line that comes and goes along the shore
    float broken = 0.5 + 0.5 * small.w + 0.35 * tiny.w;
    float reaches = 0.07 + 0.035 * sin(6.2831853 * (camera.w * 30.0 + 0.5 * wide.w + place.x * 0.03));
    float foam = smoothstep(0.0, 0.015, deep) * (1.0 - smoothstep(0.35 * reaches, reaches, deep)) * smoothstep(0.25, 0.8, broken);
    float line = smoothstep(0.0, 0.012, deep) * (1.0 - smoothstep(0.012, 0.05, deep));
    seen = lay(vec4(light.rgb * 0.92, max(foam * 0.42, line * 0.14)), seen);

    drawn = vec4(mix(fog_colour.rgb, seen.rgb, clamp(not_fog, 0.0, 1.0)), seen.a);
}
