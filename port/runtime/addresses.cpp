// The handles that stand for addresses in the game's 32-bit words (src/address.h).
// A handle is a place in the table and the count of times the place was taken,
// so that an old one is known for what it is.
#include "../../src/address.h"

#include <atomic>
#include <mutex>
#include <stdio.h>
#include <unordered_map>
#include <vector>

namespace {

const uintptr_t NUMBERS = 0x10000;      // an address under it is a number
const int INDEX_BITS = 20;
const unsigned INDEX_MASK = (1u << INDEX_BITS) - 1;
const unsigned LAST_TURN = (1u << (31 - INDEX_BITS)) - 1;   // handles are positive
const size_t RESTING = 1024;            // free places kept before one is taken again

struct Place {
    const void *address;
    unsigned turn;                      // from 1, so that a handle is never a number
};

struct Table {
    std::mutex mutex;
    std::vector<Place> places;
    std::unordered_map<const void *, unsigned> by_address;
    std::vector<unsigned> free;         // a queue: the longest free is taken first
    size_t free_start = 0;
};

// Made at the first use and never destroyed: the game's memory is given back
// after the static objects are gone
Table &table()
{
    static Table *made = new Table;
    return *made;
}

// How many addresses of each hash have a handle. Nearly every block given back
// has none, and this says so without the lock.
std::atomic<unsigned> counts[4096];

std::atomic<unsigned> &count_of(const void *address)
{
    return counts[((uintptr_t)address >> 4) * 2654435761u >> 20 & 4095];
}

void complain(const char *what, int word)
{
    fprintf(stderr, "address.h: %s handle %#x\n", what, (unsigned)word);
}

} // namespace

extern "C" int word_of_address(const void *address)
{
    if ((uintptr_t)address < NUMBERS)
        return (int)(uintptr_t)address;
    Table &t = table();
    std::lock_guard<std::mutex> lock(t.mutex);
    auto found = t.by_address.find(address);
    unsigned index;
    if (found != t.by_address.end()) {
        index = found->second;
    } else {
        if (t.free.size() - t.free_start > RESTING) {
            index = t.free[t.free_start++];
            if (t.free_start > t.free.size() / 2) {
                t.free.erase(t.free.begin(), t.free.begin() + (ptrdiff_t)t.free_start);
                t.free_start = 0;
            }
        } else {
            index = (unsigned)t.places.size();
            if (index > INDEX_MASK) {
                fprintf(stderr, "address.h: no handles left\n");
                return 0;
            }
            t.places.push_back({0, 0});
        }
        Place &place = t.places[index];
        place.address = address;
        place.turn = place.turn == LAST_TURN ? 1 : place.turn + 1;
        t.by_address.emplace(address, index);
        count_of(address)++;
    }
    return (int)(t.places[index].turn << INDEX_BITS | index);
}

extern "C" void *address_of_word(int word)
{
    if (word >= 0 && (uintptr_t)word < NUMBERS)
        return (void *)(uintptr_t)word;
    unsigned index = (unsigned)word & INDEX_MASK;
    Table &t = table();
    std::lock_guard<std::mutex> lock(t.mutex);
    if (word < 0 || index >= t.places.size() || (unsigned)word >> INDEX_BITS > t.places[index].turn
        || (unsigned)word >> INDEX_BITS == 0) {
        complain("a wrong", word);
        return 0;
    }
    const Place &place = t.places[index];
    if (!place.address || (unsigned)word >> INDEX_BITS != place.turn) {
        complain("an old", word);
        return 0;
    }
    return const_cast<void *>(place.address);
}

extern "C" const void *address_if_there(int word)
{
    unsigned index = (unsigned)word & INDEX_MASK;
    Table &t = table();
    std::lock_guard<std::mutex> lock(t.mutex);
    if (word < 0 || index >= t.places.size() || (unsigned)word >> INDEX_BITS != t.places[index].turn)
        return 0;
    return t.places[index].address;
}

extern "C" void forget_address(const void *address)
{
    if (!count_of(address))
        return;
    Table &t = table();
    std::lock_guard<std::mutex> lock(t.mutex);
    auto found = t.by_address.find(address);
    if (found == t.by_address.end())
        return;
    t.places[found->second].address = 0;
    t.free.push_back(found->second);
    t.by_address.erase(found);
    count_of(address)--;
}
