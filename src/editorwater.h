// The names of the map editor's buttons for the water. For
// src/editortick.cpp and src/editorpages.cpp.
#ifndef E2150_EDITORWATER_H
#define E2150_EDITORWATER_H

#include "editor.h"
#include "controls.h"
#include "string.h"
#include "editorcontrols.h"

static __forceinline void name_button(Dialog *page, int id, const char *key)
{
    Control *button = (Control *)page->control(id);
    WideText text;
    text.buffer = 0;
    look_up_text(&text, key);
    button->set_text(&text);
    text.release();
}

// The page of the water has its buttons' names by what the level has: water
// or lava
static __forceinline void name_water_buttons(Dialog *const &page)
{
    if (!page)
        return;
    switch (g_current_level->header.field_14) {
    case 0:
    case 1:
        name_button(page, BUTTON_WATER, "translateEditorWater");
        name_button(page, BUTTON_WATER_BACK, "translateEditorUndoWater");
        name_button(page, BUTTON_NO_WATER, "translateEditorRemoveWater");
        break;
    case 2:
        name_button(page, BUTTON_WATER, "translateEditorLava");
        name_button(page, BUTTON_WATER_BACK, "translateEditorUndoLava");
        name_button(page, BUTTON_NO_WATER, "translateEditorRemoveLava");
        break;
    }
}

#endif
