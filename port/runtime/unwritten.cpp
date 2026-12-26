// Functions of the game that src/ hasn't got yet, as far as the start needs
// them. Each goes when src/ has its own: tools/port_link.py takes whichever
// has the address in its name.
#include <windows.h>
#include "../../src/array.h"
#include "../../src/collection.h"
#include "../../src/counted.h"
#include "../../src/mission.h"
#include "../../src/scene.h"
#include "../../src/string.h"

// An array of counted objects set to a size (MFC's SetSize): the same body
// for every such array
struct CountedArray {
    void LS_006b7aa0(int size, int grow, int release);

    const void *table;
    Counted **elements;
    int count;
    int room;
    int step;
};

void CountedArray::LS_006b7aa0(int size, int grow, int release)
{
    if (grow != -1)
        step = grow;
    if (size == 0 && release) {
        if (elements) {
            for (int i = 0; i < count; i++)
                if (elements[i])
                    elements[i]->less();
            free(elements);
            elements = 0;
        }
        room = 0;
        count = 0;
        return;
    }
    if (size > room || !elements) {
        int more = step ? step : count / 8 < 4 ? 4 : count / 8 > 1024 ? 1024 : count / 8;
        int wanted = !elements || size > room + more ? size : room + more;
        elements = (Counted **)realloc(elements, wanted * sizeof *elements);
        room = wanted;
    }
    for (int i = size; i < count; i++)
        if (elements[i])
            elements[i]->less();
    if (size > count)
        memset(elements + count, 0, (size - count) * sizeof *elements);
    count = size;
}

// --- called before WinMain ----------------------------------------------------------
// The start of the game's own static objects, by functions that src/ hasn't got;
// port/starts-left-out.tsv has those that needn't be. The original also has the C
// runtime call the functions that end them, which the port does without: the
// process ends then

// An array that starts empty: but for its vtable all of it is zero already
struct EmptyArray {
    const Vftable *table;
};

class VideoFileArray { public: static const Vftable vftable; };
class SessionMachineArrayBase { public: static const Vftable vftable; };
class SessionsArrayBase { public: static const Vftable vftable; };
class Class_0073cce0 { public: static const Vftable vftable; };
class UnusedOrdersArrayBase { public: static const Vftable vftable; };
class TransferArrayBase { public: static const Vftable vftable; };

extern "C" {

extern EmptyArray g_subtitles, g_film_list_names, g_films_after, g_session_players, g_sessions, g_orders_without_turn,
    g_turns, g_unused_orders, g_transfers;

void FUN_005cd8f0() { set_vftable(&g_seen_objects, &DrawnObjectArray::vftable); }
void FUN_005cd970() { set_vftable(&g_seen_effects, &DrawnObjectArray::vftable); }
void FUN_005cd9f0() { set_vftable(&g_seen_first_effects, &DrawnObjectArray::vftable); }
void FUN_00679170() { set_vftable(&g_subtitles, &VideoFileArray::vftable); }
void FUN_00679230() { set_vftable(&g_film_list_names, &ByteTextArrayBase::vftable); }
void FUN_006792c0() { set_vftable(&g_films_after, &ByteTextArrayBase::vftable); }
void FUN_0067c160() { set_vftable(&g_session_players, &SessionMachineArrayBase::vftable); }
void FUN_0067c250() { set_vftable(&g_sessions, &SessionsArrayBase::vftable); }
void FUN_0067c620()
{
    set_vftable(&g_orders_without_turn, &Class_0073cce0::vftable);
    set_vftable(&g_turns, &Class_0073cce0::vftable);
}
void FUN_0067c6c0() { set_vftable(&g_unused_orders, &UnusedOrdersArrayBase::vftable); }
void FUN_0067c790() { set_vftable(&g_transfers, &TransferArrayBase::vftable); }

// Strings that start as the empty one, which they share
extern ByteText g_shown_texture_name, g_film_to_show, g_lobby_game_name, g_session_room_name, g_session_player_name;
extern WideText g_turn_end_text;

void FUN_005ca150() { g_shown_texture_name.init(); }
void FUN_005ca650() { g_film_to_show.init(); }
void FUN_0067c370() { g_lobby_game_name.init(); }
void FUN_0067c5c0() { g_turn_end_text.init(); }
void FUN_0067ced0() { g_session_room_name.init(); }
void FUN_0067cf30() { g_session_player_name.init(); }

// Arrays of strings, empty. Nothing in src/ uses the last three
extern WideTextArray g_others_lines;
extern ByteTextArray DAT_00a3e6c8, DAT_00a3e6b0, DAT_00a3e698;

void FUN_0067c480() { g_others_lines.construct_empty(); }
void FUN_0067cd50() { DAT_00a3e6c8.construct_called(); }
void FUN_0067cdd0() { DAT_00a3e6b0.construct_called(); }
void FUN_0067ce50() { DAT_00a3e698.construct_called(); }

}
