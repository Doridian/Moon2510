// Python's random numbers (random.Random, as documented), so that a seed is
// the same game here as in tools/original_turns.py.
#ifndef MOON_TURNS_RANDOM_H
#define MOON_TURNS_RANDOM_H

#include <initializer_list>
#include <vector>

class Random {
public:
    explicit Random(unsigned seed)
    {
        // The Mersenne Twister's init_by_array, with one word
        state[0] = 19650218u;
        for (int i = 1; i < WORDS; i++)
            state[i] = 1812433253u * (state[i - 1] ^ state[i - 1] >> 30) + i;
        int i = 1;
        for (int k = 0; k < WORDS; k++) {
            state[i] = (state[i] ^ (state[i - 1] ^ state[i - 1] >> 30) * 1664525u) + seed;
            step(i);
        }
        for (int k = 0; k < WORDS - 1; k++) {
            state[i] = (state[i] ^ (state[i - 1] ^ state[i - 1] >> 30) * 1566083941u) - i;
            step(i);
        }
        state[0] = 0x80000000u;
    }

    unsigned word()
    {
        if (next == WORDS) {
            for (int i = 0; i < WORDS; i++) {
                unsigned y = state[i] & 0x80000000u | state[(i + 1) % WORDS] & 0x7fffffffu;
                state[i] = state[(i + 397) % WORDS] ^ y >> 1 ^ (y & 1 ? 0x9908b0dfu : 0);
            }
            next = 0;
        }
        unsigned y = state[next++];
        y ^= y >> 11;
        y ^= y << 7 & 0x9d2c5680u;
        y ^= y << 15 & 0xefc60000u;
        return y ^ y >> 18;
    }

    unsigned bits(int count) { return word() >> (32 - count); }

    double fraction()
    {
        unsigned a = word() >> 5;
        unsigned b = word() >> 6;
        return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
    }

    unsigned below(unsigned count)
    {
        int length = 32 - __builtin_clz(count);
        unsigned value;
        do
            value = bits(length);
        while (value >= count);
        return value;
    }

    template <class T>
    T one_of(std::initializer_list<T> all) { return all.begin()[below((unsigned)all.size())]; }

    // So many of the numbers below a small count, none twice
    std::vector<int> sample(int below_count, int wanted)
    {
        std::vector<int> pool;
        for (int i = 0; i < below_count; i++)
            pool.push_back(i);
        std::vector<int> result;
        for (int i = 0; i < wanted; i++) {
            unsigned j = below(below_count - i);
            result.push_back(pool[j]);
            pool[j] = pool[below_count - i - 1];
        }
        return result;
    }

private:
    enum { WORDS = 624 };

    void step(int &i)
    {
        if (++i == WORDS) {
            state[0] = state[WORDS - 1];
            i = 1;
        }
    }

    unsigned state[WORDS];
    int next = WORDS;
};

#endif
