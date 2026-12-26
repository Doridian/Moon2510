// The map editor begun (MapEditor::make_windows): what there is to put on a map read from
// the game's files, and its menu and first player made.
#include <windows.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "string.h"
#include "names.h"
#include "menu.h"
#include "params.h"
#include "mission.h"

extern "C" HINSTANCE g_instance;            // the texts' module

extern "C" Level *__stdcall make_flat_level(int width, int height);
extern "C" int __stdcall make_object_command(const char *text);

// The resources' two parts of the file's name
enum { NAME_DIRECTORY = 0x1400, NAME_FILE = 0x1405 };
enum { MENU_EDITOR = 0x7e };

enum { UNITS = 0x201, BUILDINGS = 0x10101, START_POINTS = 0x80101 };  // the entries' classes

// The sort of a thing that isn't a building, in its parameters (+0x54)
enum {
    SORT_BY_RACE_A = 2,                     // with the buildings of its race,
    SORT_BY_RACE_B = 4,
    SORT_GROUP_A = 8,                       // or put under the brush,
    SORT_GROUP_B = 0x10,
    SORT_SINGLE = 0x80,                     // or one at a time,
    SORT_LAID = 0x100,                      // or laid from tile to tile
    SORT_NOBODYS = 0x402,
    SORT_ARTEFACT = 0x800
};

const int VALUE_SORT = 0x15;                // the values' places
const int VALUE_POINT_KIND = 0x1f;

const int LINE_LENGTH = 0x104;

// A line added to one of the lists
static __forceinline void add_name(ByteTextArray &names, const char *line)
{
    ByteText name;
    name.make(line);
    names.add(name.buffer->text);
    name.release();
}

static __forceinline ParameterValue *values_of(int entry)
{
    return g_parameters.values_by_id(entry);
}

// Without what is not a letter or a digit at a line's end, and without spaces
// at its start; and the first word of it
static __forceinline void trim(char *line)
{
    int length = 0;
    while (line[length])
        length++;
    while (length > 0 && !isalnum(line[length - 1]))
        length--;
    line[length] = 0;
    int spaces = 0;
    while (line[spaces] == ' ')
        spaces++;
    if (spaces)
        strcpy(line, line + spaces);
}

static __forceinline void take_word(char *word, const char *line)
{
    int i;
    for (i = 0; line[i] && line[i] != ' '; i++)
        word[i] = line[i];
    word[i] = 0;
}

// A race's list of the four, or none
#define ADD_BY_RACE(race, line)                                                \
    switch (race) {                                                            \
    case 0: add_name(neutral_objects, line); break;                            \
    case 1: add_name(race_1_buildings, line); break;                           \
    case 2: add_name(race_2_buildings, line); break;                           \
    case 3: add_name(race_3_buildings, line); break;                           \
    }

__forceinline void MapEditor::take_unit(const char *line, unsigned sort, int race)
{
    // The number at its name's end, by tens: which button it belongs to
    int button = atoi(line + strlen(line) - 2) / 10 - 1;
    if (sort & SORT_GROUP_A)
        strcpy(group_a_names[button].names[group_a_counts[button]++], line);
    else if (sort & SORT_GROUP_B)
        strcpy(group_b_names[button].names[group_b_counts[button]++], line);
    else if (sort & SORT_BY_RACE_A) {
        if (race < 0)
            race = 0;
        ADD_BY_RACE(race, line)
    } else if (sort & SORT_BY_RACE_B) {
        if (race < 0)
            race = 0;
        ADD_BY_RACE(race, line)
    } else if (sort & SORT_SINGLE) {
        if (race <= 0)
            race = 1;
        strcpy(single_names[race - 1].names[single_counts[race - 1]++], line);
    } else if (sort & SORT_NOBODYS)
        add_name(neutral_objects, line);
    else if (sort & SORT_LAID) {
        // The first place that's free from its race's on (after the last the
        // original writes over what follows)
        if (race < 0)
            race = 0;
        for (; race < 4; race++)
            if (!strlen(laid_entry_names[race]))
                break;
#ifdef PORT
        if (race >= 4)
            return;
#endif
        strcpy(laid_entry_names[race], line);
    } else if (sort & SORT_ARTEFACT)
        add_name(artefacts, line);
}

// A line of the file: an entry's name, with what a unit has after it
__forceinline void MapEditor::take_entry(const char *line)
{
    char name[0x100];
    take_word(name, line);
    int entry = g_parameters.find_entry(name);
    if (entry == -1)
        return;
    int kind = values_of(entry)[0].word;
    if (kind == -1)
        return;
    int race = g_parameters.groups.elements[g_parameters.find_entry(name) >> 16].side;
    if ((kind & BUILDINGS) == BUILDINGS) {
        ADD_BY_RACE(race, line)
    } else if ((kind & UNITS) == UNITS)
        take_unit(line, values_of(g_parameters.find_entry(name))[VALUE_SORT].word, race);
    else if ((kind & START_POINTS) == START_POINTS) {
        int point = values_of(g_parameters.find_entry(line))[VALUE_POINT_KIND].word;
        if (point == 0)
            starting_point_entry = point_entry = g_parameters.find_entry(line);
        else if (point == 1)
            point_entry = g_parameters.find_entry(line);
    } else
        switch (race) {
        case 1: add_name(race_1_units, line); break;
        case 2: add_name(race_2_units, line); break;
        case 3: add_name(race_3_units, line); break;
        }
}

__forceinline void MapEditor::read_entries(IndexedFile &file)
{
    char text[256];
    ByteText directory, name, path;
    unsigned length = LoadStringA(g_instance, NAME_DIRECTORY, text, 255);
    directory.make_buffer(length);
    memcpy(directory.buffer->text, text, length);
    directory.buffer->length = length;
    directory.buffer->text[length] = 0;
    length = LoadStringA(g_instance, NAME_FILE, text, 255);
    name.make_buffer(length);
    memcpy(name.buffer->text, text, length);
    name.buffer->length = length;
    name.buffer->text[length] = 0;
    join_path_called(&path, directory.buffer->text, name.buffer->text);
    name.release();
    directory.release();
    file.construct_opened(path.buffer->text, 0x41);
    path.release();
    while (file.good()) {
        char line[LINE_LENGTH];
        line[0] = 0;
        file.read_line(line, sizeof line, '\n');
        if (!strlen(line))
            continue;
        trim(line);
        if (strlen(line))
            take_entry(line);
    }
}

// A level of its own whose inside is all of one kind of ground, its tiles at
// random
static __forceinline void make_random_level(int width, int height)
{
    int corners[4] = {3, 3, 3, 3};
    make_flat_level(width, height);
    RECT edges = g_current_level->edges;
    WORD tiles[16];
    int count = tiles_for_corners(corners, 0, tiles, 0);
    for (int y = edges.top + 1; y <= edges.bottom - 2; y++)
        for (int x = edges.left + 1; x <= edges.right - 2; x++)
            g_cell_tiles[y][x] = tiles[(int)((float)(land_random() - 1) * count * (float)(1 / 32767.0f))];
}

int MapEditor::make_windows(int width, int height, int random)
{
    int i;
    for (i = 0; i < 9; i++) {
        if (pages[i])
            pages[i]->give_up();
        pages[i] = 0;
    }
    race = 0;
    if (random)
        make_random_level(width, height);

    for (i = 0; i < 5; i++) {
        group_b_counts[i] = 0;
        group_a_counts[i] = 0;
    }
    group_b_pressed = 0;
    group_a_pressed = 0;
    single_counts[0] = 0;
    single_counts[1] = 0;
    single_counts[2] = 0;
    single = 0;
    memset(laid_entry_names, 0, sizeof laid_entry_names);
    laid = 0;
    for (i = 0; i < 8; i++)
        g_paint_over_kinds[i] = 1;
    IndexedFile file;                       // (open until it all is made)
    read_entries(file);
    make_object_command(g_empty_text);
    UnitCommand *command = new_command();
    command->type = COMMAND_BEGIN;
    queue_command(command);

    clear(chosen, 0);
    object_line = -1;
    g_paints_blocked_ground = 0;
    field_8cc = 0;
    memset(g_kept_heights, 0, sizeof g_kept_heights);
    clear(last_joined_building, 0);
    noise_force = 10;
    laid_brush = 2;
    g_brush_size = 2;
    heights_brush = 2;
    kinds_brush = g_brush_size;
    alive_share = 0;
    player = 0;
    life = 100;
    g_editor_kinds_set = 3;
    if (menu) {
        menu->close_menu();
        menu = 0;
    }
    MenuWindow *made = (MenuWindow *)allocate_cleared(sizeof(MenuWindow));
    menu = made ? made->construct(LoadMenuA(0, MAKEINTRESOURCE(MENU_EDITOR))) : 0;
    g_flooded_area.left = g_flooded_area.top = 1000;
    g_flooded_area.right = g_flooded_area.bottom = 0;
    make_game_player(0, 0, 1, 0, 0, 0, 0);
    show_part(g_players[0]->part_in(0));
    g_edited_player = 0;
    g_current_level->work_out_tiles(0);
    tunnel_set = 0;
    tunnel_looks = 0;
    tunnel_size = 0;
    marks_tunnels = 0;
    shows_tunnels = 0;
    is_marking = 0;
    page = 0;
    only_marks_tunnels = 0;
    resources = 0;
    field_8f8 = 0;
    g_editor_singleplayer = 0;
    marker = 0;
    single = 0;
    file.destruct_called();
    return 1;
}
