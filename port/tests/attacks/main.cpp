// What one player of a network game can do to the others by the turns' messages alone
// (docs/NETPLAY.md, "What's checked"): machines of port/tests/turns, one of which sends
// what a program of ours never would. Each attack is named, and goes wrong as long as
// what it uses isn't mended (tools/attack_check.py builds and runs it).
//
//   attacks NAME [--story]
#include <memory>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "../turns/machine.h"
#include "../../net/link.h"
#include "../../../src/turnflags.h"
#include "../../../src/turnmessages.h"
#include "../../../src/turnparts.h"

namespace {

Bytes number(int value) { return Bytes((const char *)&value, 4); }
// Something with its size before it, which counts itself
Bytes sized(const Bytes &bytes) { return number((int)bytes.size() + 4) + bytes; }
Bytes message(int code, const Bytes &rest) { return sized(number(code) + rest); }
// A follower's orders by their number, the turn's by whose they are
Bytes order(const Bytes &bytes) { return sized(bytes); }
Bytes turns_order(int number_, int whose, const Bytes &bytes) { return sized(number(number_) + Bytes(1, (char)whose) + bytes); }

double processor_time()
{
    timespec time;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &time);
    return time.tv_sec + time.tv_nsec / 1e9;
}

// Machines on a network without faults, whose messages have the size that port/net/link.h allows
class Attacked : public Network {
public:
    Attacked(int count, bool story) : story(story)
    {
        real_clock = true;
        for (int i = 0; i < count; i++)
            machines.emplace_back(new Machine(this, i, count));
    }

    void send(Machine *from, unsigned to, const Bytes &bytes, bool sure) override
    {
        if (from == attacker)
            return;                         // (its own program does nothing: attack() does)
        pass(from, to, bytes, sure);
    }
    bool is_host(unsigned id) override { return machines[host]->id == id; }
    bool tells() override { return story; }
    void drop(unsigned id, Machine *) override
    {
        for (auto &machine : machines)
            if (machine->id == id && !machine->gone) {
                machine->gone = true;
                put_out |= 1 << machine->number;
                tell_gone(machine.get());
            }
    }
    void leave(int number) { drop(machines[number]->id, 0); }

    // What the attacker says, to all or one
    void attack(int to, const Bytes &bytes) { pass(attacker, to < 0 ? 0 : machines[to]->id, bytes, true); }

    void play(double milliseconds)
    {
        double end = now + milliseconds;
        while (now < end) {
            Machine *next = 0;
            bool ticks = false, woken = false;
            double when = end;
            for (auto &machine : machines) {
                if (machine->gone || machine.get() == attacker)
                    continue;
                if (machine->next_tick < when)
                    when = machine->next_tick, next = machine.get(), ticks = true;
                if (machine->next_thread < when)
                    when = machine->next_thread, next = machine.get(), ticks = woken = false;
                for (const Arriving &one : machine->arriving)
                    if (one.when < when)
                        when = one.when, next = machine.get(), ticks = false, woken = true;
            }
            now = std::max(now, when);
            if (!next)
                return;
            if (ticks)
                next->tick();
            else
                next->receive(woken);
        }
    }

    std::vector<std::unique_ptr<Machine>> machines;
    Machine *attacker = 0;
    int host = 0;
    unsigned put_out = 0;                   // a bit for each that's gone
    size_t passed = 0;                      // the bytes of those that aren't the attacker, for each receiver
    int too_large = 0;                      // messages of theirs that the connection refuses

private:
    void pass(Machine *from, unsigned to, const Bytes &bytes, bool)
    {
        if (bytes.size() + 1 > LINK_MESSAGE_MOST) {     // (port/net/session.cpp puts a byte before each)
            too_large += from != attacker;
            if (story)
                fprintf(stderr, "%8.1f   machine %d: %zu bytes are refused by the connection\n", now, from->number, bytes.size());
            return;
        }
        for (auto &machine : machines)
            if (machine.get() != from && !machine->gone && (!to || machine->id == to)) {
                machine->arriving.push_back({now + 20, ++sequence, from->id, bytes});
                if (from != attacker)
                    passed += bytes.size();
            }
    }
    void own(Machine *to, const void *bytes, size_t size)
    {
        to->arriving.push_back({now + 20, ++sequence, 0, Bytes((const char *)bytes, size)});
    }
    void tell_gone(Machine *gone)
    {
        MachineMessage message = {};
        message.type = MESSAGE_DESTROYED;
        message.kind = 1;
        message.id = gone->id;
        for (auto &machine : machines)
            if (!machine->gone)
                own(machine.get(), &message, sizeof message);
        if (host != gone->number)
            return;
        for (auto &machine : machines)
            if (!machine->gone) {
                host = machine->number;
                Message is_host = {MESSAGE_HOST};
                own(machine.get(), &is_host, sizeof is_host);
                return;
            }
    }

    bool story;
    int sequence = 0;
};

// What a follower tells of itself: the last turn carried out, the last order given
Bytes has(int turn, int last_order) { return message(PART_HAVE, number(turn) + number(last_order)); }

std::string wrong(const char *format, ...) __attribute__((format(printf, 1, 2)));
std::string wrong(const char *format, ...)
{
    char text[300];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    return text;
}

// --- the attacks: each gives what went wrong, or nothing ---------------------------------

// A guest's two orders, each within a message's size, that one turn is made of: the turn is larger than
// a message may be, and never reaches anybody
std::string turn_too_large(bool story)
{
    Attacked game(3, story);
    game.attacker = game.machines[2].get();
    auto confirm = [&](int orders) { game.attack(0, has(game.machines[0]->turn(), orders)); };
    for (int i = 0; i < 8; i++)
        confirm(0), game.play(250);
    int before = game.machines[1]->turn();
    for (int i = 1; i <= 2; i++)
        game.attack(0, message(i, order(Bytes(200000, 'x'))));
    for (int i = 0; i < 4 * 120; i++)
        confirm(2), game.play(250);
    int after = game.machines[1]->turn();
    return after - before > 200 ? "" : wrong("the honest guest went from turn %d to %d in two minutes; %d messages were too "
                                              "large; put out: %#x", before, after, game.too_large, game.put_out);
}

// The one that decides leaves. While the others wait for the next, a guest sends another a part of a
// file, and is the one that decides for it
std::string place_taken(bool story)
{
    Attacked game(4, story);
    game.attacker = game.machines[3].get();
    for (int i = 0; i < 8; i++)
        game.attack(0, has(game.machines[0]->turn(), 0)), game.play(250);
    game.leave(0);
    game.play(25);                          // both know that it's gone
    int turn = game.machines[2]->turn();
    Bytes file = message(PART_FILE, number(1) + number(0) + number(1));
    for (int i = 0; i < 40; i++) {
        game.attack(2, file);
        game.attack(2, message(PART_STATE, number(STATE_ALL) + number(turn)));
        for (int n = turn; n < turn + 60; n++)
            game.attack(2, message(n, turns_order(1000 + n, 1, "made up")));
        game.attack(1, message(PART_STATE, number(STATE_HAS) + number(8) + number(-1) + number(1)));
        game.play(250);
    }
    int made_up = 0;
    for (const CarriedOut &order : game.machines[2]->carried_out)
        made_up += order.bytes == "made up" && order.player == 1;
    return made_up ? wrong("machine 2 has carried out %d orders of a guest's that isn't the host, as machine 1's", made_up) : "";
}

// A guest says that it has given orders which never come: the one that decides asks for them all, in every
// message to everybody
std::string orders_that_never_come(bool story)
{
    Attacked game(8, story);
    game.attacker = game.machines[7].get();
    game.attack(0, has(0, 0));
    game.play(1000);
    size_t before = game.passed;
    for (int i = 0; i < 40; i++) {
        game.attack(0, has(game.machines[0]->turn(), 0x3f00));
        game.play(250);
    }
    size_t bytes = (game.passed - before) / 10;
    return bytes < 50000 ? "" : wrong("by a guest's messages of 16 bytes, four a second, the others send %zu bytes a second", bytes);
}

// Small orders behind one that never comes, each message's before the last's: they're kept, and each is put in its place by
// moving all the others
std::string orders_kept(bool story)
{
    Attacked game(3, story);
    game.attacker = game.machines[2].get();
    game.attack(0, has(0, 0));
    game.play(500);
    Bytes orders;
    for (int i = 0; i < 16000; i++)
        orders += order("x");
    size_t sent = 0;
    double began = processor_time();
    int messages = 0;
    for (; messages < 40 && processor_time() - began < 20; messages++) {
        Bytes one = message(0x3000 - messages, orders);
        sent += one.size();
        game.attack(0, one);
        game.attack(0, has(game.machines[0]->turn(), 0));
        game.play(100);
    }
    double took = processor_time() - began;
    return took < 5 ? "" : wrong("%d messages, %zu KB, have kept the one that decides busy for %.1f seconds", messages, sent / 1024, took);
}

// The same from the one that decides, to a guest: turns far ahead
std::string turns_kept(bool story)
{
    Attacked game(2, story);
    game.attacker = game.machines[0].get();
    size_t sent = 0;
    rusage before, after;
    getrusage(RUSAGE_SELF, &before);
    for (int i = 0; i < 3000; i++) {
        Bytes one = message(1000 + i, turns_order(1, 0, Bytes(200000, 'x')));
        sent += one.size();
        game.attack(1, one);
        game.play(1);
    }
    game.play(1000);
    getrusage(RUSAGE_SELF, &after);
    long grown = (after.ru_maxrss - before.ru_maxrss) / 1024;
    return grown < 256 ? "" : wrong("the host's %zu MB of turns far ahead are all kept: %ld MB more", sent >> 20, grown);
}

const struct {
    const char *name;
    std::string (*attack)(bool story);
} ATTACKS[] = {
    {"turn_too_large", turn_too_large},
    {"place_taken", place_taken},
    {"orders_that_never_come", orders_that_never_come},
    {"orders_kept", orders_kept},
    {"turns_kept", turns_kept},
};

}

int main(int count, char **arguments)
{
    bool story = count > 2 && !strcmp(arguments[2], "--story");
    int bad = 0;
    for (const auto &one : ATTACKS) {
        if (count > 1 && strcmp(arguments[1], "all") && strcmp(arguments[1], one.name))
            continue;
        // (a process each: the queue's state is in globals)
        pid_t child = fork();
        if (!child) {
            std::string answer = one.attack(story);
            printf("%s: %s\n", one.name, answer.empty() ? "good" : answer.c_str());
            fflush(stdout);
            _exit(!answer.empty());
        }
        int status = 0;
        waitpid(child, &status, 0);
        if (WIFSIGNALED(status) || WEXITSTATUS(status) > 1)
            printf("%s: the program broke\n", one.name);
        bad += status != 0;
    }
    return bad != 0;
}
