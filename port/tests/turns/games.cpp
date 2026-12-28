#include "games.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <tuple>
#include "../../runtime/savedplay.h"
#include "../../../src/turnflags.h"
#include "../../../src/turnmessages.h"
#include "../../../src/turnparts.h"

static std::string text(const char *format, ...) __attribute__((format(printf, 1, 2)));
static std::string text(const char *format, ...)
{
    char line[400];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(line, sizeof line, format, arguments);
    va_end(arguments);
    return line;
}

bool Planned::operator<(const Planned &other) const
{
    return std::tie(when, what, who, value) < std::tie(other.when, other.what, other.who, other.value);
}

Game::Game(unsigned seed, Kind kind, bool story)
    : random(seed), rough(kind != AS_ORIGINAL), story(story)
{
    int count;
    if (kind == MADE) {
        made = true;
        count = plan_made(seed);
        loss = 0;
    } else if (rough) {
        count = random.one_of({2, 3, 4, 5, 8});
        loss = random.one_of({0.0, 0.1, 0.4});
        delay = random.one_of({5.0, 40.0, 200.0, 400.0});
    } else {
        count = random.one_of({2, 2, 3, 4});
        loss = random.one_of({0.0, 0.0, 0.1, 0.4});
        delay = random.one_of({5.0, 40.0, 200.0});
    }
    for (int i = 0; i < count; i++)
        machines.emplace_back(new Machine(this, i, count));
    host = machines[0].get();
    real_clock = rough;
    if (made)
        plan_length(12000);
    else if (rough)
        plan_rough(count);
    else
        plan(count);
    if (kind == HOSTILE) {
        hostile = random.below(count);
        for (int left = random.one_of({3, 30, 300}); left; left--) {
            double when = now + random.fraction() * 20000;
            planned.push_back({when, "made up", hostile, (int)random.below(1 << 30)});
        }
    }
    if (kind == DRIFTING) {
        drifting = random.below(count);
        planned.push_back({now + random.fraction() * 20000, "drift", drifting, 0});
    }
    std::sort(planned.begin(), planned.end());
}

// As tools/original_turns.py plans it, drawing the same numbers in the same order
void Game::plan(int count)
{
    double length = random.one_of({3000, 8000, 20000});
    auto sometime = [&] { return now + random.fraction() * length; };
    for (int left = random.one_of({0, 5, 40, 120}); left; left--) {
        double when = sometime();
        int who = random.below(count);
        planned.push_back({when, "order", who, (int)random.below(1 << 30)});
    }
    if (random.fraction() < .4) {
        double when = sometime();
        int who = random.below(count);
        planned.push_back({when, "pause", who, 1});
        planned.push_back({when + random.one_of({30, 700, 4000}), "pause", who, 0});
    }
    if (random.fraction() < .2) {
        double when = sometime();
        planned.push_back({when, "length", 0, random.one_of({1, 3, 8, 60})});
    }
    if (random.fraction() < .5)
        for (int who : random.sample(count, count > 2 ? random.one_of({1, 1, 2}) : 1))
            planned.push_back({sometime(), "leave", who, 0});
    for (const char *what : {"chat", "data", "text", "lines"}) {
        for (int left = random.one_of({0, 0, 3}); left; left--) {
            double when = sometime();
            int who = random.below(count);
            planned.push_back({when, what, who, (int)random.below(1 << 30)});
        }
    }
    for (int left = random.one_of({0, 0, 0, 1, 3}); left; left--) {
        double when = sometime();
        int who = random.below(count);
        planned.push_back({when, "stall", who, random.one_of({300, 2000, 9000})});
    }
    double more = 3000;
    if (random.fraction() < .12) {
        double when = sometime();
        planned.push_back({when, "silent", (int)random.below(count), 0});
        more = random.one_of({3000, 60000, 200000});
    }
    planned.push_back({now + length + more, "end", 0, 0});
    if (random.fraction() < .2)
        planned.push_back({now + length + more - 20, "joined", 0, 0x7000 + (int)random.below(9)});
}

void Game::plan_rough(int count)
{
    double length = random.one_of({3000, 8000, 20000});
    auto sometime = [&] { return now + random.fraction() * length; };
    for (int left = random.one_of({5, 40, 120, 400}); left; left--) {
        double when = sometime();
        int who = random.below(count);
        planned.push_back({when, "order", who, (int)random.below(1 << 30)});
    }
    // The one that decides goes, and often the next one soon after
    int leaving = random.below(count);
    double when = sometime();
    for (int who = 0; who < leaving; who++) {
        planned.push_back({when, "leave", random.fraction() < .8 ? who : (int)random.below(count), 0});
        when = random.fraction() < .5 ? when + random.fraction() * 4 * delay : sometime();
    }
    for (int left = random.one_of({0, 0, 1, 2}); left; left--) {
        when = sometime();
        int who = random.below(count);
        planned.push_back({when, "pause order", who, 0});
        planned.push_back({when + random.one_of({300, 1000, 4000}), "go on", who, 0});
    }
    // The one that decides may always end a pause
    for (int i = 0; i < 4; i++)
        planned.push_back({now + length + 10000 + i * 5000, "go on", -1, 0});
    if (random.fraction() < .2)
        planned.push_back({sometime(), "length", 0, random.one_of({1, 3, 8, 20})});
    for (int left = random.one_of({0, 0, 1, 3}); left; left--) {
        when = sometime();
        int who = random.below(count);
        planned.push_back({when, "stall", who, random.one_of({300, 2000, 9000})});
    }
    planned.push_back({now + 2 * length + 60000, "end", 0, 0});
}

// --- the made ones -----------------------------------------------------------------

struct MadeGame {
    const char *name;                       // the mend's that it goes wrong without
    int machines;
    double delay;
    std::vector<Planned> planned;           // from the start on, in milliseconds
};
// Nothing that needn't arrive comes from one to another for so long; the rest comes after it
static int link_for(int to, int milliseconds) { return to | milliseconds << 4; }

static const MadeGame MADE_GAMES[] = {
#include "made_games.h"
};

const char *Game::made_name(int which)
{
    return which >= 0 && which < (int)(sizeof MADE_GAMES / sizeof *MADE_GAMES) ? MADE_GAMES[which].name : 0;
}

int Game::plan_made(int which)
{
    const MadeGame &game = MADE_GAMES[which];
    for (Planned event : game.planned) {
        event.when += now;
        if (event.what == "lies")
            hostile = event.who;
        planned.push_back(event);
    }
    delay = game.delay;
    return game.machines;
}
void Game::plan_length(double length) { planned.push_back({now + 2 * length + 60000, "end", 0, 0}); }

// --- between the machines ---------------------------------------------------------

void Game::deliver(Machine *to, unsigned from, const Bytes &bytes, bool sure)
{
    if (to->gone)
        return;
    if (made) {
        double when = now + delay;
        for (auto &machine : machines) {
            auto until = cut.find({machine->number, to->number});
            if (machine->id == from && until != cut.end() && until->second > now) {
                if (!sure)
                    return;
                when = until->second + delay;
            }
        }
        to->arriving.push_back({when, ++sequence, from, bytes});
        return;
    }
    if (!sure && random.fraction() < loss)
        return;
    double when = now + delay * (0.5 + random.fraction());
    if (sure) {                             // in order
        double &last = last_sure[{from, to->number}];
        when = last = std::max(when + delay * (random.fraction() < loss) * 2, last);
    }
    to->arriving.push_back({when, ++sequence, from, bytes});
}

void Game::deliver_own(Machine *to, const void *message, size_t size)
{
    deliver(to, 0, Bytes((const char *)message, size), true);
}

void Game::send(Machine *from, unsigned to, const Bytes &bytes, bool sure)
{
    // (the original sends no sums, and its games are to be the same)
    int code = 0;
    if (bytes.size() >= 8)
        memcpy(&code, &bytes[4], 4);
    if (!rough && code == PART_SUMS)
        return;
    if (story)
        tell(from, to, bytes, sure);
    if (made && from->number == hostile && bytes.size() >= 12 && ((const int *)bytes.data())[1] == PART_STATE
        && ((const int *)bytes.data())[2] == STATE_HAS) {
        // A turn far ahead with an order of 2's, and then what an honest one tells at the end
        int parts[] = {0, PART_STATE, STATE_HAS, 8 + 10, 1000, 10, 50};
        Bytes lie((const char *)parts, sizeof parts);
        lie += Bytes("\2x", 2);
        const int rest[] = {8, -1, 1};
        lie += Bytes((const char *)rest, sizeof rest);
        int size = (int)lie.size();
        lie.replace(0, 4, (const char *)&size, 4);
        for (auto &machine : machines)
            if (machine->id == to)
                deliver(machine.get(), from->id, lie, sure);
        return;
    }
    if (hostile >= 0) {
        if (last_sent.size() == 32)
            last_sent.erase(last_sent.begin());
        last_sent.push_back(bytes);
    }
    for (auto &machine : machines)
        if (machine.get() != from && (to == 0 || to == machine->id))
            deliver(machine.get(), from->id, bytes, sure);
}

// A machine gone: the connection tells the others, and one that it's the host
void Game::drop(unsigned id, Machine *)
{
    for (auto &machine : machines) {
        if (machine->id != id || machine->gone)
            continue;
        machine->gone = true;
        Machine *first = 0;
        for (auto &other : machines) {
            if (other->gone)
                continue;
            if (!first)
                first = other.get();
            MachineMessage message;
            memset(&message, 0, sizeof message);
            message.type = MESSAGE_DESTROYED;
            message.kind = 1;
            message.id = id;
            deliver_own(other.get(), &message, sizeof message);
        }
        if (first && host == machine.get()) {
            host = first;
            host_changed = true;
            Message message = {MESSAGE_HOST};
            deliver_own(first, &message, sizeof message);
        }
    }
}

// A message told: its parts by their codes, a turn's or an order's by its number
void Game::tell(Machine *from, unsigned to, const Bytes &bytes, bool sure)
{
    fprintf(stderr, "%8.1f   machine %d (turn %d, %x) to %d%s:", now, from->number, from->turn(), from->flags(),
            to ? (int)(to - 0x1000) / 7 : -1, sure ? ", sure" : "");
    const int *words = (const int *)bytes.data();
    size_t size = bytes.size();
    if (size >= 8 && words[1] == -1) {
        words += 2;
        size -= 8;
    }
    while (size >= 8 && words[0] >= 8 && (size_t)words[0] <= size) {
        fprintf(stderr, " %d", words[1]);
        if (words[1] < -1 && words[0] >= 12)
            fprintf(stderr, "(%d", words[2]);
        if (words[1] < -1 && words[0] >= 16)
            fprintf(stderr, " %d", words[3]);
        if (words[1] < -1 && words[0] >= 12)
            fprintf(stderr, ")");
        size -= words[0];
        words = (const int *)((const char *)words + words[0]);
    }
    fprintf(stderr, "\n");
}

// A message that a machine would send only to break the others: one that was
// sent changed here and there, or parts of silly numbers
Bytes Game::made_up(Random &random)
{
    static const int silly[] = {-1, -2, -3, -4, -5, -6, 0, 1, 2, 3, 4, 5, 6, 8, 9, 12, 13, 16, 0x7fffffff, (int)0x80000000,
                                0x10000, 0x7ffffff0, -0x7ffffff0, 255};
    auto number = [&] { return random.fraction() < .7 ? silly[random.below(sizeof silly / sizeof *silly)]
                                                       : (int)random.word(); };
    Bytes bytes;
    if (random.fraction() < .7 && !last_sent.empty()) {
        bytes = last_sent[random.below((unsigned)last_sent.size())];
        for (int left = random.one_of({1, 1, 2, 5}); left; left--) {
            if (bytes.size() < 8)
                break;
            unsigned at = random.below((unsigned)bytes.size() - 3);
            int value;
            switch (random.below(4)) {
            case 0:
                value = number();
                bytes.replace(at & ~3, 4, (const char *)&value, 4);
                break;
            case 1:                         // a little more or less
                memcpy(&value, &bytes[at], 4);
                value += (int)random.below(9) - 4;
                bytes.replace(at, 4, (const char *)&value, 4);
                break;
            case 2:
                bytes.resize(at + 3);
                break;
            default:
                bytes[at] = (char)random.below(256);
            }
        }
    } else {
        for (int left = random.one_of({1, 2, 5, 40}); left; left--) {
            int value = number();
            bytes.append((const char *)&value, 4);
        }
    }
    if (random.fraction() < .8 && bytes.size() >= 4) {      // its own size is right
        int size = (int)bytes.size();
        bytes.replace(0, 4, (const char *)&size, 4);
    }
    return bytes;
}

// --- what happens -------------------------------------------------------------------

void Game::happens(const Planned &planned)
{
    Machine *who = planned.who < 0 ? host : machines[planned.who].get();
    if (planned.what == "end")
        ended = true;
    if (who->gone)
        return;
    if (story)
        fprintf(stderr, "%8.1f %s: machine %d, %d\n", now, planned.what.c_str(), planned.who, planned.value);
    const std::string &what = planned.what;
    if (what == "order") {
        Random bytes(planned.value);
        Bytes order;
        for (int left = bytes.one_of({1, 4, 12, 30, 200}); left; left--)
            order += (char)bytes.below(256);
        if (order[0] == ORDER_SAVE)             // (which only the one that decides may give)
            order[0]++;
        who->order(rough ? who->tag() + order : order);
    } else if (what == "made up") {
        Random random(planned.value);
        Bytes bytes = made_up(random);
        Machine *to = random.fraction() < .5 ? 0 : machines[random.below((unsigned)machines.size())].get();
        if (bytes.size() && to != who)
            send(who, to ? to->id : 0, bytes, random.fraction() < .7);
    } else if (what == "pause order") {
        who->order(who->tag() + Machine::PAUSE);
    } else if (what == "go on") {
        if (who->flags() & (TURNS_PAUSED | TURNS_PAUSE_ASKED))
            who->pause(0);
    } else if (what == "pause") {
        who->pause(planned.value);
    } else if (what == "length") {
        who->set_ticks_a_turn(planned.value);
    } else if (what == "leave") {
        drop(who->id, 0);
    } else if (what == "stall") {
        who->next_tick = std::max(who->next_tick, now) + planned.value;
        who->next_thread = std::max(who->next_thread, now) + planned.value;
        who->stalled = now + planned.value;
    } else if (what == "chat") {
        static const WCHAR text[] = {'l', 'i', 'n', 'e', 0};
        static const ChatText chat = {sizeof chat, 0, text};
        ChatMessage message;
        memset(&message, 0, sizeof message);
        message.type = MESSAGE_CHAT;
        message.chat = &chat;
        deliver_own(who, &message, sizeof message);
    } else if (what == "data") {
        DataMessage message;
        message.type = MESSAGE_DATA;
        message.kind = 1;
        int whose = planned.value % (int)(machines.size() + 1);
        message.id = whose ? machines[whose - 1]->id : 1;
        deliver_own(who, &message, sizeof message);
    } else if (what == "text") {
        who->text();
    } else if (what == "lines") {
        who->take_lines();
    } else if (what == "joined") {
        static const WCHAR name[] = {'j', 'o', 'i', 'n', 'e', 'd', 0};
        MachineMessage message;
        memset(&message, 0, sizeof message);
        message.type = MESSAGE_CREATED;
        message.kind = 1;
        message.id = planned.value;
        message.name = name;
        deliver_own(who, &message, sizeof message);
    } else if (what == "big order") {
        who->order(who->tag() + Bytes(planned.value, 'x'));
    } else if (what == "cut") {
        cut[{planned.who, planned.value & 15}] = now + (planned.value >> 4);
    } else if (what == "stands") {
        still = host->turn();
    } else if (what == "stood") {
        if (host->turn() != still)
            complaint = text("machine %d went from turn %d to %d in a pause", host->number, still, host->turn());
    } else if (what == "drift") {
        who->drift = 1;
    } else if (what == "silent") {
        who->gone = true;                   // and nobody is told
    }
}

void Game::play()
{
    size_t next = 0;
    while (!ended) {
        // What's first: something planned, a tick, a round of a thread, or
        // one woken by a message
        auto first = std::make_tuple(planned[next].when, 0, 0);
        bool any = false;
        for (auto &machine : machines) {
            if (machine->gone)
                continue;
            any = true;
            first = std::min(first, std::make_tuple(machine->next_tick, 1, machine->number));
            first = std::min(first, std::make_tuple(machine->next_thread, 2, machine->number));
            if (!machine->arriving.empty()) {
                double when = std::min_element(machine->arriving.begin(), machine->arriving.end())->when;
                first = std::min(first, std::make_tuple(std::max(when, machine->stalled), 3, machine->number));
            }
        }
        if (!any)
            return;
        now = std::max(now, std::get<0>(first));
        Machine *machine = machines[std::get<2>(first)].get();
        switch (std::get<1>(first)) {
        case 0:
            happens(planned[next++]);
            break;
        case 1:
            machine->tick();
            break;
        default:
            machine->receive(std::get<1>(first) == 3);
        }
    }
}

// --- what's asked of a game -------------------------------------------------------------

// What each player's orders came to, as the machines still there carried them
// out: all it gave, in its order, each once. The last ones of a player that has gone may
// never have arrived
std::string Game::twice_or_missing()
{
    for (auto &machine : machines) {
        if (machine->gone || machine->number == hostile)
            continue;
        if (rough && hostile < 0 && machine.get() == host && !machine->waits_for_none())
            return text("machine %d still waits for orders, state %x", machine->number, machine->flags());
        std::vector<size_t> next(16);
        for (const CarriedOut &order : machine->carried_out) {
            if (order.player < 0 || order.player >= (int)machines.size())
                return text("machine %d carries out an order of player %d", machine->number, order.player);
            if (order.player == hostile)
                continue;
            const std::vector<Bytes> &given = machines[order.player]->given;
            size_t &at = next[order.player];
            if (at < given.size() && given[at] == order.bytes) {
                at++;
                continue;
            }
            size_t which = std::find(given.begin(), given.end(), order.bytes) - given.begin();
            return which == given.size()
                ? text("machine %d, turn %d: an order that player %d never gave", machine->number, order.turn,
                       order.player)
                : text("machine %d, turn %d: order %zu of player %d %s, %zu is next", machine->number, order.turn,
                       which, order.player, which < at ? "again" : "too early", at);
        }
        if (!rough)
            continue;
        for (auto &other : machines)
            if (!other->gone && other->number != hostile && next[other->number] != other->given.size())
                return text("machine %d, turn %d: %zu of player %d's %zu orders carried out, state %x",
                            machine->number, machine->turn(), next[other->number], other->number,
                            other->given.size(), machine->flags());
    }
    return "";
}

// The one that decides at the end, and has for a minute, knows whose world isn't its own, and says it of no other
std::string Game::wrong_worlds()
{
    unsigned right = 0;
    for (auto &machine : machines)
        if (!machine->gone && machine->drift != host->drift)
            right |= 1 << machine->number;
    for (auto &machine : machines) {
        unsigned allowed = drifting == machine->number ? ~0u : drifting >= 0 ? 1u << drifting : 0;
        if (hostile >= 0)
            allowed |= 1 << hostile;
        if (machine->number != hostile && machine->told & ~allowed)
            return text("machine %d finds the worlds of %#x to be others", machine->number, machine->told);
    }
    if (!host->gone && (host->told & right) != right)
        return text("machine %d doesn't find that the worlds of %#x are others, but %#x", host->number, right,
                    host->told);
    return "";
}

std::string Game::wrong()
{
    if (story)
        for (auto &machine : machines) {
            fprintf(stderr, "machine %d%s, turn %d:", machine->number, machine->gone ? ", gone" : "",
                    machine->turn());
            for (const CarriedOut &order : machine->carried_out) {
                const std::vector<Bytes> &given = machines[order.player & 7]->given;
                fprintf(stderr, " %d/%d.%d", order.turn, order.player,
                        (int)(std::find(given.begin(), given.end(), order.bytes) - given.begin()));
            }
            fprintf(stderr, "\n");
        }
    if (!complaint.empty())
        return complaint;
    for (auto &machine : machines)
        if (machine->shown_by_thread)
            return text("machine %d's receiving thread shows texts or gives orders, %d times", machine->number,
                        machine->shown_by_thread);
    if (hostile >= 0 && (host_changed || hostile == 0))
        return "";                          // what it says may count: they needn't agree
    Machine *before = 0;
    for (auto &machine : machines) {
        if (machine->gone || machine->number == hostile)
            continue;
        if (hostile < 0 && machine->refused)
            return text("machine %d finds that %d messages make no sense", machine->number, machine->refused);
        if (before) {
            const std::vector<CarriedOut> &a = before->carried_out, &b = machine->carried_out;
            for (size_t i = 0; i < a.size() && i < b.size(); i++)
                if (!(a[i] == b[i]))
                    return text("machines %d and %d out of step from order %zu, turns %d and %d", before->number,
                                machine->number, i, a[i].turn, b[i].turn);
        }
        before = machine.get();
    }
    std::string worlds = rough ? wrong_worlds() : "";
    return worlds.empty() ? twice_or_missing() : worlds;
}

static unsigned sum(unsigned so_far, const Bytes &bytes)
{
    for (unsigned char c : bytes)
        so_far = (so_far ^ c) * 16777619u;
    return (so_far ^ (unsigned)bytes.size()) * 16777619u;
}

// The game told so that two programs' can be compared: tools/turns_check.py
// makes the same of tools/original_turns.py's
std::string Game::line()
{
    std::string line;
    for (auto &machine : machines) {
        unsigned orders = 2166136261u, messages = 2166136261u;
        for (const CarriedOut &order : machine->carried_out)
            orders = sum(orders, order.bytes);
        for (const Bytes &message : machine->sent)
            messages = sum(messages, message);
        line += text(" %zu:%08x:%zu:%08x", machine->carried_out.size(), orders, machine->sent.size(), messages);
    }
    return line;
}
