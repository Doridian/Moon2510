// What the map editor's list of entries (control 0x528) shows of the level's
// points. For src/editorpoints.cpp and src/editorlist.cpp.
#ifndef E2150_EDITORLISTS_H
#define E2150_EDITORLISTS_H

#include "editor.h"
#include "string.h"
#include "mission.h"
#include "widgets.h"
#include "editorcontrols.h"
#include "editorpoints.h"

extern "C" const char g_editor_start_point_player_key[];  // "translateEditorStartPointPlayer"
extern "C" const char g_editor_mark_point_key[];  // "translateEditorMarkPoint"
extern "C" const WCHAR LSDAT_007735cc[];    // %s %d
extern "C" const WCHAR g_marked_point_format[];  // %s: %d (%d,%d,%d)

const int MARKERS = 0x400;              // a marker's number is less

static __forceinline ListControl *entries(Dialog *page)
{
    return (ListControl *)page->control(LIST_ENTRIES);
}

// The same, asked for each time it's used
struct Page_entries {
    Page_entries(Dialog *page) : page(page) {}
    __forceinline ListControl *operator->() const { return entries(page); }

    Dialog *page;
};

// The players with a starting point listed, each after the text
template <class LIST>
static __forceinline void add_starts(LIST list, WideText &line, const WideText &text)
{
    for (int i = 0; i < 16; i++)
        if (starting_x(g_current_level, i) >= 0) {
            format_wide(&line, LSDAT_007735cc, text.buffer->text, i);
            list->add_last(line.buffer->text);
        }
}

// The list made of them, the line of one selected (none if it isn't there)
template <class LIST>
static __forceinline void list_starts(LIST list, WideText &line, const int &selected)
{
    WideText text;
    list->clear();
    text.init();
    look_up_text(&text, g_editor_start_point_player_key);
    add_starts(list, line, text);
    list->select_line(points_up_to(g_current_level, selected));
    text.release();
}

// The markers added by their numbers, each after the text
template <class LIST>
static __forceinline void add_markers(LIST list, Level *level, WideText &line, const WideText &text,
                                      WideTextArray &lines)
{
    int line_of[MARKERS];
    lines.construct_empty();
    memset(line_of, -1, sizeof line_of);
    list->clear();
    PointTable::Entry *next = level->first_numbered_point();
    while (next) {
        unsigned number, z;
        int x, y;
        WORD w;
        next = level->next_numbered_point(next, &number, &x, &y, &z, &w);
        format_wide(&line, g_marked_point_format, text.buffer->text, number, x, y, z);
        line_of[number] = lines.count;
        lines.add(line.buffer->text);
    }
    for (int i = 0; i < MARKERS; i++)
        if (line_of[i] >= 0)
            list->add_last(lines.elements[line_of[i]].buffer->text);
}

// The list made of them, the line of one selected (none if it isn't there)
template <class LIST>
static __forceinline void list_markers(LIST list, Level *level, WideText &line, const int &selected)
{
    WideText text;
    WideTextArray lines;
    text.init();
    look_up_text(&text, g_editor_mark_point_key);
    add_markers(list, level, line, text, lines);
    list->select_line(marker_line(selected));
    lines.destruct();
    text.release();
}

#endif
