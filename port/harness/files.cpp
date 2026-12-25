// Files passed among the machines before a game (src/transfers.cpp), by the
// program's own files and index (tools/netplay.py --files):
//
//   MOON_TEST_FILES=N  in the main menu N files of any size are sent and received in
//                      this one program, with the parts as they are, or changed, and
//                      with names that lead out of the directory. Then it ends:
//                      0, or 1 if a file came otherwise than it was sent, or outside
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <vector>
#include "../platform/files.h"
#include <windows.h>
#include "../../src/gamestate.h"
#include "../../src/index.h"
#include "../../src/state.h"
#include "../../src/turns.h"
#include "../../src/turnlink.h"
#include "../../src/turnparts.h"
#include "../runtime/samegame.h"

extern "C" SessionMachineArray g_session_players;
extern "C" DWORD g_own_player;
extern "C" int __stdcall send_open_file(FileStream *file, int player);  // sent to a player
extern "C" int __stdcall begin_transfer(int number);
extern "C" int __stdcall await_file(int number, int machine, const char *name);
extern "C" int __stdcall give_up_transfer(int number, int machine);

static std::vector<std::string> g_parts;

// Keeps what's sent. Nothing else of it is asked for here
struct KeepingTransport {
    static LONG send(const BYTE *data, DWORD size, int *number)
    {
        g_parts.push_back(std::string((const char *)data, size));
        *number = 77;
        return (LONG)0x8000000a;            // it's on its way
    }
};
class TestTransport : public TurnTransport {
#define NOTHING(slot) LONG __stdcall slot() override { return 0; }
    LONG __stdcall QueryInterface(const GUID &, void **) override { return 0; }
    DWORD __stdcall AddRef() override { return 1; }
    DWORD __stdcall Release() override { return 1; }
    NOTHING(slot_3) NOTHING(slot_4) NOTHING(slot_5) NOTHING(slot_6) NOTHING(slot_7) NOTHING(slot_8)
    LONG __stdcall DestroyPlayer(DWORD) override { return 0; }
    NOTHING(slot_10) NOTHING(slot_11) NOTHING(slot_12) NOTHING(slot_13) NOTHING(slot_14) NOTHING(slot_15)
    NOTHING(slot_16) NOTHING(slot_17) NOTHING(slot_18) NOTHING(slot_19)
    LONG __stdcall GetPlayerData(DWORD, BYTE *, DWORD *, DWORD) override { return -1; }
    NOTHING(slot_21) NOTHING(slot_22) NOTHING(slot_23) NOTHING(slot_24)
    LONG __stdcall Receive(DWORD *, DWORD *, DWORD, BYTE *, DWORD *) override { return TRANSPORT_NO_MESSAGES; }
    LONG __stdcall Send(DWORD, DWORD, DWORD, const BYTE *, DWORD) override { return 0; }
    NOTHING(slot_27) NOTHING(slot_28) NOTHING(slot_29) NOTHING(slot_30) NOTHING(slot_31) NOTHING(slot_32)
    NOTHING(slot_33) NOTHING(slot_34) NOTHING(slot_35) NOTHING(slot_36) NOTHING(slot_37) NOTHING(slot_38) NOTHING(slot_39)
    LONG __stdcall SendChatMessage(DWORD, DWORD, DWORD, ChatText *) override { return 0; }
    NOTHING(slot_41) NOTHING(slot_42) NOTHING(slot_43) NOTHING(slot_44) NOTHING(slot_45)
    LONG __stdcall GetPlayerFlags(DWORD, DWORD *) override { return 0; }
    NOTHING(slot_47) NOTHING(slot_48)
    LONG __stdcall SendEx(DWORD, DWORD, DWORD, const BYTE *data, DWORD size, DWORD, DWORD, int *, int *number) override
    {
        return KeepingTransport::send(data, size, number);
    }
    LONG __stdcall GetMessageQueue(DWORD, DWORD, DWORD, int *count, DWORD *) override { return *count = 0; }
    LONG __stdcall CancelMessage(int, DWORD) override { return 0; }
};

// (rand gives 15 bits)
static int below(int count) { return (rand() << 15 | rand()) % count; }

static std::string content_of(const std::string &path)
{
    std::string all;
    if (FILE *file = fopen(platform::native_path(path.c_str()).c_str(), "rb")) {
        char bytes[4096];
        for (size_t size; (size = fread(bytes, 1, sizeof bytes, file)) > 0;)
            all.append(bytes, size);
        fclose(file);
    }
    return all;
}

static void change(std::vector<std::string> &parts)
{
    static const int silly[] = {-1, 0, 1, 2, 3, 0x7fffffff, (int)0x80000000, -2, 100000};
    std::string &part = parts[below((int)parts.size())];
    switch (below(6)) {
    case 0: part.resize(below((int)part.size() + 1)); break;
    case 1: part += std::string(1 + below(100000), 'x'); break;
    case 2: std::swap(part, parts[below((int)parts.size())]); break;
    case 3: parts.push_back(std::string(part)); break;
    case 4: parts.erase(parts.begin() + below((int)parts.size())); break;
    default:
        if (part.size() >= 20)
            memcpy(&part[12 + 4 * below(2)], &silly[below(sizeof silly / sizeof *silly)], 4);
    }
}

static int test_files(int runs)
{
    static const char *const names[] = {"Levels\\sent.lnd", "Levels\\Other\\sent too.mis", "..\\escaped.txt", "Levels\\..\\..\\escaped.txt",
                                        "/tmp/moon-escaped", "C:\\escaped.txt", "..", "Levels\\.. \\escaped.txt"};
    // (the directories of a path are made by its backslashes, as the index has them)
    const int GOOD_NAMES = 2;
    static TestTransport transport;
    moon_sends_files = true;
    TurnTransport *before = g_turn_transport;
    g_turn_transport = &transport;
    static SessionMachine players[2];
    g_session_players.elements = players;
    g_session_players.count = g_session_players.room = 2;
    g_session_players.elements[0].number = g_own_player = 0x100;
    g_session_players.elements[1].number = 0x200;
    int bad = 0, whole = 0, refused = 0;
    for (int run = 0; run < runs; run++) {
        srand(run);
        std::string sent;
        for (int left = below(4) ? below(60000) : below(4) * 0x2000; left > 0; left--)
            sent += (char)rand();
        const char *source = "U:\\sent.tmp";
        FILE *file = fopen(platform::native_path(source).c_str(), "wb");
        fwrite(sent.data(), 1, sent.size(), file);
        fclose(file);
        g_parts.clear();
        begin_transfer(run);                // a number there isn't
        FileStream *stream = (FileStream *)allocate_cleared(sizeof(FileStream));
        int number = send_open_file(stream->construct_opened(source, MODE_READ, 0, -1), 1);
        begin_transfer(number);
        FileSending *sender = g_transfers.elements[g_transfers.count - 1];
        while (send_next_file_part(sender) > 0)
            ;
        sender->message_on_way = 0;
        give_up_transfer(number, g_own_player);

        bool changed = below(2);
        if (changed)
            for (int left = 1 + below(3); left && g_parts.size(); left--)
                change(g_parts);
        const char *name = names[below(3) ? below(GOOD_NAMES) : below(sizeof names / sizeof *names)];
        await_file(5, 0x200, name);
        FileSending *receiver = g_transfers.elements[g_transfers.count - 1];
        bool good = true, over = false;
        for (const std::string &part : g_parts) {
            if (part.size() < 12)
                continue;                   // (turncheck.cpp refuses it before)
            // (a block of its own, for the sanitizer)
            BYTE *bytes = (BYTE *)malloc(part.size() - 12);
            memcpy(bytes, part.data() + 12, part.size() - 12);
            good = take_file_part(receiver, bytes, (int)part.size() - 12);
            free(bytes);
            over = good && receiver->parts_done == -1;
            if (!good || over)
                break;
        }
        std::string path = receiver->path.buffer->text;
        if (over) {
            whole++;
            std::string there = content_of("U:\\" + path);
            if (!changed && (there != sent || path.find("scaped") != std::string::npos)) {
                bad++;
                printf("files: run %d: %zu bytes sent as %s, %zu came as %s\n", run, sent.size(), name, there.size(),
                       path.c_str());
            }
        } else {
            refused++;
            if (!changed) {
                bad++;
                printf("files: run %d: %zu bytes sent as %s in %zu parts, and refused\n", run, sent.size(), name, g_parts.size());
            }
        }
        give_up_transfer(5, 0x200);
        if (g_transfers.count) {
            bad++;
            printf("files: run %d: %d transfers are left\n", run, g_transfers.count);
            g_transfers.set_size(0, -1, 1);
        }
    }
    std::vector<platform::FileInfo> left;
    platform::list_directory("U:\\Unfinished", &left);
    if (left.size()) {
        bad++;
        printf("files: %zu are left in the temporary directory\n", left.size());
    }
    g_turn_transport = before;
    printf("files: %d sent, %d came whole, %d didn't: %d faults\n", runs, whole, refused, bad);
    return bad != 0;
}

// Each frame, on the main thread
void files_frame()
{
    static const char *runs = getenv("MOON_TEST_FILES");
    if (!runs || g_game_state != GAME_NONE)
        return;
    int bad = test_files(atoi(runs));
    fflush(stdout);
    _exit(bad);
}
