// The controls of the dialog that builds, changes and makes units
// (ConstructionDialog, src/dialog.h) and of the pages of items (ItemPage,
// src/pages.h), by their ids. By what they show and what pressing them does:
// none has a name in the game.
// For .cpp files only: see docs/STYLE.md, "Declarations".
#ifndef E2150_CONSTRUCTIONIDS_H
#define E2150_CONSTRUCTIONIDS_H

enum {
    ITEMS_BACK = 0x6010,                // the arrows by a page of items
    ITEMS_FORWARD = 0x6011,
    ITEMS_SORTS = 0x6013,               // the list of the sorts of vehicles
    CONSTRUCTION_KINDS = 0x6014,        // the tabs: the kinds of what can be built
    CONSTRUCTION_KINDS_FRAME = 0x601e,  // the frames: around the kinds of parts,
    CONSTRUCTION_PARTS_FRAME = 0x601f,  // the parts,
    CONSTRUCTION_DESIGN_FRAME = 0x6020, // the design,
    CONSTRUCTION_ABOUT = 0x6021,        // the text about it,
    CONSTRUCTION_MODELS_FRAME = 0x6023, // and the models
    CONSTRUCTION_PARTS_BACK = 0x6025,   // the arrows by the parts
    CONSTRUCTION_PARTS_FORWARD = 0x6026,
    CONSTRUCTION_LABEL = 0x6027,        // the words by the other controls
    CONSTRUCTION_TEXT = 0x6028,         // what is said of the design
    CONSTRUCTION_NAME = 0x6029,         // the design's name, to edit
    CONSTRUCTION_SCRIPT = 0x602a,       // the combo box with the scripts
    CONSTRUCTION_ADD = 0x602b,          // the design added to the records
    CONSTRUCTION_CHANGE = 0x602c,       // the units changed to it
    CONSTRUCTION_CLOSE = 0x602d,        // the dialog closed
    CONSTRUCTION_PICTURE = 0x602e,      // the design turning; can be pressed
    CONSTRUCTION_PROTECTION = 0x602f,   // the design's numbers
    CONSTRUCTION_WEAPON = 0x6030,
    CONSTRUCTION_COST = 0x6031,
    CONSTRUCTION_TIME = 0x6032,
    CONSTRUCTION_NEW = 0x6033,          // a new design
    CONSTRUCTION_NEW_LABEL = 0x6034,    // and the word on its button
    CONSTRUCTION_NEXT = 0x6035,         // the next record, and the one before
    CONSTRUCTION_PREVIOUS = 0x6036,
    CONSTRUCTION_REMOVE = 0x6037,       // the record removed
    CONSTRUCTION_SAVE = 0x6038,         // the design kept
    CONSTRUCTION_MODELS_BACK = 0x6039,  // the arrows by the models
    CONSTRUCTION_MODELS_FORWARD = 0x603a,
    CONSTRUCTION_MONEY_LABEL = 0x603b,  // the money
    CONSTRUCTION_MONEY = 0x603c,
    CONSTRUCTION_PAUSED = 0x603d,       // shown while the production is paused
    CONSTRUCTION_PAUSE = 0x603e,        // what pauses it
    CONSTRUCTION_SHIELDS = 0x603f,      // all units' shields made better
};

// The first of each run: one for each item, kind, part or model
enum {
    ITEMS_BUTTONS = 0x6200,             // the items' buttons
    ITEMS_NAMES = 0x6280,               // on them: their names,
    ITEMS_LEFT_TEXTS = 0x6300,          // a text at the left
    ITEMS_RIGHT_TEXTS = 0x6380,         // and at the right,
    ITEMS_FIRST_BARS = 0x6400,          // and two bars
    ITEMS_SECOND_BARS = 0x6480,
    CONSTRUCTION_KIND_BUTTONS = 0x6900, // the parts' kinds
    CONSTRUCTION_PART_BUTTONS = 0x6980, // the parts
    CONSTRUCTION_MODEL_BUTTONS = 0x6b00, // the models
};

#endif
