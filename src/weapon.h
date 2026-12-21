// What's mounted on a unit (its base's slot 27, 0x40d0a0): the weapons and
// the other mounts the vehicles ask by kind (src/vehicle.cpp)
#ifndef E2150_WEAPON_H
#define E2150_WEAPON_H

#include "objects.h"

// A weapon (0x108 bytes; constructor 0x44c760): the kind 0x102
class Class_0072d8d4 : public Class_0072f50c {
public:
    virtual int FUN_004554c0();         // 0x4b6420 has it over 256

    // What the vehicles' slots 120 to 143 hand on
    void FUN_0044e970(Class_0073d150 *object, int a, int b);
    void FUN_0044ea00(int x, int y, int z, int a, int b);
    void FUN_0044ed30();
    void FUN_00452990(int a);           // 0 or 1
    BYTE FUN_00452b90(Class_0073d150 *object);
    BYTE FUN_00452c80(int x, int y, int z);
    int FUN_00453200(Class_0073d150 *object);
    int FUN_004533e0(Type_004127b0 position);
    int FUN_00455560();
    int FUN_00455670();

    void FUN_0044ccf0(int id, int count);   // ammunition put in: its entry, how much
    int FUN_00455580();                 // -1 with no ammunition

    BYTE unknown_70[0x78 - 0x70];
    union {
        unsigned field_78;
        BYTE field_78_bytes[4];         // the second's bits: 0 0x4b6920's, 1 0x4b69e0's
    };
    BYTE unknown_7c[4];
    int field_80;                       // its ammunition's entry, or -1
    int field_84;                       // its ammunition; its values' +0x88 the most
    BYTE unknown_88[0x108 - 0x88];
};

// Another mount (0x7c bytes): the kind 0x802
class Class_0073118c : public Class_0072f50c {
public:
    BYTE unknown_70[0x74 - 0x70];
    unsigned field_74;                  // bits 0 to 3: 0x4b6aa0's and the three after it;
                                        // 8 what 0x583ca0 looks for, 2 and 4 0x583e10
    BYTE unknown_78[4];
};

#endif
