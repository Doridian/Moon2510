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
    // Kinds: the games of tools/original_turns.py by the same numbers; and rough
    // ones, of up to eight machines that go one after the other, which are
    // left alone at the end until everything given is carried out
    // Hostile ones: rough, and one of the machines sends messages that make no
    // sense, or a wrong one. The others mustn't break, and as long as the
    // same honest one decides they stay in step
    // Drifting ones: rough, and one machine's world is another from some time
    // on, which the one that decides has to find
    // Made ones: a few, each written to go wrong without one mend
    enum Kind { AS_ORIGINAL, ROUGH, HOSTILE, DRIFTING, MADE };
    Game(unsigned seed, Kind kind, bool story);     // story: what happens told on stderr

    static const char *made_name(int which);    // 0 past the last

    void play();
    // What isn't as it should be, or nothing
    std::string wrong();
    std::string line();

    void send(Machine *from, unsigned to, const Bytes &bytes, bool sure) override;
    void drop(unsigned id, Machine *by) override;
    bool tells() override { return story; }
    bool is_host(unsigned id) override { return host->id == id; }

private:
    void plan(int count);
    void plan_rough(int count);
    int plan_made(int which);               // how many machines
    void plan_length(double length);
    Bytes made_up(Random &random);
    void happens(const Planned &planned);
    void deliver(Machine *to, unsigned from, const Bytes &bytes, bool sure);
    void deliver_own(Machine *to, const void *message, size_t size);
    std::string twice_or_missing();
    std::string wrong_worlds();
    void tell(Machine *from, unsigned to, const Bytes &bytes, bool sure);

    Random random;
    bool rough;
    bool story;
    int hostile = -1;                       // which machine is
    int drifting = -1;                      // which one's world is another
    std::vector<Bytes> last_sent;           // for it to change
    bool host_changed = false;
    bool made = false;                      // nothing in it is left to chance
    std::map<std::pair<int, int>, double> cut;  // from one machine to another nothing comes until then
    int still = -1;                         // the turn that the one that decides stands at
    std::string complaint;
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
