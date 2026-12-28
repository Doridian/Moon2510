// The setup's messages (port/runtime/setupcheck.cpp) by the thousand: good ones, which
// have to be let through, and the same with things changed, of which those that
// are let through have to be ones that the game can read without harm
// (tools/setup_check.py; docs/NETPLAY.md, "What's checked").
#include <set>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <windows.h>
#include <zlib.h>
#undef min
#undef max
#include "../turns/random.h"
#include "../../runtime/received.h"
#include "../../runtime/samegame.h"

typedef std::string Bytes;

BYTE moon_program_sum[20] = {'p', 'r', 'o', 'g', 'r', 'a', 'm'};
static int g_other_programs;            // how often another version was told of
void moon_tell_other_program(const BYTE *) { g_other_programs++; }

static bool g_tells;
void moon_refused(const char *format, ...)
{
    if (!g_tells)
        return;
    va_list arguments;
    va_start(arguments, format);
    vprintf(format, arguments);
    printf("\n");
    va_end(arguments);
}

static Bytes packed(const Bytes &bytes)
{
    uLongf size = compressBound(bytes.size());
    Bytes out(size, 0);
    compress2((Bytef *)&out[0], &size, (const Bytef *)bytes.data(), bytes.size(), 6);
    out.resize(size);
    return out;
}

static Bytes number(int value) { return Bytes((const char *)&value, 4); }
static Bytes some_id(Random &random)
{
    Bytes id;
    for (int i = 0; i < 16; i++)
        id += (char)random.below(256);
    return id;
}
static Bytes text(const char *characters) { return number((int)strlen(characters)) + characters; }

static const int SUMS = sizeof(GameSums);

// --- good ones --------------------------------------------------------------------

static const int PLAYER = 0x51;

static Bytes guest_message(Random &random)
{
    int kind = random.one_of({1, 2, 4, 8, 0x10, 0x20, 0x40});
    Bytes message = number(PLAYER) + number(kind);
    switch (kind) {
    case 1:
        message += (char)((int)random.below(16) - 1);
        message += (char)random.below(4);
        break;
    case 2:
        message += some_id(random) + number(random.below(0xa0));
        break;
    case 4:
    case 0x10:
    case 0x20:
        message += number(random.below(5));
        break;
    case 0x40:
        int count = random.one_of({0, 1, 7, 100});
        message += number(count);
        for (int i = 0; i < count; i++)
            message += some_id(random);
    }
    return message;
}

struct State {
    Bytes bytes;
    int scripts;
};

static State host_state(Random &random)
{
    State state;
    int players = random.one_of({1, 2, 5, 15}), scripts = random.one_of({0, 1, 4});
    int kind = random.one_of({0, 0, 2});
    Bytes places, races;
    std::vector<int> numbers;
    for (int i = 0; i < 15; i++) {
        numbers.push_back(i < players ? 0x100 + i : random.fraction() < .5 ? 0 : (int)random.below(2 + scripts));
        races += (char)random.below(4);
    }
    for (int i = 14; i > 0; i--)            // (as the host's own list has them, in any order)
        std::swap(numbers[i], numbers[random.below(i + 1)]);
    for (int who : numbers)
        places += number(who);
    int choices = random.one_of({0, 4, 500}), files = 3 + scripts + random.one_of({0, 2, 20});
    state.scripts = scripts;
    state.bytes = Bytes((const char *)moon_program_sum, sizeof moon_program_sum);
    while (state.bytes.size() < SUMS)
        state.bytes += (char)random.below(256);
    state.bytes += random.fraction() < .2 ? text("") + text("") : text("\"A map\" (Map)") + text("\"A game\"");
    state.bytes += text(random.one_of({0, 1}) ? "A mod, another" : "");
    state.bytes += text(random.one_of({0, 1}) ? "0123456789abcdef0123456789abcdef 7146 00001bea Our game" : "");
    state.bytes += some_id(random) + number(random.below(1000)) + number(kind) + places + races + number(choices)
        + Bytes(choices, 'c') + number(scripts) + number(files);
    for (int i = 0; i < files; i++)
        state.bytes += some_id(random);
    for (int i = 0; i < players; i++)
        state.bytes += number(0x10 + i) + text(random.one_of({0, 1}) ? "a player" : "");
    state.bytes += number(0);
    if (kind == 2) {
        state.bytes += number(0x28) + number(5) + number(20);
        return state;
    }
    for (int left = random.one_of({0, 1, 6}); left; left--) {
        int told = 1 + random.below(5);
        state.bytes += number(0x10 + random.below(players)) + number(told);
        if (told == 1)
            state.bytes += number(3) + number(1) + text("a map");
        if (told == 4)
            state.bytes += number(3) + number(1) + some_id(random) + text("a map");
        if (told == 2)
            state.bytes += some_id(random);
        if (told == 3)
            state.bytes += number(3);
    }
    state.bytes += number(0);
    return state;
}

// --- changed ----------------------------------------------------------------------------

static Bytes changed(Bytes bytes, Random &random)
{
    static const int silly[] = {-1, 0, 1, 2, 3, 5, 14, 15, 16, 17, 0xff, 0x100, 0x10e, 0x10f, 0x110, 0x7fffffff,
                                (int)0x80000000, 0xffff, 0x10000, 0x20000000, 0x10000000};
    for (int left = random.one_of({1, 1, 2, 6}); left; left--) {
        unsigned at = random.below((unsigned)bytes.size());
        int value = random.fraction() < .8 ? silly[random.below(sizeof silly / sizeof *silly)] : (int)random.word();
        switch (random.below(5)) {
        case 0:
        case 1:
            at &= ~3;
            bytes.replace(at, 4, number(value));
            break;
        case 2:
            bytes[at] = (char)random.below(256);
            break;
        case 3:
            bytes.resize(at + 1);
            break;
        default:
            bytes.insert(at & ~3, number(value));
        }
    }
    return bytes;
}

// --- read as the game does (src/setupnetwork.cpp, src/sessiongame.cpp), each step asked for sense -------

struct Reader {
    const Bytes &bytes;
    size_t at = 0;
    const char *wrong = 0;

    void ask(bool good, const char *what)
    {
        if (!good && !wrong)
            wrong = what;
    }
    Bytes take(size_t size)
    {
        ask(at <= bytes.size() && size <= bytes.size() - at, "reads past the end");
        if (wrong)
            return Bytes(size < 100000 ? size : 0, 0);
        at += size;
        return bytes.substr(at - size, size);
    }
    int take_number()
    {
        int value;
        memcpy(&value, take(4).data(), 4);
        return value;
    }
    Bytes take_text()
    {
        int length = take_number();
        ask(length >= 0 && length < 256, "a text's length");
        return wrong ? Bytes() : take(length);
    }
};

static const char *guest_harm(const Bytes &message)
{
    Reader in = {message};
    in.ask(in.take_number() == PLAYER, "another's message");
    switch (in.take_number()) {
    case 1: {
        int place = (signed char)in.take(1)[0];
        in.take(1);
        in.ask(place < 15, "a place there isn't");
        break;
    }
    case 2:
        in.take(16);
        in.take_number();
        break;
    case 4:
    case 0x10:
    case 0x20:
        in.take_number();
        break;
    case 0x40: {
        int count = in.take_number();
        in.ask(count >= 0 && count < 100000, "a count");
        for (int i = 0; i < count && !in.wrong; i++)
            in.take(16);
    }
    }
    return in.wrong;
}

// The sums, and the names that are shown
static void take_names(Reader *in)
{
    in->ask(!memcmp(in->take(sizeof moon_program_sum).data(), moon_program_sum, sizeof moon_program_sum), "another program's");
    in->take(SUMS - sizeof moon_program_sum);
    for (int i = 0; i < 4; i++)         // the map, the kind of game, the mods and the save
        for (char c : in->take_text())
            in->ask((BYTE)c >= ' ' && c != '<' && c != '>', "a name that can't be shown");
}

static const char *host_harm(const Bytes &message, int scripts)
{
    Reader in = {message};
    take_names(&in);
    in.take(16);
    in.take_number();
    int state = in.take_number(), places[15];
    for (int &who : places)
        who = in.take_number();
    in.take(15);
    int choices = in.take_number();
    in.ask(choices >= 0 && choices <= 0x100000, "the size of the choices");
    if (!in.wrong)
        in.take(choices);
    int of_scripts = in.take_number(), files = in.take_number();
    if (state == 4 || state == 5)
        return in.wrong;
    in.ask(of_scripts == scripts, "other scripts than before");
    in.ask(files >= 3 + of_scripts && files < 100000, "too few files");
    for (int i = 0; i < files && !in.wrong; i++)
        in.take(16);
    std::set<int> players;
    for (int player; !in.wrong && (player = in.take_number());) {
        in.ask(players.insert(player).second, "a player twice");
        in.take_text();
    }
    int count = (int)players.size();
    in.ask(count <= 15, "too many players");
    std::set<int> placed;
    for (int who : places) {
        in.ask(who >= -1 && (who < 2 + of_scripts || who >= 0x100 && who < 0x100 + count), "nobody's place");
        in.ask(who < 0x100 || placed.insert(who).second, "a player in two places");
    }
    if (state == 2 || state == 3) {
        in.ask((int)placed.size() == count, "a player without a place");
        in.ask(in.take_number() >= 0, "the ticks between messages");
        in.ask(in.take_number() > 0, "a turn's ticks");
        in.ask(in.take_number() > 0, "a second's ticks");
        return in.wrong;
    }
    while (!in.wrong && in.take_number()) {
        switch (in.take_number()) {
        case 4:
        case 1: {
            bool again = false;
            int told;
            memcpy(&told, message.data() + in.at - 4, 4);
            again = told == 4;
            in.take_number();
            in.take_number();
            if (again)
                in.take(16);
            in.ask(in.take_text().find_first_of(Bytes("\\/:.\0", 5)) == Bytes::npos, "a file's name");
            break;
        }
        case 2:
            in.take(16);
            break;
        case 3:
            in.take_number();
            break;
        case 5:
            break;
        default:
            in.ask(false, "something else told");
        }
    }
    return in.wrong;
}

// The bytes alone in a block, so that the sanitizer sees a byte read too many
template <class Asked>
static bool asked_of(const Bytes &bytes, Asked asked)
{
    BYTE *block = (BYTE *)malloc(bytes.size());
    memcpy(block, bytes.data(), bytes.size());
    bool good = asked(block, (int)bytes.size());
    free(block);
    return good;
}

int main(int count, char **arguments)
{
    int first = count > 1 ? atoi(arguments[1]) : 0, runs = count > 2 ? atoi(arguments[2]) : 10000;
    int bad = 0, let = 0;
    auto fault = [&](int seed, const char *what, const char *why) {
        if (bad++ < 10)
            printf("%d: %s: %s\n", seed, what, why);
    };
    for (int seed = first; seed < first + runs; seed++) {
        Random random(seed);
        auto guest = [](const BYTE *b, int size) { return moon_guest_message_is_good(b, size, PLAYER); };
        Bytes message = guest_message(random);
        if (!asked_of(packed(message), guest))
            fault(seed, "a guest's", "a good one refused");
        State state = host_state(random);
        int scripts = random.fraction() < .5 ? -1 : state.scripts;
        auto host = [&](const BYTE *b, int size) { return moon_host_state_is_good(b, size, scripts); };
        g_tells = true;
        if (!asked_of(packed(state.bytes), host))
            fault(seed, "the host's", "a good one refused");
        // Another version's: told as that, and nothing else of it read
        g_other_programs = 0;
        Bytes others = state.bytes.substr(0, 20 + random.below(200));
        others[random.below(20)] ^= 1 + random.below(255);
        if (asked_of(packed(others), host) || g_other_programs != 1)
            fault(seed, "the host's", "another version's isn't told as that");
        g_tells = false;
        for (int i = 0; i < 20; i++) {
            Bytes other = changed(message, random);
            if (asked_of(packed(other), guest)) {
                let++;
                if (const char *harm = guest_harm(other))
                    fault(seed, "a guest's", harm);
            }
            other = changed(state.bytes, random);
            if (asked_of(packed(other), host)) {
                let++;
                Reader in = {other};
                take_names(&in);
                in.take(16 + 4 + 4 + 60 + 15);
                int choices = in.take_number();
                if (!in.wrong && choices >= 0 && (size_t)choices < other.size())
                    in.take(choices);
                int its = in.take_number();
                if (const char *harm = host_harm(other, scripts < 0 ? its : scripts))
                    fault(seed, "the host's", harm);
            }
            // Broken as it's packed
            other = changed(packed(random.fraction() < .5 ? message : state.bytes), random);
            asked_of(other, guest);
            asked_of(other, host);
        }
    }
    // What unpacks to far more than anything there is
    if (asked_of(packed(Bytes(64 << 20, 0)), [](const BYTE *b, int size) { return moon_host_state_is_good(b, size, -1); }))
        fault(-1, "the host's", "64 MB of nothing let through");
    static const struct {
        const char *path;
        bool inside;
    } paths[] = {{"Levels\\map.lnd", true}, {"map.lnd", true}, {"a\\b/c..d", true}, {"", true}, {"..\\map", false},
                 {"Levels\\..\\..\\map", false}, {"/etc", false}, {"\\\\there\\map", false}, {"C:map", false},
                 {"Levels/.. /x", false}, {"Levels\\..", false}, {"Levels\\...\\x", false}, {".", false}};
    for (auto &path : paths)
        if (moon_path_stays_inside(path.path) != path.inside)
            fault(-1, path.path, path.inside ? "refused" : "let through");
    printf("setup: %d good messages of each and %d changed ones, %d of these let through: %d faults\n", runs, runs * 60,
           let, bad);
    return bad != 0;
}
