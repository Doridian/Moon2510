// The map editor's window of the players (players_window_procedure): each one's race, and
// whether it's to be removed.
#include <windows.h>
#include "editor.h"
#include "editorwidgets.h"
#include "windowmessages.h"

extern "C" const char g_editor_player_key[];  // "translateEditorPlayer"
extern "C" const char DAT_00748784[];   // "translateRaceUCS"
extern "C" const char DAT_00748798[];   // "translateRaceED"
extern "C" const char DAT_007487a8[];   // "translateRaceLC"
extern "C" const char DAT_007547b4[];   // "translateEditorDelete"
extern "C" const char g_dialog_button_cancel_key[];  // "translateDialogButtonCancel"
extern "C" const char DAT_0075479c[];   // "translateDialogButtonOK"
extern "C" const WCHAR g_wide_integer_format[];  // %d
extern "C" const char g_empty_text[];

extern "C" UnitCommand *g_players_command;  // the command it gives as it's closed: held

const int PLAYERS = 16;
const int IN_COLUMN = 8;                // the players in the first of the two columns
const int RACES = 3;                    // numbered from 1

const unsigned RADIO = 9;               // a button of which only one in its group is pressed
const int BUTTON_RACE = 0x51b;          // three a player, for those there are
const int BUTTON_REMOVE = 0x560;        // one a player, by its number

static __forceinline SIZE measure_named(WideText &text, const char *key, int look)
{
    look_up_text(&text, key);
    return measure(text, look);
}

// A place moved to the right of itself
static __forceinline void step_right(RECT &place, int width)
{
    place.left = place.right;
    place.right += width;
}

static __forceinline void make_named_label(WideText &text, const char *key, const RECT &place, Window *window)
{
    look_up_text(&text, key);
    make_label(text.buffer->text, VISIBLE, place, window);
}

// The window's controls: a line a player, in two columns if there are many,
// and the two buttons under them
static __forceinline void make_controls(Dialog *window, unsigned players)
{
    RECT place = {0, 0, 0, 0};
    RECT client = window->shown_place_called();
    WideText text;
    text.init();
    g_players_command = 0;
    SIZE player = measure_named(text, g_editor_player_key, LOOK_LABEL);
    int race_width = measure_named(text, DAT_00748784, LOOK_LABEL).cx;
    SIZE remove = measure_named(text, DAT_007547b4, LOOK_LABEL);
    int high = remove.cy;
    int remove_width = remove.cx + remove.cx / 2;
    int gap = (client.right - race_width * RACES - player.cx - client.left - remove_width) / 2;
    if (players > IN_COLUMN)
        gap /= 3;

    int left = client.left + gap;
    place.left = left;
    place.top = client.top + high;
    place.right = left + player.cx;
    place.bottom = place.top + high;
    make_named_label(text, g_editor_player_key, place, window);
    step_right(place, race_width);
    make_named_label(text, DAT_00748784, place, window);
    step_right(place, race_width);
    make_named_label(text, DAT_00748798, place, window);
    step_right(place, race_width);
    make_named_label(text, DAT_007487a8, place, window);
    step_right(place, race_width);

    int button = 0;
    for (int i = 0; i < PLAYERS; i++) {
        if (!g_players[i])
            continue;
        int above = place.top;
        if (button == IN_COLUMN * RACES) {
            left = place.right + high;
            above = client.top + high;
        }
        place.left = left;
        place.right = left + player.cx;
        place.top = above + high + high / 2;
        place.bottom = place.top + high;
        TextControl *number = (TextControl *)allocate_cleared(sizeof(TextControl));
        number = number ? number->construct() : 0;
        format_wide(&text, g_wide_integer_format, i);
        number->make_text(text.buffer->text, VISIBLE | 1, &place, window, 0, g_looks[LOOK_LABEL]);
        step_right(place, race_width);
        new_button()->make_button(g_empty_text, VISIBLE | FIRST | RADIO, &place, window, BUTTON_RACE + button, 0);
        step_right(place, race_width);
        new_button()->make_button(g_empty_text, VISIBLE | RADIO, &place, window, BUTTON_RACE + 1 + button, 0);
        step_right(place, race_width);
        new_button()->make_button(g_empty_text, VISIBLE | RADIO, &place, window, BUTTON_RACE + 2 + button, 0);
        step_right(place, remove_width);
        Button *removed = new_button();
        look_up_text(&text, DAT_007547b4);
        removed->make_by_text(text.buffer->text, VISIBLE | KEPT_DOWN, &place, window, BUTTON_REMOVE + i, 0);
        ((Button *)window->control(BUTTON_RACE - 1 + button + g_players[i]->race))->set_checked(1);
        button += RACES;
    }

    place.top = client.bottom - high * 2;
    place.bottom = place.top + high;
    int look_height = g_looks[LOOK_BUTTON]->height;
    place.bottom = look_height < 0 ? place.bottom - look_height : place.top + look_height;
    SIZE cancel = measure_named(text, g_dialog_button_cancel_key, LOOK_LABEL);
    look_up_text(&text, DAT_0075479c);
    int width = cancel.cx > measure(text, LOOK_LABEL).cx ? cancel.cx : measure(text, LOOK_LABEL).cx;
    width += width / 4;
    place.left = (client.right - width * 2 - cancel.cy - client.left) / 2 + client.left;
    place.right = place.left + width;
    new_button()->make_by_text(text.buffer->text, VISIBLE, &place, window, 1, 0);
    place.left = place.right + cancel.cy;
    place.right = place.left + width;
    look_up_text(&text, g_dialog_button_cancel_key);
    new_button()->make_by_text(text.buffer->text, VISIBLE, &place, window, 2, 0);
    text.release();
}

// The players' races set, and the ones to remove given as a command
static __forceinline void take_choices(Dialog *window)
{
    int removed = 0;
    int button = BUTTON_RACE;
    for (Player **player = g_players; player < g_players + PLAYERS; player++)
        if (*player) {
            for (int race = 1; race <= RACES; race++)
                if (((Button *)window->control(button + race - 1))->is_checked()) {
                    (*player)->race = race;
                    break;
                }
            button += RACES;
        }
    for (int i = 0; i < PLAYERS; i++)
        if (g_players[i] && ((Button *)window->control(BUTTON_REMOVE + i))->is_checked())
            removed |= 1 << i;
    g_players_command = new_command();
    g_players_command->type = COMMAND_PLAYERS;
    g_players_command->parameter = removed;
}

extern "C" int __stdcall players_window_procedure(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case TOLD_USED:                             // a button
        if (id == 1) {
            take_choices(window);
            window->close(-1);
        } else if (id == 2)
            window->close(-1);
        break;
    case TOLD_OPENED:                             // made: the parameter is how many players there are
        make_controls(window, param);
        break;
    case TOLD_CLOSED:                             // closed
        if (g_players_command)
            queue_command(g_players_command);
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}
