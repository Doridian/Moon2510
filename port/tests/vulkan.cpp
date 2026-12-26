// The renderer's device on a small picture of its own, without the game (tools/vulkan_check.py):
// a card, or what stands for one, has all that port/render/vulkan/ asks for and draws what it should
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <memory>
#include <vector>
#include "../platform/error.h"
#include "../platform/window.h"
#include "../render/device.h"

using namespace render;

static const Size PICTURE = {256, 192};
static int failures;

static void check(bool good, const char *what)
{
    printf("  %-60s %s\n", what, good ? "good" : "BAD");
    failures += !good;
}

// A rectangle, by its corners from the bottom left; its texture once over it
static void add(std::vector<Vertex> *all, float left, float low, float right, float high, float depth, const float *colour,
                float not_fog = 255)
{
    const float corners[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (const float *at : corners)
        all->push_back({{left + (right - left) * at[0], low + (high - low) * at[1], depth},
                        {colour[0], colour[1], colour[2], colour[3]}, {at[0], at[1]}, not_fog});
}

static bool near(uint32_t pixel, int red, int green, int blue)
{
    return abs((int)(pixel & 255) - red) <= 2 && abs((int)(pixel >> 8 & 255) - green) <= 2
        && abs((int)(pixel >> 16 & 255) - blue) <= 2;
}

static bool draw_all(Device &device, uint32_t texture)
{
    const float white[4] = {1, 1, 1, 1}, red[4] = {1, 0, 0, 1}, green_half[4] = {0, 1, 0, 0.5f}, blue[4] = {0, 0, 1, 1};
    const float clear[4] = {0.2f, 0.4f, 0.6f, 1};
    std::vector<Vertex> vertices;
    std::vector<Draw> draws;
    auto one = [&](Look look, uint32_t of, float left, float low, float right, float high, float depth, const float *colour,
                   float not_fog = 255) {
        draws.push_back({look, of, {1, 1, 0}, (uint32_t)vertices.size(), 6});
        add(&vertices, left, low, right, high, depth, colour, not_fog);
    };
    const Look solid = {Blend::None, true, true, false, false};
    one(solid, 0, 10, 10, 60, 60, 0.5f, red);
    one(solid, 0, 30, 30, 90, 90, 0.7f, blue);                                  // behind the red one
    one({Blend::Alpha, false, true, false, false}, 0, 10, 10, 30, 30, 0.1f, green_half);
    one({Blend::Add, false, false, false, false}, 0, 70, 70, 80, 80, 0.9f, red);
    one(solid, texture, 100, 10, 164, 74, 0.5f, white);
    one({Blend::None, true, true, true, true}, texture, 180, 10, 188, 18, 0.5f, white);  // its level of 8 pixels
    one(solid, 0, 100, 100, 150, 150, 0.5f, red, 0);                            // nothing but fog
    Pass pass = {clear, true, {2.0f / PICTURE.width, 2.0f / PICTURE.height}, {-1, -1}, vertices.data(),
                 (uint32_t)vertices.size(), draws.data(), (uint32_t)draws.size()};
    return device.draw(pass);
}

int main()
{
    if (!platform::open_window("Moon2510", 640, 480)) {
        printf("vulkan: no window: %s\n", platform::last_error());
        return 2;
    }
    platform::show_window(true);
    if (!platform::draw_natively(true)) {
        printf("vulkan: no window to draw on by itself: %s\n", platform::last_error());
        return 2;
    }
    std::string why;
    std::unique_ptr<Device> device(open_vulkan(&why));
    if (!device) {
        printf("vulkan: no device: %s\n", why.c_str());
        return 1;
    }
    printf("vulkan: %s%s\n", device->name().c_str(), device->checked() ? ", checked" : "");
    // A texture of quarters, and its levels each of one colour
    const uint32_t quarters[2][2] = {{0xff0000ff, 0xff00ff00}, {0xffff0000, 0xffffffff}};
    std::vector<uint32_t> pixels;
    int levels = 0;
    for (int size = 64; size; size /= 2, levels++)
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++)
                pixels.push_back(levels ? 0xff000000 | (uint32_t)(levels * 30) : quarters[y / 32][x / 32]);
    for (int samples : {1, 4, 8}) {
        printf("%d samples asked for\n", samples);
        if (!device->make_picture(PICTURE, {samples, samples})) {
            check(false, "a picture");
            continue;
        }
        printf("  %d samples, anisotropy %d\n", device->quality().samples, device->quality().anisotropy);
        uint32_t texture = device->make_texture({64, 64}, levels, pixels.data());
        check(texture, "a texture");
        check(draw_all(*device, texture), "a pass");
        std::vector<uint32_t> got((size_t)PICTURE.width * PICTURE.height);
        check(device->read(0, 0, PICTURE, got.data()), "the picture read");
        auto at = [&](int x, int y) { return got[(PICTURE.height - 1 - y) * PICTURE.width + x]; };
        check(near(at(200, 180), 51, 102, 153), "the clear colour");
        check(near(at(45, 45), 255, 0, 0) && near(at(75, 60), 0, 0, 255), "the nearer in front");
        check(near(at(20, 20), 128, 128, 0), "blended by alpha");
        check(near(at(75, 75), 255, 0, 255), "added");
        check(near(at(110, 20), 255, 0, 0) && near(at(150, 20), 0, 255, 0) && near(at(110, 60), 0, 0, 255)
              && near(at(150, 60), 255, 255, 255), "a texture, its first line at v 0");
        check(near(at(184, 14), 90, 0, 0), "a texture's smaller level");
        check(near(at(120, 120), 255, 255, 0), "fog");
        bool shown = true;
        for (int i = 0; i < 5; i++)
            shown = shown && draw_all(*device, texture) && device->show({640, 480});
        platform::WindowSize now = platform::window_size();
        check(shown && device->show({now.width, now.height}), "on the window");
        device->let_go_texture(texture);
        device->free_textures();
    }
    device->wait();
    device.reset();
    platform::close_window();
    printf("vulkan: %s\n", failures ? "NOT as it should be" : "ok");
    return failures != 0;
}
