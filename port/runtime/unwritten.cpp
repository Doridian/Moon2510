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
    void FUN_006b7aa0_twin(int size, int grow, int release);

    const void *table;
    Counted **elements;
    int count;
    int room;
    int step;
};

void CountedArray::FUN_006b7aa0_twin(int size, int grow, int release)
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
class Class_0075a768 { public: static const Vftable vftable; };
class UnusedOrdersArrayBase { public: static const Vftable vftable; };
class TransferArrayBase { public: static const Vftable vftable; };

extern "C" {

extern EmptyArray g_subtitles, g_film_list_names, g_films_after, g_session_players, g_sessions, g_orders_without_turn,
    g_turns, g_unused_orders, g_transfers;

void FUN_005d8df0() { set_vftable(&g_seen_objects, &DrawnObjectArray::vftable); }
void FUN_005d8e70() { set_vftable(&g_seen_effects, &DrawnObjectArray::vftable); }
void FUN_005d8ef0() { set_vftable(&g_seen_first_effects, &DrawnObjectArray::vftable); }
void FUN_0068cb00() { set_vftable(&g_subtitles, &VideoFileArray::vftable); }
void FUN_0068cbb0() { set_vftable(&g_film_list_names, &ByteTextArrayBase::vftable); }
void FUN_0068cc40() { set_vftable(&g_films_after, &ByteTextArrayBase::vftable); }
void FUN_0068fbf0() { set_vftable(&g_session_players, &SessionMachineArrayBase::vftable); }
void FUN_0068fce0() { set_vftable(&g_sessions, &SessionsArrayBase::vftable); }
void FUN_006900a0()
{
    set_vftable(&g_orders_without_turn, &Class_0075a768::vftable);
    set_vftable(&g_turns, &Class_0075a768::vftable);
}
void FUN_00690120() { set_vftable(&g_unused_orders, &UnusedOrdersArrayBase::vftable); }
void FUN_006901e0() { set_vftable(&g_transfers, &TransferArrayBase::vftable); }

// Strings that start as the empty one, which they share
extern ByteText g_shown_texture_name, g_film_to_show, g_lobby_game_name, g_session_room_name, g_session_player_name;
extern WideText g_turn_end_text;

void FUN_005d5490() { g_shown_texture_name.init(); }
void FUN_005d5a30() { g_film_to_show.init(); }
void FUN_0068fe00() { g_lobby_game_name.init(); }
void FUN_00690040() { g_turn_end_text.init(); }
void FUN_006909b0() { g_session_room_name.init(); }
void FUN_00690a10() { g_session_player_name.init(); }

// Arrays of strings, empty. Nothing in src/ uses the last three
extern WideTextArray g_others_lines;
extern ByteTextArray DAT_00a616dc, DAT_00a616c8, DAT_00a616b0;

void FUN_0068ff10() { g_others_lines.construct_empty(); }
void FUN_00690830() { DAT_00a616dc.construct_called(); }
void FUN_006908b0() { DAT_00a616c8.construct_called(); }
void FUN_00690930() { DAT_00a616b0.construct_called(); }

}
