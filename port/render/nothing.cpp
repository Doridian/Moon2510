// A device that takes everything and draws nothing: for played games whose
// pictures nobody asks for, on a machine with or without a graphics card. What
// the game reads of its renderer is the same as with one, what's under the mouse
// too: that's found by the corners it projects itself.
#include "device.h"
#include <algorithm>

namespace render {
namespace {

class Nothing : public Device {
public:
    std::string name() override { return "nothing"; }
    bool checked() override { return false; }
    bool make_picture(Size, Quality quality) override
    {
        has = quality;
        return true;
    }
    Quality quality() override { return has; }

    uint32_t make_texture(Size, int, const uint32_t *) override { return ++last; }
    void let_go_texture(uint32_t) override {}
    void free_textures() override {}

    uint32_t make_model(const ModelCorner *, uint32_t, const uint32_t *, uint32_t) override { return 0; }
    void let_go_model(uint32_t) override {}

    bool draw(const Pass &) override { return true; }
    bool read(int, int, Size size, uint32_t *pixels) override
    {
        std::fill_n(pixels, (size_t)size.width * (size_t)size.height, 0u);
        return true;
    }
    bool show(Size) override { return true; }

    void wait() override {}

private:
    Quality has = {1, 1};
    uint32_t last = 0;
};

}

Device *open_nothing() { return new Nothing; }

}
