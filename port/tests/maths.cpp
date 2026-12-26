// Whether another system's maths library gives the game the same numbers (docs/PORT.md, "Numbers").
//   maths write FILE     this system's results
//   maths compare FILE   against another's: fails if one differs in what the game plays by
// Played by: the tables of src/mathtables.cpp, which hold all the sines the simulation takes, and the
// angles of slopes (src/unitroot.cpp's tilt_of). The rest is the library at large, for the drawing.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

struct Group {
    std::string name;
    bool played;                        // the game's state is by it
    std::vector<double> values;
};

static uint64_t state = 2510;
static double between(double low, double high)
{
    state = state * 6364136223846793005u + 1442695040888963407u;
    return low + (high - low) * (double)(state >> 11) / 9007199254740992.0;
}

static uint64_t bits_of(double value)
{
    uint64_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static std::vector<Group> all()
{
    std::vector<Group> groups;
    Group sines = {"the tables of sines, cosines and tangents", true, {}};
    for (int i = 0; i < 256; i++) {
        volatile double angle = i * (2 * 3.1415926535 / 256);       // (or the compiler works it out)
        for (float one : {(float)sin(angle), (float)cos(angle), (float)tan(angle)})
            sines.values.push_back(one);
    }
    groups.push_back(sines);
    Group tilts = {"slopes' angles", true, {}};
    for (int rise = -1500; rise <= 1500; rise++)
        for (int length = 1; length <= 1024; length++)
            tilts.values.push_back((uint8_t)(int)(atan2(rise, length) * 40.74486710170301));
    groups.push_back(tilts);
    Group scales = {"the map's scale (src/mapview.cpp)", false, {}};
    for (int i = 1; i <= 4096; i++)
        scales.values.push_back((int)pow(2.0, (int)(log(i / 4.0) / log(2.0))));
    groups.push_back(scales);
    const int MANY = 200000;
#define AT_LARGE(what, value) { \
        Group one = {what, false, {}}; \
        for (int i = 0; i < MANY; i++) { \
            double x = between(-7, 7), y = between(-7, 7); \
            (void)y; \
            one.values.push_back(value); \
        } \
        groups.push_back(one); \
    }
    AT_LARGE("sin", sin(x))
    AT_LARGE("cos", cos(x))
    AT_LARGE("tan", tan(x))
    AT_LARGE("atan2", atan2(x, y))
    AT_LARGE("sqrt", sqrt(fabs(x)))
    AT_LARGE("pow", pow(fabs(x), y))
    AT_LARGE("log", log(fabs(x)))
    return groups;
}

int main(int count, char **arguments)
{
    if (count != 3)
        return 2;
    bool writes = !strcmp(arguments[1], "write"), wrong = false;
    FILE *file = fopen(arguments[2], writes ? "wb" : "rb");
    if (!file)
        return 2;
    for (const Group &group : all()) {
        size_t size = group.values.size(), differ = 0, as_float = 0;
        if (writes) {
            fwrite(group.values.data(), sizeof(double), size, file);
            continue;
        }
        std::vector<double> theirs(size);
        if (fread(theirs.data(), sizeof(double), size, file) != size) {
            fclose(file);
            return 2;
        }
        for (size_t i = 0; i < size; i++) {
            differ += bits_of(theirs[i]) != bits_of(group.values[i]);
            as_float += (float)theirs[i] != (float)group.values[i];
        }
        printf("%-45s %8zu of %8zu differ, %zu as a float%s\n", group.name.c_str(), differ, size, as_float,
               group.played ? "  (played by)" : "");
        wrong = wrong || (group.played && differ);
    }
    return fclose(file) || wrong;
}
