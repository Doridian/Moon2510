// The card's memory for textures. There are thousands, and a driver may give
// only 4096 pieces: so they share large blocks.
#ifndef MOON_RENDER_MEMORY_POOL_H
#define MOON_RENDER_MEMORY_POOL_H

#include <map>
#include <memory>
#include <vector>
#include "calls.h"

namespace render {

class MemoryPool {
public:
    struct Block {
        VkDeviceMemory memory;
        uint32_t type;                  // of the card's kinds of memory
        VkDeviceSize size;
        std::map<VkDeviceSize, VkDeviceSize> free;      // places and their sizes, none touching another
    };
    struct Piece {
        Block *block;                   // 0: none
        VkDeviceSize place, size;
    };

    // most: so many bytes in all, 0: as many as there are
    void start(VkDevice device, VkDeviceSize most);
    void stop();                        // with all that's in it
    Piece take(const VkMemoryRequirements &wanted, uint32_t type);
    void give_back(const Piece &piece);

private:
    VkDevice device = VK_NULL_HANDLE;
    VkDeviceSize most = 0, held = 0;
    std::vector<std::unique_ptr<Block>> blocks;
};

}

#endif
