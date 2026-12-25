#include "memory_pool.h"

namespace render {

static const VkDeviceSize BLOCK = 32 << 20;

void MemoryPool::start(VkDevice of, VkDeviceSize at_most)
{
    device = of;
    most = at_most;
    held = 0;
}

void MemoryPool::stop()
{
    for (auto &block : blocks)
        vkFreeMemory(device, block->memory, nullptr);
    blocks.clear();
    held = 0;
}

// The first room that's large enough, cut from its start
static bool cut(MemoryPool::Block *block, const VkMemoryRequirements &wanted, MemoryPool::Piece *piece)
{
    for (auto room = block->free.begin(); room != block->free.end(); ++room) {
        VkDeviceSize start = room->first, end = start + room->second;
        VkDeviceSize place = (start + wanted.alignment - 1) / wanted.alignment * wanted.alignment;
        if (place + wanted.size > end)
            continue;
        block->free.erase(room);
        if (place > start)
            block->free[start] = place - start;
        if (place + wanted.size < end)
            block->free[place + wanted.size] = end - place - wanted.size;
        *piece = {block, place, wanted.size};
        return true;
    }
    return false;
}

MemoryPool::Piece MemoryPool::take(const VkMemoryRequirements &wanted, uint32_t type)
{
    Piece piece = {nullptr, 0, 0};
    for (auto &block : blocks)
        if (block->type == type && cut(block.get(), wanted, &piece))
            return piece;
    VkDeviceSize size = wanted.size > BLOCK ? wanted.size : BLOCK;
    if (most && held + size > most)
        return piece;
    VkMemoryAllocateInfo about = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, size, type};
    VkDeviceMemory memory;
    if (vkAllocateMemory(device, &about, nullptr, &memory) != VK_SUCCESS)
        return piece;
    held += size;
    blocks.emplace_back(new Block{memory, type, size, {{0, size}}});
    cut(blocks.back().get(), wanted, &piece);
    return piece;
}

void MemoryPool::give_back(const Piece &piece)
{
    Block *block = piece.block;
    VkDeviceSize place = piece.place, size = piece.size;
    auto after = block->free.lower_bound(place);
    if (after != block->free.end() && after->first == place + size) {
        size += after->second;
        after = block->free.erase(after);
    }
    if (after != block->free.begin()) {
        auto before = std::prev(after);
        if (before->first + before->second == place) {
            before->second += size;
            place = before->first;
            size = before->second;
        } else {
            block->free[place] = size;
        }
    } else {
        block->free[place] = size;
    }
    // An empty block goes back to the card, but for the last one
    if (size != block->size || blocks.size() < 2)
        return;
    for (size_t i = 0; i < blocks.size(); i++)
        if (blocks[i].get() == block) {
            vkFreeMemory(device, block->memory, nullptr);
            held -= block->size;
            blocks.erase(blocks.begin() + (long)i);
            return;
        }
}

}
