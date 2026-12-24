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

// The buttons that do something at once
enum {
    BUTTON_SCATTER = 0x41c, BUTTON_UNSCATTER = 0x41d, BUTTON_ALIVE = 0x454, BUTTON_PAINT_ALL = 0x490,
    BUTTON_SMOOTH = 0x4d4, BUTTON_WATER_BACK = 0x4d6, BUTTON_MARK_TUNNELS = 0x4d7, BUTTON_ADD = 0x4f4,
    BUTTON_4F5 = 0x4f5, BUTTON_LESS = 0x501, BUTTON_MORE = 0x502, BUTTON_KINDS_BY_HEIGHT = 0x516,
    BUTTON_517 = 0x517, BUTTON_FRACTAL = 0x518, SLIDER_HEIGHT = 0x519, BUTTON_NOISE = 0x51a,
    SLIDER_ROUGHNESS = 0x51b, BUTTON_CAMERA_BORDER = 0x51c, BUTTON_CAMERA_FAR = 0x51d,
    BUTTON_CAMERA_NEAR = 0x51e, BUTTON_DIG = 0x524, BUTTON_ADDED = 0x525, BUTTON_526 = 0x526,
    BUTTON_HEIGHTS_BACK = 0x529, BUTTON_52C = 0x52c, TEXT_WORTH = 0x52d, BUTTON_PLAYERS = 0x52f,
    BUTTON_NO_WATER = 0x56d
};

#endif
