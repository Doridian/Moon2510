// The game's dialogs (src/window.h's Class_0073b1bc deriving), by their
// kind: 10 what a building makes, 12 the research, 14 its tree, 15 to 18
// and 23 the players' (src/allies.cpp), 19 a picture behind others, 20 the
// statistics, 22 a game saved or loaded.
//
// Each has a constructor, a function that opens it and a procedure like a
// Win32 dialog's, which gets messages by the numbers Windows has for them,
// less 0x110 for the first two: 0 a command (a the control), 1 the dialog
// made, 0x101 a key, 0x115 a list scrolled.
#ifndef E2150_DIALOG_H
#define E2150_DIALOG_H

#include <windows.h>
#include "array.h"
#include "pages.h"
#include "mission.h"
#include "part.h"
#include "research.h"
#include "script.h"

// The vtable the destructors of arrays of scripts store
class Class_007309f0 {
public:
    static const Vftable vftable;
};

// Whether the player's commands aren't taken (nobody's to give)
extern "C" int FUN_004902e0();

// Where a dialog of a size goes: the middle of the part of the screen the
// panels leave (__stdcall)
extern "C" void __stdcall FUN_004f7600(int width, int height, POINT *out);

// What a dialog's procedure leaves to the library (__stdcall)
extern "C" int __stdcall FUN_00629760(Class_0073b1bc *dialog, unsigned message, int a, int b);

typedef int (__stdcall *DialogProcedure)(Class_0073b1bc *dialog, unsigned message, int a, int b);

// A dialog made from its resource, put in its place and shown
static __forceinline void open_dialog(Class_0073b1bc *dialog, int resource,
                                      DialogProcedure procedure)
{
    dialog->FUN_00627070(resource, 0);
    dialog->FUN_00629420(procedure, 0, 1, 0);
    POINT place;
    FUN_004f7600(dialog->field_20.right - dialog->field_20.left,
                 dialog->field_20.bottom - dialog->field_20.top, &place);
    dialog->FUN_00629d30(place.x, place.y, -1);
    dialog->FUN_00629520(5);
}

// An array as its constructor makes it: empty
template <class A>
static __forceinline void start_array(A &array)
{
    array.field_4 = 0;
    array.field_10 = 0;
    array.field_c = 0;
    array.field_8 = 0;
    set_vftable(&array, &A::vftable);
}

template <class A>
static __forceinline void start_array(A &array, const Vftable *vftable)
{
    array.field_4 = 0;
    array.field_10 = 0;
    array.field_c = 0;
    array.field_8 = 0;
    set_vftable(&array, vftable);
}

// And its destructor, for elements that need none
template <class A>
static __forceinline void destroy_array(A &array, const Vftable *vftable)
{
    set_vftable(&array, vftable);
    if (array.field_4) {
        FUN_0071e2bc(array.field_4);
        array.field_4 = 0;
    }
    set_vftable(&array, &Class_0072b394::vftable);
}

// Scripts, an array (0x14 bytes; vtable 0x7309d0)
class Class_007309d0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046a5d0(int a);
    virtual int FUN_0046a6a0(int a);
    virtual Class_007309d0 *FUN_00466aa0(unsigned flags);

    static const Vftable vftable;

    void FUN_004741c0(int size, int grow, int release);     // MFC's SetSize

    GUID *field_4;                      // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// --- the construction, the research (src/gamedialogs.cpp) --------------------

class Class_0072c744;
class Class_00730aec;

// The construction and the production (0x3f8 bytes; kind 10)
class Class_00734658 : public Class_0073b1bc {
public:
    int FUN_004f83a0();                 // its kind
    int FUN_004f83b0();                 // whether its +0x68 is 0
    int FUN_004f83c0();                 // whether it's 1
    void FUN_004f8f40();                // whether the game is paused, said or not
    void FUN_004f9040();
    void FUN_004f95f0(Class_0072c744 *building, int added);
    void FUN_004f9be0(Class_0073d150 *object);  // one of the part's +0x30's or +0x284's added
    void FUN_004f9c20(Class_0073d150 *object);  // and removed
    void FUN_004f9c60(Class_0072c744 *building);    // a building added
    __forceinline void added(Class_0072c744 *building)      // and inline
    {
        if (field_68 == 1)
            FUN_004f95f0(building, 1);
    }
    void FUN_004f9c80(Class_00730aec *object, int what);    // a building changed
    void FUN_004f9d80(int id);          // a production record added
    void FUN_004f9da0(int id, int other, BYTE change);   // and changed
    void FUN_004fa240(int item);        // a research item done

    int field_68;
    BYTE unknown_6c[0x3f8 - 0x6c];
};

// Its tabs' pages (kind 11)
class Class_007346f0 : public Class_0073c5d0 {
public:
    int FUN_0050aec0();                 // its kind
};

// A lab's page (0x100 bytes; kind 13)
class Class_007348b4 : public Class_0073c5d0 {
public:
    int FUN_0050d2f0();                 // its kind
    void FUN_0050d8b0();                // its tips closed and let go of
    void FUN_0050d990(int on);          // and shown when the mouse is over, or not
    void FUN_0050dd40(int all);         // brought up to date

    BYTE unknown_6c[0xa0 - 0x6c];
    int field_a0;                       // whether it has tips (0x7466b4 at first)
    Tips field_a4;            // the tips
    BYTE unknown_b8[0x100 - 0xb8];
};

// The researches (0x7c bytes; kind 12)
class Class_00734818 : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734818 *FUN_0050b520();     // the constructor
    Class_00734818 *FUN_0050b550(unsigned flags);   // the deleting destructor
    int FUN_0050c1e0();                 // its kind
    void FUN_0050c6b0();                // whether the game is paused, said or not
    int FUN_0050c7b0();                 // field_74, which is then 0
    int FUN_0050c7c0();                 // field_78, which is then 0
    int FUN_0050c7d0(int x, int y, unsigned keys);  // its slot 16: the page's first
    void FUN_0050c830();                // the player's labs changed: its pages told
    void FUN_0050c860();                // its money and its pages brought up to date

    Class_0073b520 *field_68;           // the tabs
    int field_6c;                       // the money shown
    Class_0073badc *field_70;           // the text it's in
    int field_74;
    int field_78;
};

// A research item's place in the tree (0x44 bytes)
class Type_00511020;

// Such places, an array (0x14 bytes)
class Class_00734968 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00734968 *FUN_00525750(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_006c5cd0(int size, int grow, int release);     // MFC's SetSize

    Type_00511020 **field_4;            // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Type_00511020 {
public:
    void FUN_00511020();                // the destructor, the ones under it let go of too

    int field_0;                        // the research item, by its index
    int field_4;                        // 1 once it's done
    BYTE unknown_8[0x18 - 8];
    Type_00511020 *field_18;            // the one above it
    Class_00734968 field_1c;            // the ones under it
    int field_30;                       // its column
    int field_34;                       // and its row
    int field_38;                       // the same from the first shown, or -1
    int field_3c;
    int field_40;                       // 1: to be drawn again
};

// The places by their items (0x1c bytes; the shape of MFC's CMap, vtable
// 0x734a9c)
class Class_00734a9c {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00734a9c *FUN_00525790(unsigned flags);  // the deleting destructor

    struct Entry {
        Entry *field_0;                 // the next in its chain
        unsigned field_4;               // its hash
        unsigned field_8;               // the item
        Type_00511020 *field_c;
    };

    // MFC's Lookup, inline: the entry, or 0
    __forceinline Entry *find(unsigned key)
    {
        if (field_4) {
            for (Entry *entry = field_4[(key >> 4) % field_8]; entry; entry = entry->field_0) {
                if (entry->field_8 == key)
                    return entry;
            }
        }
        return 0;
    }

    Entry **field_4;                    // the chains
    unsigned field_8;                   // how many
    BYTE unknown_c[0x1c - 0xc];
};

// The buttons, by column and row
typedef PageArray<Class_0073b264 *, Class_00731084> Buttons;

// The research tree (kind 14)
class Class_00734a04 : public Class_0073b1bc {
public:
    Class_00734a04 *FUN_00511660(unsigned flags);   // the deleting destructor
    void FUN_00511690();                // the destructor
    int FUN_00512ec0();                 // its kind
    void FUN_005138f0();                // its scrolling buttons, enabled or not
    void FUN_00513a50(int page);        // scrolled to the right by one, or by a page
    void FUN_00513b00(int page);        // and down
    void FUN_00513bb0();                // the money brought up to date, and the queue
    void FUN_00513cb0();                // whether the game is paused, said or not
    int FUN_00513db0();                 // field_b8, which is then 0
    int FUN_00513dd0();                 // field_b4, which is then 0
    void FUN_00513df0(int column, int row);     // the first shown set
    void FUN_00513e40(Type_00511020 *place, int hidden);    // a place put where it goes, and
                                        // the ones under it
    void FUN_00513f50(Type_00511020 *place, int column, int row);   // drawn
    void FUN_00515380();                // emptied
    int FUN_005167c0(Type_00511020 *place);     // the last row it or one under it is in
    void FUN_00516810(unsigned item);   // a research item done
    void FUN_005168a0();                // the player's labs changed: the next
    void FUN_005168b0();                // the queue brought up to date
    void FUN_005169c0(Class_00730a48 *queue);

    // Emptied and filled again from a column and a row
    __forceinline void scroll(int column, int row)
    {
        FUN_00515380();
        field_dc = column;
        field_e0 = row;
        put();
        FUN_005138f0();
    }
    __forceinline void put()
    {
        for (int i = 0; i < field_68.field_8; i++)
            FUN_00513e40(field_68.field_4[i], 0);
    }

    // A button, 0 past the end
    __forceinline Class_0073b264 *button(int column, int row)
    {
        int index = row * field_d0 + column;
        return index < field_fc.field_8 ? field_fc.field_4[index] : 0;
    }

    Class_00734968 field_68;            // the places that have none above them
    Class_00734a9c field_7c;            // all of them, by their items
    Class_00730a48 field_98;            // the queue shown
    int field_ac;                       // how many columns there are
    int field_b0;                       // and rows
    int field_b4;
    int field_b8;
    int field_bc;                       // the money shown
    BYTE unknown_c0[0xd0 - 0xc0];
    int field_d0;                       // how many columns are shown
    int field_d4;                       // and rows
    BYTE unknown_d8[4];
    int field_dc;                       // the first column shown
    int field_e0;                       // and row
    BYTE unknown_e4[4];
    Class_0073badc *field_e8;           // the money's text
    BYTE unknown_ec[0xfc - 0xec];
    Buttons field_fc;                   // the buttons
};

// --- the players' dialogs (src/allies.cpp) -----------------------------------

// A player chosen for what's selected (0x7c bytes; kind 15; resource 0x92)
class Class_00734abc : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734abc *FUN_00516d10();     // the constructor
    Class_00734abc *FUN_00516d40(unsigned flags);   // the deleting destructor
    int FUN_00516d90();                 // opened
    int FUN_00516e00();                 // its kind
    void FUN_00516f10();                // the list filled

    Class_0072b6a0 field_68;            // the players' numbers, by the list's entries
};

// The alliances (0xd0 bytes; kind 16; resource 0x96)
class Class_00734b54 : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734b54 *FUN_00517220();     // the constructor
    Class_00734b54 *FUN_005172b0(unsigned flags);   // the deleting destructor
    int FUN_00517370();                 // opened
    int FUN_005173e0();                 // its kind
    void FUN_00517740();                // brought up to date
    void FUN_00517b10();                // filled
    void FUN_005187f0();                // the first list scrolled, the others with it
    void FUN_00518820();                // the second
    void FUN_00518850();                // and the third
    void FUN_00518880(const Type_006fe590 *text, int what); // a button given
    void give(const Type_006fe590 *text, int what);         // the same, inline
    void FUN_005188e0(int state);       // the buttons for a player
    void FUN_00518ce0();                // an alliance offered to the player selected,
    void FUN_00518d20();                // made neutral
    void FUN_00518d60();                // or an enemy

    Class_0073b8b0 *field_68;           // the lists: names,
    Class_0073b8b0 *field_6c;           // races
    Class_0073b8b0 *field_70;           // and what each is to the player
    Class_0073badc *field_74[4];        // the buttons
    int field_84[4];                    // what each does: 1 an alliance offered, 2 neutral,
                                        // 3 an enemy, 4 the dialog closed; 0 nothing
    Class_0072b6a0 field_94;            // the players, by entry: their numbers,
    Class_0072b6a0 field_a8;            // the names' colours less 1
    Class_0072b6a0 field_bc;            // and what they were to the player: 0 offered an
                                        // alliance, 1 an ally, 2 an enemy, 3 neutral
};

// An alliance another player offers (0x6c bytes; kind 17; resource 0x97)
class Class_00734bec : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734bec *FUN_00518da0();     // the constructor
    Class_00734bec *FUN_00518dc0(unsigned flags);   // the deleting destructor
    int FUN_00518df0(int player);       // opened
    int FUN_00518e60();                 // its kind
    void FUN_00518f30();                // the question's text
    int FUN_0062f4c0();                 // field_68

    int field_68;                       // the player who offers it
};

// Units or money given to an ally (0x90 bytes; kind 18; resource 0x98)
class Class_00734c84 : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734c84 *FUN_00519270();     // the constructor
    Class_00734c84 *FUN_005192b0(unsigned flags);   // the deleting destructor
    int FUN_0062f4c0();                 // field_68
    int FUN_00519310(int money);        // opened
    int FUN_00519380();                 // its kind
    void FUN_00519660();                // the lists filled again if the allies have changed
    void FUN_00519690();                // its controls set
    void FUN_00519940();                // the lists filled

    int field_68;                       // 1 for money
    Class_0072b6a0 field_6c;            // the allies' numbers, by entry
    WORD field_80;                      // the allies when the lists were filled, by bit
    BYTE unknown_82[2];
    Class_0073b8b0 *field_84;           // the lists: names
    Class_0073b8b0 *field_88;           // and races
    Class_0073badc *field_8c;           // the button of the amount
};

// A script chosen for what's selected (0x80 bytes; kind 23; resource 0x9f)
class Class_00734fbc : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734fbc *FUN_005234d0();     // the constructor
    Class_00734fbc *FUN_00523500(unsigned flags);   // the deleting destructor
    int FUN_00523550();                 // opened
    int FUN_005235c0();                 // its kind
    void FUN_005236f0();                // the list filled

    Class_007309d0 field_68;            // the scripts, by entry
    int field_7c;                       // the entry the units have now: -1 none, -2 they
                                        // differ
};

// --- the picture behind the others ------------------------------------------

// A full screen's picture (0x68 bytes; kind 19)
class Class_00734d1c : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734d1c *FUN_00519df0();     // the constructor
    Class_00734d1c *FUN_00519e10(unsigned flags);   // the deleting destructor
    int FUN_00519e40(const RECT *where, int picture, int other, int a);     // opened
    int FUN_0051a010();                 // its kind
};

// --- the statistics (src/statistics.cpp) --------------------------------------

// What the parts have made of their days, an array (0x14 bytes)
class Class_00730980 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00730980 *FUN_00524aa0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0046abb0(int size, int grow, int release);     // MFC's SetSize

    Type_004c93a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The same, which sorts itself (0x18 bytes; vtables 0x7350ec and 0x734e4c)
class Class_00734e4c : public Class_00730980 {
public:
    static const Vftable vftable;

    typedef int (__stdcall *Compare)(const Type_004c93a0 *a, const Type_004c93a0 *b);

    Class_00734e4c *FUN_00524b50(Compare compare);      // the constructor
    void FUN_00525070(int first, int last);     // sorted, the last element with -1

    Compare field_14;                   // 0x524b20
};

// A line of a page (0x58 bytes): a number of each player's
struct Type_00734f00 {
    Type_006fe590 field_0;              // its text
    int field_4;                        // 1 if it's shown
    unsigned field_8;                   // bits; 0 and 1: a bar shows it, 2: a number,
                                        // 4: the bar's whole is another line's
    BYTE unknown_c[0x14 - 0xc];
    int field_14;                       // that line
    BYTE unknown_18[4];
    Class_0072b6a0 field_1c;            // by the player: the numbers,
    Class_0072b6a0 field_30;            // how much of them is shown yet,
    Class_0072b6a0 field_44;            // and how much of the bar, in hundredths

    __forceinline void destruct();      // the destructor, inline
    void FUN_0051ee80();                // and out of line
};

// A page's lines, an array (0x14 bytes)
class Class_00734f00 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00734f00 *FUN_00525810(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_00734f00 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The texts and the bars, by line and player
typedef PageArray<Class_0073badc *, Class_00731084> Controls;

// A page of the statistics (0xe8 bytes; kind 21)
class Class_00734e68 : public Class_0073c5d0 {
public:
    static const Vftable vftable;

    Class_00734e68 *FUN_0051b1e0(Class_00734e4c *parts);    // the constructor
    Class_00734e68 *FUN_0051b2a0(unsigned flags);   // the deleting destructor
    void FUN_0051b3c0(Class_0073b520 *tabs, int index, int kind);   // made, a page of the tabs
    int FUN_0051ef10();                 // its kind
    int FUN_0051ef20(unsigned message, int a, int b);   // a message: whether it's done with
    void FUN_0051f080();                // the time passed, the numbers grown
    int FUN_0051f140(int part, int what);       // a number of a part's
    void FUN_005204b0(int percent);     // the numbers grown to so much of the greatest
    void FUN_005206d0();                // and back to 0

    // The numbers from 0 again, growing or not
    __forceinline void restart(int growing)
    {
        field_dc = growing;
        field_e0 = 0;
    }

    BYTE unknown_6c[4];
    Class_00734e4c *field_70;           // the parts
    Class_00734f00 field_74;            // the lines
    Class_0072b6a0 field_88;
    Class_0072b6a0 field_9c;            // the greatest number of each line that's shown
    BYTE unknown_b0[4];
    Controls field_b4;   // the texts
    Controls field_c8;   // and the bars
    int field_dc;                       // 1 while the numbers grow
    __int64 field_e0;                   // the clock when they began to, 0 at first
};

// The statistics (0x88 bytes; kind 20)
class Class_00734db4 : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734db4 *FUN_0051a270(unsigned flags);   // the deleting destructor
    int FUN_0051a340();                 // its kind
    void FUN_0051a5e0();                // its button, its tabs and its pages made
    void FUN_0051a880();                // and the players' names

    Class_00734d1c *field_68;           // the picture behind, held
    Class_0073b520 *field_6c;           // the tabs
    Class_00734e4c field_70;            // the parts
};

// --- a game saved or loaded (src/savedialog.cpp) ----------------------------

// The files' dialog (0xb8 bytes; kind 22; resources 0x9d and 0x3caa)
class Class_00734f14 : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734f14 *FUN_00520750();     // the constructor
    Class_00734f14 *FUN_005207f0(unsigned flags);   // the deleting destructor
    int FUN_00520a60();                 // its kind
    // The files and their titles: a mission's saves (0x520a70), the others'
    // (0x5210b0), and a third kind to load (0x521530)
    void FUN_00520a70(Class_00734fac *files, Class_00734fac *titles, Class_0072b6a0 *numbers,
                      int *seen);
    void FUN_005210b0(Class_00734fac *files, Class_00734fac *titles, Class_0072b6a0 *numbers,
                      int *seen);
    void FUN_00521530(Class_00734fac *files, Class_00734fac *titles, Class_0072b6a0 *numbers);
    void FUN_00521ea0(Type_006fe590 *out, int number);  // a file's name, for a number
    int FUN_00522610();                 // what a question's answer leads to, once there's one
    void FUN_00522980();                // its list filled
    void FUN_00522bb0();                // saved
    void FUN_00522e10();                // loaded
    void FUN_005231e0(int question, const Type_006fe590 *text);     // a question asked

    Class_0073b1bc *field_68;           // the window it was opened over, held
    int field_6c;                       // 1 if it paused the game
    int field_70;                       // 1 to load, 0 to save
    int field_74;                       // what the menu's 0x64f300 gets once it's closed
    int field_78;                       // the question asked: 1 a file replaced, 2 deleted,
                                        // 3 loaded though the land has changed; 0 none
    int field_7c;                       // 1 unless a file has been chosen
    Class_00734fac field_80;            // the files,
    Class_00734fac field_94;            // and their titles, by the list's entries
    Class_0073b8b0 *field_a8;           // the list
    Type_006fe590 field_ac;             // the title to save with, at first
    Type_006fe590 field_b0;             // the file to load
    int field_b4;                       // the entry the question is about
};

// Opened over a window, if there's one, its place the middle if number is -1
extern "C" Class_00734f14 *__stdcall FUN_00520950(int load, int number, Class_0073b1bc *over);

#endif
