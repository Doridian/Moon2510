// The object at g_interface (GameInterface, 0x81c bytes; constructor
// 0x47b4b0), made as a game starts (0x46328d, 0x464725, 0x4695dc) and
// destroyed as it ends. Only what our code calls or reads is declared.
#ifndef E2150_GAME_H
#define E2150_GAME_H

#include <windows.h>
#include "string.h"
#include "position.h"
#include "interface.h"
#include "objects.h"

class Level;
class PlayerPart;
class UnitList;
class CountedObject;
class Stream;
class Position;
class CActive;
class CountedObject;
class Building;
class MapObject;
class UnitCommand;
class Dialog;
class Class_007310a8;
class SelectionPage;
class Class_00733ed4;
class Class_00733fdc;
class Class_007340e4;
class Class_007341ec;
class Stream;
struct Vftable;
template <class T> class Held;          // src/building.h

// Its base: the vtable and one word (constructor 0x6ffb60). The counted
// base, CountedObject, shares four of its six slots.
class SavedObject {
public:
    virtual unsigned class_bits();
    virtual int FUN_006ffb90(Stream *stream);           // read from a stream: field_4
    virtual int FUN_006ffbb0(Stream *stream);           // written to one
    virtual SavedObject *deleting_destructor(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();

    static const Vftable vftable;

    SavedObject *construct();           // the constructor

    DWORD field_4;                      // 0 at first
};

// The music of a level (0x44 bytes; vtable 0x732ca4; the game's +0x288;
// src/music.cpp): the race's tracks, played one after another by what goes on
class Class_00732ca4 : public SavedObject {
public:
    static const Vftable vftable;

    Class_00732ca4 *construct();        // the constructor
    void destruct();                    // the destructor
    Class_00732ca4 *FUN_004b85f0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_004b8640(Stream *stream);           // slot 1: read
    int FUN_004b8720(Stream *stream);           // slot 2: written

    void FUN_004b8830(int race);        // another race's: from the start
    void FUN_004b8880();                // its tracks counted
    void FUN_004b89b0();                // kind 3 asked for, at this tick
    void FUN_004b89c0();                // a tick: every 61, another if none plays
    void FUN_004b8a80(int kind);        // the next of a kind played

    int field_8;                        // the race, 1 to 3
    int field_c;                        // which track of its kind plays, or -1
    int field_10;                       // the last one's kind
    int field_14;                       // the last of each kind: 1,
    int field_18;                       // 2,
    int field_1c;                       // and 3, or -1
    int field_20;                       // how often in a row the last of kind 3 was
    int field_24;                       // kind 3 asked for,
    int field_28;                       // and at which tick, or -1
    int field_2c;                       // the ticks to the next look
    const struct Type_004b8880 *field_30;   // its tracks
    int field_34;                       // how many of kind 1,
    int field_38;                       // 2,
    int field_3c;                       // and 3
    int field_40;                       // the kind playing, or 0
};

// The slots are written by tools/vtable.py (00730f90 0073d138)
class GameInterface : public SavedObject {
public:
    virtual void FUN_0047cfa0();        // a game begins
    virtual int FUN_0047e0b0(int a);
    virtual void FUN_0047d950(Level *level);           // a level shown first: its part's
    virtual void FUN_0047d9a0(Level *level, int b);           // and one destroyed
    virtual int FUN_00482ac0(MapObject *object);       // the cursor's number
                                                // over an object, and over a tile
    virtual int FUN_004827c0(int x, int y);
    virtual int FUN_004834b0();
    virtual int FUN_00483980(unsigned key, BYTE state);  // a key pressed
    virtual int FUN_00483cc0(BYTE key);        // and let go
    virtual int FUN_00487c60(const Position *position, BYTE keys);
    virtual int FUN_00487c80(const Position *from, const Position *position, BYTE keys);
    virtual int FUN_00487e70(const Position *position, int a);
    virtual int FUN_00487f10(const Position *position, int b);
    virtual int FUN_00488410(const Position *position, int b);
    virtual int FUN_00488420(const Position *position, int b);
    virtual int FUN_00488430(const Position *position, int b);
    virtual int FUN_004880f0(const Position *position, int a);
    virtual int FUN_004882c0(const Position *position, int b);
    virtual int FUN_0048a3a0(Dialog *window, unsigned message, int id, int param);
                                        // the procedure of the game's windows (0x654da0)
    virtual void FUN_00481a20();        // the cursors, by what's selected
    // What's shown and selected of a level, by index, or -1 for all, forgotten;
    // pages: the panel's pages emptied too
    virtual void FUN_004834d0(int index, int pages);
    virtual void FUN_00488d60(Held<MapObject> object);        // the left button on an object
    virtual void FUN_004889f0(int x, int y);    // and on a tile
    virtual void FUN_004834c0();
    virtual int FUN_00481e10(MapObject *object);
    virtual int FUN_00481c60(int x, int y);
    virtual class MenuWindow *FUN_0048a390();         // the menu on the bar

    static const Vftable vftable;

    GameInterface *construct();         // the constructor
    void destruct();                    // the destructor
    GameInterface *FUN_0047ba20(unsigned flags);    // slot 3: the deleting destructor
    void FUN_0047c130();                // a game loaded: its menu, and the files forgotten
    int FUN_0047c300(Stream *stream);           // slot 1: read
    int FUN_0047c790(Stream *stream);           // slot 2: written
    CActive *FUN_0047edd0();            // the one vehicle selected, or 0
    void FUN_0048a8d0();                // the panel brought up to date
    void FUN_0048b4b0(int x, int y, int layer);     // the view brought to a tile

    // Text to the console in a level: SetConsoleText2's, and with a colour,
    // SetConsoleTextCol2's
    void FUN_0048e370();                // 0x571440's, as a mission ends
    // The interface told of a change in diplomacy between two players, by
    // number: 0 allied, 1 neutral, 2 enemies, 3 an alliance offered, 4 one
    // refused (as src/diplomacy.cpp passes them)
    void FUN_0048f790(int number, int other, int change);
    void set_console_text(Level *level, const WCHAR *text);
    void set_coloured_console_text(Level *level, int colour, const WCHAR *text);
    void FUN_004900c0(WideText *out);             // the question whether the mission ends
    PlayerPart *get_part();             // a player's part, its +8: 0x5884b0 acts for it alone
    void FUN_00489990(const ByteText &text);        // 0x5723f0's
    void FUN_0048e690(Level *level, const WideText &text); // SetConsoleText's
    void FUN_0048e990(Level *level, int colour, const WideText &text);
        // SetConsoleTextCol's
    void FUN_004895e0(UnitList *unit, CountedObject *object);          // 0x4c6130's
    int FUN_0047fe50(CountedObject *object);        // 0x5b55a0's, with its flag set
    int FUN_0047fe00(CountedObject *object);        // 0x5b55a0's, with it clear

    // What a player's part (src/part.cpp) tells it while it's shown
    void FUN_004892c0(Building *building);          // a building added
    void FUN_00489310(Building *building);          // and removed
    void FUN_00489490(CountedObject *object);       // one of +0x30's or +0x284's added
    void FUN_004894d0(CountedObject *object);       // and removed
    void FUN_00489510(Building *building, int a);
    void FUN_00489560();
    void FUN_00489570(UnitList *unit);              // a unit with a list added
    void FUN_004895c0(CountedObject *unit);         // and removed
    void FUN_004897c0(CActive *vehicle, int kind, CountedObject *building);            // a vehicle added
    void FUN_00489820(CActive *vehicle);            // and removed
    void FUN_00489840(int item, int a);             // a research item done
    void FUN_004899d0(int id, int other, BYTE change);   // a production record changed
    void FUN_00489a40(int id);                      // and added
    void FUN_00489aa0(CActive *unit, int a);
    void FUN_00489b50();                            // the player's labs changed
    void FUN_00489ba0(int entry, int enabled);      // a building enabled or not
    void FUN_005e4480(int item, int enabled);       // a research item: it does nothing
    void FUN_0047d650(PlayerPart *part);            // another part shown, or none with 0

    // What's selected
    ListSlot *selected_here();          // the level's
    int FUN_00480330(CActive *unit);            // one no longer, or with 0 none
    int FUN_0047fed0(CActive *object, int told, int level);            // an object selected
    int FUN_0047fe90(CountedObject *object, int a);
    int FUN_0048d520();                 // whether one is the player's, of the kind 0x20c00000,
                                        // with its slot 232 set
    int FUN_004814f0(BYTE by, BYTE how, MapObject *like);         // the objects a click
                                        // or a drag finds selected
    int FUN_0047f7c0();                 // whether there's one of a kind 0x20000 after the
                                        // first, the first a vehicle of the player's
    void FUN_0048d690();                // the commands it can be given found
    // The objects in a rectangle selected (how 0 or 1; 0: the others no longer) or not,
    // and those the rectangle covers as the camera shows it
    int FUN_00480550(int x1, int y1, int x2, int y2, int layer, BYTE how);
    int FUN_00480930(int x1, int y1, int x2, int y2, int layer, int camera, BYTE how);
    void FUN_00488460();                // the left button on an object or a tile, by what the
                                        // mouse is doing
    int more();                         // whether another is held after it, inline
    void FUN_0048d000();                // the building being put ordered
    void FUN_0048dcc0();                // the commands what's selected can be given, again
    void FUN_0047efc0();                // what the tick's update does each 15 ticks:
    void FUN_0047f3e0();
    void FUN_0047e970();
    void FUN_0047fa20();                // the levels in +0x324 brought up to date
    void FUN_004939c0();                // the player's files sent to the other machines
    void FUN_0047d370();                // the game shown: a player's files given to it
    int cursor(int index);              // inline: a cursor,
    CountedObject *only();              // and the one selected, 0 for none or several
    CActive *own_building();            // the building of its own that is, or 0
    int FUN_0047f640();                 // whether the first is the player's and takes orders
    void FUN_00489e10(int a);
    void FUN_00489f80(int a, int b, int c);     // what the interface shows of it, again
    SelectionCommandArray *FUN_0048de70();  // the commands it can be given
    void FUN_0047f9e0(MapObject *object);       // the object's level's bit in +0x328 set

    // An item of a page pressed (src/pages.cpp)
    void FUN_0048bc80(CountedObject *object, int a, int ctrl, int shift,
                      int anothers);    // selected; another player's too, if it's seen
    void FUN_0048bea0(CountedObject *object, int anothers);     // looked at
    void FUN_0048c030(int index, int a, int ctrl);  // a unit with a list, by its place
    void FUN_0048c1b0(int index);
    void FUN_0048c410(int id);          // a building chosen to be put somewhere
    void FUN_0048c550(int id);
    void FUN_0048c900(MenuCommand *command, int index);
    void FUN_0048b1c0(int place);       // one of those selected, by its place, alone
    void FUN_0048b5c0(int place);       // it's looked at,
    void FUN_0048b820();                // and the first one
    void FUN_0048c620(int order);       // where an order of the first one's queue goes
    int is_alone(CountedObject *object);    // inline: whether it's all that's selected
    void leave_order();                 // and what 0x48d2d0 does, without what follows

    // The interface's windows and panels
    void close_window();                // as 0x483400, inline (src/interface.cpp)
    void FUN_00483400();                // the window at +0x388 closed, while +0x394 is above 0
    void FUN_0048ba50();                // the first tab chosen, while the panel's shown
    void FUN_0048ba70(int tab);         // a tab chosen
    void FUN_0048d2d0();                // the drag or the order's place no longer shown
    void FUN_0048f220(int hour, int minute, WideText *out);           // a time, as text
    void FUN_0048ea80(int strength, int x, int y, WideText *out);            // and a wind
    void FUN_0048f360();                // the money shown again: it's unknown,
    void FUN_0048f370();                // and now
    void FUN_0048f4d0(int resumed);     // the game let go on, or a dialog brought up to date
    void FUN_0048f560(int paused, int a);   // the pause shown in the console's place
    void FUN_00494900(int a);           // the same while it's paused
    void FUN_00490d60();                // what the panel shows of the weather and the time again
    void FUN_00490f90();                // the voices in +0x398 found
    int FUN_00490300(int group);        // the group a building's vehicles of the kind the mouse
                                        // is over go to: 0 without one
    void FUN_006c58d0();                // the screen made in the state 3 (0x64f0f0)
    int FUN_00483d00(int key, int pressed);     // a key's command, given
    void FUN_00483e00(int command, int pressed, int a);
    void FUN_00486e40();                // the next tab,
    void FUN_00486f30();                // and the labs' panel's
    void FUN_004891f0(int keys);
    Class_00731034 *FUN_00490ce0();     // its +0xe8
    int FUN_00490cf0(CountedObject *building);      // a building's place in it, or -1
    int FUN_00490d20(int group, Type_00490760 *building);   // a group's, for one building
    Level *FUN_0048e320();              // the level of the part it shows
    int FUN_0048e330(const ProductionRecord *record);  // 0x5273f0's, by the player's race
    void FUN_0048e350(const ProductionRecord *record);  // and 0x5271d0's
    void FUN_004907c0(CActive *vehicle, Building *building);
    // The tiles the mouse is over or drags over, within the level's edges;
    // and in the grid's cells
    void FUN_00481360(RECT *out);
    void FUN_004814b0(RECT *out);

    void FUN_00487ac0();                // what the mouse is doing given up: escape, the right
                                        // button
    int FUN_00483a40(int key, int *paused);     // a key while a dialog's shown: whether it's
                                        // one of the four commands' it opens and closes
    void FUN_00484c40();                // the three dialogs' commands
    void FUN_00484e20(int a);
    void FUN_00485360();
    void FUN_004855d0();                // the allies' dialog, in a game of one level
    void FUN_00485740();                // money given: with 0 to those selected's owner's allies,
    void FUN_004858a0();                // and with 1
    // Where the view goes
    void FUN_00485a20();                // where the building selected sends what it makes
    void FUN_00485c70();                // the last places something happened, one after another
    void FUN_00485f70();                // the unit selected followed, or no longer
    void FUN_0048b330(CountedObject *object);   // to an object,
    void LS_00488a20(int number);       // where the view is, kept,
    void LS_00488d00(int number);       // and gone back to
    void LS_00488e90();                 // the player's next unit
    void LS_004891d0();                 // where the first transporter selected takes things from,
    void LS_00489400();                 // and where it puts them
    // The groups, by number: made of what's selected, and selected
    void FUN_00486720(int group);
    void FUN_00486b40(int group);
    // A building of a kind (FUN_004876f0's) chosen to be put somewhere
    void FUN_00487550(int kind, int second);

    // The commands (src/orders.cpp): one given to what's selected, or sent
    // to the machines of a game of several, with the objects it's for (0:
    // what's selected)
    void give_command(UnitCommand *command, OrderArray *objects);
    // Commands given to what's selected
    void LS_00490140(BYTE a);           // 0x163, and nothing chosen for the next click
    void LS_004901b0(BYTE a);           // 0x164
    void LS_00490220();                 // 0x165
    void FUN_0048af30(int on);          // 0x11a, or 0x11b as it's off again
    void FUN_0048b010(int on);          // 0x11d, or 0x11e
    void LS_00487cb0();                 // the buildings' tab chosen, if it has a page
    void LS_00487cd0();                 // the units with lists',
    void LS_00487cf0();                 // the vehicles'
    int FUN_00491f80(BYTE **out, UnitCommand *command, OrderArray *objects);            // encoded:
                                        // how many bytes
    BYTE FUN_00492340(NumberBlock *last, NumberBlock *changed);         // what's selected
                                        // against the last command's: 1 the same, 2 more
                                        // after them, 3 some gone, 0 neither (changed: all)
    // Several commands given at once, from a dialog: those that differ by
    // their targets alone are sent as one, for the targets
    void FUN_00491810(CommandArray *commands);
    void FUN_00491e60(const ProductionRecord *record);  // a production record added,
    void FUN_00491ef0(const ProductionRecord *record);  // and one changed: sent too
    int FUN_00492230(BYTE **out, const ProductionRecord *record);   // encoded: how many bytes
    // A message from a machine, by its first byte
    void FUN_004925a0(const BYTE *message, int size, int player);
    void FUN_00492700(const BYTE *message, int size, int player);   // a command's
    void FUN_00492e70(PlayerPart *part, UnitCommand *command, ListSlot *objects,
                      int player);      // carried out
    void FUN_00493800(const BYTE *message, int size, ProductionRecord *record);  // a record read
    void FUN_00493d70(const BYTE *message, int size, int player);   // a player's files' ids
    // The ids two dialogs show and what they're called: in a game of several
    // machines something was to be done with them, and nothing is
    void FUN_00494000(IdArray *ids, class LSClass_0074facc *names);
    void FUN_00494020(IdArray *ids, class Class_007309e0 *names, class NumberArray *kinds);
    // The second in Lost Souls, whose linker made one of all the empty
    // functions of three arguments
    void FUN_004c62b0(IdArray *ids, class LSClass_0074facc *names, class NumberArray *kinds);
    void FUN_00494930(int split, int *numbers, int count);     // the numbers' low words put
                                        // before their high ones, or back
    // Those an order or a click makes, by the command's type
    void FUN_00489bd0();                // 0xf2
    void FUN_00489c30();                // 0xf3
    void FUN_00489c90();                // 0xf5
    void FUN_00489cf0();                // 0xf6
    void FUN_00489d50();                // 0xf7
    void FUN_00489db0();                // 0xf4
    void FUN_0048b0f0();                // 0xf7, while +0x28c is set
    void FUN_0048b160();                // 0xf4, and +0x28c cleared
    void FUN_0048d330(int item);        // 0x116: a research item queued
    void FUN_0048d390(int item);        // 0x117
    void FUN_0048d3f0(int item);        // 0x118
    void FUN_0048d450(int a, BYTE b);   // 0x105
    void FUN_0048d4c0(int a);          // 0x15
    void FUN_0048de80(int other);      // 0x11f: an alliance with the player offered
    void FUN_0048def0(int other);      // 0x11e: the player made neutral
    void FUN_0048df60(int other);      // 0x11d: and an enemy
    void FUN_0048dfd0(int other, int accept);     // 0x120: the player's offer answered
    void FUN_0048e050(int a);          // 0x121
    void FUN_0048e0b0(int a, int b);   // 0x122
    void FUN_0048e120(Type_0048e120 a); // 0x123
    void FUN_0048e1a0(int a);           // 0x126
    void FUN_0048e240(int a, int b);    // 0x11a
    void FUN_0048e2c0(int a);           // 0x119
    void FUN_004865d0(int a);           // 0x9e
    void FUN_00486640(int a);           // 0x9f
    void FUN_004866b0(BYTE a);          // 0xa0
    void FUN_004862a0();                // 0x9b: the game faster
    void FUN_004863b0();                // 0x9c: slower
    void FUN_004864c0();                // 0x9d: at its usual speed
    void FUN_00486110();                // 0x9a: paused, or let go on

    PlayerPart *part;                   // the player's part it shows
    ListSlot selected[4];               // what's selected, by level
    int level_index;                    // the level shown: its index
    int field_20;                       // 1 at first
    Class_00731044 groups;              // the groups
    int field_38;                       // -1 at first: the group chosen, in its high word
    OrderMarks order_marks;
    Class_00731034 field_e8;            // buildings and the groups their vehicles go to
    Class_0072eaac field_fc;            // the cursors: a number for each of what's under the mouse
    unsigned field_1fc;                 // a tick: 10000 before the start at first
    int field_200;
    BYTE mouse_state;                   // what the mouse is doing: 0 nothing, 1 to 4
    BYTE field_205;
    BYTE unknown_206[2];
    int field_208;
    int field_20c;
    BYTE field_210;
    BYTE unknown_211[3];
    int click_command;                  // the command a click gives; 2 at first
    int field_218;
    int field_21c;
    int field_220;                      // -1 at first
    int field_224;                      // a tile, or -1
    int field_228;
    Position field_22c;                 // where a drag began
    Position field_232;                 // and where it is
    int field_238;
    int field_23c;
    SelectionCommandArray field_240;    // the commands what's selected can be given
    LSClass_0074c954 field_258;
    int field_26c[4];                 // -1 at first
    int field_27c;
    int field_280;
    int field_284;                      // 15 at first
    int field_288;
    BYTE field_28c;                     // the vehicles held (1) or their orders kept (2): the
                                        // orders 0xf2 and 0xf5; 0 neither
    BYTE unknown_28d[3];
    int field_290;
    int field_294;
    Position field_298;                 // its third word 0xffff at first
    BYTE unknown_29e[2];
    int field_2a0;                      // -1 at first
    Class_00735100 field_2a4;
    WideText field_2cc[4];              // the console's text, by level
    Class_00732ca4 field_2dc;
    CountedObject *field_320;           // held
    unsigned field_324;                 // levels, by bit
    int field_328;
    int field_32c;                      // -1 at first
    int field_330;
    int field_334;                      // while set, Defeat says nothing of other players
    int field_338;                      // -1 at first
    Dialog *dialog;                     // the dialog shown, held
    class MenuWindow *field_340;        // the menu on the bar, or 0
    SelectionPage *selection_page;      // the panel's pages, held: of what's selected,
    Class_00733ed4 *field_348;          // of what can be built,
    Class_00733fdc *field_34c;          // of the buildings,
    Class_007340e4 *field_350;          // of the units with lists,
    Class_007341ec *field_354;          // of the vehicles
    int field_358[5];                   // and their tabs, by index
    int field_36c;                      // the money shown, -1 for none
    int field_370;
    unsigned field_374;                 // the weather shown, 0x80000000 for none
    unsigned field_378;
    unsigned field_37c;
    WideText field_380;
    BYTE field_384;                     // the time shown, 0xff for none
    BYTE field_385;
    BYTE unknown_386[2];
    Class_007310a8 *field_388;          // a building's tip, held
    int field_38c;
    int field_390;
    int field_394;                      // above 0 while +0x388's is shown
    Class_00731014 field_398;           // the voices of what's on the map (0x490f90)
    int field_3ac;
    int field_3b0;
    NumberBlock field_3b4;              // what the last command sent named (0x491f80),
    NumberBlock field_3c0;
    NumberBlock field_3cc;              // and what this machine's last did
    BYTE *field_3d8;                    // commands waiting to be sent,
    int field_3dc;                      // and how many bytes
    BYTE *field_3e0;                    // a command encoded,
    int field_3e4;                      // and how many bytes there's room for
    NumberBlock field_3e8[16];          // the objects its last command was for, by player
    ListSlot field_4a8;                 // and those a message's is for
    Type_00493d70 field_4ac[16];        // and the players' files, by player
    int field_86c;                      // while set, a command given goes to the others in a
                                        // game of several machines
};

extern "C" GameInterface *g_interface;

#endif
