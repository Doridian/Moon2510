// The players. Class_00730a1c is a player for the whole game; for each
// level (DAT_00767aac) it makes a Class_00733b90, its part in that level,
// which is the object the script natives for players get. Only what our
// code reads is a field; the bytes between are unknown_, by offset.
#ifndef E2150_PLAYER_H
#define E2150_PLAYER_H

// A player (0x22c bytes; constructor 0x46b990, config/classes.tsv)
class Class_00730a1c {
public:
    // The vtable, by the functions in its slots. Their parameters' types
    // aren't known beyond their size; our code calls none of them.
    virtual int FUN_0045cb20();
    virtual int FUN_0046bfa0(int a);
    virtual int FUN_0046c6e0(int a);
    virtual Class_00730a1c *FUN_0046bc90(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();
    // sets the number (+0x30), the race (+0x2c) and the name (+0x18), and
    // makes the parts in each level (Class_00733b90)
    virtual int FUN_0046ce50(int number, int race, int a, int b, const char *name);
    virtual int FUN_0046df20(int a);
    virtual void FUN_0046df00(int a);
    virtual void FUN_0046d030(int a, int b);
    virtual void FUN_0046d0d0(int a, int b);

    void FUN_00473380(const char *name, int enabled);   // EnableResearch's
    void FUN_004733d0(int a, const char *name, int enabled);    // EnableBuilding's
    void FUN_00473510(int enabled);     // the military units limit on or off (+0x60)
    void FUN_00473520(int limit);       // the military units limit (+0x64)
    int FUN_006320b0();                 // the military units limit (+0x64)

    BYTE unknown_04[0x28];
    int field_2c;                       // the race: GetRace's
    WORD field_30;                      // the player's bit (0x46ce50 sets it): GetIFF's
    BYTE unknown_32[0x2e];
    int field_60;                       // EnableMilitaryUnitsLimit's
    int field_64;                       // SetMilitaryUnitsLimit's
    BYTE unknown_68[0x184 - 0x68];
    int field_184[20];                  // the scripts' data (GetScriptData, SetScriptData);
                                        // the constructor clears 20, the loader reads 20
    BYTE unknown_1d4[0x22c - 0x1d4];
};

// A player's part in one level (0x288 bytes; constructor 0x4c73b0)
class Class_00733b90 {
public:
    virtual int FUN_0045cc00();
    virtual int FUN_004c77c0(int a);
    virtual int FUN_004c7ce0(int a);
    virtual Class_00733b90 *FUN_004c7500(unsigned flags);  // the deleting destructor
    virtual void FUN_004c8100();
    virtual void FUN_006ffb80();
    virtual int FUN_004c86b0(int a);
    virtual void FUN_004ca940();
    virtual void FUN_004caaa0(int a);

    void FUN_004c9220(int amount);      // AddMoney's
    void FUN_004c9250(int amount);      // SetMoney's
    int FUN_004c9280();                 // GetMoney's
    void FUN_004cf920(const char *name, int enabled);   // EnableBuilding's
    void FUN_004cf940(const char *name, int enabled);   // EnableResearch's
    void FUN_004cf960(int enabled);     // EnableSendingToBase's

    BYTE unknown_04[4];
    Class_00730a1c *field_8;            // its player (FUN_004c8150)
    BYTE unknown_0c[4];
    int field_10;                       // EnableBuilding passes it on
    BYTE unknown_14[8];
    int field_1c;                       // the player's number: GetNumber's (FUN_004c8150)
    BYTE unknown_20[0x28];
    int field_48;                       // money
    BYTE unknown_4c[0x134 - 0x4c];
    int field_134;                      // money collected by now
    BYTE unknown_138[4];
    int field_13c;                      // money: AddMoney and SetMoney both add to it
    BYTE unknown_140[0x16c - 0x140];
    int field_16c;                      // money sent to base
    BYTE unknown_170[0x288 - 0x170];
};

// The players, by number (FUN_0046fe00 reads their bits, +0x30, and masks)
extern "C" Class_00730a1c *DAT_00767a6c[16];

#endif
