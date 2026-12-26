// Sounds that a player puts in place of the game's (docs/PORT.md, "Sounds of the player's own").
//
// They are WAV files in the user's directory, by the sound's own path:
//     Sounds/Sht/dz_d.wav                for the game's Sht\dz_d.wav
// or a directory further down, so that several collections can be there side by side:
//     Sounds/Anything/Sht/dz_d.wav
// What's in none comes first, then the first of them by name. Case is ignored.
//
// A sound may depend on whose it is, and several may take turns:
//     Sounds/Sht/dz_d@EDWEQ.wav          for objects whose entry's name begins with EDWEQ
//     Sounds/Sht/ppm1.2.wav, ppm1.3.wav  in turn with ppm1.wav or, without it, the game's
//     Sounds/Sht/dz_d@EDWEQ.2.wav        both
//
// The game never knows: it reads its own sound as ever and says when it's played and how
// loud, and only what the mixer takes the samples from is another.
#ifndef MOON_PLATFORM_OWNSOUNDS_H
#define MOON_PLATFORM_OWNSOUNDS_H

#include <map>
#include <memory>
#include <mutex>
#include <stdint.h>
#include <string>
#include <vector>

namespace platform {

struct Wave {
    int rate = 0;                       // samples a second
    std::vector<float> samples;         // of one channel, 1.0 the loudest of 16 bits
};

// A WAV file: 8, 16, 24 or 32 bits or floats, one channel or two (which are
// made one), a usual rate from 8000 to 192000. False: it isn't, and why
bool read_wave(const std::vector<uint8_t> &file, Wave *wave, std::string *why);

// Whether they're looked for as the game starts its sound: yes, unless it's said before
void use_own_sounds(bool wanted);
bool own_sounds_wanted();

class OwnSounds {
public:
    explicit OwnSounds(const char *directory);  // one of the game's paths (files.h)
    int count() const { return files_found; }
    // What's to be heard now for a sound of the game's, by its name as the game has it,
    // and by the parameters' name of the object that makes it, or "". Null: the game's own,
    // because there's nothing, it's that one's turn, or what there is can't be used (the
    // log says why, once). Any thread
    std::shared_ptr<const Wave> choose(const char *name, const char *object);

private:
    struct Found {
        std::string path;
        std::shared_ptr<const Wave> wave;       // once it's been asked for
        bool wrong = false;
    };

    // A sound's files for some objects
    struct Turns {
        std::string object;                     // how their names begin; empty: for all
        Found *first = nullptr;                 // the one without a number, if there is one
        std::vector<Found *> further;
        int last = -1;                          // whose turn it was: 0 the first's, then the further ones'
    };

    void look_in(const std::string &directory, const std::string &within, int deep);
    void add(const std::string &sound, const std::string &object, Found *file, bool further);
    int next_turn(const Turns &turns);
    std::shared_ptr<const Wave> wave_of(Found *file);

    std::mutex lock;
    std::map<std::string, Found> files;         // by "sht\dz_d@edweq.2"
    std::map<std::string, std::vector<Turns>> sounds;   // by "sht\dz_d", the longest object's name first
    uint32_t chance = 1;                // for the turns, and nothing of the game's
    int files_found = 0;
    size_t kept = 0;                    // the bytes of all waves here
};

}

#endif
