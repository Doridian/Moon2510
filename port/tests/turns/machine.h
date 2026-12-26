// One machine of a network game, for the turns' test: src/turnqueue.cpp,
// turns.cpp and turnthread.cpp have their state in globals, so each machine
// keeps a copy of them all, put in place while it's at work. What the queue
// asks of Windows, of the connection and of the rest of the game is answered
// here (machine.cpp).
#ifndef MOON_TURNS_MACHINE_H
#define MOON_TURNS_MACHINE_H

#include <algorithm>
#include <string>
#include <vector>
#include <windows.h>
#undef min
#undef max

typedef std::string Bytes;

// An order carried out
struct CarriedOut {
    int turn;
    int player;
    Bytes bytes;

    bool operator==(const CarriedOut &other) const
    {
        return turn == other.turn && player == other.player && bytes == other.bytes;
    }
};

struct Arriving {
    double when;
    int sequence;
    unsigned from;
    Bytes bytes;

    bool operator<(const Arriving &other) const
    {
        return when != other.when ? when < other.when : sequence < other.sequence;
    }
};

class Network;

class Machine {
public:
    Machine(Network *network, int number, int count);

    // What happens to it
    void tick();
    void receive(bool woken);               // the thread, once round
    void order(const Bytes &bytes);
    void pause(int on);
    // What the rough games' orders begin with, so that no two are the same;
    // and the rest of one that pauses the game where it's carried out
    Bytes tag();
    static const char PAUSE[];
    void set_ticks_a_turn(int ticks);
    void text();
    void take_lines();
    // Whether everything given is over and done with, for the one that decides
    bool waits_for_none();

    unsigned flags();
    int turn();

    Network *network;
    int number;
    unsigned id;
    bool gone = false;
    double next_tick = 0;
    double next_thread = 0;
    double stalled = 0;
    std::vector<Arriving> arriving;
    std::vector<CarriedOut> carried_out;
    std::vector<Bytes> given;               // its own orders, as it gave them
    std::vector<Bytes> sent;                // everything it sent
    int refused = 0;                        // how many messages it found to make no sense
    unsigned drift = 0;                     // what its world has that the others' haven't
    unsigned told = 0;                      // a bit for each machine that it found to have another world
    int shown_by_thread = 0;                // how often the receiving thread showed something, or gave an order
    int pauses = 0;                         // how often the game told it that it's paused, or not

private:
    void enter();                           // its globals are the ones in place
    void start(int count);

    std::vector<char> kept;
};

// Between the machines
class Network {
public:
    virtual ~Network() {}
    virtual void send(Machine *from, unsigned to, const Bytes &bytes, bool sure) = 0;
    virtual bool is_host(unsigned id) = 0;
    virtual bool tells() = 0;
    virtual void drop(unsigned id, Machine *by) = 0;

    double now = 10000;                     // milliseconds
    bool ticking = true;                    // whether the clock goes at first
    bool real_clock = false;                // whether the ticks' time is kept: tools/original_turns.py has it at 0
    int queued = 0;                         // messages that wait to be sent, as the connection says
};

#endif
