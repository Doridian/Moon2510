// Where a frame's time goes, on the processor and on the card, for whoever asks:
// MOON_FRAME_TIMES=N has a few lines in the log every N seconds (docs/PORT.md,
// "Vulkan"). Not asked for, it costs a test a mesh.
//
// All of it is for the thread that draws.
#ifndef MOON_RENDER_TIMES_H
#define MOON_RENDER_TIMES_H

#include <stdint.h>

namespace render {

// What the time goes to. What's drawn is counted on the card by the same
enum class Part : uint8_t {
    Rest,                               // of the frame: the interface, mostly
    View,                               // a view, but for its parts below: what's in sight, water, effects
    Minimap,
    Ground,                             // the cells in sight
    OnGround,                           // textures laid on cells: shadows, tracks, light
    MeshWalk,                           // through a mesh's nodes: their matrices, what's mounted on them
    MeshCorners,                        // its corners on the screen, and lit
    MeshPointer,                        // whether the pointer is on its faces
    MeshFaces,                          // its faces gathered for the card
    ModelsOnCard,                       // nodes that the card puts on the screen itself (models.h)
    Underground,                        // vehicles in the tunnels, through the ground (underground.h)
    Water,                              // the better one (water.h); the original's is among the view's
    KeptFaces,                          // those that are partly clear, at the frame's end
    Giving,                             // the draws given to the card
    Waiting,                            // for the card to be done with an earlier frame
    Showing,                            // the picture on the window
    COUNT
};
const int FRAME_PARTS = (int)Part::COUNT;

extern bool times_asked;

// The time from here to the scope's end is this part's, but for what a part within it takes
class Timed {
public:
    explicit Timed(Part part) : is_on(times_asked)
    {
        if (is_on)
            enter(part);
    }
    ~Timed()
    {
        if (is_on)
            leave();
    }
    Timed(const Timed &) = delete;
    Timed &operator=(const Timed &) = delete;

private:
    static void enter(Part part);
    static void leave();

    bool is_on;
};

Part part_now();                        // whose time it is
void count_corners(int count);          // a node's, put on the screen
void count_triangles(int count);        // the part's, given to the card
void count_draw();                      // and a draw of the part's

void times_frame_begins();
void times_frame_ends();
void times_of_card(const double *milliseconds);         // a pass's by part, once the card is done with it

}

#endif
