// A network game made up by a seed: the machines, what's under way between
// them, and what happens when.
#ifndef MOON_TURNS_GAMES_H
#define MOON_TURNS_GAMES_H

#include <map>
#include <memory>
#include <string>
#include "machine.h"
#include "random.h"

struct Planned {
    double when;
    std::string what;
    int who;
    int value;

    bool operator<(const Planned &other) const;
};

class Game : public Network {
public:
    // Kinds: the games of tools/queuecheck.py by the same numbers; and rough
    // ones, of up to eight machines that go one after the other, which are
    // left alone at the end until everything given is carried out
    Game(unsigned seed, bool rough, bool story);    // story: what happens told on stderr

    void play();
    // What isn't as it should be, or nothing
    std::string wrong();
    std::string line();

    void send(Machine *from, unsigned to, const Bytes &bytes, bool sure) override;
    void drop(unsigned id, Machine *by) override;

private:
    void plan(int count);
    void plan_rough(int count);
    void happens(const Planned &planned);
    void deliver(Machine *to, unsigned from, const Bytes &bytes, bool sure);
    void deliver_own(Machine *to, const void *message, size_t size);
    std::string twice_or_missing();
    void tell(Machine *from, unsigned to, const Bytes &bytes, bool sure);

    Random random;
    bool rough;
    bool story;
    double loss;
    double delay;
    std::vector<std::unique_ptr<Machine>> machines;
    std::vector<Planned> planned;
    std::map<std::pair<unsigned, int>, double> last_sure;
    Machine *host;
    int sequence = 0;
    bool ended = false;
};

#endif
