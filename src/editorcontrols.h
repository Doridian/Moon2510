// The ids of the controls in the map editor's panel.
#ifndef E2150_EDITORCONTROLS_H
#define E2150_EDITORCONTROLS_H

// The panel's controls, by their pages
enum {
    // the objects
    BUTTON_LIFE_25 = 0x455, BUTTON_LIFE_50 = 0x456, BUTTON_LIFE_100 = 0x457,
    EDIT_NUMBER = 0x500, LIST_ENTRIES = 0x528, COMBO_RACE = 0x52a, COMBO_GROUP = 0x52b, TEXT_NUMBER = 0x55d,
    // the heights' shapes, the ground's kinds, and whether each is painted over
    BUTTON_SHAPE = 0x430, BUTTON_KIND = 0x4d8, BUTTON_OVER = 0x4e1,
    // what's laid or put on the ground
    BUTTON_RESOURCES = 0x4e0, BUTTON_GROUP_B = 0x4e9, BUTTON_GROUP_A = 0x4ee, BUTTON_WATER = 0x4f3,
    BUTTON_SINGLE = 0x506, BUTTON_LAID = 0x51f,
    // the tunnels: which sixteen, which of those, and how wide
    BUTTON_TUNNELS = 0x4b9, BUTTON_TUNNEL = 0x4bd, BUTTON_TUNNEL_SIZE = 0x4cd
};

#endif
