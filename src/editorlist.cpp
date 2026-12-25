// What the map editor's list of entries (control 0x528) shows (MapEditor::list_entries).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "entryname.h"
#include "editorlists.h"

extern "C" const char g_editor_line_format[];  // %s # %s %s %s %s
extern "C" const char g_translate_prefix[];  // "translate"
extern "C" const char g_translate_short_prefix[];  // "translateShort"
extern "C" const WCHAR LSDAT_00773958[];    // +
extern "C" const WCHAR LSDAT_00763e24[];    // a space

// What to list: a race's, or without one
enum { LIST_BUILDINGS = 0, LIST_UNITS = 1 };
enum { LIST_POINTS = 0, LIST_NOBODYS = 1, LIST_ARTEFACTS = 2, LIST_MARKERS = 3 };

const int PARTS = 5;                    // of a line: the entry's name, and what it has
const int PART_LENGTH = 0x20;

static __forceinline void join(WideText &line, const WCHAR *separator, const WideText &part)
{
    WideText between, begun, whole;
    between.make(separator);
    line.ref(join_wide_texts(&whole, join_wide_texts(&begun, &line, &between), &part));
    whole.release();
    begun.release();
    between.release();
}

// A line's entries by their names, the first a building or a unit and the
// others what it has: whether there's a first
static __forceinline int describe(const ByteText &names, WideText &line, WideText &part)
{
    char name[PARTS][PART_LENGTH];
    ByteText text;
    text.copy(&names);
    int count = sscanf(text.buffer->text, g_editor_line_format, name[0], name[1], name[2], name[3], name[4]);
    text.release();
    int entry = g_parameters.find_entry(name[0]);
    if (entry == -1)
        return 0;
    entry_name(line, entry, g_translate_prefix, 0);
    int is_building = (g_parameters.values_by_id(entry)[0].word & 0x10101) == 0x10101;
    for (int i = 1; i < count; i++) {
        char *carried = strchr(name[i], '@');
        if (carried)
            *carried++ = 0;
        entry = g_parameters.find_entry(name[i]);
        if (entry == -1)
            continue;
        if (is_building) {
            entry_name(part, entry, g_translate_prefix, 0);
            join(line, LSDAT_00773958, part);
        } else {
            entry_name(part, entry, g_translate_short_prefix, 1);
            join(line, LSDAT_00763e24, part);
        }
        if (!carried)
            continue;
        entry = g_parameters.find_entry(carried);
        if (entry == -1)
            continue;
        entry_name(part, entry, g_translate_short_prefix, 1);
        if (part.buffer->length == 0)
            entry_name(part, entry, g_translate_prefix, 0);
        join(line, LSDAT_00773958, part);
    }
    return 1;
}

// The lines of the panel's list made again: a race's buildings or units, or
// without a race the level's points or nobody's things
void MapEditor::list_entries(int what, int race)
{
    ListControl *list = entries(pages[2]);
    const ByteTextArray *names = 0;
    WideText line, part;
    line.init();
    part.init();
    if (race == 0)
        switch (what) {
        case LIST_POINTS: {
            WideText text;
            list->clear();
            text.init();
            look_up_text(&text, g_editor_start_point_player_key);
            add_starts(list, line, text);
            text.release();
            break;
        }
        case LIST_NOBODYS: names = &neutral_objects; break;
        case LIST_ARTEFACTS: names = &artefacts; break;
        case LIST_MARKERS: {
            WideText marker, text;
            WideTextArray lines;
            marker.init();
            text.init();
            look_up_text(&text, g_editor_mark_point_key);
            add_markers(list, g_current_level, marker, text, lines);
            lines.destruct();
            text.release();
            marker.release();
            break;
        }
        }
    else if (what == LIST_BUILDINGS)
        switch (race) {
        case 1: names = &race_1_buildings; break;
        case 2: names = &race_2_buildings; break;
        case 3: names = &race_3_buildings; break;
        }
    else if (what == LIST_UNITS)
        switch (race) {
        case 1: names = &race_1_units; break;
        case 2: names = &race_2_units; break;
        case 3: names = &race_3_units; break;
        }
    if (names) {
        list->clear();
        for (int i = 0; i < names->count && describe(names->elements[i], line, part); i++)
            list->add_last(line.buffer->text);
    }
    part.release();
    line.release();
}
