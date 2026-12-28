// The dialog where a game is saved or loaded (src/dialog.h's
// FilesDialog): its files by their titles, and the questions it asks
// before it replaces, deletes or loads one.
#include "dialog.h"
#include "dialogtext.h"
#include "index.h"
#include "playerdir.h"
#include "stream.h"
#include "gamestate.h"
#include "windowmessages.h"
#include "../port/runtime/savedplay.h"

// The dialog's controls
enum {
    TITLE_ID = 0x499,                   // the saved game's title, to edit
    GAMES_ID = 0x559,                   // the list of the saved games
    LOAD_ID = 0x55a,
    SAVE_ID = 0x9d84,
    DELETE_ID = 0x9d95,
};

extern "C" int g_game_state;            // the game's state: 4 in the menus
static CountedObject *const g_null_object_pages = 0;  // 0, in .rdata

extern "C" int g_save_question_answer;  // the answer to the question: -1 none yet, 6 yes
extern "C" NumberArray g_save_numbers; // the saves' numbers
extern "C" BYTE g_fill_file_list_statics, g_do_answered_statics, g_ask_statics, g_load_chosen_statics,
    g_save_chosen_statics;
extern "C" int g_save_numbers_seen[20001];  // the numbers seen

// The saves: one loaded, saved with a title, deleted; its time;
// what's wrong with one (0 nothing, 1 the land has changed, its name in
// land; 2 another version, 3 and 4 a file missing); a title for a new one;
// the number in a file's name, or -1
extern "C" int load_game_called(const char *file, int takes_copy);
extern "C" int save_game_called(const char *file, const WCHAR *title, int keeps_copy);
extern "C" int remove_saved_game(const char *file);
extern "C" int read_save_time(const char *file, SYSTEMTIME *out);
extern "C" BYTE check_saved_game(const char *file, ByteText *land);
extern "C" void make_timed_game_title(WideText *out);

// A string passed by value: a copy, which who gets it lets go of
struct Passed_text : public ByteText {
    inline Passed_text(const ByteText &text)
    {
        *(Buffer *volatile *)&buffer = 0;
        buffer = text.buffer;
        buffer->references++;
    }
    // as the one it's given to has it (src/saved.cpp)
    Passed_text(const Passed_text &other) { copy(&other); }
};
extern "C" int saved_game_number(Passed_text file);

extern "C" int is_paused();             // whether the game is paused
extern "C" void pause_game(int paused);
extern "C" int show_menu_page(int menu);
extern "C" int show_message(const WCHAR *text);              // a text to the console

// The window behind closed, if it's open, and let go of
static inline void close_behind(FilesDialog *dialog)
{
    if (dialog->over && dialog->over->is_window_open())
        dialog->over->close(-1);
    Dialog *none = 0;
    if (dialog->over)
        dialog->over->give_up();
    dialog->over = none;
}

// A string's constructor: 0, then the empty string
template <class Text>
static inline void construct(Text &text)
{
    *(typename Text::Buffer *volatile *)&text.buffer = 0;
    text.init();
}

// And its destructor
template <class Text>
static inline void destruct(Text &text)
{
    text.release();
    text.buffer = 0;
}

FilesDialog *FilesDialog::construct()
{
    Dialog::construct();
    over = 0;
    start_array(file_names);
    start_array(file_titles);
    ::construct(first_title);
    ::construct(file_to_load);
    question = 0;
    paused_game = 0;
    set_vftable(this, &FilesDialog::vftable);
    is_new_file = 1;
    return this;
}

// The destructor of an array of strings, inline
template <class Strings>
static inline void destroy_elements(Strings &array)
{
    if (array.elements) {
        destruct_strings(array.elements, array.count);
        deallocate(array.elements);
        array.elements = 0;
    }
    set_vftable(&array, &ArrayRoot::vftable);
}

static inline void destroy_strings(FileNameArray &array)
{
    set_vftable(&array, &ByteTextList::vftable);
    destroy_elements(array);
}
static inline void destroy_strings(WideTextArray &array)
{
    set_vftable(&array, &WideTextArrayBase::vftable);
    destroy_elements(array);
}

FilesDialog *FilesDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &FilesDialog::vftable);
    ::destruct(file_to_load);
    ::destruct(first_title);
    destroy_strings(file_titles);
    destroy_strings(file_names);
    if (over)
        over->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

FileNameArray *FileNameArray::deleting_destructor(unsigned flags)
{
    destroy_strings(*this);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int files_dialog_procedure(Dialog *window, unsigned message, int id, int param);

extern "C" FilesDialog *open_files_dialog(int load, int number, Dialog *over)
{
    FilesDialog *dialog = (FilesDialog *)allocate_cleared(sizeof(FilesDialog));
    if (dialog)
        dialog = dialog->construct();
    else
        dialog = 0;
    dialog->is_loading = load;
    dialog->menu_result = number;
    if (over) {
        Dialog *behind = dialog->over;
        dialog->over = over;
        over->references++;
        if (behind && --behind->references == 0)
            behind->deleting_destructor(1);
    } else
        close_behind(dialog);
    if (!dialog->is_loading)
        dialog->make_from_resource((const char *)0x9d, 0);
    else
        dialog->make_from_resource((const char *)0x3caa, 0);
    dialog->set_procedure(files_dialog_procedure, 0, 1, 0);
    if (number == -1) {
        POINT place;
        middle_of_free_screen(dialog->screen_place.right - dialog->screen_place.left,
                              dialog->screen_place.bottom - dialog->screen_place.top, &place);
        dialog->move_to(place.x, place.y, -1);
        dialog->set_shown(5);
    }
    return dialog;
}

int FilesDialog::own_class_bits()
{
    return 22;
}

extern "C" int files_dialog_procedure(Dialog *window, unsigned message, int id, int param)
{
    FilesDialog *dialog = (FilesDialog *)window;
    switch (message) {
    case TOLD_OPENED:
        dialog->fill_list();
        return 1;
    case TOLD_CLOSED:
        if (dialog->paused_game && is_paused()) {
            dialog->paused_game = 0;
            pause_game(0);
        }
        if (dialog->is_loading == 1) {
            if (!dialog->is_new_file && dialog->file_to_load.buffer->length > 0
                && load_game_called(dialog->file_to_load.buffer->text, 1)) {
                close_behind(dialog);
                return 1;
            }
            close_behind(dialog);
            if (g_game_state == GAME_NONE) {
                if (dialog->menu_result == -1)
                    dialog->menu_result = 0;
                show_menu_page(dialog->menu_result);
                return 1;
            }
        }
        return 1;
    case TOLD_USED:
        switch ((unsigned)id) {
        case 2:
            dialog->is_new_file = 1;
            dialog->close(-1);
            return 1;
        case LOAD_ID:
            dialog->load_chosen();
            return 1;
        case SAVE_ID:
            dialog->save_chosen();
            return 1;
        case DELETE_ID: {
            int index = dialog->file_list->selection();
            if (index != -1) {
                dialog->asked_entry = index;
                dialog->ask(2, &dialog->file_titles.at(index));
                return 1;
            }
            break;
        }
        }
        return 1;
    case WM_LBUTTONDBLCLK:
        if (id == GAMES_ID && dialog->file_list->selection() != -1) {
            if (!dialog->is_loading)
                dialog->save_chosen();
            else
                dialog->load_chosen();
        }
        return 1;
    case WM_TIMER:
        if (!dialog->do_answered())
            default_dialog_procedure(dialog, WM_TIMER, id, param);
        return 1;
    case WM_KEYUP: {
        unsigned key = param & 0xff;
        if (key == 8) {
            int index = dialog->file_list->selection();
            int focus;
            if (index != -1 && dialog->focus_child(&focus) == dialog->file_list) {
                dialog->asked_entry = index;
                dialog->ask(2, &dialog->file_titles.at(index));
            }
        } else if (key == 0x1b) {
            if (!dialog->is_loading && dialog->file_list->selection() != -1) {
                dialog->file_list->select_line(-1);
                return 1;
            }
            dialog->is_new_file = 1;
            dialog->close(-1);
        } else if (key == 13) {
            if (!dialog->is_loading)
                dialog->save_chosen();
        } else
            default_dialog_procedure(dialog, WM_KEYUP, id, param);
        return 1;
    }
    case TOLD_LINE_CHOSEN:
        if (id == GAMES_ID && !dialog->is_loading) {
            int index = dialog->file_list->selection();
            if (index != -1) {
                Control *title = (Control *)dialog->control(TITLE_ID);
                if (title)
                    title->set_text(&dialog->file_titles.at(index));
            }
        }
    default:
        default_dialog_procedure(window, message, id, param);
        return 1;
    }
}

STATIC_TEXT(g_new_save_title_text, destruct_new_save_title_text)
STATIC_TEXT(g_console_save_message_in_savedialog_1_text, destruct_console_save_message_in_savedialog_1_text)
STATIC_TEXT(g_changed_save_title_text, destruct_changed_save_title_text)

// Whether a string is a text
static inline int is_text(const WideText &string, const WCHAR *text)
{
    if (wcslen(text) != string.buffer->length)
        return 0;
    return wcscmp(string.buffer->text, text) == 0;
}

// MFC's RemoveAt, inline
template <class Strings>
static inline void remove_string(Strings &array, int index)
{
    int move = array.count - (index + 1);
    destruct_strings(array.elements + index, 1);
    if (move)
        memcpy(&array.elements[index], &array.elements[index + 1], move * sizeof *array.elements);
    array.count--;
}

int FilesDialog::do_answered()
{
    if (question) {
    if (g_save_question_answer != -1) {
    if (g_save_question_answer == 6) {
        int index = file_list->selection();
        if (index == asked_entry) {
            if (question == 1) {
                START_STATIC(g_new_save_title_text, g_do_answered_statics, 1, destruct_new_save_title_text)
                Control *title = (Control *)control(TITLE_ID);
                title->get_text(&g_new_save_title_text);
                if (moon_is_network_game()) {
                    moon_ask_for_save(SAVED_BY_HAND, g_new_save_title_text.buffer->text);
                } else if (save_game_called(file_names.at(index).buffer->text,
                                     g_new_save_title_text.buffer->text, 1)) {
                    START_STATIC(g_console_save_message_in_savedialog_1_text, g_do_answered_statics, 2,
                                 destruct_console_save_message_in_savedialog_1_text)
                    look_up(g_console_save_message_in_savedialog_1_text, "translateConsoleSaveMessage");
                    show_message(g_console_save_message_in_savedialog_1_text.buffer->text);
                }
            } else if (question == 2) {
                if (moon_is_network_game() ? moon_delete_saved_game(saved_game_number(*file_names.at_called(index)))
                                           : remove_saved_game(file_names.at(index).buffer->text)) {
                    if (!is_loading) {
                        Control *title = (Control *)control(TITLE_ID);
                        if (title) {
                            START_STATIC(g_changed_save_title_text, g_do_answered_statics, 4,
                                         destruct_changed_save_title_text)
                            title->get_text(&g_changed_save_title_text);
                            if (is_text(g_changed_save_title_text, file_titles.at(index).buffer->text))
                                title->set_text(&first_title);
                        }
                    }
                    file_list->remove_line(index);
                    remove_string(file_names, index);
                    remove_string(file_titles, index);
                }
                question = 0;
                return 1;
            }
            is_new_file = 0;
            close(-1);
        }
    }
    question = 0;
    }
    return 1;
    }
    return 0;
}

// --- the files --------------------------------------------------------------

extern "C" HINSTANCE g_instance;        // the program's texts
extern "C" WideText g_player_name;            // the player's name
extern "C" int read_save_time_and_title(const char *file, SYSTEMTIME *saved, WideText *title);

// The numbers of the game's own saves, by turns: four of them, from these
enum { AUTOMATIC = 20000, AUTOMATIC_LAST = 39999, AUTOMATICS = 4, OTHERS = 100000 };

// A text of the program's, unless it's there
static inline void load_once(ByteText &text, unsigned id)
{
    char buffer[256];
    unsigned length = LoadStringA(g_instance, id, buffer, 255);
    assign(text, buffer, length);
}

// The part of a files' pattern from its last dot
static inline void load_extension(ByteText &text)
{
    if (!text.buffer->length) {
        load_once(text, 0x1b02);
        int dot = text.find_last('.', -1);
        if (dot != -1) {
            ByteText part;
            text.ref(text.from(&part, dot));
            part.release();
        }
    }
}

STATIC_STRING(g_found_save_name, destruct_found_save_name)
STATIC_STRING(g_saves_pattern, destruct_saves_pattern)
STATIC_STRING(g_saves_pattern_end, destruct_saves_pattern_end)
STATIC_TEXT(g_found_save_title, destruct_found_save_title)
extern "C" BYTE g_list_saves_statics;

void FilesDialog::list_saves(FileNameArray *files, WideTextArray *titles,
                             NumberArray *numbers, int *seen)
{
    START_STATIC(g_found_save_name, g_list_saves_statics, 1, destruct_found_save_name)
    START_STATIC(g_saves_pattern, g_list_saves_statics, 2, destruct_saves_pattern)
    START_STATIC(g_saves_pattern_end, g_list_saves_statics, 4, destruct_saves_pattern_end)
    START_STATIC(g_found_save_title, g_list_saves_statics, 8, destruct_found_save_title)
    files->set_size(0, -1, 1);
    titles->set_size(0, -1, 1);
    if (!g_saves_pattern_end.buffer->length)
        load_once(g_saves_pattern_end, 0x1b02);
    in_players(g_saves_pattern);
    g_saves_pattern.append(g_saves_pattern_end.buffer->text);
    int search = g_index.find_first(g_saves_pattern.buffer->text, &g_found_save_name);
    if (search < 0)
        return;
    do {
        SYSTEMTIME time;
        read_save_time_and_title(g_found_save_name.buffer->text, &time, &g_found_save_title);
        int number = saved_game_number(g_found_save_name);
        // The game's own are only there to be loaded
        if ((number < AUTOMATIC || is_loading == 1) && number < OTHERS) {
            if (number >= AUTOMATIC && number < AUTOMATIC + AUTOMATICS)
                seen[number - AUTOMATIC] = 1;
            const char *file = g_found_save_name.buffer->text;
            int index = files->count;
            files->set_size(index + 1, -1, 1);
            files->elements[index].assign(file);
            const WCHAR *title = g_found_save_title.buffer->text;
            index = titles->count;
            titles->set_size(index + 1, -1, 1);
            titles->elements[index].assign(title);
            numbers->add_sized(number);
        }
    } while (!g_index.find_next(search, &g_found_save_name));
    g_index.find_close(search);
}

STATIC_STRING(g_swapped_save_name, destruct_swapped_save_name)
STATIC_STRING(g_compared_save_name, destruct_compared_save_name)
extern "C" BYTE g_sort_saves_statics;

// Sorted by the files' names, the game's own saves the latest last: the one
// after the number that's free is the oldest
void FilesDialog::sort_saves(FileNameArray *files, WideTextArray *titles,
                             NumberArray *numbers, int *seen)
{
    START_STATIC(g_swapped_save_name, g_sort_saves_statics, 1, destruct_swapped_save_name)
    START_STATIC(g_compared_save_name, g_sort_saves_statics, 2, destruct_compared_save_name)
    int unused = 0;
    for (int slot = 0; slot < AUTOMATICS; slot++) {
        if (!seen[slot]) {
            unused = slot;
            break;
        }
    }
    int count = files->count;
    for (int i = 0; i < count - 1; i++) {
        g_swapped_save_name.ref(&files->elements[i]);
        int first = -1;
        int number = numbers->elements[i];
        for (int j = i + 1; j < count; j++) {
            g_compared_save_name.ref(&files->elements[j]);
            if (number >= AUTOMATIC && number <= AUTOMATIC_LAST && numbers->elements[j] >= AUTOMATIC
                && numbers->elements[j] <= AUTOMATIC_LAST) {
                int other = numbers->elements[j];
                if (other - AUTOMATIC < unused && number - AUTOMATIC > unused)
                    continue;
                if (number - AUTOMATIC < unused && other - AUTOMATIC > unused) {
                    g_swapped_save_name.ref(&g_compared_save_name);
                    number = numbers->elements[j];
                    first = j;
                } else if (number > other) {
                    g_swapped_save_name.ref(&g_compared_save_name);
                    number = numbers->elements[j];
                    first = j;
                }
            } else if (strcmp(g_compared_save_name.buffer->text, g_swapped_save_name.buffer->text) < 0) {
                g_swapped_save_name.ref(&g_compared_save_name);
                number = numbers->elements[j];
                first = j;
            }
        }
        if (first != -1) {
            g_compared_save_name.ref(&files->elements[i]);
            files->elements[i].ref(&files->elements[first]);
            files->elements[first].ref(&g_compared_save_name);
            {
                ByteText bytes;
                titles->elements[i].to_bytes(&bytes);
                g_compared_save_name.ref(&bytes);
                bytes.destroy();
            }
            titles->elements[i].ref(&titles->elements[first]);
            {
                WideText wide;
                g_compared_save_name.to_wide(&wide);
                titles->elements[first].ref(&wide);
                wide.release();
                wide.buffer = 0;
            }
            int swapped = numbers->elements[i];
            numbers->elements[i] = numbers->elements[first];
            numbers->elements[first] = swapped;
        }
    }
}

STATIC_STRING(g_replay_list_name, destruct_replay_list_name)
STATIC_STRING(g_replay_list_text, destruct_replay_list_text)
STATIC_STRING(g_replay_list_line, destruct_replay_list_line)
STATIC_STRING(g_replay_list_directory, destruct_replay_list_directory)
STATIC_STRING(g_replay_extension, destruct_replay_extension)
STATIC_STRING(g_replay_list_file, destruct_replay_list_file)
extern "C" BYTE g_list_replays_statics;

// A text file of the player's: each save's name, with the number the game
// gives a replay of it, and its title
void FilesDialog::list_replays(FileNameArray *files, WideTextArray *titles,
                               NumberArray *numbers)
{
    START_STATIC(g_replay_list_name, g_list_replays_statics, 1, destruct_replay_list_name)
    START_STATIC(g_replay_list_text, g_list_replays_statics, 2, destruct_replay_list_text)
    START_STATIC(g_replay_list_line, g_list_replays_statics, 4, destruct_replay_list_line)
    START_STATIC(g_replay_list_directory, g_list_replays_statics, 8, destruct_replay_list_directory)
    START_STATIC(g_replay_extension, g_list_replays_statics, 0x10, destruct_replay_extension)
    START_STATIC(g_replay_list_file, g_list_replays_statics, 0x20, destruct_replay_list_file)
    load_extension(g_replay_extension);
    in_players(g_replay_list_directory);
    if (!g_replay_list_file.buffer->length)
        load_once(g_replay_list_file, 0x1b03);
    {
        ByteText joined;
        g_replay_list_name.ref(join_strings(&joined, &g_replay_list_directory, &g_replay_list_file));
        joined.release();
    }
    int room[sizeof(FileStream) / sizeof(int)];
    FileStream *stream = (FileStream *)room;
    {
        ByteText directory, path;
        directory.copy(&g_data_directory);
        stream->construct_opened(join_strings(&path, &directory, &g_replay_list_name)->buffer->text, 0x42,
                                 0, -1);
        path.destroy();
        directory.release();
    }
    if (stream->good()) {
        {
            WideText player;
            ByteText bytes, first, line;
            player.copy(&g_player_name);
            player.to_bytes(&bytes);
            first.copy(&bytes);
            g_replay_list_text.ref(join_byte_texts(&line, &first, ":\n"));
            line.destroy();
            first.destroy();
            bytes.destroy();
            player.release();
        }
        stream->Stream::write(g_replay_list_text.buffer->text, g_replay_list_text.buffer->length);
        int count = files->count;
        for (int i = 0; i < count; i++) {
            ByteText *file = &files->elements[i];
            int slash = file->find_last('\\', -1);
            if (slash == -1) {
                g_replay_list_text.ref(&files->elements[i]);
            } else {
                ByteText part;
                g_replay_list_text.ref(files->elements[i].from(&part, slash + 1));
                part.destroy();
            }
            if (numbers->elements[i] != -1) {
                format_bytes(&g_replay_list_line, "%06d%s", numbers->elements[i] + OTHERS,
                            g_replay_extension.buffer->text);
                g_replay_list_text.append(" + ");
                g_replay_list_text.append(g_replay_list_line.buffer->text);
            }
            g_replay_list_text.append("\t->\t");
            {
                ByteText bytes;
                titles->elements[i].to_bytes(&bytes);
                g_replay_list_text.append(bytes.buffer->text);
                bytes.destroy();
            }
            append(g_replay_list_text, '\n');
            stream->Stream::write(g_replay_list_text.buffer->text, g_replay_list_text.buffer->length);
        }
    }
    stream->destruct_called();
}

STATIC_STRING(g_save_name_directory, destruct_save_name_directory)
STATIC_STRING(g_save_name_extension, destruct_save_name_extension)
extern "C" BYTE g_file_name_for_statics;

void FilesDialog::file_name_for(ByteText *out, int number)
{
    START_STATIC(g_save_name_directory, g_file_name_for_statics, 1, destruct_save_name_directory)
    START_STATIC(g_save_name_extension, g_file_name_for_statics, 2, destruct_save_name_extension)
    format_bytes(out, "%06d", number);
    load_extension(g_save_name_extension);
    in_players(g_save_name_directory);
    ByteText joined, whole;
    out->ref(join_strings(&whole, join_strings(&joined, &g_save_name_directory, out),
                          &g_save_name_extension));
    whole.destroy();
    joined.release();
}

extern "C" void destruct_save_numbers()
{
    destroy_array(g_save_numbers, &NumberArrayBase::vftable);
}

// In a network game: those of network games, which are its own
static void list_network_saves(FileNameArray *files, WideTextArray *titles)
{
    files->set_size(0, -1, 1);
    titles->set_size(0, -1, 1);
    const char *file;
    for (int i = 0; const WCHAR *title = moon_save_by_hand(i, &file); i++) {
        files->set_size(i + 1, -1, 1);
        files->elements[i].assign(file);
        titles->set_size(i + 1, -1, 1);
        titles->elements[i].assign(title);
    }
}

void FilesDialog::fill_list()
{
    if (!(g_fill_file_list_statics & 1)) {
        g_fill_file_list_statics |= 1;
        start_array(g_save_numbers);
        atexit(destruct_save_numbers);
    }
    if (g_save_numbers.count > 0)
        g_save_numbers.count = 0;
    memset(g_save_numbers_seen, 0, sizeof g_save_numbers_seen);
    file_list = (ListControl *)control(GAMES_ID);
    if (moon_is_network_game()) {
        list_network_saves(&file_names, &file_titles);
    } else {
        list_saves(&file_names, &file_titles, &g_save_numbers, g_save_numbers_seen);
        sort_saves(&file_names, &file_titles, &g_save_numbers, g_save_numbers_seen);
    }
    // The last saved is the one chosen to load
    int count = file_titles.count;
    int last = -1;
    FILETIME latest;
    latest.dwLowDateTime = 0;
    latest.dwHighDateTime = 0;
    for (int i = 0; i < count; i++) {
        file_list->add_last(file_titles.at(i).buffer->text);
        SYSTEMTIME time;
        FILETIME saved;
        read_save_time(file_names.at(i).buffer->text, &time);
        SystemTimeToFileTime(&time, &saved);
        if (saved.dwHighDateTime > latest.dwHighDateTime
            || (saved.dwHighDateTime == latest.dwHighDateTime
                && saved.dwLowDateTime > latest.dwLowDateTime)) {
            latest = saved;
            last = i;
        }
    }
    if (!is_loading) {
        make_timed_game_title(&first_title);
        EditControl *title = (EditControl *)control(TITLE_ID);
        if (title) {
            title->set_wrapped(1);
            title->most_characters = 40;
            title->set_text(&first_title);
        }
    } else {
        list_replays(&file_names, &file_titles, &g_save_numbers);
        if (last != -1 && last < file_list->texts.count) {
            file_list->select_line(last);
            file_list->scroll_to_line(last);
        }
    }
    set_focus_child(file_list, 0);
    if (!is_paused() && !moon_is_network_game()) {
        pause_game(1);
        paused_game = 1;
    }
    if (g_save_numbers.count > 0)
        g_save_numbers.count = 0;
}

STATIC_TEXT(g_typed_save_title, destruct_typed_save_title)
STATIC_STRING(g_typed_save_file, destruct_typed_save_file)
STATIC_TEXT(g_console_save_message_in_savedialog_2_text, destruct_console_save_message_in_savedialog_2_text)

void FilesDialog::save_chosen()
{
    if (is_loading)
        return;
    START_STATIC(g_typed_save_title, g_save_chosen_statics, 1, destruct_typed_save_title)
    int index = file_list->selection();
    Control *title = (Control *)control(TITLE_ID);
    title->get_text(&g_typed_save_title);
    if (!g_typed_save_title.buffer->length)
        return;
    if (moon_is_network_game()) {
        // By its title, as it's on all machines: one that's there already is replaced
        for (index = 0; index < file_titles.count; index++)
            if (is_text(g_typed_save_title, file_titles.at(index).buffer->text))
                break;
        if (index < file_titles.count) {
            file_list->select_line(index);
        } else {
            moon_ask_for_save(SAVED_BY_HAND, g_typed_save_title.buffer->text);
            is_new_file = 0;
            close(-1);
            return;
        }
    }
    if (index != -1) {
        asked_entry = index;
        ask(1, &file_titles.at(index));
        return;
    }
    // A new file, its number after the greatest
    START_STATIC(g_typed_save_file, g_save_chosen_statics, 2, destruct_typed_save_file)
    int number = 0;
    FileNameArray &files = file_names;
    int count = files.count;
    for (int i = 0; i < count; i++) {
        int found = saved_game_number(*files.at_called(i));
        if (found >= number)
            number = found + 1;
    }
    file_name_for(&g_typed_save_file, number);
    if (g_typed_save_file.buffer->length > 0) {
        if (save_game_called(g_typed_save_file.buffer->text, g_typed_save_title.buffer->text, 1)) {
            START_STATIC(g_console_save_message_in_savedialog_2_text, g_save_chosen_statics, 4,
                         destruct_console_save_message_in_savedialog_2_text)
            look_up(g_console_save_message_in_savedialog_2_text, "translateConsoleSaveMessage");
            show_message(g_console_save_message_in_savedialog_2_text.buffer->text);
        }
        is_new_file = 0;
        close(-1);
    }
}

STATIC_STRING(g_missing_land_name, destruct_missing_land_name)
STATIC_TEXT(g_save_error_text, destruct_save_error_text)
STATIC_TEXT(g_save_load_error_version_message_in_savedialog_2_text,
            destruct_save_load_error_version_message_in_savedialog_2_text)
STATIC_TEXT(g_save_load_error_missing_file_message_text, destruct_save_load_error_missing_file_message_text)
STATIC_TEXT(g_save_load_error_version_message_in_savedialog_1_text,
            destruct_save_load_error_version_message_in_savedialog_1_text)

// Whether a saved game was played with other mods than there are now
// (port/runtime/modspage.cpp): 0 if not, 1 if it's said that it can't be loaded, 2 if it's asked
int moon_ask_about_mods(const char *file, int is_wrong, int *answer);

void FilesDialog::load_chosen()
{
    if (is_loading != 1)
        return;
    int index = file_list->selection();
    if (index == -1)
        return;
    START_STATIC(g_missing_land_name, g_load_chosen_statics, 1, destruct_missing_land_name)
    BYTE wrong = check_saved_game(file_names.at(index).buffer->text, &g_missing_land_name);
    if (int mods = moon_ask_about_mods(file_names.at(index).buffer->text, wrong, &g_save_question_answer)) {
        if (mods == 2) {                // a yes loads it, as with another land
            is_new_file = 1;
            file_to_load.release();
            file_to_load.buffer = file_names.at(index).buffer;
            file_to_load.buffer->references++;
            asked_entry = index;
            question = 3;
        }
        return;
    }
    if (!wrong) {
        is_new_file = 0;
        file_to_load.release();
        file_to_load.buffer = file_names.at(index).buffer;
        file_to_load.buffer->references++;
        close(-1);
        return;
    }
    START_STATIC(g_save_error_text, g_load_chosen_statics, 2, destruct_save_error_text)
    if (wrong == 1) {
        is_new_file = 1;
        file_to_load.release();
        file_to_load.buffer = file_names.at(index).buffer;
        file_to_load.buffer->references++;
        asked_entry = index;
        WideText land;
        g_missing_land_name.to_wide(&land);
        ask(3, &land);
        land.release();
        return;
    }
    switch (wrong) {
    case 3:
    case 4:
        START_STATIC(g_save_load_error_missing_file_message_text, g_load_chosen_statics, 8,
                     destruct_save_load_error_missing_file_message_text)
        look_up(g_save_load_error_missing_file_message_text, "translateSaveLoadErrorMissingFileMessage");
        {
            WideText land;
            g_missing_land_name.to_wide(&land);
            WideText held;                  // let go of at the call's end
            held.copy(&land);
            format_wide(&g_save_error_text, g_save_load_error_missing_file_message_text.buffer->text,
                        held.buffer->text);
            held.release();
            land.release();
        }
        break;
    default:
        START_STATIC(g_save_load_error_version_message_in_savedialog_1_text, g_load_chosen_statics, 0x10,
                     destruct_save_load_error_version_message_in_savedialog_1_text)
        look_up(g_save_load_error_version_message_in_savedialog_1_text,
                "translateSaveLoadErrorVersionMessage");
        share_text(g_save_error_text, g_save_load_error_version_message_in_savedialog_1_text);
        break;
    case 2:
        START_STATIC(g_save_load_error_version_message_in_savedialog_2_text, g_load_chosen_statics, 4,
                     destruct_save_load_error_version_message_in_savedialog_2_text)
        look_up(g_save_load_error_version_message_in_savedialog_2_text,
                "translateSaveLoadErrorVersionMessage");
        share_text(g_save_error_text, g_save_load_error_version_message_in_savedialog_2_text);
        break;
    }
    show_message_box(g_save_error_text.buffer->text, 0, 0, 0,
                     g_game_state == GAME_NONE ? g_looks[58] : 0, 0, 0);
}

STATIC_TEXT(g_save_question_text, destruct_save_question_text)
STATIC_TEXT(g_save_load_overwrite_message_text, destruct_save_load_overwrite_message_text)
STATIC_TEXT(g_save_load_delete_message_text, destruct_save_load_delete_message_text)
STATIC_TEXT(g_save_load_warning_land_changed_text, destruct_save_load_warning_land_changed_text)

void FilesDialog::ask(int question, const WideText *text)
{
    START_STATIC(g_save_question_text, g_ask_statics, 1, destruct_save_question_text)
    if (question == 1) {
        START_STATIC(g_save_load_overwrite_message_text, g_ask_statics, 2,
                     destruct_save_load_overwrite_message_text)
        look_up(g_save_load_overwrite_message_text, "translateSaveLoadOverwriteMessage");
        format_wide(&g_save_question_text, g_save_load_overwrite_message_text.buffer->text,
                    text->buffer->text);
    } else if (question == 2) {
        START_STATIC(g_save_load_delete_message_text, g_ask_statics, 4,
                     destruct_save_load_delete_message_text)
        look_up(g_save_load_delete_message_text, "translateSaveLoadDeleteMessage");
        format_wide(&g_save_question_text, g_save_load_delete_message_text.buffer->text, text->buffer->text);
    } else {
        START_STATIC(g_save_load_warning_land_changed_text, g_ask_statics, 8,
                     destruct_save_load_warning_land_changed_text)
        look_up(g_save_load_warning_land_changed_text, "translateSaveLoadWarningLandChanged");
        format_wide(&g_save_question_text, g_save_load_warning_land_changed_text.buffer->text,
                    text->buffer->text);
    }
    Dialog *message = show_message_box(g_save_question_text.buffer->text, 4, 0, &g_save_question_answer,
                                       g_game_state == GAME_NONE ? g_looks[58] : 0, 0, 0);
    if (message) {
        this->question = question;
        RECT own = screen_place;
        RECT box = message->screen_place;
        message->move_to(
            (own.right - own.left) / 2 - (box.right - box.left) / 2 + own.left,
            (own.bottom - own.top) / 2 - (box.bottom - box.top) / 2 + own.top, -1);
        message->set_shown(5);
    } else
        this->question = 0;
}
