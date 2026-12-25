// The menu's word, as it's first drawn, that two of the game's directories
// have no files, and its setting not to say it again. Lost Souls' own.
#include <windows.h>
#include <string.h>
#include "dialog.h"
#include "widgets.h"
#include "settings.h"
#include "index.h"

extern "C" HINSTANCE g_instance;        // the texts' module
extern "C" int g_missing_files_state;   // 0 the menu isn't drawn yet, 1 it is, 2 it's asked
extern "C" const char LSDAT_007713b8[]; // every file of a directory
extern "C" int g_screen_width;          // the screen's width
extern "C" int g_screen_height;         // and height

enum {
    DIRECTORY_1 = 0x1900,               // the texts in the program: the two directories,
    DIRECTORY_2 = 0x1700,
    SETTINGS_KEY = 0x1f37,              // the settings' key,
    SAY_IT = 0x1f3b,                    // and the setting
    DIALOG = 0x3cb3,
    NOT_AGAIN = 0x418
};

// A text the program has, by its number
static __forceinline void program_text(ByteText *text, unsigned id)
{
    char own[256];
    unsigned length = LoadStringA(g_instance, id, own, 255);
    if (!text->buffer)
        text->make_buffer(length);
    else if (text->buffer->references > 1 || text->buffer->room < length)
        text->reserve_empty(text->buffer->length + length);
    memcpy(text->buffer->text, own, length);
    text->buffer->length = length;
    text->buffer->text[length] = 0;
}

// Whether a directory of the two has no file
extern "C" int __stdcall is_a_directory_empty()
{
    ByteText one;
    one.buffer = 0;
    one.init();
    ByteText two;
    two.buffer = 0;
    two.init();
    ByteText found;
    found.buffer = 0;
    found.init();
    program_text(&one, DIRECTORY_1);
    one.append(LSDAT_007713b8);
    program_text(&two, DIRECTORY_2);
    two.append(LSDAT_007713b8);
    int missing = 1;
    int search = g_index.find_first(one.buffer->text, &found);
    if (search >= 0) {
        g_index.find_close(search);
        search = g_index.find_first(two.buffer->text, &found);
        if (search >= 0) {
            g_index.find_close(search);
            missing = 0;
        }
    }
    found.release();
    two.release();
    one.release();
    return missing;
}

// The dialog's procedure
extern "C" int __stdcall missing_files_message(Dialog *dialog, unsigned message, int id, int param)
{
    if (message == 0 && id == 1) {
        if (((Button *)dialog->control(NOT_AGAIN))->is_checked()) {
            ByteText key;
    key.buffer = 0;
            program_text(&key, SETTINGS_KEY);
            SettingsKey settings(key.buffer->text);
            key.release();
            ByteText name;
    name.buffer = 0;
            program_text(&name, SAY_IT);
            DWORD value = 0;
            RegSetValueExA(settings.player_key, name.buffer->text, 0, REG_DWORD,
                           (const BYTE *)&value, sizeof value);
            name.release();
        }
        dialog->close(-1);
    }
    return default_dialog_procedure(dialog, message, id, param);
}

// Called as the main menu comes up: the second time it says once that files are missing, if they
// are and the player has not said to be told no more
extern "C" void __stdcall warn_of_missing_files()
{
    if (g_missing_files_state == 0) {
        g_missing_files_state = 1;
        return;
    }
    if (g_missing_files_state != 1)
        return;
    g_missing_files_state = 2;
    ByteText key;
    key.buffer = 0;
    program_text(&key, SETTINGS_KEY);
    SettingsKey settings(key.buffer->text);
    key.release();
    ByteText name;
    name.buffer = 0;
    program_text(&name, SAY_IT);
    int say = settings.read_or(name.buffer->text, 1) && is_a_directory_empty();
    name.release();
    if (say) {
        Dialog *dialog = (Dialog *)allocate_cleared(sizeof *dialog);
        if (dialog)
            dialog = dialog->construct();
        dialog->make_from_resource((const char *)(size_t)DIALOG, g_looks[58]);
        dialog->set_procedure(missing_files_message, 0, 1, 0);
        dialog->move_to((dialog->screen_place.left - dialog->screen_place.right + g_screen_width) / 2,
                        (dialog->screen_place.top - dialog->screen_place.bottom + g_screen_height) / 2,
                        -1);
        dialog->set_shown(5);
        if (--dialog->references == 0)
            dialog->deleting_destructor(1);
    }
}
