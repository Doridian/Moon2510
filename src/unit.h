// The units: the map's objects that the Command* script natives give
// commands to, through slot 346 (docs/HOOK.md, "The script natives"). Only
// Class_0072b6fc and the classes deriving from it have that slot: the other
// classes on the counted base stop at 329 slots or fewer.
//
// The comments' slot numbers and offsets, and the numbers in names as _s119,
// are the first game's, as the functions' addresses are; those in LS_ names
// are Lost Souls'.
//
// The slots are written by tools/vtable.py (0072b6fc 0073d150 --base
// 00730aec=0073d150): each class declares the slots it adds, named by the
// function in its own vtable, arguments counted from that function's ret N.
// Most hold default stubs (0x49bd90 fills 121, 0x547ac0 37, 0x5463a0 37),
// named again with _s<slot> where they repeat. Types are ours where our code
// calls the slot; the rest are ints until known. A slot whose function is
// worked out has the name of what it does: the script native that calls it
// and reports that name (GetHP), or the native named from it
// (docs/SCRIPTS.md, "The units' slots").
#ifndef E2150_UNIT_H
#define E2150_UNIT_H

#include "command.h"
#include "position.h"
#include "string.h"

class Class_0072b6fc;
class Class_0073619c;
class Class_00732114;
class Class_0072b6dc;
class Class_0072c744;
class Class_00731024;
class Class_00733594;
class Class_00733b90;
class Class_00739ec0;
class Class_0073a940;
class Class_0073ae94;
class Class_0073ceec;
class Class_0073d078;
class Type_006ce670;
class Class_0073cc3c;
class Class_007372b8;

class Class_00730aec : public Class_0073d150 {
public:
    virtual int FUN_004768f0(unsigned a);   // its parameter entry given: 0 if it has no mesh
    virtual int FUN_00547ac0(int a);
    virtual void FUN_004a7da0();
    virtual int FUN_00547ac0_s9(Class_0073ceec *script);
    virtual int FUN_00547ac0_s10(int a);
    virtual int FUN_00547ac0_s11(int a);
    virtual int FUN_004769d0();
    virtual int FUN_0049bd80(int a, int b, int c, int d, int e);
    virtual int FUN_004a7da0_s14();
    virtual int FUN_00547ac0_s15(Class_0073a940 *level);  // a level going (0x40c510)
    virtual void FUN_00476a20(int a);
    virtual BYTE FUN_00547ac0_s17(Class_0073d150 *object);   // a shot coming at it (0x49cd60)
    virtual int FUN_005e4480(Class_0073d150 *object, Class_0073d150 *other);    // 0x410b20's
    virtual int FUN_004a7da0_s19();
    virtual void FUN_00477de0(BYTE a);  // its +0x40 set
    virtual void FUN_00477770(int a, Type_004127b0 *position);  // its position, four times
    virtual void FUN_004777a0(Type_004127b0 *position);     // a point of it, and
    virtual int FUN_004777d0(const Type_004127b0 *from, Type_004127b0 *out);    // the one to
                                        // aim at from another (a weapon's, 0x453580)
    virtual int FUN_00477800(const Type_004127b0 *from, Type_004127b0 *position);
    virtual Class_0072b6fc *FUN_004775a0();     // the vehicle it is, or is part of (0x46fa20
                                        // calls its slot 318)
    virtual Class_007372b8 *FUN_004775b0(int which);    // the same for some of them (0x546be0)
    virtual Class_00730aec *FUN_005463a0(int index);    // one of what it holds, by its place (a
                                        // unit's weapons, 0 to 3), or 0: 0x4cba20 counts it
    virtual int FUN_00667c90(Class_00730aec *object, int index, int c);  // one put in its place
    virtual int FUN_005463a0_s29(int a);
    virtual int FUN_00630160(Class_00730aec *part, int b);  // a part of it (its +0x38) goes: b -1
    virtual int FUN_005e4480_s31(Class_00730aec *part, Type_004127b0 *position);  // where a part is on it
    virtual int FUN_004c62b0(Class_00730aec *part, BYTE *a, BYTE *b);
    virtual Class_00730aec *FUN_005463a0_s33(int a);     // another's, taken off it by s35
                                        // and put there by s34 (0x423670)
    virtual int FUN_00630160_s34(Class_00730aec *a, int b);
    virtual int FUN_005463a0_s35(int a);
    virtual int FUN_00630160_s36(Class_00730aec *part, int place);
    virtual int LS_00557310_s37();
    virtual Class_00733b90 *FUN_00477690();  // its player's part: GetNumberOfUnits'
    virtual int FUN_004776b0(Class_00733b90 *part);     // its player's part set
    virtual int FUN_0049bd90();
    virtual BYTE FUN_00546c40();        // a vehicle's +0x179
    virtual int FUN_004776d0(int a);
    virtual int FUN_00477740(WORD x, WORD y, BYTE a);   // moved by so much
    virtual int FUN_00477700(const Type_004127b0 *position, const BYTE *directions,
                             int a);    // put at a position, turned (0x41b270)
    virtual void FUN_004786d0(int a, int b, int c, int d);
    virtual WORD FUN_00477df0();
    virtual int FUN_0049bd90_s45();
    virtual int FUN_0049bd90_s46();
    virtual DWORD FUN_00477680();
    virtual WORD GetHP();               // GetHP's and GetMaxHP's (+0x44 in Class_007372b8)
    WORD FUN_005463b0();                // 49 to 61: none
    virtual WORD FUN_005463b0_s49();
    virtual WORD GetShield();           // GetShield's and GetMaxShield's
    virtual WORD FUN_005463b0_s51();
    virtual int FUN_005463b0_s52();
    virtual int FUN_005463b0_s53();
    virtual WORD GetTemperature();      // GetTemperature's and GetMaxTemperature's
    virtual int FUN_005463b0_s55();
    virtual WORD GetElectronics();      // GetElectronics' and GetMaxElectronics'
    virtual int FUN_005463b0_s57();
    virtual WORD GetAmmo();             // GetAmmo's and GetMaxAmmo's
    virtual int FUN_005463b0_s59();
    // Hit by a shot at a position, on a part of it or -1: so much harm of so
    // many kinds, told what its shield held; 1 if it's destroyed
    virtual int FUN_004778c0(Class_00732114 *shot, const Type_004127b0 *position, int part,
                             int amount, int kinds, int *held, int now);
    virtual int FUN_004a7da0_s61();
    virtual void FUN_00477900(int a, int b);
    virtual void FUN_00477960();
    virtual Class_00730aec *FUN_00477b80(int amount, int kinds);    // gone: what it leaves
    virtual int FUN_004786b0();        // its position's x and y
    virtual int FUN_004786c0();
    virtual Class_0072b6fc *FUN_0049bd80_s67(int a, int b, int c, int d, int e);
    virtual int LS_00479f80(int a, int b, int c, const Type_004127b0 *position, int d);    // a unit's
                                        // next slot calls it with its own position
    virtual int FUN_004786d0_s68(int a, int b, int c, int d);
    virtual int FUN_004a7da0_s69();
    virtual int FUN_0049bd90_s70();
    virtual int FUN_0049bd90_s71();
    virtual Class_0073d150 *FUN_0049bd90_s72();
    virtual int FUN_004a7da0_s73();
    virtual Class_0072b6fc *FUN_005463a0_s74(int a);
    virtual Class_0072b6fc *FUN_00630160_s75(int a, int b);
    virtual Class_0073d150 *FUN_00630160_s76(int a, int b);  // 0x4b74b0's
    virtual Class_00730aec *LS_00479f90_s80(int a, int b);  // an object, or 0
    virtual int Wait(int a);            // so many ticks: Class_0073619c's action 1 (0x536690)
    virtual int IsWaiting();            // in action 1's state (0x5366d0)
    virtual int FUN_00547ac0_s79(int a);
    virtual int FUN_0049bd90_s80();
    virtual int FUN_0049bd90_s81();
    virtual int FUN_0049bd90_s82();
    virtual int FUN_00667c90_s83(int a, int b, int c);
    virtual int FUN_00667c90_s84(int a, int b, int c);
    virtual int FUN_00667c90_s85(int a, int b, int c);
    virtual int FUN_00667c90_s86(int a, int b, int c);
    virtual int FUN_005463a0_s87(Class_0073d150 *a);
    virtual int FUN_005463a0_s88(Class_0073d150 *a);
    virtual int FUN_005463a0_s89(Class_0073d150 *a);
    virtual int FUN_005463a0_s90(Class_0073d150 *a);
    virtual int FUN_0049bd90_s91();
    virtual int FUN_0049bd90_s92();
    virtual int FUN_0049bd90_s93();
    virtual int FUN_0049bd90_s94();
    virtual int DistanceTo(int a, int b);   // to a point (0x536e30)
    virtual int FUN_004a7da0_s96();
    virtual int LS_006ccd70_s101(const char *key);
    virtual const WCHAR *LS_00557310_s102();
    virtual int MoveToPoint(int a, int b, int c);   // the vehicles' action 2 (0x4b5930)
    virtual int FUN_004c62b0_s98(int a, int b, int c);
    virtual int FUN_004c62b0_s99(int a, int b, int c);
    virtual int FUN_004c62b0_s100(int a, int b, int c);
    virtual int FUN_004c62b0_s101(int a, int b, int c);
    virtual int FUN_004c62b0_s102(int a, int b, int c);
    virtual int FUN_004c62b0_s103(int a, int b, int c);
    virtual int FUN_004786d0_s104(int a, int b, int c, int d);
    virtual int MoveToObject(Class_0073d150 *a);    // its point as action 2, 3 or 5 (0x4b5ca0)
    virtual int StopMoving();           // the vehicles' action 10 (0x4b5e10)
    virtual int Land();                 // the vehicles' action 11 (0x4b5e40)
    virtual int FUN_00547ac0_s108(int a);
    virtual int FUN_004a7da0_s109();
    virtual int IsMoving();             // the vehicles' +4 bit 0x1000 (0x4b5ee0)
    virtual int FUN_0049bd90_s111();
    virtual int FUN_004786e0();        // and in tiles, with its layer
    virtual int FUN_004786f0();
    virtual int FUN_00478700();
    virtual int FUN_00478710();        // its +0x2e
    virtual int FUN_00547ac0_s116(int a);
    virtual int FUN_00667c90_s117(int a, int b, int c);
    virtual int LS_00557310_s124();
    virtual int FUN_004a7da0_s118();
    virtual int LS_00557310_s126();
    virtual int FUN_0049bd90_s119();
    virtual int FUN_005463a0_s120(int a);
    virtual int FUN_005463a0_s121(int a);
    virtual int FUN_005463a0_s122(int a);
    virtual int FUN_004c62b0_s123(int a, Class_0073d150 *b, int c);
    virtual void FUN_0054b720(int a, int b, int c, int d, int e);
    virtual int FUN_00630160_s125(int a, Class_0073d150 *b);
    virtual int FUN_00478720(int a, int b, int c, int d);
    virtual int FUN_005e4480_s127(int a, int b);
    virtual int FUN_00547ac0_s128(int a);
    virtual int FUN_005463a0_s129(int a);
    virtual int FUN_005463a0_s130(int a);
    virtual int LS_00478fe0_s139(int a);
    virtual int FUN_0049bd90_s131();
    virtual int FUN_0049bd90_s132();
    virtual int FUN_0049bd90_s133();
    virtual int FUN_0049bd90_s134();
    virtual Class_0073d150 *FUN_0049bd90_s135();
    virtual int FUN_004a7da0_s136();
    virtual int FUN_00547ac0_s137(Class_0073d150 *a);
    virtual int FUN_00547ac0_s138(int a);
    virtual int FUN_005463a0_s139(Class_0073d150 *a);
    virtual int FUN_00667c90_s140(int a, int b, int c);
    virtual int FUN_00630160_s141(int a, Class_0073d150 *b);
    virtual int FUN_00478720_s142(int a, int b, int c, int d);
    virtual int FUN_005463a0_s143(int a);
    virtual int FUN_0049bd90_s144();
    virtual int FUN_0049bd90_s145();
    virtual int LS_00557310_s155();
    virtual int LS_00557310_s156();
    virtual int LS_00557310_s157();
    virtual int FUN_00547ac0_s146(int a);
    virtual int FUN_0049bd90_s147();
    virtual int FUN_0049bd90_s148();
    virtual int FUN_0049bd90_s149();
    virtual int FUN_0049bd90_s150();
    virtual int FUN_0049bd90_s151();
    virtual int FUN_0049bd90_s152();
    virtual int FUN_0049bd90_s153();
    virtual int FUN_0049bd90_s154();
    virtual int FUN_0049bd90_s155();
    virtual int FUN_00667c90_s156(int a, int b, int c);
    virtual int FUN_004a7da0_s157();
    virtual int FUN_0049bd90_s158();
    virtual int FUN_0049bd90_s159();
    virtual int FUN_0049bd90_s160();
    virtual int FUN_00667c90_s161(int a, int b, int c);
    virtual int FUN_00478730(int a, int b, int c, int d, int e, int f);
    virtual int FUN_00478730_s163(int a, int b, int c, int d, int e, int f);
    virtual int FUN_00478730_s164(int a, int b, int c, int d, int e, int f);
    virtual int FUN_00478730_s165(int a, int b, int c, int d, int e, int f);
    virtual int FUN_00667c90_s166(int a, int b, int c);
    virtual int FUN_004a7da0_s167();
    virtual int FUN_0049bd90_s168();
    virtual int FUN_0049bd90_s169();
    virtual int FUN_0049bd90_s170();
    virtual int FUN_0049bd90_s171();
    virtual int FUN_0049bd90_s172();
    virtual int FUN_0049bd90_s173();
    virtual int FUN_0049bd90_s174();
    virtual int FUN_0049bd90_s175();
    virtual int FUN_0049bd90_s176();
    virtual int FUN_0049bd90_s177();
    virtual int FUN_004a7da0_s178();
    virtual int FUN_004a7da0_s179();
    virtual int FUN_0049bd90_s180();
    virtual int FUN_0049bd90_s181();
    virtual int FUN_005463a0_s182(Class_0073d150 *a);
    virtual Class_0073d150 *FUN_0049bd90_s183();
    virtual int FUN_004c62b0_s184(int a, int b, int c);
    virtual int FUN_004a7da0_s185();
    virtual int FUN_0049bd90_s186();
    virtual int FUN_0049bd90_s187();
    virtual int FUN_0049bd90_s188();
    virtual int FUN_0049bd90_s189();
    virtual int FUN_0049bd90_s190();
    virtual int FUN_0049bd90_s191();
    virtual int FUN_0049bd90_s192();
    virtual int FUN_0049bd90_s193();
    virtual int FUN_0049bd90_s194();
    virtual Class_0073d150 *FUN_0049bd90_s195();
    virtual Class_0073d150 *FUN_0049bd90_s196();
    virtual int FUN_004a7da0_s197();
    virtual int FUN_004a7da0_s198();
    virtual int FUN_004c62b0_s199(int a, int b, int c);
    virtual int FUN_0049bd90_s200();
    virtual int FUN_0049bd90_s201();
    virtual int FUN_0049bd90_s202();
    virtual int FUN_005463a0_s203(Class_0073d150 *a);
    virtual Class_0073d150 *FUN_0049bd90_s204();
    virtual int FUN_0049bd90_s205();
    virtual int FUN_0049bd90_s206();
    virtual int FUN_0049bd90_s207();
    virtual int FUN_005463a0_s208(Class_0073d150 *a);
    virtual Class_0073d150 *FUN_0049bd90_s209();
    virtual int FUN_0049bd90_s210();
    virtual int FUN_0049bd90_s211();
    virtual int FUN_0049bd90_s212();
    virtual int FUN_00667c90_s213(int a, int b, int c);
    virtual int FUN_00667c90_s214(int a, int b, int c);
    virtual int FUN_00667c90_s215(int a, int b, int c);
    virtual Class_0073d150 *FUN_0049bd90_s216();
    virtual Class_0073d150 *FUN_0049bd90_s217();
    virtual Class_0073d150 *FUN_0049bd90_s218();
    virtual Class_0073d150 *FUN_0049bd90_s219();
    virtual int FUN_00547ac0_s220(Class_0073d150 *a);
    virtual int FUN_00547ac0_s221(Class_0073d150 *a);
    virtual int FUN_005e4480_s222(Class_0073d150 *a, int b);
    virtual int FUN_00547ac0_s223(Class_0073d150 *a);
    virtual int FUN_0049bd90_s224();
    virtual int FUN_0049bd90_s225();
    virtual int FUN_0049bd90_s226();
    virtual int FUN_0049bd90_s227();
    virtual int FUN_0049bd90_s228();
    virtual int FUN_0049bd90_s229();
    virtual int FUN_0049bd90_s230();
    virtual int FUN_0049bd90_s231();
    virtual int LS_00557310_s244();
    virtual int LS_00557310_s245();
    virtual int FUN_0049bd90_s232();
    virtual int FUN_0049bd90_s233();
    virtual int FUN_005463a0_s234(Class_0073d150 *a);
    virtual int FUN_005463a0_s235(Class_0073d150 *a);
    virtual int FUN_005463a0_s236(Class_0073d150 *a);
    virtual int FUN_005463a0_s237(Class_0073d150 *a);
    virtual int FUN_005463a0_s238(Class_0073d150 *a);
    virtual int FUN_00478720_s239(Class_0073d150 *a, int b, int c, int d);
    virtual int FUN_005463a0_s240(Class_0073d150 *a);
    virtual int FUN_005463a0_s241(Class_0073d150 *a);
    virtual int FUN_005463a0_s242(Class_0073d150 *a);
    virtual int FUN_005463a0_s243(int a);
    virtual int FUN_00547ac0_s244(int a);
    virtual int FUN_00547ac0_s245(int a);
    virtual int FUN_00547ac0_s246(int a);
    virtual int FUN_004a7da0_s247();
    virtual int FUN_004a7da0_s248();
    virtual int FUN_0049bd90_s249();
    virtual int FUN_0049bd90_s250();
    virtual int FUN_0049bd90_s251();
    virtual int FUN_005463a0_s252(Class_0073d150 *a);
    virtual Class_0073d150 *FUN_0049bd90_s253();
    virtual int FUN_0049bd90_s254();
    virtual int FUN_0049bd90_s255();
    virtual int FUN_0049bd90_s256();
    virtual int FUN_0049bd90_s257();
    virtual int FUN_0049bd90_s258();
    virtual int FUN_0049bd90_s259();
    virtual Class_0073d150 *FUN_0049bd90_s260();
    virtual int FUN_0049bd90_s261();
    virtual int FUN_0049bd90_s262();
    virtual int FUN_0049bd90_s263();
    virtual int FUN_0049bd90_s264();
    virtual int FUN_0049bd90_s265();
    virtual int FUN_0049bd90_s266();
    virtual int FUN_0049bd90_s267();
    virtual int FUN_004a7da0_s268();
    virtual Class_0073d150 *FUN_0049bd90_s269();
    virtual int FUN_004a7da0_s270();
    virtual int FUN_004a7da0_s271();
    virtual int FUN_0049bd90_s272();
    virtual int FUN_0054b720_s273(int a, int b, int c, int d, int e);
    virtual int FUN_00547ac0_s274(int a);
    virtual int FUN_0049bd90_s275();
    virtual int FUN_0049bd90_s276();
    virtual int FUN_00667c90_s277(int a, int b, int c);
    virtual int FUN_0049bd90_s278();
    virtual int FUN_0049bd90_s279();
    virtual int FUN_0049bd90_s280();
    virtual int FUN_00478730_s281(int a, int b, int c, int d, int e, int f);
    virtual int FUN_00667c90_s282(int a, int b, int c);
    virtual int FUN_00667c90_s283(int a, int b, int c);
    virtual int FUN_004a7da0_s284();
    virtual int FUN_0049bd90_s285();
    virtual int FUN_0049bd90_s286();
    virtual int FUN_0049bd90_s287();
    virtual int FUN_0049bd90_s288();
    virtual int FUN_0049bd90_s289();
    virtual int LS_00479fe0_s304(int a, int b, int c);
    virtual int LS_00479fe0_s305(int a, int b, int c);
    virtual int LS_00479fe0_s306(int a, int b, int c);
    virtual int LS_00557310_s307();
    virtual int LS_00557310_s308();
    virtual int LS_00557310_s309();
    virtual int LS_00557310_s310();
    virtual int LS_00479fd0_s311(int a, int b, int c);
    virtual int LS_00479fd0_s312(int a, int b, int c);
    virtual int LS_00479fa0_s313(int a, int b, int c, int d);
    virtual int LS_00557310_s314();
    virtual int LS_00557310_s315();
    virtual int LS_00557310_s316();
    virtual int LS_00479fe0_s317(int a, int b, int c);
    virtual int LS_00479fc0_s318();
    virtual int LS_00479fe0_s319(int a, int b, int c);
    virtual int LS_00479fc0_s320();

    int FUN_00536ae0();                 // the bit 0x20 of +0x10's +0x54
    static const Vftable vftable;

    // Made part of an object, unless it's one's already
    __forceinline void set_owner(Class_00730aec *owner)
    {
        if (!owner || !field_30)
            field_30 = owner;
    }
    Class_00730aec *FUN_004767c0();     // the constructor
    void FUN_004768b0();                // the destructor
    Class_00730aec *FUN_00476860(unsigned flags);   // slot 3, the deleting destructor
    void FUN_004769e0();                // its own function in the base's slot 5
    void FUN_004775d0(Type_004127b0 *position);  // its position on the map, with those of
                                        // what it's a part of
    void FUN_00477650(BYTE *a);         // its +0x2e and those of what it's a part of, summed
    void FUN_00477830(BYTE bits);       // bits of +0x1c set, at the tick at +0x24
    // Its position and its three angles, without what slot 42 does more
    void FUN_004a4790(const Type_004127b0 *position, const BYTE *directions);
    BYTE FUN_00477850();                // +0x1c, whose low four bits are read once
    void FUN_00477880(BYTE bits);       // bits of +0x1c cleared
    void FUN_004778a0(BYTE bits);       // bits of +0x1c set, at the tick at +0x20
    void FUN_004778d0(int a, int b);    // slots 61 and 62

    void FUN_00536f20(Type_004127b0 *position);  // its words at +0x28 copied out
    BYTE *FUN_00537540();               // its byte at +0x2e
    void FUN_0045ea60(BYTE direction);  // and set
    int FUN_00476a50(Class_0073d078 *stream);   // its own slots 1 and 2: read,
    int FUN_00476c70(Class_0073d078 *stream);   // written
    int FUN_00536f50();                 // whether +0x10's +0x7c is 0x10
    int FUN_00536f60();                 // whether +0x10's +0x7c is 0x19
    int LS_005380b0(unsigned bits);     // its +4's bits
    int LS_00537a50();                  // whether it's 0x1e

    unsigned field_c;                   // its parameter entry: the group's index in the
                                        // high word, the entry's in the low (0x4768f0)
    DWORD *field_10;                    // that entry's values (Class_00738318's), one a
                                        // field: a word, or a string by the entry's kinds
    Class_0073ae94 *field_14;           // its mesh, counted: the entry's value 1 names it
    Class_0073cc3c *field_18;            // made from the entry's value 7 unless that's -1, counted
    BYTE field_1c;                      // bits; the low four last 20 ticks from +0x20
                                        // (0x477850); its high four are kept in the unit's
                                        // +0xcf while bit 3 of +4 is set (0x411e50)
    BYTE unknown_1d[3];
    unsigned field_20;                  // the tick 0x4778a0 set bits at
    Type_004127b0 field_24;             // its position: cleared by the constructor (0x4767c0)
    BYTE field_2a;                      // 0x537520 returns it (through 0x537540); the
    BYTE field_2b;                      // constructor clears the three
    BYTE field_2c;
    BYTE unknown_2d[3];
    Class_00730aec *field_30;           // the object it's on or a part of (0x45e1b0), or 0
    union {
        BYTE field_34[4];               // the current frames of the mesh's four animations
        DWORD field_34_all;
    };
    BYTE field_38;                      // the mesh's lights that shine: spots, then omnis, a bit
                                        // each (0x6060e0, 0x606fc0); slot 20's argument
                                        // (0x410bb0) sets it: 0 or 0xff; 0xff from the constructor
    BYTE unknown_39[3];                 // objects of this class alone are 0x44 bytes
                                        // (0x739ec0's)
};

// A point's height, from the ground's under it
typedef int (__stdcall *Type_00547ba0)(Type_004127b0 *position);

class Class_007372b8 : public Class_00730aec {
public:
    static const Vftable vftable;

    // Its own functions in the base's slots (src/unitroot.cpp)
    int FUN_00546620(unsigned entry);   // 6: made from a parameter entry
    int FUN_005469b0(Class_0073d078 *stream);   // 1: read
    int FUN_00546ac0(Class_0073d078 *stream);   // 2: written
    void FUN_00546730();                // 5
    int FUN_005466c0(WORD x, WORD y, WORD z, BYTE facing, int a);    // 13: at a tile
    void FUN_005467b0(int a);           // 16
    Class_007372b8 *FUN_00546bd0();     // 25: itself, while it's live
    Class_007372b8 *FUN_00546be0(int which);    // 26
    int FUN_00546c20(int facing);       // its footprint, at a facing
    void FUN_00547360(int a, int b, int c);     // 41
    int FUN_00546c60(const Type_004127b0 *position, const BYTE *directions, int how);   // 42
    WORD FUN_0054b6a0();                // 49: +0x46
    void FUN_0054c020();                // in a multiplayer game, put among the objects by
                                        // their number (src/objectmap.cpp), 291's
    void FUN_0054c140();                // and taken out
    void FUN_005474c0();                // its player counted in its cell
    void FUN_00547ad0(BYTE a, int x, int y, int layer, int b);
    // What stands on a tile set, and so high above it; and how far that is
    // over 0x180 (src/unitroot.cpp)
    void FUN_0054bcf0(int what, int x, int y, int layer, int height);
    void FUN_0054be60(int on, int x, int y, int value);
    int FUN_00547e30(Type_004127b0 *position, BYTE *facing, int a, int b);

    Class_007372b8 *FUN_00546520();     // the constructor
    Class_007372b8 *FUN_00546550(unsigned flags);   // 3: the deleting destructor
    void FUN_005465c0();                // the destructor
    int FUN_00548560(Class_00739ec0 *part, int index);  // one of +0x48 let go of
    int FUN_005485f0(int index);        // one, or with -1 all of them
    int FUN_005487b0(int x, int y, unsigned layer);     // whether it stands on the tile
    int FUN_00548850(int x, int y);     // whether its footprint has the cell
    int FUN_005484b0(int a, int b, int c);  // a part added, at the first free place
    // Which sides of a footprint's tiles a tile is on, by bit
    BYTE FUN_005486d0(DWORD footprint, int x, int y);
    // The function that gives a point's height, by the kind of ground
    Type_00547ba0 FUN_00547ba0(int kind);
    // Its place, and where one of its mesh's slots is, turned as it is
    void FUN_00549e80(int slot, Type_004127b0 *out);    // 21: the slot, from 24 on
    void FUN_00549ef0(Type_004127b0 *out);              // 22: as high as its mesh there
    int FUN_00549f20(const Type_004127b0 *from, Type_004127b0 *out);    // 23: the slot 24
    int FUN_0054a000(const Type_004127b0 *from, Type_004127b0 *out);    // 24: the slot 28
    // How far a point is from its footprint, turned: the first with its own
    // place and facing put in
    int FUN_0054a3e0(int a, int b, int c);
    int FUN_0054a420(int x, int y, int layer, BYTE facing, int a, int b, int c);
    int FUN_0054a5c0(const Type_004127b0 *from, int kind, Type_004127b0 *found);
    // a tile of those around it found, for something at a point: 0 for none
    int FUN_0054a610(const Type_004127b0 *from, int kind, int c, int d, int e, int f,
                     Type_004127b0 *found);
    int FUN_0054a660(int x, int y, int layer, BYTE facing, const Type_004127b0 *from,
                     int kind, int c, int d, int e, int f, Type_004127b0 *found);
    BYTE FUN_0054b2a0(int a, int b, int c);
    // where to stand to build it at a place, from a point: 0 for nowhere
    int FUN_0054ad70(int x, int y, int layer, BYTE facing, const Type_004127b0 *from, int kind,
                     int height, int a, int b, int c, int d, Type_004127b0 *found);
    // the way to a point beside its footprint, in 256ths of a turn
    BYTE FUN_0054b2e0(int x, int y, int layer, BYTE facing, int a, int b, int c);
    WORD FUN_0054b690();                // 48: the hit points
    WORD FUN_0054b6e0();                // 44: +0x60
    int FUN_0054a160(Class_00732114 *shot, const Type_004127b0 *position, int b, int amount,
                     int kinds, int *held, int now);    // 60: hit by a shot
    void FUN_0054b6b0(WORD hp);         // the hit points set
    virtual int FUN_0054bcc0(int a, int b, int c, int d);
    virtual void FUN_00546bc0();
    virtual int FUN_005463a0_s292(int a);
    virtual int FUN_00546c40_s294();
    virtual int FUN_0049bd90_s295();
    virtual int FUN_00546c50();
    virtual int FUN_00546c50_s297();
    virtual void FUN_00549f90(int slot, Type_004127b0 *out);    // the slot, from 28 on
    virtual void FUN_0054a070(const Type_004127b0 *position, int slot);  // what leaves its
                                        // entry's puffs made there, or on the slot
    virtual int FUN_0054a1c0(const Type_004127b0 *position, int b, int amount, int kinds);
                                        // hit at a position (DamageArea, 0x4d0ef0)
    virtual int FUN_0054a260(int amount);
    virtual int FUN_00546c50_s302();
    virtual int FUN_00547ac0_s303(int a);
    virtual int FUN_0054b6c0(WORD bits);    // whether players with the bits (+0x30) see it
    virtual int FUN_004be0c0(int a);
    virtual int FUN_005463a0_s306(int a);
    virtual int FUN_005463a0_s307(int a);
    virtual int LS_004ede90();
    virtual void FUN_0054b6f0(WORD players);    // a building's two objects' (0x41b440)
    virtual int FUN_00547ac0_s309(int a);
    virtual int FUN_00547ac0_s310(int a);
    virtual int FUN_00547ac0_s311(int a);
    virtual int FUN_004a7da0_s312();
    virtual int FUN_00547ac0_s313(int a);
    virtual int FUN_00547ac0_s314(int a);
    virtual int FUN_00547ac0_s315(int a);
    virtual int FUN_0049bd90_s316();
    virtual int FUN_0054b700();
    virtual int FUN_00547ac0_s318(int a);
    virtual void FUN_00547570();        // taken off the ways between tiles
    virtual void FUN_00547a70();
    virtual int FUN_00547ac0_s321(Type_004127b0 *position);
    virtual int FUN_0054b720_s322(Class_0073d150 *object, const Type_004127b0 *position,
                                  int direction, int d, int e);     // 0x41df00's
    virtual int FUN_0049bd90_s323();
    virtual int FUN_0049bd90_s324();
    virtual int FUN_00547ac0_s325(int a);
    // What stands on its footprint's tiles set; -1 where it stands, or as it
    // faces
    virtual void FUN_00547380(int what, int x, int y, int layer, int facing);

    BYTE LS_0054b830(Class_0073d150 *object);   // 17: Lost Souls' own
    void LS_005477a0(const Type_004127b0 *position);    // its position set, nothing else
    int FUN_00547c50(int x, int y, int layer);  // the height of the ground at a tile
    int LS_0054c0a0();                 // its +0x64

    WORD field_3c;                      // the hit points: slot 48 (0x54b690), GetHP's
    WORD field_3e;                      // the most it can have, without its rank's (0x410220)
    Class_00739ec0 *field_40[3];        // counted; each one's +0x38 is this object
    int field_4c[2];                    // by 0x546be0: the last value it saw of a counter
    int field_54;                       // whether its footprint is one tile (0x40c020): an
                                        // order for one takes 1 of the room, else 3 (0x46b560)
    WORD field_58;                      // the players who see it, by bit; with +0xc4, a
                                        // building's +0x130 is the two together
    BYTE unknown_5a[2];
    int field_5c;
    BYTE field_60;                      // halved as it turns (0x4233c0)
    BYTE unknown_61[3];
    DWORD field_64;                     // -1 from the constructor (0x546520); what the
                                        // multiplayer encoder (0x491f80) sends for a unit
};

class Class_0072b6fc : public Class_007372b8 {
public:
    virtual int FUN_004c62b0_s327(Type_004127b0 *position, BYTE *facing, int down);
    virtual int FUN_005e4480_s328(Class_0072b6fc *building, const Type_004127b0 *position);
    virtual int FUN_005e4480_s329(Class_0073d150 *a, int b);
    virtual void FUN_00410c40(Type_004127b0 *position, int *facing);  // 0x536e90's
    virtual int FUN_005e4480_s331(Type_004127b0 *position, int *b);
    virtual int FUN_00547ac0_s332(Class_0072b6fc *vehicle);
    virtual int FUN_00547ac0_s333(Class_0072b6fc *vehicle);
    virtual int FUN_00547ac0_s334(Class_0072b6fc *vehicle);
    virtual int FUN_005463a0_s335(Class_0073619c *vehicle);
    virtual void FUN_004152c0(Type_004127b0 *position, BYTE *facing);
    virtual int FUN_0049bd90_s337();
    virtual int FUN_005463a0_s338(Class_0073d150 *weapon);
    virtual int FUN_005463a0_s339(Class_0073d150 *weapon);
    virtual int FUN_00630160_s340(Class_0073d150 *weapon, Class_0073d150 *target);
    virtual int FUN_00630160_s341(Class_0073d150 *weapon, int b);
    virtual int FUN_005463a0_s342(int a);
    virtual void FUN_00414ea0(Class_00730aec *weapon);
    virtual int FUN_0040df00(Class_00733594 *list, int b);   // 0x4c6130's, a unit and 1
    virtual int FUN_0040df50(Class_00733594 *list);
    virtual int FUN_005463a0_s346(Class_0072dd94 *command);  // a command given: the Command* natives'
    virtual int FUN_0049bd90_s347();
    virtual int FUN_0040df70(Class_0072dd94 *command);  // a command carried out
    virtual void FUN_0040e4b0(Class_0072dd94 *command, int done);
    virtual int FUN_00547ac0_s350(class Class_0072eaac *cursors);   // the cursors it has here
    virtual void LS_00415d10(BYTE a);   // its +0xc8 set
    virtual int LS_00415d20();          // and given
    virtual int FUN_00415120();
    virtual int FUN_004151b0();
    virtual int FUN_00411b00(int a);
    virtual void LS_0040ed90();         // what it sees marked, on the surface or in a tunnel
    virtual int FUN_004a7da0_s354();
    virtual void FUN_00411e50();
    virtual void FUN_00411e70();
    virtual void FUN_00410720(int a, const Type_004127b0 *position);
    virtual void FUN_00410690(int a);
    virtual void FUN_00410640(int on, int told);
    virtual int ChangePlayer(Class_00733b90 *player, int b);   // ChangePlayer's and GiveTo's (b 1)
    virtual int FUN_00547ac0_s361(Class_00731024 *commands);   // the commands it can be given added
    virtual int LS_00478fe0_s396(int a);
    virtual int FUN_00630160_s362(int slot, LSType_00715ff0 *out);

    static const Vftable vftable;

    // Its own functions in the base's slots (src/unitbase.cpp)
    // The nearest of its player's buildings of a kind (their +0xfc), one
    // whose +0x114 is set sooner than one whose isn't
    Class_0072c744 *FUN_00412f80(int kind);
    // The same, but in turn one of those not half as far again as that one
    Class_0072c744 *FUN_00413240(int kind);
    // The unit or object around it (cells within a radius) that's the best by
    // one measure, of the kinds and players wanted
    Class_0072b6fc *FUN_004127c0(int kinds, unsigned players, int measure, int layers, int radius);
    int FUN_0040c7b0(Class_0073d078 *stream);   // 1: read
    int FUN_0040cba0(Class_0073d078 *stream);   // 2: written
    Class_0072b6fc *FUN_0040bd30(unsigned flags);   // 3: the deleting destructor
    void FUN_0040c300();                // 5
    int FUN_0040c020(int a);            // 6: made from a parameter entry
    void FUN_0040c260(int a);           // 7
    void FUN_0040d7d0(int shield);      // 10: its shield's entry chosen
    void FUN_0040d860(int a);           // 11
    int FUN_0040d870();                 // 12
    void FUN_0040c3d0();                // 14
    void FUN_0040d610(int a);           // 16
    BYTE FUN_0040dde0(Class_0073d150 *object);  // 17
    void FUN_00411e20();                // 19
    void FUN_00410bb0(int a);           // 20
    Class_00730aec *FUN_0040d0a0(int index);    // 27: a weapon
    int FUN_0040d0b0(Class_00730aec *weapon, int index, int b);     // 28: one put in place
    int FUN_0040d210(int index);        // 29: one let go of, or with -1 all of them
    int FUN_0040d180(Class_00730aec *weapon, int index);    // 30: that one
    void FUN_0040d300(Class_00730aec *weapon, Type_004127b0 *out);  // 31
    void FUN_0040d340(Class_00730aec *weapon, BYTE *a, BYTE *b);    // 32
    Class_00730aec *FUN_0040d3e0(int index);    // 33 to 36: the same for +0x88
    int FUN_0040d400(Class_00730aec *object, int index);
    int FUN_0040d540(int index);
    int FUN_0040d4a0(Class_00730aec *object, int index);
    int FUN_0040de70(Class_00733b90 *part);     // 38: its player's part set
    int FUN_0040ed30();                 // 39
    WORD FUN_00410480();                // 44
    WORD FUN_00410220();                // 49: the most hit points, with its rank's
    WORD FUN_00410260();                // 50: the shield
    WORD FUN_00410280();                // 51: the most shield
    WORD FUN_004102a0();                // 52: the rank, with slot 313's
    WORD FUN_004102d0();                // 53: the highest rank
    WORD FUN_004102e0();                // 54: the temperature
    WORD FUN_004102f0();                // 55: the most
    WORD FUN_00410300();                // 56: the electronics
    WORD FUN_00410310();                // 57: the most
    WORD FUN_00410320();                // 58: the ammunition
    WORD FUN_00410350();                // 59: the most
    void FUN_0040d6e0();                // 61
    void FUN_0040d750();                // 63
    Class_00730aec *FUN_0040d780(int a, int b);     // 64
    int FUN_0040d2f0();                 // 81: +0x98, or its player's colour
    void FUN_004157b0();                // 96: bit 8 of +4 set
    Class_0073d150 *FUN_0040de10();     // 135: +0xd0
    void FUN_0040de20();                // 136: let go of
    int FUN_00415060();                 // 144
    void FUN_0040cf00();                // 291
    BYTE FUN_0040d2e0();                // 294: +0xca
    int FUN_00410680();                 // 295: bit 7 of +4
    int Hit(const Type_004127b0 *position, int b, int amount, unsigned kinds);     // 300: hit
    int HitByLaserWall(int amount);       // 301: hit by a laser wall
    void FUN_004103e0(int a);           // 303
    int FUN_00410450(WORD bits);       // 304
    int FUN_00410490(WORD bits);       // 306
    int FUN_004104c0(WORD bits);        // 307
    void FUN_00410520(WORD bits);       // 309
    void FUN_00410560(WORD bits);       // 310
    void FUN_00410570(WORD bits);       // 311
    void FUN_00410590();                // 312
    void FUN_004105a0(BYTE a);          // 313
    void FUN_004105d0(BYTE a);          // 314
    void FUN_00410610(BYTE a);          // 315
    void FUN_00410380(int a);           // 325: the temperature around it changed

    // Its other functions
    Class_0072b6fc *FUN_0040bb80();     // the constructor
    void FUN_0040beb0();                // the destructor
    void FUN_0040c510(Class_0073a940 *level);   // its slot 15
    int FUN_0040d390(Class_00730aec *weapon);   // a weapon's number: twice its index,
                                        // one more for the weapon's own; -1 not its
    void FUN_0040e6e0();                // its lights by the time of day
    BYTE repaired_by();
    void cool();                        // the parts of the ticks, inline in both
    void move_with(int a);
    int recover(int a);
    void recharge();
    // 0x40ed90's: for the players with the first bits, and those with the others
    void FUN_0040ed90(WORD players, WORD others, int a);    // on the surface
    void FUN_0040f650(WORD players, WORD others, int a);    // and in a tunnel
    // Whether each tile it samples on the straight line between two points has
    // the bit 19: is dug
    static int __stdcall FUN_0040fc20(int x, int y, int to_x, int to_y);
    int FUN_0040ff20(WORD hp, int electronics, int both);   // repaired by so much
    void FUN_00410200();                // the electronics whole again
    void FUN_004107d0(int message, Type_004127b0 *position, int a);
    void FUN_00410800();                // short of money: message 5 in the base, 4 in the mission
    void FUN_00410840();                // the messages 7 and 6, the same way
    void FUN_00410890(int x, int y);    // the message 0x15 at a cell, to its allies too
    void FUN_004109a0(Class_0072b6fc *other);   // it has destroyed the other
    // A weapon's slot 18, by number
    void FUN_00410b20(int number, Class_0073d150 *object, Class_0073d150 *other);
    int FUN_00410b80(int column);       // a value of its rank's (0x75e178)
    int FUN_00410c30();                 // +0xce: 0, 1 or 2, a command 7's kind (0x4ca340)
    int FUN_00410c90();                 // whether its player has a better shield for it
    int FUN_00410cf0();                 // that shield's entry, or -1
    int FUN_00411280();                 // whether its player has a better weapon for it
    int FUN_00411330();                 // whether its player has a better one of it
    int FUN_00411370();                 // whether it has a weapon of the kind 0x1002
    void FUN_00411b10();                // the better shield bought
    void FUN_00411b30(int shield);      // a shield bought, or with -1 taken off
    void FUN_004113b0();                // what 0x52ee90 has done for bit 0 of +0x19c
    void FUN_00411ce0();                // made the better one of its player's
    void FUN_00410030(Class_00733b90 *part, int b);     // 360: ChangePlayer's
    void FUN_00414ec0();
    void uncover(int x, int y, int layer, unsigned players, int told);
    void meet(Class_0072b6fc *object, const Type_004127b0 *at);
    Class_0072b6fc *LS_00414f10(unsigned kinds, int radius);    // 80: the nearest artefact of
                                        // the kinds, by its values' +0x60
    Class_0072b6fc *LS_00414330(BYTE kinds, int radius);    // 79: what to fire at
    void FUN_004136b0(int kinds, int players, int layers, const Type_004127b0 *position,
                     int radius);       // 70: DAT_0075e160 filled
    int LS_004136c0(int a, int b, int c, int d);    // 71: slot 70 from its own position
    void FUN_0040fd00(int x, int y, int a);
    int LS_0040e020();                  // +0xd0
    int LS_004104a0();                  // 338: bit 2 of its values' +0x4c clear
    int LS_00415740();                  // whether it has a weapon that fires as 10
    int FUN_00414dc0(int x, int y, int layer);  // whether a point is in its level
    int FUN_00414e20(int a);            // whether it's 0 to 3
    int FUN_00414e40(int id);           // whether an entry is one of its race's kind 4
    void FUN_00414f00(Type_004127b0 *position, int *facing);
    int FUN_00414fe0();                 // whether it can fire at once (0x4b62e0)
    int FUN_004141b0();                 // 69 to 74: those found (0x75e160), one by one,
    int FUN_004141c0();                 // the first again, and all dropped
    Class_0073d150 *FUN_004141e0();
    void FUN_00414210();
    Class_0072b6dc *FUN_00413fa0();     // the array 74 to 78 find others in
    Class_0072b6fc *FUN_00414270(int a);            // 74 and 75: slot 67, with 1, 1, 15
    Class_0072b6fc *FUN_00414290(int a, int b);
    int FUN_00415240();
    int FUN_004154f0();                 // RegenerateAmmo's, for weapons with bit 8 of +0x78
    int FUN_00415640();                 // and for those without it
    Class_0073d150 *FUN_00414990(int radius);   // the nearest thing on the ground that can be
                                        // taken (its values' bit 5 of +0x54), cells around it
    int FUN_00415750(int shield);       // a shield given, up to the best it takes
    Class_00733594 *FUN_0040def0();     // its +0x74 (0x537480)
    int FUN_00537280();                 // 0x5372f0's
    // Whether it flies, inline: its parameters' bits 3 to 5 are 3, 4 or 5
    int flies()
    {
        DWORD kind = field_10[38] >> 3 & 7;
        return kind == 3 || kind == 4 || kind == 5;
    }
    void FUN_00410bf0(BYTE a);          // its +0xce set (0x4c5bf0's)
    void FUN_0040deb0(int player);      // Repaint's, with a player's number
    int FUN_004152f0();                 // RegenerateHP's
    int FUN_00415310();                 // RegenerateTemperature's
    int FUN_00415340();                 // RegenerateElectronics'
    int FUN_00415370();                 // RegenerateShield's
    int FUN_004153b0();                 // RegenerateAmmo's
    void FUN_004107b0(int message, int a);  // its part's message (0x4cb420)
    int FUN_00535fa0(GUID script);      // the command 0x123's, for a vehicle
    void FUN_00410d60(int a, int b, int c, int d);     // the command 0x11b's
    void FUN_0040c7a0();                 // its slot 8 (the base's own call of it)
    int FUN_0040d880(Class_00732114 *shot, const Type_004127b0 *position, int b, int amount,
                     int kinds, int *held, int now);    // 60: hit by a shot; 1 if it's gone
    int FUN_0040e800(int a);            // 40: its tick; 0 while it's stopped
    int FUN_0040eaf0(int a);            // the tick of an artefact's carrier: without its
                                        // base's, its command and its weapons

    Class_00733b90 *field_68;           // its player's part (slot 38, 0x40de70); while 0,
                                        // a building looks for no source (0x41efa0)
    Class_00733594 *field_6c;           // the unit whose list it's in, or 0 (0x40df00)
    Class_00730aec *field_70[4];        // counted (the constructor 0x40bb80 sets each to
                                        // 0x72b6d8's): the ammunition, slot 58 (0x410320),
                                        // is the sum of their slot 58s
    Class_00730aec *field_80[4];        // set and counted the same way
    int field_90;                       // slots 11 and 12's
    Class_0073cc3c *field_94;            // counted: by its values' +0x5c, if its player
                                        // has any (+0x50, 0x40c260)
    BYTE field_98;                      // a player's number, as its part's +0x20 gives it
                                        // (Repaint's, 0x40deb0)
    BYTE unknown_99;
    WORD field_9a;                      // the electronics: slot 56 (0x410300), GetElectronics'
    WORD field_9c;                      // the most temperature it takes (its values' +0x44)
    WORD field_9e;                      // the temperature: slot 54 (0x4102e0), GetTemperature's
    WORD field_a0;                      // the temperature around it, which +0xa6 is set to
    BYTE field_a2;                      // 10 as it's hotter than that; 0 not
    BYTE unknown_a3;
    int field_a4;                       // while 0, the shield (slot 50, 0x410260) reads 0
    int field_a8;                       // its shield's entry in the group its values' +0x64
                                        // names, or -1 (0x40d7d0)
    WORD field_ac;                      // the shield, while +0xac isn't 0: GetShield's
    WORD field_ae;                      // the most shield it has
    signed char field_b0;               // +0xb9 as the shield is hit, from its entry's +8
    signed char field_b1;               // 0 while the shield is whole
    BYTE unknown_b2[2];
    int field_b4;                       // what its shields have cost (0x411b30); 0x4cba20
                                        // takes it off its entry's value 0
    WORD field_b8;                      // how many enemies it has destroyed (0x4109a0)
    BYTE field_ba;                      // its rank by them, 0 to 8 (0x740fd0's)
    BYTE unknown_bb;
    WORD field_bc;                      // +0x60 as it was before (0x4103e0)
    WORD field_be;                      // players by bit: slot 311 sets them
    WORD field_c0;                      // +0xc6 as it was before
    BYTE field_c2;                      // bit 0: it has a weapon (a 0x102 at +0x78)
    BYTE field_c3;                      // bits 0 to 3 set by slots 312 to 315, moved to
                                        // 4 to 7 by slot 303; with 0 or 4, commands
                                        // are ignored (0x535910)
    WORD field_c4;                      // four bits each: slots 313, 314 and 315's
    BYTE field_c6;                      // 1 or 2: slot 20 called with 0xff or 0 (0x410bf0)
    BYTE field_c7;                      // +0x1c's high bits, kept (0x411e50)
    BYTE field_c8;                         // slots 382 and 383 set and give it; saved
    BYTE unknown_c9[3];
    Class_0073d150 *field_cc;           // an object, held (slots 135 and 136)
    unsigned field_d0;                  // the tick it was last hit by someone (0x40da00)
    Class_0072dd94 *field_d4;           // the command it's carrying out, held: 0x40e4b0
                                        // takes the next from +0xdc's
    unsigned field_d8;                  // bit 2: carrying out +0xdc's commands; bit 3: they
                                        // repeat, each kept once done (0x40e4b0)
    Class_0072bca8 field_dc;            // its commands, in turn (0x40e4b0)
    int field_f0;                       // the one of them being carried out: -1 none, -2
                                        // the first next (0x40e4b0)
};

// The null object the game stores in a Type_00537590 it clears: 0, in .rdata
static Class_0073d150 *const DAT_00736198 = 0;

// What a unit with a script is asked to do next (0x14 bytes; constructor
// 0x535210, destructor 0x535270): an action, by its number. The base's
// setters (0x535e10, 0x535e40, 0x535ef0, 0x535f40) take the number and the
// words each needs; the vehicles' slot 365 (0x4a8980) takes up actions 2 to
// 12 and the base's (0x535c60) action 1.
struct Type_00535210 {
    Type_00535210 *FUN_00535210();      // the constructor: no object, the rest not set
    void FUN_00535270();                // the destructor
    Type_00535210 &FUN_0043bc50(const Type_00535210 &other);    // copied, its object held

    WORD field_0;                       // the action; 0 none
    WORD field_2;                       // a point: x, y and z (tiles; z the layer,
    WORD field_4;                       // 0 or 1), as 0x414dc0 checks them; the
    WORD field_6;                       // vehicles' destination (0x4a8a40)
    WORD field_8;
    WORD field_a;
    WORD field_c;
    WORD field_e;                       // action 1's ticks; action 9's one word
    Type_00537590 field_10;             // an object (0x535cf0 holds it)
};

// A unit with a script (0x11c bytes; constructor 0x535190): the base of the
// vehicles' classes (Class_00732688 and the five deriving from it). The
// slots are written by tools/vtable.py (0073619c 0072b6fc).
class Class_0073619c : public Class_0072b6fc {
public:
    virtual int FUN_004a7da0_s363();
    void FUN_004a7da0();                        // Class_00732688's in that slot: nothing
    virtual int FUN_00535c00();         // its action's tick: 1 while it waits (state 1)
                                        // or does nothing (0); the vehicles' 0x4a7ef0
                                        // carries out the rest
    virtual void FUN_00535c60();         // the action asked for taken up (0x535db0)
    virtual void FUN_00535dd0();
    virtual void FUN_00536610(int a);    // 0 as it starts waiting, 1 as it's done: the
                                        // bit 0x800000 of +4 set and cleared

    static const Vftable vftable;

    Class_0073619c *FUN_00535190();     // the constructor
    void FUN_00535220();                // the destructor
    Class_0073619c *FUN_005351e0(unsigned flags);   // the deleting destructor, slot 3

    // Read, written (slots 1 and 2), let go of by a level (slots 5, 14, 15)
    int FUN_005352b0(Class_0073d078 *stream);
    int FUN_00535440(Class_0073d078 *stream);
    void FUN_005356e0();
    void FUN_00535700();
    void FUN_00535750(Class_0073a940 *level);

    // The base's slots 360 (ChangePlayer), 346 (a command given), 347
    // (whether it's carrying one out) and 79 (the command done)
    void FUN_00535850(Class_00733b90 *player, int b);
    int FUN_00535910(Class_0072dd94 *command);
    int FUN_00535940();                 // +0xcb's bits 0 and 4: whether commands are ignored
    int FUN_00535950();
    void FUN_005359e0(Class_0072dd94 *command);
    void FUN_005366e0(int a);

    // The script, another by its file's id
    int FUN_00535fa0(GUID id);
    void FUN_00536110(GUID *id);        // the script's id, or 0
    int FUN_00536560(int slot, LSType_00715ff0 *out);     // slot 362: a command's name

    // The base's slots 82 to 95: its player's number, what its player sees
    // of a point, whose side an object is on, the level's edges, a distance
    int FUN_00536790();
    int FUN_005367e0(int x, int y, int z);
    int FUN_005368a0(int x, int y, int z);
    int FUN_00536950(int x, int y, int z);
    int FUN_005369e0(int x, int y, int z);
    int FUN_00536af0(Class_00730aec *object);
    int FUN_00536b70(Class_00730aec *object);
    int FUN_00536bf0(Class_00730aec *object);
    int FUN_00536c70(Class_007372b8 *object);
    int FUN_00536cb0();
    int FUN_00536d10();
    int FUN_00536d60();
    int FUN_00536db0();
    int FUN_00536e30(int x, int y);

    void FUN_00535630();                // made: its name its production record's, or its
                                        // entries' names together
    const WCHAR *LS_00538140();         // its name
    void FUN_00536180(Class_00731024 *commands);    // slot 361: its script's commands added
    void LS_005380e0(const char *key);  // LS 101: its name given, by its key
    int LS_00537010(int command);       // whether its script has one, 5 to 0x8a
    int LS_00537160();                  // slot 383: its +0xc8, its part's if that's none

    // Its own functions in the base's slots 9 (its script given), 8 and 40
    // (its tick), and its script's events with 0 to 2 arguments
    void FUN_00535880(Class_0073ceec *script);
    void FUN_005358a0();
    int FUN_005358c0(int a);
    void FUN_00535960(int event);
    void FUN_00535980(int event, int a);
    void FUN_005359a0(int event, int a, int b);
    void FUN_005359c0(int event, int a, int b);

    // Its own functions in the base's slots 77 (Wait), 78 (IsWaiting) and
    // 80 (whether no action is asked for)
    void FUN_00536690(int ticks);
    int FUN_005366d0();
    int FUN_00536740();

    // Its action: one asked for with what it needs, the state it's in
    void FUN_00535e10(WORD action);
    void FUN_00535e40(WORD action, WORD e);
    void FUN_00535ef0(WORD action, WORD x, WORD y, WORD z);
    void FUN_00535f40(WORD action, WORD x, WORD y, WORD z, WORD e);
    void FUN_00535e80(WORD action, Class_0073d150 *object);     // with an object
    void FUN_00535eb0(WORD action, Class_0073d150 *object, WORD e);     // and one word
    void FUN_00535db0();                // taken up at once while it's in state 0
    void FUN_00535ca0();                // action 1 taken up: the ticks, state 1
    void FUN_00535cf0(Type_00535210 *out);  // the action copied out, and none asked for
    void FUN_00535bb0(int state);       // the state set, and the action asked for taken up
    int FUN_00535be0();                 // whether one is asked for
    void FUN_00535bf0(int state);
    void FUN_00536640(DWORD bits, int on);  // bits of +4 set or cleared

    int FUN_00535c50();                 // the state
    int FUN_00535c90();                 // the action asked for

    Type_006ce670 *field_f4;            // its script, running
    int field_f8;                       // its action's state: 0 none, 1 waiting
                                        // (action 1), 2 to 7 the vehicles' (0x4a7ef0)
    Type_00537590 field_fc;             // the command it's carrying out for its script; the AI gives
                                        // new work only while it's none (0x580070)
    Type_00535210 field_100;            // the action asked for, until it's taken up
    int field_114;                      // ticks left to wait (0x535c00)
    LSType_00715ff0 field_118;          // its name (0x535630 takes the parameters')
};

// An element of Class_00733594's list (0x18 bytes; 0x4c25a0 adds one): a
// unit, counted, and what goes with it
struct Type_004c25a0 {
    Type_004c25a0() : field_0(0) {}
    // Copied and assigned with its unit held, and released when done, as
    // the game has it inline (0x4c6970 swaps two)
    Type_004c25a0(const Type_004c25a0 &other)
    {
        field_0 = other.field_0;
        if (field_0)
            ++field_0->field_8;
        field_4.copy(other.field_4);
        field_c = other.field_c;
        field_10 = other.field_10;
        field_14 = other.field_14;
    }
    Type_004c25a0 &operator=(const Type_004c25a0 &other)
    {
        Class_0072b6fc *old = field_0;
        field_0 = other.field_0;
        if (field_0)
            ++field_0->field_8;
        release(old);
        field_4.copy(other.field_4);
        field_c = other.field_c;
        field_10 = other.field_10;
        field_14 = other.field_14;
        return *this;
    }
    ~Type_004c25a0()
    {
        let_go(field_0);
    }
    Type_004c25a0 *FUN_004c71f0(const Type_004c25a0 *other);    // the same out of line

    Class_0072b6fc *field_0;            // the unit, held
    Type_006ff990 field_4;              // its place in the list, in tiles from the first's
                                        // (0x4c6830 and 0x4c6870 give x and y, 0x4c67e0
                                        // sets them)
    int field_c;                        // what stood on its tile, and on the one it steps
    int field_10;                       // to, while 0x4c3370 has them cleared
    int field_14;                       // bits: 2 it's where it was sent, 4 0x4c5b40's, 5
                                        // 0x4c59f0's, 6 to be let go of once it stops
};

// The array of them (MFC's CArray, 0x14 bytes; vtable 0x733b48)
class Class_00733b48 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004c6bf0(Class_0073d078 *stream);   // read
    virtual int FUN_004c6dc0(Class_0073d078 *stream);   // written
    virtual Class_00733b48 *FUN_004c7160(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    void FUN_004c6eb0(int size, int grow, int release);     // MFC's SetSize
    __forceinline void add(const Type_004c25a0 &element);   // MFC's Add
    int size() const { return field_8; }                    // GetSize
    Type_004c25a0 &operator[](int index) { return field_4[index]; }

    typedef Type_004c25a0 Element;
    Type_004c25a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The class it's of as it's let go of (vtable 0x733b58)
struct Class_00733b58 {
    static const Vftable vftable;
};

// A kind of unit with a list of others (0x160 bytes; constructor 0x4c12d0).
// The natives registered after the type at -0x21c get one (285 to 310).
// The slots are written by tools/vtable.py (00733594 0072b6fc).
class Class_00732c54;

class Class_00733594 : public Class_0072b6fc {
public:
    virtual int FUN_004c1520(int a, int b);
    virtual int FUN_004c14c0(int a);

    static const Vftable vftable;
    Class_00733594 *FUN_004c12d0();     // the constructor
    void FUN_004c6b00(int bits);        // 0x4c40e0 hands it bits 5 to 7
    void FUN_004c23d0(int index);       // 0x4c68b0's
    void FUN_004c3840(int x, int y, int layer);     // sent to a point, in their places
    int FUN_004c25a0(Class_0073d150 *unit, int a, int b, int c);    // a unit added to the list
    void FUN_004c4150(Class_0072b6fc *unit);    // 0x40d610's, as a unit in it goes
    int FUN_004c2a70(Class_0072b6fc *unit);     // 0x40df00's, as the unit joins it
    void FUN_004c54b0(int on);          // 0x4c5540's: bit 0 of each one's +0x14, its place
                                        // in the list 0, 0 as it's set
    int FUN_004c1880(GUID script);      // the command 0x123's
    // What it is by the values of its units (src/unitlist.cpp)
    void FUN_004c1560(int entry, int number);
    void FUN_004c15a0(LSType_00715ff0 *out);    // its title: its entry's, and its number
    void FUN_004c1820(int which);       // one of the two scripts of its own
    void FUN_004c19a0(GUID *id);        // the script's id, or 0
    void FUN_004c2820(Class_0072dd94 *command);     // each one's slot 346
    Class_0072b6fc *FUN_004c2f70();     // the unit at +0x128
    void FUN_004c2eb0(int *hp, int *max_hp, int *count, int *ammo);
    __forceinline void send(int i, const int &x, const int &y, const int &layer);
    int FUN_004c37c0(int index);        // whether a unit is in its place
    void LS_004c36d0();                 // those that don't move out of it, and it gone if none is
                                        // left
    void FUN_004c2f90(Class_00731024 *commands);    // slot 361: its script's commands added
    int LS_004c3b50(int slot);          // whether its script has a name for a command
    int LS_004c4970();                  // bit 2 of +0x154
    int LS_004c50f0();                  // bit 0
    int LS_004c56a0();                  // whether one of them is of the kind 0x20c00101
    void FUN_004c5160();                // places given, four a row
    const int *FUN_004c5400(Class_0072b6fc *unit);      // its speeds, by the kinds of ground
    void FUN_004c5ae0(Class_0072b6fc *);
    void FUN_004c3680();
    void FUN_004c5af0(Class_0073d150 *unit);    // a unit's bits 2 set and 4 cleared
    int FUN_004c5b40(Class_0072b6fc *unit, Class_0072b6fc *other);  // bit 4 set, unless
                                        // the other has bit 2: 0 then, or if it isn't
                                        // in the same list
    int FUN_004c6730();                 // the first one's tile
    int FUN_004c6750();
    int FUN_004c6770();
    void FUN_004c1390();                // the destructor
    void FUN_004c2860();                // the slowest speeds found
    int FUN_004c32c0(int slot, LSType_00715ff0 *out);     // a handler's text, if it has one
    void FUN_004c3370(int found);       // the units no longer live dropped, what stands on
                                        // the others' tiles kept (if asked) and cleared
    int FUN_004c51b0(int index, unsigned __int64 route, int x, int y, int layer);   // whether
                                        // a unit can take a route from a tile
    int FUN_004c5560(Class_00732c54 *regions, unsigned __int64 route, Class_0072b6fc *unit);
                                        // the regions a route goes through
    __int64 FUN_004c59f0(Class_0072b6fc *unit, Class_00732c54 *regions);    // the first one's
                                        // route, for one that can take it

    // Its own functions in the base's slots
    int FUN_004c1c00(Class_0073d078 *stream);   // 1 and 2: read, written
    int FUN_004c1e00(Class_0073d078 *stream);
    Class_00733594 *FUN_004c1360(unsigned flags);       // 3: the deleting destructor
    void FUN_004c1a00();                // 14
    void FUN_004c1a40(Class_0073a940 *level);   // 15
    int FUN_004c4260();                 // 65 and 66: the middle of its units, x and y
    int FUN_004c4290();
    void FUN_004c48f0(int a);           // 79: its command done
    int FUN_004c49c0(Class_00730aec *object);   // 87 to 90, as 0x536af0 and the three
    int FUN_004c4a40(Class_00730aec *object);   // after it
    int FUN_004c4ac0(Class_00730aec *object);
    int FUN_004c4b40(Class_007372b8 *object);
    int FUN_004c4ba0();                 // 91 to 94: its level's edges
    int FUN_004c4c00();
    int FUN_004c4c60();
    int FUN_004c4cc0();
    int FUN_004c4d30(int x, int y);     // 95, DistanceTo: from the first one
    void FUN_004c65e0();                // 106, StopMoving
    int FUN_004c6590();                 // 110, IsMoving: whether one of them is
    int FUN_004c4d90();                 // 131 to 134: whether one of them has
    int FUN_004c4de0();
    int FUN_004c4e30();
    int FUN_004c4e80();
    int FUN_004c4170(Class_00733594 *list, int b);      // 344: its units into another
    int FUN_004c2020(Class_0072dd94 *command);  // 346
    int FUN_004c42c0(int a);            // 40: a tick: 0 once it has no units left
    void FUN_004c2230(Class_0072dd94 *command, int b);  // 349
    void FUN_004c2dd0(int *cursors);    // 350: as a vehicle's (0x4a9160)
    void FUN_004c2310(int message, const Type_004127b0 *position);  // 357 and 358
    void FUN_004c2250(int message);
    void FUN_004c2d70(int on, int told);    // 359: each one's too
    void FUN_004c1b40(Class_00733b90 *part, int b);     // 360, ChangePlayer

    Type_006ce670 *field_f4;            // its script, running
    DWORD field_f8[7];                  // its slowest units' speeds, by the kinds of ground
                                        // (0x4c5400)
    Class_00733b48 field_114;           // the list
    int field_128;                      // which one 0x4c2f70 gives
    BYTE unknown_12c[4];
    __int64 field_130;                  // the first one's route, as a vehicle's +0x138
    int field_138;                      // with an empty list, what 0x4c62c0,
    int field_13c;                      // 0x4c6300 and 0x4c6340 return in place
    int field_140;                      // of the first unit's position
    int field_144;                      // where it has been sent last, as +0x138
    int field_148;
    int field_14c;
    Class_0072dd94 *field_150;          // its command, held (0x4c48f0)
    unsigned field_154;                 // bits 0 to 2 and 28 to 30 read and set by natives;
                                        // 8 at first
    int field_158;                      // -1 at first; slot 363's second argument; a part
                                        // sorts them by it (0x4cd3a0)
    BYTE unknown_15c[4];
};

// The object at a tile, held, or none
extern "C" void __stdcall FUN_00549010(int x, int y, int layer, Class_0073d150 **out);

// The same by other tests (none of the three is decompiled)
extern "C" void __stdcall FUN_005488c0(int x, int y, int layer, Class_0073d150 **out);
extern "C" void __stdcall FUN_00548d30(int x, int y, int layer, Class_0073d150 **out);

// An object made of an entry, held; its part given (slot 38) unless it's 0,
// and slot 7 called if a is set. 0 if it couldn't be
extern "C" Class_00730aec *__stdcall FUN_00475550(int entry, Class_00733b90 *part, int a);

// Whether the script with the id is one for this kind of unit
extern "C" int __stdcall FUN_00476460(Class_0072b6fc *unit, GUID id);

#endif
