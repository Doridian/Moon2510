// The map editor's dialog to open a map (open_map_dialog).
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"
#include "misheader.h"
#include "names.h"
#include "entryname.h"
#include "windowmessages.h"

extern "C" HINSTANCE g_instance;
extern "C" UnitCommand *g_open_map_command;  // the command the dialog gives as it's closed
extern "C" BYTE g_map_lists_made;           // which of the two lists are constructed, by bit
extern "C" void end_map_titles();
extern "C" void end_map_files();
extern "C" int __stdcall read_map_header(const GUID *id, FullMissionHeader *header, unsigned version);

enum {
    BUTTON_OPEN = 1,
    BUTTON_CANCEL = 2,
    LIST_MAPS = 0x46a,
    BUTTON_BY_TITLE = 0x571,
    BUTTON_BY_FILE = 0x572
};

// The resources' patterns the maps are found by
enum { PATTERN_MAPS = 0x1304, PATTERN_OTHER_MAPS = 0x1305 };

// How the listing went
enum { NO_MAPS, NO_OTHER_MAPS, MAPS_LISTED };

const int NAME_LENGTH = 0x40;               // a command's name of a map

static __forceinline void construct_lists()
{
    if (!(g_map_lists_made & 1)) {
        g_map_lists_made |= 1;
        g_map_files.construct_called();
        atexit(end_map_files);
    }
    if (!(g_map_lists_made & 2)) {
        g_map_lists_made |= 2;
        g_map_titles.construct_empty();
        atexit(end_map_titles);
    }
}

static __forceinline void destruct_header(FullMissionHeader &header)
{
    header.tile_set_file.destroy();
    header.land_name.destroy();
    header.header.mission_name.destroy();
}

// What a file is called without its path and its extension, in the text's place
static __forceinline void cut_name(ByteText &path, int start)
{
    ByteText name;
    path.ref(path.middle(&name, start, path.find('.', -1) - start));
    name.release();
}

static __forceinline int is_listed(const char *file)
{
    int i;
    for (i = 0; i < g_map_files.count; i++)
        if (g_map_files.elements[i].is(file))
            break;
    return i < g_map_files.count;
}

// A map listed by its file, if its header can be read: its title, and what
// the file is called
static __forceinline void list_map(ByteText &path, int start, FullMissionHeader &header,
                                   ByteText &key, WideText &title)
{
    GUID id = *id_in_index(path.buffer->text);
    if (!read_map_header(&id, &header, 0))
        return;
    key.assign(header.land_name.buffer->text);
    if (key.buffer->length)
        look_up_text(&title, key.buffer->text);
    else
        empty_text(title);
    cut_name(path, start);
    g_map_titles.add(title.buffer->text);
    g_map_files.add(path.buffer->text);
}

static __forceinline void read_pattern(int resource, ByteText &pattern)
{
    char text[256];
    unsigned length = LoadStringA(g_instance, resource, text, 255);
    assign_text(pattern, text, length);
}

// Both lists made: every map there is, but those whose names begin with ! only
// if the console's variable asks for them. Whether there's any
static __forceinline int list_maps(ByteText &path, ByteText &pattern, WideText &title,
                                   FullMissionHeader &header, ByteText &key, ByteText &other_key)
{
    read_pattern(PATTERN_MAPS, pattern);
    int start = pattern.find('\\', -1) + 1;
    int search = g_index.find_first(pattern.buffer->text, &path);
    if (search < 0)
        return NO_MAPS;
    do {
        if (g_editor_singleplayer || path.own_char(start) != '!')
            list_map(path, start, header, key, title);
    } while (!g_index.find_next(search, &path));
    g_index.find_close(search);

    // The others are asked for by what their files are called, not by their
    // paths: the original's mistake, it finds none so
    read_pattern(PATTERN_OTHER_MAPS, pattern);
    search = g_index.find_first(pattern.buffer->text, &path);
    if (search < 0)
        return NO_OTHER_MAPS;
    do {
        cut_name(path, start);
        if ((g_editor_singleplayer || path.own_char(0) != '!') && !is_listed(path.buffer->text))
            list_map(path, start, header, other_key, title);
    } while (!g_index.find_next(search, &path));
    g_index.find_close(search);
    return MAPS_LISTED;
}

static __forceinline void convert(ByteText &to, const WideText &from)
{
    ByteText bytes;
    to.ref(from.to_bytes(&bytes));
    bytes.release();
}

static __forceinline void convert(WideText &to, const ByteText &from)
{
    WideText wide;
    to.ref(from.to_wide(&wide));
    wide.release();
}

static __forceinline void show_texts(ListControl *list, ByteTextArray *texts)
{
    list->add_byte_lines((FileNameArray *)texts);
}

static __forceinline void show_texts(ListControl *list, WideTextArray *texts)
{
    list->add_lines((ListTextArray *)texts);
}

static __forceinline int is_before(const ByteText &first, const ByteText &second)
{
    return strcmp(first.buffer->text, second.buffer->text) < 0;
}

static __forceinline int is_before(const WideText &first, const WideText &second)
{
    return wcscmp(first.buffer->text, second.buffer->text) < 0;
}

// Two lines of the list exchanged: in the texts it's sorted by, and in the
// others, held as the first kind meanwhile
template <class TEXTS, class OTHERS, class TEXT>
static __forceinline void exchange(TEXTS &texts, OTHERS &others, TEXT &held, int one, int other)
{
    held.ref(&texts.elements[one]);
    texts.elements[one].ref(&texts.elements[other]);
    texts.elements[other].ref(&held);
    convert(held, others.elements[one]);
    others.elements[one].ref(&others.elements[other]);
    convert(others.elements[other], held);
}

// The maps sorted by one of the two arrays, which the list then shows; the
// one selected stays so
template <class TEXTS, class OTHERS, class TEXT>
static __forceinline void sort_maps(ListControl *list, TEXTS &texts, OTHERS &others, TEXT &least,
                                    TEXT &other)
{
    least.init();
    other.init();
    int selected = list->selection();
    int count = texts.count;
    for (int i = 0; i < count - 1; i++) {
        least.ref(&texts.elements[i]);
        int found = -1;
        for (int j = i + 1; j < count; j++) {
            other.ref(&texts.elements[j]);
            if (is_before(other, least)) {
                least.ref(&other);
                found = j;
            }
        }
        if (found == -1)
            continue;
        exchange(texts, others, other, i, found);
        if (selected == i)
            selected = found;
        else if (selected == found)
            selected = i;
    }
    list->clear();
    show_texts(list, &texts);
    list->select_line(selected);
    other.release();
    least.release();
}

// The map chosen opened at the next tick, the dialog and the window beside the
// panel closed
static __forceinline void open_chosen(Dialog *dialog)
{
    char *name = (char *)allocate_cleared(NAME_LENGTH);
    int line = ((ListControl *)dialog->control(LIST_MAPS))->selection();
    if (line < 0)
        return;
    strcpy(name, g_map_files.elements[line].buffer->text);
    g_open_map_command = new_command();
    g_open_map_command->type = COMMAND_OPEN_MAP;
    g_open_map_command->parameter = ADDRESS_WORD(name);
    dialog->close(-1);
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)g_null_object_editor);
    }
}

extern "C" int __stdcall open_map_dialog(Dialog *dialog, unsigned message, int id, int param)
{
    construct_lists();
    ByteText path, key, pattern, other_key;
    WideText title;
    path.init();
    key.init();
    pattern.init();
    title.init();
    other_key.init();
    int result = 1;
    switch (message) {
    case TOLD_OPENED: {
        FullMissionHeader header;
        header.construct();
        g_open_map_command = 0;
        int listed = list_maps(path, pattern, title, header, key, other_key);
        if (listed == MAPS_LISTED) {
            dialog->message(TOLD_USED, BUTTON_BY_FILE, 0);
            ((Button *)dialog->control(BUTTON_BY_FILE))->set_checked(1);
            dialog->set_shown(5);
        }
        destruct_header(header);
        if (listed != MAPS_LISTED) {
            result = listed == NO_OTHER_MAPS;
            goto end;
        }
        break;
    }
    case TOLD_CLOSED:
        if (g_open_map_command)
            queue_command(g_open_map_command);
        g_map_titles.set_size(0, -1, 1);
        g_map_files.set_size(0, -1, 1);
        break;
    case TOLD_USED:
    case WM_LBUTTONDBLCLK:
        switch (id) {
        case BUTTON_OPEN:
        case LIST_MAPS:
            open_chosen(dialog);
            break;
        case BUTTON_CANCEL:
            dialog->close(-1);
            break;
        case BUTTON_BY_TITLE: {
            WideText least, other;
            sort_maps((ListControl *)dialog->control(LIST_MAPS), g_map_titles, g_map_files, least,
                      other);
            break;
        }
        case BUTTON_BY_FILE: {
            ByteText least, other;
            sort_maps((ListControl *)dialog->control(LIST_MAPS), g_map_files, g_map_titles, least,
                      other);
            break;
        }
        }
        break;
    }
    result = default_dialog_procedure(dialog, message, id, param);
end:
    other_key.release();
    title.release();
    pattern.release();
    key.release();
    path.release();
    return result;
}
