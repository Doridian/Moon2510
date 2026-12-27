// Where a frame's time goes (times.h).
#include "times.h"
#include "../platform/error.h"
#include <chrono>
#include <stdlib.h>
#include <string>

namespace render {

static const char *const asked_for = getenv("MOON_FRAME_TIMES");
bool times_asked = asked_for != nullptr;

namespace {

using Clock = std::chrono::steady_clock;

const char *const NAMES[FRAME_PARTS] = {"rest", "view", "minimap", "ground", "on ground", "mesh walk", "mesh corners", "mesh pointer",
                                  "mesh faces", "on the card", "underground", "water", "kept faces", "giving", "waiting", "showing"};

struct Sum {
    double processor, card;             // milliseconds
    int64_t entered, triangles, draws;
};
Sum sums[FRAME_PARTS];
int64_t corners;
int frames;
Clock::time_point first, last;          // the lines before; since when it's the part's

const int DEEPEST = 32;
Part inside[DEEPEST];                   // the parts that are in one another
int depth;

double milliseconds(Clock::duration time) { return std::chrono::duration<double, std::milli>(time).count(); }

// What has gone by belongs to the part that was on
void close_part()
{
    Clock::time_point now = Clock::now();
    if (depth)
        sums[(int)inside[depth - 1]].processor += milliseconds(now - last);
    last = now;
}

void tell()
{
    double processor = 0, card = 0;
    for (const Sum &sum : sums) {
        processor += sum.processor;
        card += sum.card;
    }
    platform::log_line("a frame of %d: %.3f ms on the processor, %.3f ms on the card; %.0f mesh corners", frames,
                       processor / frames, card / frames, (double)corners / frames);
    for (int i = 0; i < FRAME_PARTS; i++)
        platform::log_line("  %-12s %7.3f ms, card %7.3f ms, %7.1f times, %8.1f triangles, %6.1f draws", NAMES[i],
                           sums[i].processor / frames, sums[i].card / frames, (double)sums[i].entered / frames,
                           (double)sums[i].triangles / frames, (double)sums[i].draws / frames);
    for (Sum &sum : sums)
        sum = {};
    corners = 0;
    frames = 0;
}

}

void Timed::enter(Part part)
{
    if (depth == DEEPEST)
        platform::fail("Parts of a frame's time in one another without end.");
    close_part();
    inside[depth++] = part;
    sums[(int)part].entered++;
}

void Timed::leave()
{
    close_part();
    if (depth)
        depth--;
}

Part part_now() { return depth ? inside[depth - 1] : Part::Rest; }
void count_corners(int count) { corners += count; }
void count_triangles(int count) { sums[(int)part_now()].triangles += count; }
void count_draw() { sums[(int)part_now()].draws++; }

void times_frame_begins()
{
    if (!times_asked)
        return;
    depth = 0;
    last = Clock::now();
    inside[depth++] = Part::Rest;
    sums[0].entered++;
}

void times_frame_ends()
{
    if (!times_asked)
        return;
    close_part();
    depth = 0;
    frames++;
    double every = atof(asked_for) > 0 ? atof(asked_for) : 5;
    if (last - first < std::chrono::duration<double>(every))
        return;
    tell();
    first = last;
}

void times_of_card(const double *milliseconds_by_part)
{
    for (int i = 0; i < FRAME_PARTS; i++)
        sums[i].card += milliseconds_by_part[i];
}

}
