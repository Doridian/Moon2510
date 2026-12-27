// The drawing's test: `make render-check` builds it and runs it, on the graphics
// card or with Mesa's Vulkan in software (tools/render_check.py). It draws
// triangles, textures and a model made up here through device.h, reads the
// picture back and looks at pixels of it, and at the window. It needs nothing of
// the game's, so renderer.cpp isn't in it: the recorded games try that.
#include <functional>
#include <initializer_list>
#include <memory>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../../platform/clock.h"
#include "../../platform/system.h"
#include "../../platform/window.h"
#include "../device.h"

using namespace render;

namespace {

int failures;

struct Colour {
    float red, green, blue;
};

void look_at(int line, const char *where, uint32_t got, Colour wanted, int near)
{
    const float parts[] = {wanted.red, wanted.green, wanted.blue};
    bool good = true;
    for (int i = 0; i < 3; i++) {
        float off = (float)(got >> i * 8 & 0xff) - parts[i];
        good = good && off <= (float)near && off >= (float)-near;
    }
    if (good)
        return;
    printf("render:%d: %s is %u %u %u, not %.0f %.0f %.0f\n", line, where, got & 0xff, got >> 8 & 0xff,
           got >> 16 & 0xff, parts[0], parts[1], parts[2]);
    failures++;
}

void check(int line, bool good, const char *what)
{
    if (good)
        return;
    printf("render:%d: %s\n", line, what);
    failures++;
}
#define CHECK(what) check(__LINE__, what, #what)

// Cards and software may round the last digit another way
const int NEAR = 2;

const Look PLAIN = {Blend::None, false, false, false, false};
const Look BY_DEPTH = {Blend::None, true, true, false, false};
const Colour BLACK = {0, 0, 0}, WHITE = {255, 255, 255}, RED = {255, 0, 0}, GREEN = {0, 255, 0}, BLUE = {0, 0, 255};
const uint32_t RED_PIXEL = 0xff0000ff, GREEN_PIXEL = 0xff00ff00, BLUE_PIXEL = 0xffff0000, WHITE_PIXEL = 0xffffffff;

struct Box {
    float left, bottom, right, top;
};

// What's drawn in one pass, on a picture whose pixels are counted from its lower left corner
class Drawing {
public:
    explicit Drawing(Size size) : size(size) {}

    // Two triangles of one colour, its parts to 255 and the alpha to 1. The texture's part: u and v of
    // the lower left corner and of the upper right one
    void box(const Look &look, Box at, float depth, Colour colour, float alpha = 1, uint32_t texture = 0,
             Box part = {0, 0, 1, 1})
    {
        const float corners[6][4] = {{at.left, at.bottom, part.left, part.bottom},  {at.left, at.top, part.left, part.top},
                                     {at.right, at.top, part.right, part.top},      {at.left, at.bottom, part.left, part.bottom},
                                     {at.right, at.top, part.right, part.top},      {at.right, at.bottom, part.right, part.bottom}};
        begin(look, texture, 6);
        for (const float *one : corners)
            vertices.push_back({{one[0], one[1], depth},
                                {colour.red / 255, colour.green / 255, colour.blue / 255, alpha},
                                {one[2], one[3]},
                                not_fog});
    }

    void model(const Look &look, uint32_t model, uint32_t first, uint32_t count, uint32_t texture = 0)
    {
        draws.push_back({look, texture, {fog.red / 255, fog.green / 255, fog.blue / 255}, first, count, model,
                         Part::Rest});
    }

    void begin(const Look &look, uint32_t texture, uint32_t count)
    {
        draws.push_back({look, texture, {fog.red / 255, fog.green / 255, fog.blue / 255}, (uint32_t)vertices.size(),
                         count, 0, Part::Rest});
    }

    Pass pass(const float *clear_colour, bool clears_depth) const
    {
        Pass made = {};
        made.clear_colour = clear_colour;
        made.clears_depth = clears_depth;
        made.scale[0] = 2.0f / (float)size.width;
        made.scale[1] = 2.0f / (float)size.height;
        made.offset[0] = made.offset[1] = -1;
        made.vertices = vertices.data();
        made.vertex_count = (uint32_t)vertices.size();
        made.draws = draws.data();
        made.draw_count = (uint32_t)draws.size();
        made.scenes = scenes.data();
        made.scene_count = (uint32_t)scenes.size();
        made.places = places.data();
        made.place_count = (uint32_t)places.size();
        made.cells = cells.data();
        made.cell_count = (uint32_t)cells.size();
        made.shapes = shapes.data();
        made.shape_views = shape_views.data();
        made.shape_view_count = (uint32_t)shape_views.size();
        made.waters = waters.data();
        made.water_count = (uint32_t)waters.size();
        return made;
    }

    // The picture made black and this drawn on it
    void draw_anew(Device *device) const
    {
        static const float black[4] = {0, 0, 0, 1};
        CHECK(device->draw(pass(black, true)));
    }

    Colour fog = BLACK;
    float not_fog = 255;
    std::vector<Vertex> vertices;
    std::vector<Draw> draws;
    std::vector<ModelScene> scenes;
    std::vector<ModelPlace> places;
    std::vector<ModelCell> cells;
    std::vector<Shape> shapes;
    std::vector<ShapeView> shape_views;
    std::vector<WaterLook> waters;

private:
    Size size;
};

// The picture as it's read back, its pixels counted from the lower left corner as they're drawn
class Picture {
public:
    Picture(Device *device, Size size) : size(size), pixels((size_t)size.width * (size_t)size.height)
    {
        CHECK(device->read(0, 0, size, pixels.data()));
    }
    uint32_t at(int x, int y) const { return pixels[(size_t)(size.height - 1 - y) * (size_t)size.width + (size_t)x]; }

private:
    Size size;
    std::vector<uint32_t> pixels;
};
#define LOOK(picture, x, y, ...) look_at(__LINE__, #x ", " #y, (picture).at(x, y), __VA_ARGS__, NEAR)

const Size SIZE = {64, 48};

// --- each thing that's tried --------------------------------------------------------------

void test_colours(Device *device)
{
    const float clear[4] = {0.2f, 0.4f, 0.6f, 1};
    CHECK(device->draw(Drawing(SIZE).pass(clear, true)));
    LOOK(Picture(device, SIZE), 0, 0, {51, 102, 153});
    LOOK(Picture(device, SIZE), 63, 47, {51, 102, 153});

    Drawing drawing(SIZE);
    drawing.box(PLAIN, {0, 0, 8, 8}, 0.5f, {255, 128, 0});
    drawing.box(PLAIN, {56, 40, 64, 48}, 0.5f, {600, -40, 51});     // held to what there is
    // One triangle, from black at the left to white at the right
    drawing.begin(PLAIN, 0, 3);
    drawing.vertices.push_back({{16, 0, 0.5f}, {0, 0, 0, 1}, {0, 0}, 255});
    drawing.vertices.push_back({{16, 32, 0.5f}, {0, 0, 0, 1}, {0, 0}, 255});
    drawing.vertices.push_back({{48, 0, 0.5f}, {1, 1, 1, 1}, {0, 0}, 255});
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    LOOK(picture, 0, 0, {255, 128, 0});
    LOOK(picture, 7, 7, {255, 128, 0});
    LOOK(picture, 8, 8, BLACK);
    LOOK(picture, 56, 40, {255, 0, 51});
    LOOK(picture, 55, 40, BLACK);
    LOOK(picture, 24, 4, {67.7f, 67.7f, 67.7f});
    LOOK(picture, 40, 4, {195.2f, 195.2f, 195.2f});
    LOOK(picture, 40, 12, BLACK);                                   // beyond its long side

    // A part of the picture, its top line first
    uint32_t part[4] = {};
    CHECK(device->read(55, 7, {2, 2}, part));
    look_at(__LINE__, "the part's upper right pixel", part[1], {255, 0, 51}, NEAR);
    look_at(__LINE__, "the part's upper left pixel", part[0], BLACK, NEAR);
    look_at(__LINE__, "the part's lower right pixel", part[3], BLACK, NEAR);
    CHECK(device->read(63, 47, {2, 2}, part) && !part[0] && !part[3]);     // not on the picture
}

void test_textures(Device *device)
{
    const uint32_t two[] = {RED_PIXEL, GREEN_PIXEL, BLUE_PIXEL, WHITE_PIXEL};
    uint32_t texture = device->make_texture({2, 2}, 1, two);
    CHECK(texture);
    Look smooth = PLAIN, repeats = PLAIN;
    smooth.smooth = true;
    repeats.repeats = true;
    Drawing drawing(SIZE);
    drawing.box(PLAIN, {0, 0, 16, 16}, 0.5f, WHITE, 1, texture);
    drawing.box(PLAIN, {16, 0, 32, 16}, 0.5f, {128, 128, 128}, 1, texture);
    drawing.box(smooth, {32, 0, 48, 16}, 0.5f, WHITE, 1, texture);
    drawing.box(PLAIN, {0, 16, 16, 32}, 0.5f, WHITE, 1, texture, {0, 0, 2, 2});
    drawing.box(repeats, {16, 16, 32, 32}, 0.5f, WHITE, 1, texture, {0, 0, 2, 2});
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    LOOK(picture, 1, 1, RED);
    LOOK(picture, 14, 1, GREEN);
    LOOK(picture, 1, 14, BLUE);
    LOOK(picture, 14, 14, WHITE);
    LOOK(picture, 17, 1, {128, 0, 0});
    LOOK(picture, 33, 1, RED);                      // smooth, but no pixel beside this one
    LOOK(picture, 39, 1, {143.4f, 111.6f, 0});      // between two
    LOOK(picture, 1, 17, RED);
    LOOK(picture, 14, 17, GREEN);                   // the edge goes on
    LOOK(picture, 6, 17, GREEN);
    LOOK(picture, 25, 17, RED);                     // it begins again
    LOOK(picture, 30, 30, WHITE);
    device->let_go_texture(texture);
}

void test_levels(Device *device)
{
    // 16 by 16 red, 8 by 8 green, 4 by 4 blue, 2 by 2 white
    std::vector<uint32_t> pixels(256, RED_PIXEL);
    pixels.insert(pixels.end(), 64, GREEN_PIXEL);
    pixels.insert(pixels.end(), 16, BLUE_PIXEL);
    pixels.insert(pixels.end(), 4, WHITE_PIXEL);
    uint32_t texture = device->make_texture({16, 16}, 4, pixels.data());
    CHECK(texture);
    Drawing drawing(SIZE);
    drawing.box(PLAIN, {0, 0, 32, 32}, 0.5f, WHITE, 1, texture);
    drawing.box(PLAIN, {32, 0, 48, 16}, 0.5f, WHITE, 1, texture);
    drawing.box(PLAIN, {48, 0, 56, 8}, 0.5f, WHITE, 1, texture);
    drawing.box(PLAIN, {56, 0, 60, 4}, 0.5f, WHITE, 1, texture);
    drawing.box(PLAIN, {60, 0, 62, 2}, 0.5f, WHITE, 1, texture);
    drawing.box(PLAIN, {62, 0, 63, 1}, 0.5f, WHITE, 1, texture);        // smaller than its last level
    drawing.box(PLAIN, {32, 16, 44, 28}, 0.5f, WHITE, 1, texture);      // between the first two
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    LOOK(picture, 16, 16, RED);
    LOOK(picture, 40, 8, RED);
    LOOK(picture, 52, 4, GREEN);
    LOOK(picture, 58, 2, BLUE);
    LOOK(picture, 61, 1, WHITE);
    LOOK(picture, 62, 0, WHITE);
    // The logarithm of 16 / 12 is 0.415: how exactly it's found is the card's affair
    look_at(__LINE__, "between two levels", picture.at(38, 22), {149, 106, 0}, 16);
    device->let_go_texture(texture);
}

void test_blending(Device *device)
{
    const uint32_t half_clear[] = {0x80ffffff};
    uint32_t texture = device->make_texture({1, 1}, 1, half_clear);
    Look alpha = PLAIN, add = PLAIN;
    alpha.blend = Blend::Alpha;
    add.blend = Blend::Add;
    Drawing drawing(SIZE);
    drawing.box(PLAIN, {0, 0, 64, 48}, 0.5f, {100, 150, 200});
    drawing.box(alpha, {0, 0, 8, 8}, 0.5f, {200, 50, 0}, 0.25f);
    drawing.box(add, {8, 0, 16, 8}, 0.5f, {50, 20, 100}, 0.25f);        // whatever its alpha
    drawing.box(PLAIN, {16, 0, 24, 8}, 0.5f, {200, 50, 0}, 0.25f);
    drawing.box(alpha, {24, 0, 32, 8}, 0.5f, WHITE, 0.5f, texture);     // the texture's by the corners'
    drawing.box(alpha, {32, 0, 40, 8}, 0.5f, WHITE, 0);
    // In their order: the other way round it would be another colour
    drawing.box(alpha, {40, 0, 48, 8}, 0.5f, RED, 0.5f);
    drawing.box(alpha, {40, 0, 48, 8}, 0.5f, BLUE, 0.5f);
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    LOOK(picture, 60, 40, {100, 150, 200});
    LOOK(picture, 4, 4, {125, 125, 150});
    LOOK(picture, 12, 4, {150, 170, 255});
    LOOK(picture, 20, 4, {200, 50, 0});
    LOOK(picture, 28, 4, {138.9f, 176.4f, 213.8f});
    LOOK(picture, 36, 4, {100, 150, 200});
    LOOK(picture, 44, 4, {88.8f, 37.5f, 177.5f});
    device->let_go_texture(texture);
}

void test_fog(Device *device)
{
    Look alpha = PLAIN;
    alpha.blend = Blend::Alpha;
    Drawing drawing(SIZE);
    drawing.fog = {100, 0, 200};
    drawing.box(PLAIN, {0, 0, 8, 8}, 0.5f, {200, 100, 0});
    drawing.not_fog = 127.5f;
    drawing.box(PLAIN, {8, 0, 16, 8}, 0.5f, {200, 100, 0});
    drawing.not_fog = 0;
    drawing.box(PLAIN, {16, 0, 24, 8}, 0.5f, {200, 100, 0});
    drawing.fog = {0, 255, 0};                      // another in the same pass
    drawing.box(PLAIN, {24, 0, 32, 8}, 0.5f, {200, 100, 0});
    drawing.box(alpha, {32, 0, 40, 8}, 0.5f, {200, 100, 0}, 0.5f);      // the fog is as clear as what's in it
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    LOOK(picture, 4, 4, {200, 100, 0});
    LOOK(picture, 12, 4, {150, 50, 100});
    LOOK(picture, 20, 4, {100, 0, 200});
    LOOK(picture, 28, 4, GREEN);
    LOOK(picture, 36, 4, {0, 127.5f, 0});
}

void test_depth(Device *device)
{
    Look unwritten = BY_DEPTH, untested = BY_DEPTH;
    unwritten.writes_depth = false;
    untested.tests_depth = false;
    Drawing drawing(SIZE);
    drawing.box(BY_DEPTH, {0, 0, 32, 8}, 0.5f, RED);
    drawing.box(BY_DEPTH, {0, 0, 8, 8}, 0.6f, GREEN);           // behind it
    drawing.box(BY_DEPTH, {8, 0, 16, 8}, 0.4f, GREEN);          // before it
    drawing.box(BY_DEPTH, {16, 0, 24, 8}, 0.5f, GREEN);         // as far
    drawing.box(untested, {24, 0, 32, 8}, 0.6f, GREEN);         // over it all the same, and further now
    drawing.box(BY_DEPTH, {24, 0, 28, 8}, 0.55f, BLUE);
    drawing.box(unwritten, {32, 0, 40, 8}, 0.2f, RED);          // leaves no depth
    drawing.box(BY_DEPTH, {32, 0, 40, 8}, 0.9f, GREEN);
    drawing.draw_anew(device);
    Picture first(device, SIZE);
    LOOK(first, 4, 4, RED);
    LOOK(first, 12, 4, GREEN);
    LOOK(first, 20, 4, GREEN);
    LOOK(first, 30, 4, GREEN);
    LOOK(first, 26, 4, BLUE);
    LOOK(first, 36, 4, GREEN);

    // The next pass goes on with the picture and its depth
    Drawing more(SIZE);
    more.box(BY_DEPTH, {0, 0, 16, 4}, 0.45f, WHITE);
    CHECK(device->draw(more.pass(nullptr, false)));
    Picture second(device, SIZE);
    LOOK(second, 4, 2, WHITE);
    LOOK(second, 12, 2, GREEN);
    LOOK(second, 4, 6, RED);
    // Or with the picture alone
    CHECK(device->draw(more.pass(nullptr, true)));
    Picture third(device, SIZE);
    LOOK(third, 12, 2, WHITE);
    LOOK(third, 12, 6, GREEN);
}

// Textures come and go while the card still draws with others
void test_letting_go(Device *device)
{
    std::vector<uint32_t> pixels((size_t)256 * 256);
    for (int round = 0; round < 40; round++) {
        uint32_t red = (uint32_t)round * 6;
        pixels.assign(pixels.size(), 0xff000000 | red);
        uint32_t texture = device->make_texture({256, 256}, 1, pixels.data());
        CHECK(texture);
        device->let_go_texture(texture);            // the next pass still draws with it
        Drawing drawing(SIZE);
        drawing.box(PLAIN, {0, 0, 64, 48}, 0.5f, WHITE, 1, texture);
        drawing.draw_anew(device);
        if (round % 13 == 0)
            LOOK(Picture(device, SIZE), 30, 30, {(float)red, 0, 0});
        if (round == 20)
            device->free_textures();
    }
    device->wait();
}

// One square of two triangles, one tile wide, seen from straight above
void test_models(Device *device)
{
    const ModelCorner corners[] = {{{-0.5f, -0.5f, 0}, {0, 0, 1}, {0.25f, 0.5f}},
                                   {{-0.5f, 0.5f, 0}, {0, 0, 1}, {0.25f, 0.5f}},
                                   {{0.5f, 0.5f, 0}, {0, 0, 1}, {0.25f, 0.5f}},
                                   {{0.5f, -0.5f, 0}, {0, 0, 1}, {0.25f, 0.5f}}};
    const uint32_t facing[] = {0, 1, 2, 0, 2, 3}, away[] = {0, 2, 1, 0, 3, 2};
    uint32_t seen = device->make_model(corners, 4, facing, 6), unseen = device->make_model(corners, 4, away, 6);
    CHECK(seen && unseen && seen != unseen);
    const uint32_t two[] = {WHITE_PIXEL, GREEN_PIXEL};
    uint32_t texture = device->make_texture({2, 1}, 1, two);

    Drawing drawing(SIZE);
    ModelScene scene = {};
    scene.tile_pixels = 8;                          // at the depth of 0.5 a tile is 16 pixels
    scene.light_share = 0.5f;
    scene.depth_scale = 1;
    scene.unlit_brightness = 0.5f;
    const float sun[] = {0.5f, 0.25f, 0}, in_water[] = {0.1f, 0.2f, 0.3f};
    for (int i = 0; i < 3; i++) {
        scene.sun[i] = sun[i];
        scene.ambient_in_water[i] = in_water[i];    // where the sun doesn't reach at all
    }
    scene.cells_in_row = 4;
    scene.cell_count = 20;
    drawing.scenes.push_back(scene);
    // The cells get brighter to the right, by a fifth each. The last two rows have fog
    for (int i = 0; i < 20; i++)
        drawing.cells.push_back({{0.2f, 0.4f, 0.6f}, 0.4f + 0.2f * (float)(i % 4), 0, i < 12 ? 255.0f : 127.5f, 0});
    // Where its middle is, on the picture and on the map
    auto place = [&drawing](float x, float y, float map_x, float map_y) {
        ModelPlace made = {{1, 0, 0, x / 16}, {0, 1, 0, y / 16}, {0, 0, -0.1f, 0.5f}, {1, 0, 0, map_x},
                           {0, 1, 0, map_y}, {0, 0, 0.8f}, -100, {0.1f, 0.1f, 0.1f}, 0, 0, 0, 0, 0};
        drawing.places.push_back(made);
        return &drawing.places.back();
    };
    place(8, 8, 1, 1);
    place(24, 8, 1, 1)->is_unlit = 1;
    place(40, 8, 1, 1)->water = 1;                  // a tile deep in it
    place(8, 24, 1, 1)->u_moved = 0.5f;
    place(24, 24, 1, 3.5f)->is_fogged = 1;
    place(56, 24, 1, 1);
    drawing.fog = {0, 0, 200};
    drawing.model(BY_DEPTH, seen, 0, 5, texture);
    drawing.model(BY_DEPTH, unseen, 5, 1);
    drawing.box(BY_DEPTH, {0, 0, 4, 16}, 0.6f, RED);            // behind it
    drawing.box(BY_DEPTH, {4, 0, 6, 16}, 0.4f, RED);            // before it
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    // The sun's 0.8, the light everywhere and half of the cell's: 0.6, 0.5, 0.4, by the brightness there
    auto lit = [](float brightness) { return Colour{153 * brightness, 127.5f * brightness, 102 * brightness}; };
    LOOK(picture, 8, 8, lit(0.606f));
    LOOK(picture, 14, 4, lit(0.681f));
    LOOK(picture, 1, 8, lit(0.519f));
    LOOK(picture, 5, 8, RED);
    LOOK(picture, 24, 8, {77.3f, 77.3f, 77.3f});
    LOOK(picture, 40, 8, {30.9f, 61.8f, 92.7f});
    LOOK(picture, 8, 24, {0, 77.3f, 0});            // the texture's other half
    LOOK(picture, 24, 24, {46.4f, 38.6f, 130.9f});  // half in the fog
    LOOK(picture, 56, 24, BLACK);                   // it faces away

    // Let go of, it's still there for the next pass; what comes then may have its place
    device->let_go_model(seen);
    device->let_go_model(unseen);
    drawing.draw_anew(device);
    LOOK(Picture(device, SIZE), 8, 8, lit(0.606f));
    device->wait();
    uint32_t another = device->make_model(corners, 4, facing, 6);
    CHECK(another);
    drawing.draws.clear();
    drawing.model(BY_DEPTH, another, 5, 1);
    drawing.draw_anew(device);
    LOOK(Picture(device, SIZE), 56, 24, lit(0.606f));

    // More and more in a pass, and the last of them is looked at, until the card has room for them all
    drawing.places.assign(1, drawing.places[5]);
    for (size_t count : {10, 100, 1000, 10000})
        for (int pass = 0; pass < 4; pass++) {
            ModelPlace outside = drawing.places[0];
            outside.across[3] = 100;
            drawing.places.resize(count, outside);
            drawing.places.back() = drawing.places[0];
            drawing.places[0] = outside;
            drawing.draws.clear();
            drawing.model(BY_DEPTH, another, 0, (uint32_t)count);
            drawing.draw_anew(device);
            LOOK(Picture(device, SIZE), 56, 24, lit(0.606f));
            std::swap(drawing.places[0], drawing.places.back());
        }
    device->let_go_model(another);
    device->let_go_texture(texture);
}

// Squares as flat shapes, laid on a grey picture; its edges are smooth where it has several samples a pixel
void test_shapes(Device *device, bool smooth)
{
    const ModelCorner corners[] = {{{-0.5f, -0.5f, 0}, {}, {}}, {{-0.5f, 0.5f, 0}, {}, {}},
                                   {{0.5f, 0.5f, 0}, {}, {}}, {{0.5f, -0.5f, 0}, {}, {}}};
    const uint32_t facing[] = {0, 1, 2, 0, 2, 3};
    const uint32_t square = device->make_model(corners, 4, facing, 6);
    CHECK(square);
    Drawing drawing(SIZE);
    ModelScene scene = {};
    scene.tile_pixels = 8;                          // at the depth of 0.5 a tile is 16 pixels
    drawing.scenes.push_back(scene);
    auto view = [&drawing](int left, int bottom, int width, int height) {
        drawing.shape_views.push_back({left, bottom, width, height, (uint32_t)drawing.shapes.size(), 0});
    };
    auto shape = [&](float x, float y, Colour colour) {
        ModelPlace place = {};
        place.across[0] = place.up[1] = 1;
        place.across[3] = x / 16;
        place.up[3] = y / 16;
        place.away[3] = 0.5f;
        place.ambient[0] = colour.red / 255;
        place.ambient[1] = colour.green / 255;
        place.ambient[2] = colour.blue / 255;
        place.u_moved = (float)(drawing.shapes.size() + 1) / 255;
        drawing.shapes.push_back({square, (uint32_t)drawing.places.size()});
        drawing.places.push_back(place);
        drawing.shape_views.back().count++;
    };
    auto lay = [&](float left, float bottom, float right, float top) {
        drawing.not_fog = smooth ? 255.0f : 0.0f;
        drawing.box({Blend::Alpha, false, false, false, false}, {left, bottom, right, top}, 0,
                    {0.34f * 255, 0.94f * 255, 0.56f * 255}, 1, 0, {1, 1, 1, 1});
        drawing.draws.back().lays_shapes = true;
    };
    drawing.box(PLAIN, {0, 0, 64, 48}, 0.5f, {100, 100, 100});
    view(0, 0, 64, 48);
    shape(16, 16, RED);
    shape(28, 16, GREEN);                           // over its right part
    shape(60, 8, WHITE);                            // where the next view is
    view(40, 0, 24, 24);
    shape(40, 8, BLUE);                             // and its left half is outside
    lay(0, 0, 40, 48);
    lay(40, 0, 64, 24);
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    LOOK(picture, 12, 16, {152.7f, 66, 66});
    LOOK(picture, 28, 16, {66, 152.7f, 66});
    LOOK(picture, 4, 16, {100, 100, 100});
    LOOK(picture, 60, 8, {100, 100, 100});
    LOOK(picture, 44, 8, {66, 66, 152.7f});
    LOOK(picture, 37, 4, {100, 100, 100});
    if (smooth) {
        LOOK(picture, 7, 16, {76.2f, 46.3f, 46.3f});
    } else {
        LOOK(picture, 7, 16, {44, 44, 44});         // the rim, the line, and where one ends at the other
        LOOK(picture, 8, 16, {245.7f, 6, 6});
        LOOK(picture, 19, 16, {245.7f, 6, 6});
        LOOK(picture, 20, 16, {6, 245.7f, 6});
        LOOK(picture, 6, 16, {100, 100, 100});
    }
    device->let_go_model(square);
}

// Water without waves, looked at from straight above, on grey ground
void test_water(Device *device)
{
    const uint32_t none = 0x80808080, flat = device->make_texture({1, 1}, 1, &none);
    CHECK(flat);
    Drawing drawing(SIZE);
    WaterLook look = {};
    look.camera[2] = 10;
    look.across[0] = look.up[1] = 0.01f;
    look.ahead[2] = -1;
    look.sun[2] = -1;                               // below the ground: no glint
    for (int i = 0; i < 3; i++) {
        look.sky_above[i] = look.sky_beside[i] = 0;
        look.own_colour[i] = 0.4f;
        look.level_light[i] = 1;
    }
    look.own_colour[3] = 0.5f;
    drawing.waters.push_back(look);
    look.own_colour[0] = 0.8f;
    drawing.waters.push_back(look);
    auto water = [&](Box at, float deep, uint32_t which) {
        drawing.box({Blend::Alpha, false, false, true, true}, at, 0, WHITE, 1, flat, {deep, 0, deep, 0});
        drawing.draws.back().water = which;
    };
    drawing.box(PLAIN, {0, 0, 64, 48}, 0.5f, {100, 100, 100});
    water({0, 0, 16, 48}, -0.5f, 1);                // the ground is above it
    water({16, 0, 32, 48}, 4, 1);
    water({32, 0, 48, 48}, 4, 2);
    drawing.fog = BLUE;
    drawing.not_fog = 0;
    water({48, 0, 64, 48}, 4, 1);
    drawing.draw_anew(device);
    Picture picture(device, SIZE);
    // 0.46 of it covers the ground, and 0.05 of a black sky that
    LOOK(picture, 8, 24, {100, 100, 100});
    LOOK(picture, 24, 24, {83.4f, 91.4f, 103.9f});
    LOOK(picture, 40, 24, {115.5f, 91.4f, 103.9f});
    LOOK(picture, 56, 24, {51.3f, 51.3f, 175.5f});
    device->let_go_texture(flat);
}

// Several samples a pixel and finer textures, as far as there are any here
void test_quality(Device *device)
{
    CHECK(device->make_picture(SIZE, {4, 16}));
    Quality has = device->quality();
    CHECK(has.samples >= 1 && has.samples <= 4 && has.anisotropy >= 1 && has.anisotropy <= 16);
    Look smooth = BY_DEPTH;
    smooth.smooth = true;
    const uint32_t one[] = {WHITE_PIXEL};
    uint32_t texture = device->make_texture({1, 1}, 1, one);
    Drawing drawing(SIZE);
    drawing.box(smooth, {8, 8, 24.5f, 24}, 0.5f, {200, 100, 40}, 1, texture);
    drawing.draw_anew(device);
    Picture first(device, SIZE);
    LOOK(first, 16, 16, {200, 100, 40});
    LOOK(first, 25, 16, BLACK);
    if (has.samples == 4)
        LOOK(first, 24, 16, {100, 50, 20});         // half of the pixel
    Drawing more(SIZE);
    more.box(BY_DEPTH, {0, 0, 64, 48}, 0.6f, BLUE);             // the samples and their depth stay, too
    CHECK(device->draw(more.pass(nullptr, false)));
    Picture second(device, SIZE);
    LOOK(second, 16, 16, {200, 100, 40});
    LOOK(second, 40, 40, BLUE);
    if (has.samples == 4)
        LOOK(second, 24, 16, {100, 50, 147.5f});
    device->let_go_texture(texture);
    test_shapes(device, true);
    CHECK(device->make_picture(SIZE, {1, 1}));
    CHECK(device->quality() == (Quality{1, 1}));
}

// --- the window ------------------------------------------------------------------------------

// What X has in the window. Its library is the one SDL has opened; its headers aren't needed for this
class Seen {
public:
    static bool can()
    {
        return platform::native_window().system == platform::NativeWindow::X11 && get_image() && get_pixel() && destroy();
    }

    explicit Seen(Size size)
    {
        platform::NativeWindow window = platform::native_window();
        const int WHOLE_PIXELS = 2;                 // ZPixmap
        image = get_image()(window.display, window.window, 0, 0, (unsigned)size.width, (unsigned)size.height, ~0UL,
                            WHOLE_PIXELS);
    }
    ~Seen()
    {
        if (image)
            destroy()(image);
    }
    Seen(const Seen &) = delete;
    Seen &operator=(const Seen &) = delete;

    // Red in the low byte, as everywhere here; the window's top line is 0
    uint32_t at(int x, int y) const
    {
        unsigned long pixel = image ? get_pixel()(image, x, y) : 0;
        return (uint32_t)((pixel >> 16 & 0xff) | (pixel & 0xff00) | (pixel & 0xff) << 16);
    }

private:
    typedef void *(*GetImage)(void *display, unsigned long window, int x, int y, unsigned width, unsigned height,
                              unsigned long planes, int format);
    typedef unsigned long (*GetPixel)(void *image, int x, int y);
    typedef int (*Destroy)(void *image);

    static void *function(const char *name)
    {
        static void *library = platform::os::open_library("libX11.so.6");
        return library ? platform::os::find_function(library, name) : nullptr;
    }
    static GetImage get_image() { return (GetImage)function("XGetImage"); }
    static GetPixel get_pixel() { return (GetPixel)function("XGetPixel"); }
    static Destroy destroy() { return (Destroy)function("XDestroyImage"); }

    void *image;
};

void take_events()
{
    platform::Event event;
    while (platform::next_window_event(&event) || platform::next_input_event(&event)) {
    }
}

bool wait_for(const std::function<bool()> &what)
{
    const uint32_t LONGEST = 5000, begun = platform::clock_milliseconds();
    do {
        take_events();
        if (what())
            return true;
        platform::clock_sleep(20);
    } while (platform::clock_milliseconds() - begun < LONGEST);
    return false;
}

struct Expected {
    int x, y;
    Colour colour;
};

// The picture shown until the window has it so
void look_at_window(int line, Device *device, Size window, std::initializer_list<Expected> all)
{
    platform::size_window(window.width, window.height);
    bool sized = wait_for([window] {
        platform::WindowSize is = platform::window_inside();
        return is.width == window.width && is.height == window.height;
    });
    if (!sized) {
        platform::WindowSize is = platform::window_inside();
        printf("render:%d: the window is %d by %d, not %d by %d\n", line, is.width, is.height, window.width,
               window.height);
        failures++;
        return;
    }
    auto off = [](uint32_t got, Colour wanted) {
        const float parts[] = {wanted.red, wanted.green, wanted.blue};
        float most = 0;
        for (int i = 0; i < 3; i++) {
            float by = (float)(got >> i * 8 & 0xff) - parts[i];
            most = by > most ? by : -by > most ? -by : most;
        }
        return most;
    };
    bool good = wait_for([&] {
        if (!device->show(window))
            return false;
        Seen seen(window);
        for (const Expected &one : all)
            if (off(seen.at(one.x, one.y), one.colour) > (float)NEAR)
                return false;
        return true;
    });
    if (good)
        return;
    Seen seen(window);
    for (const Expected &one : all)
        look_at(line, ("the window's " + std::to_string(one.x) + ", " + std::to_string(one.y)).c_str(),
                seen.at(one.x, one.y), one.colour, NEAR);
}

void test_window(Device *device)
{
    // Four parts of different colours, 4 by 3 as a whole
    Drawing drawing(SIZE);
    drawing.box(PLAIN, {0, 24, 32, 48}, 0.5f, RED);
    drawing.box(PLAIN, {32, 24, 64, 48}, 0.5f, GREEN);
    drawing.box(PLAIN, {0, 0, 32, 24}, 0.5f, BLUE);
    drawing.box(PLAIN, {32, 0, 64, 24}, 0.5f, WHITE);
    drawing.draw_anew(device);
    CHECK(device->show({0, 0}));                    // it has no size just now
    platform::show_window(true);
    if (!Seen::can()) {
        printf("render: what's on the window: not looked at, it isn't X's\n");
        CHECK(device->show({320, 240}));
        return;
    }
    // Five times as large; then in its own shape, black beside it and over it
    look_at_window(__LINE__, device, {320, 240}, {{4, 4, RED}, {315, 4, GREEN}, {4, 235, BLUE}, {315, 235, WHITE},
                                                 {150, 110, RED}, {170, 130, WHITE}});
    look_at_window(__LINE__, device, {480, 240}, {{70, 120, BLACK}, {410, 120, BLACK}, {90, 10, RED}, {390, 10, GREEN},
                                                 {90, 230, BLUE}, {390, 230, WHITE}});
    look_at_window(__LINE__, device, {320, 400}, {{160, 70, BLACK}, {160, 330, BLACK}, {10, 90, RED}, {310, 310, WHITE}});

    // A picture of another size on the same window, larger than it
    const Size larger = {640, 800};
    CHECK(device->make_picture(larger, {1, 1}));
    CHECK(device->show({320, 400}));                // nothing is on it yet
    Drawing next(larger);
    next.box(PLAIN, {0, 0, 640, 400}, 0.5f, {40, 80, 120});
    next.box(PLAIN, {600, 760, 640, 800}, 0.5f, RED);
    next.draw_anew(device);
    Picture picture(device, larger);
    LOOK(picture, 639, 399, {40, 80, 120});
    LOOK(picture, 639, 400, BLACK);
    LOOK(picture, 639, 799, RED);
    look_at_window(__LINE__, device, {320, 400}, {{160, 210, {40, 80, 120}}, {160, 190, BLACK}, {310, 10, RED}});
    LOOK(Picture(device, larger), 639, 799, RED);   // showing it changes nothing
    CHECK(device->make_picture(SIZE, {1, 1}));
}

}

// 0: all as it should be, 1: not, 2: there's no Vulkan to try
int main()
{
    std::string why;
    std::unique_ptr<Device> device(open_vulkan(&why));
    CHECK(!device && !why.empty());                 // no window
    if (!platform::open_window("Moon2510's drawing test", 320, 240)) {
        printf("render: no window\n");
        return 1;
    }
    // Twice: the second one finds nothing left of the first
    for (int start = 0; start < 2; start++) {
        device.reset(open_vulkan(&why));
        if (!device) {
            printf("render: no Vulkan here: %s\n", why.c_str());
            platform::close_window();
            return 2;
        }
        if (!start)
            printf("render: %s, %s\n", device->name().c_str(),
                   device->checked() ? "the validation layers look on" : "NOT checked by the validation layers");
        CHECK(device->make_picture(SIZE, {1, 1}));
        CHECK(device->show({320, 240}));            // nothing is on it yet
        test_colours(device.get());
        if (start)
            break;
        test_textures(device.get());
        test_levels(device.get());
        test_blending(device.get());
        test_fog(device.get());
        test_depth(device.get());
        test_letting_go(device.get());
        test_models(device.get());
        test_shapes(device.get(), false);
        test_water(device.get());
        test_quality(device.get());
        test_window(device.get());
        test_colours(device.get());
    }
    device.reset();
    platform::close_window();
    printf("render: %s\n", failures ? "FAILED" : "ok");
    return failures != 0;
}
