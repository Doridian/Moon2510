// The level's points for the map editor's files: the players' starting points
// and the markers, and which lines of the panel's list (control 0x528) are
// theirs.
#ifndef E2150_EDITORPOINTS_H
#define E2150_EDITORPOINTS_H

#include "editor.h"

// Every point given back (MFC's RemoveAll, inline)
static __forceinline void empty_points(Class_0073a978 &points)
{
    if (points.field_4)
        deallocate(points.field_4);
    points.field_4 = 0;
    points.field_c = 0;
    points.field_10 = 0;
    points.field_14->free_chain();
    points.field_14 = 0;
}

// A point of the level taken out of its numbers (MFC's RemoveKey, inline)
static __forceinline void remove_point(Class_0073a978 &points, unsigned number)
{
    if (!points.field_4)
        return;
    Class_0073a978::Entry **previous = &points.field_4[(number >> 4) % points.field_8];
    for (Class_0073a978::Entry *entry = *previous; entry; entry = entry->next) {
        if (entry->field_8 == number) {
            *previous = entry->next;
            entry->next = points.field_10;
            points.field_10 = entry;
            if (--points.field_c == 0)
                empty_points(points);
            return;
        }
        previous = &entry->next;
    }
}

// How many markers there are up to a number, less one
static __forceinline int markers_up_to(Level *level, int number)
{
    int x, y;
    unsigned z;
    WORD w;
    int line = -1;
    for (int i = 0; i <= number; i++)
        if (level->FUN_00562890(i, &x, &y, &z, &w))
            line++;
    return line;
}

// Which line of the list a marker's is: -1 if there's no such marker
static __forceinline int marker_line(int number)
{
    int x, y;
    unsigned z;
    WORD w;
    if (g_current_level->FUN_00562890(number, &x, &y, &z, &w))
        return markers_up_to(g_current_level, number);
    return -1;
}

// And how many starting points up to a player's, less one
static __forceinline int points_up_to(Level *level, int player)
{
    int line = -1;
    for (int i = 0; i <= player; i++)
        if (starting_x(level, i) >= 0)
            line++;
    return line;
}

static __forceinline int point_line(int player)
{
    Level *level = g_current_level;
    return starting_x(level, player) >= 0 ? points_up_to(level, player) : -1;
}

// The object of the player's starting point taken up, or made, and put at a tile
__forceinline void MapEditor::put_start_of_player(Level *const &level, int x, int y)
{
    if (point_objects[player]) {
        ((MapObject *)point_objects[player])->FUN_00476a20(0);
        level->header.FUN_00568b00(player, -1, -1);
    } else {
        MapObject *made = make_map_object(field_1100, g_players[player]->part_in(0), 1);
        let_go(point_objects[player]);
        point_objects[player] = made;
    }
    ((MapObject *)point_objects[player])->FUN_0049bd80(x, y, 0, 0, 1);
}

#endif
