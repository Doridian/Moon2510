// The units: the map's objects that the Command* script natives give
// commands to, through slot 346 (docs/HOOK.md, "The script natives"). Only
// Class_0072b6fc and the classes deriving from it have that slot: the other
// classes on the counted base stop at 329 slots or fewer.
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

class Class_00733b90;
class Class_0073ae94;
class Class_0073ceec;
class Class_0072b6fc;
class Type_006ce670;

class Class_00730aec : public Class_0073d150 {
public:
    virtual int FUN_004768f0(int a);
    virtual int FUN_00547ac0(int a);
    virtual int FUN_004a7da0();
    virtual int FUN_00547ac0_s9(int a);
    virtual int FUN_00547ac0_s10(int a);
    virtual int FUN_00547ac0_s11(int a);
    virtual int FUN_004769d0();
    virtual int FUN_0049bd80(int a, int b, int c, int d, int e);
    virtual int FUN_004a7da0_s14();
    virtual int FUN_00547ac0_s15(int a);
    virtual int FUN_00476a20(int a);
    virtual int FUN_00547ac0_s17(int a);
    virtual int FUN_005e4480(int a, int b);
    virtual int FUN_004a7da0_s19();
    virtual int FUN_00477de0(int a);
    virtual int FUN_00477770(int a, int b);
    virtual int FUN_004777a0(int a);
    virtual int FUN_004777d0(int a, int b);
    virtual int FUN_00477800(int a, int b);
    virtual Class_0072b6fc *FUN_004775a0();     // the vehicle it is, or is part of (0x46fa20
                                        // calls its slot 318)
    virtual int FUN_004775b0(int a);
    virtual Class_00730aec *FUN_005463a0(int a);    // what it carries, by its place (0 to 3),
                                        // or 0: 0x4cba20 counts it
    virtual int FUN_00667c90(int a, int b, int c);
    virtual int FUN_005463a0_s29(int a);
    virtual int FUN_00630160(int a, int b);
    virtual int FUN_005e4480_s31(int a, int b);
    virtual int FUN_004c62b0(int a, int b, int c);
    virtual Class_00730aec *FUN_005463a0_s33(int a);     // another's, taken off it by s35
                                        // and put there by s34 (0x423670)
    virtual int FUN_00630160_s34(Class_00730aec *a, int b);
    virtual int FUN_005463a0_s35(int a);
    virtual int FUN_00630160_s36(int a, int b);
    virtual Class_00733b90 *FUN_00477690();  // its player's part: GetNumberOfUnits'
    virtual int FUN_004776b0(Class_00733b90 *part);     // its player's part set
    virtual int FUN_0049bd90();
    virtual int FUN_004776d0(int a);
    virtual int FUN_00477740(int a, int b, int c);
    virtual int FUN_00477700(const Type_004127b0 *position, const BYTE *directions,
                             int a);    // put at a position, turned (0x41b270)
    virtual int FUN_004786d0(int a, int b, int c, int d);
    virtual int FUN_00477df0();
    virtual int FUN_0049bd90_s45();
    virtual int FUN_0049bd90_s46();
    virtual int FUN_00477680();
    virtual WORD GetHP();               // GetHP's and GetMaxHP's (+0x44 in Class_007372b8)
    virtual WORD FUN_005463b0_s49();
    virtual WORD GetShield();           // GetShield's and GetMaxShield's
    virtual int FUN_005463b0_s51();
    virtual int FUN_005463b0_s52();
    virtual int FUN_005463b0_s53();
    virtual WORD GetTemperature();      // GetTemperature's and GetMaxTemperature's
    virtual int FUN_005463b0_s55();
    virtual WORD GetElectronics();      // GetElectronics' and GetMaxElectronics'
    virtual int FUN_005463b0_s57();
    virtual WORD GetAmmo();             // GetAmmo's and GetMaxAmmo's
    virtual int FUN_005463b0_s59();
    virtual int FUN_004778c0(int a, int b, int c, int d, int e, int f, int g);
    virtual int FUN_004a7da0_s61();
    virtual int FUN_00477900(int a, int b);
    virtual int FUN_00477960();
    virtual int FUN_00477b80(int a, int b);
    virtual int FUN_004786b0();
    virtual int FUN_004786c0();
    virtual int FUN_0049bd80_s67(int a, int b, int c, int d, int e);
    virtual int FUN_004786d0_s68(int a, int b, int c, int d);
    virtual int FUN_004a7da0_s69();
    virtual int FUN_0049bd90_s70();
    virtual int FUN_0049bd90_s71();
    virtual Class_0073d150 *FUN_0049bd90_s72();
    virtual int FUN_004a7da0_s73();
    virtual int FUN_005463a0_s74(int a);
    virtual int FUN_00630160_s75(int a, int b);
    virtual Class_0073d150 *FUN_00630160_s76(int a, int b);  // 0x4b74b0's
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
    virtual int FUN_004786e0();
    virtual int FUN_004786f0();
    virtual int FUN_00478700();
    virtual int FUN_00478710();
    virtual int FUN_00547ac0_s116(int a);
    virtual int FUN_00667c90_s117(int a, int b, int c);
    virtual int FUN_004a7da0_s118();
    virtual int FUN_0049bd90_s119();
    virtual int FUN_005463a0_s120(int a);
    virtual int FUN_005463a0_s121(int a);
    virtual int FUN_005463a0_s122(int a);
    virtual int FUN_004c62b0_s123(int a, Class_0073d150 *b, int c);
    virtual int FUN_0054b720(int a, int b, int c, int d, int e);
    virtual int FUN_00630160_s125(int a, Class_0073d150 *b);
    virtual int FUN_00478720(int a, int b, int c, int d);
    virtual int FUN_005e4480_s127(int a, int b);
    virtual int FUN_00547ac0_s128(int a);
    virtual int FUN_005463a0_s129(int a);
    virtual int FUN_005463a0_s130(int a);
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

    void FUN_00536f20(Type_004127b0 *position);  // its words at +0x28 copied out
    BYTE *FUN_00537540();               // its byte at +0x2e
    void FUN_004778a0(BYTE bits);       // +0x1c's set
    void FUN_0045ea60(BYTE direction);  // and set
    Class_00730aec *FUN_004767c0();     // the constructor
    void FUN_004768b0();                // the destructor
    int FUN_00536f50();                 // whether +0x10's +0x7c is 0x10
    int FUN_00536f60();                 // whether +0x10's +0x7c is 0x19

    unsigned field_c;                   // its parameter entry: the group's index in the
                                        // high word, the entry's in the low (0x4768f0)
    DWORD *field_10;                    // that entry's values (Class_00738318's), one a
                                        // field: a word, or a string by the entry's kinds
    Class_0073ae94 *field_14;           // its mesh (0x5ef7a0, from its entry's value 1)
    BYTE unknown_18[0x1c - 0x18];
    BYTE field_1c;                      // bits (0x4778a0)
    BYTE unknown_1d[3];
    unsigned field_20;                  // the tick they were last set at
    BYTE unknown_24[0x28 - 0x24];
    Type_004127b0 field_28;             // its position: cleared by the constructor (0x4767c0)
    BYTE field_2e;                      // 0x537520 returns it (through 0x537540); the
    BYTE field_2f;                      // constructor clears the three
    BYTE field_30;
    BYTE unknown_31[0x38 - 0x31];
    Class_00730aec *field_38;           // the object it's on (0x45e1b0), or 0
    BYTE field_3c[4];                   // the current frames of the mesh's four animations
    BYTE field_40;                      // slot 20 sets it
    BYTE unknown_41[0x44 - 0x41];       // the constructor's fields go to +0x40; objects
                                        // of this class alone are 0x44 bytes (0x739ec0's)
};

class Class_007372b8 : public Class_00730aec {
public:
    virtual int FUN_0054bcc0(int a, int b, int c, int d);
    virtual int FUN_00546bc0();
    virtual int FUN_005463a0_s292(int a);
    virtual int FUN_00546c40();
    virtual int FUN_00546c40_s294();
    virtual int FUN_0049bd90_s295();
    virtual int FUN_00546c50();
    virtual int FUN_00546c50_s297();
    virtual int FUN_00549f90(int a, int b);
    virtual int FUN_0054a070(int a, int b);
    virtual int FUN_0054a1c0(int a, int b, int c, int d);
    virtual int FUN_0054a260(int a);
    virtual int FUN_00546c50_s302();
    virtual int FUN_00547ac0_s303(int a);
    virtual int FUN_0054b6c0(int a);
    virtual int FUN_004be0c0(int a);
    virtual int FUN_005463a0_s306(int a);
    virtual int FUN_005463a0_s307(int a);
    virtual int FUN_0054b6f0(WORD players);     // a building's two objects' (0x41b440)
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
    virtual int FUN_00547570();
    virtual int FUN_00547a70();
    virtual int FUN_00547ac0_s321(int a);
    virtual int FUN_0054b720_s322(int a, int b, int c, int d, int e);
    virtual int FUN_0049bd90_s323();
    virtual int FUN_0049bd90_s324();
    virtual int FUN_00547ac0_s325(int a);
    virtual int FUN_00547380(int a, int b, int c, int d, int e);

    Class_007372b8 *FUN_00546520();     // the constructor
    void FUN_005465c0();                // the destructor
    int FUN_00546620(unsigned entry);   // slot 6: made of an entry
    int FUN_005469b0(Class_0073d078 *stream);   // slot 1: read
    int FUN_00546ac0(Class_0073d078 *stream);   // slot 2: written

    WORD field_44;                      // the hit points: slot 48 (0x54b690), GetHP's
    BYTE unknown_46[0x60 - 0x46];
    WORD field_60;                      // players' bits, with +0xc4: a building's +0x130
                                        // is the two together (0x410520, 0x410560)
    BYTE unknown_62[0x68 - 0x62];
    BYTE field_68;                      // halved as it turns (0x4233c0)
    BYTE unknown_69[3];
    DWORD field_6c;                     // -1 from the constructor (0x546520); what the
                                        // multiplayer encoder (0x491f80) sends for a unit
};

class Class_0072b6fc : public Class_007372b8 {
public:
    virtual int FUN_004c62b0_s327(int a, int b, int c);
    virtual int FUN_005e4480_s328(int a, int b);
    virtual int FUN_005e4480_s329(int a, int b);
    virtual int FUN_00410c40(Type_004127b0 *position, int *b);  // 0x536e90's
    virtual int FUN_005e4480_s331(int a, int b);
    virtual int FUN_00547ac0_s332(int a);
    virtual int FUN_00547ac0_s333(int a);
    virtual int FUN_00547ac0_s334(int a);
    virtual int FUN_005463a0_s335(int a);
    virtual int FUN_004152c0(int a, int b);
    virtual int FUN_0049bd90_s337();
    virtual int FUN_005463a0_s338(int a);
    virtual int FUN_005463a0_s339(int a);
    virtual int FUN_00630160_s340(int a, int b);
    virtual int FUN_00630160_s341(int a, int b);
    virtual int FUN_005463a0_s342(int a);
    virtual int FUN_00414ea0(int a);
    virtual int FUN_0040df00(Class_0073d150 *a, int b);   // 0x4c6130's, a unit and 1
    virtual int FUN_0040df50(int a);
    virtual void FUN_005463a0_s346(Class_0072dd94 *command);  // a command given: the Command* natives'
    virtual int FUN_0049bd90_s347();
    virtual int FUN_0040df70();  // arguments unknown
    virtual int FUN_0040e4b0(int a, int b);
    virtual int FUN_00547ac0_s350(int a);
    virtual int FUN_00415120();
    virtual int FUN_004151b0();
    virtual int FUN_00411b00(int a);
    virtual int FUN_004a7da0_s354();
    virtual int FUN_00411e50();
    virtual int FUN_00411e70();
    virtual int FUN_00410720(int a, int b);
    virtual int FUN_00410690(int a);
    virtual int FUN_00410640(int a, int b);
    virtual int ChangePlayer(Class_00733b90 *player, int b);   // ChangePlayer's and GiveTo's (b 1)
    virtual int FUN_00547ac0_s361(int a);
    virtual int FUN_00630160_s362(int a, int b);

    int FUN_0040def0();                 // its +0x74 (0x537480)
    int FUN_00537280();                 // 0x5372f0's
    void FUN_00410bf0(BYTE a);          // its +0xce set (0x4c5bf0's)
    void FUN_0040deb0(int player);      // Repaint's, with a player's number
    void FUN_004152f0();                // RegenerateHP's
    void FUN_00415310();                // RegenerateTemperature's
    void FUN_00415340();                // RegenerateElectronics'
    void FUN_00415370();                // RegenerateShield's
    void FUN_004153b0();                // RegenerateAmmo's
    int FUN_00535fa0(GUID script);      // the command 0x123's, for a vehicle
    void FUN_00410d60(int a, int b, int c, int d);     // the command 0x11b's
    void FUN_00411b30(int a);           // the command 0x11c's
    int FUN_0040c7a0();                 // its slot 8 (the base's own call of it)
    int FUN_0040e800(int a);            // its slot 40 (the base's own call of it)

    int field_70;                       // while 0, a building looks for no source (0x41efa0)
    BYTE unknown_74[0x78 - 0x74];
    Class_00730aec *field_78[4];        // counted (the constructor 0x40bb80 sets each to
                                        // 0x72b6d8's): the ammunition, slot 58 (0x410320),
                                        // is the sum of their slot 58s
    Class_00730aec *field_88[4];        // set and counted the same way
    BYTE unknown_98[0xa2 - 0x98];
    WORD field_a2;                      // the electronics: slot 56 (0x410300), GetElectronics'
    BYTE unknown_a4[2];
    WORD field_a6;                      // the temperature: slot 54 (0x4102e0), GetTemperature's
    BYTE unknown_a8[0xac - 0xa8];
    int field_ac;                       // while 0, the shield (slot 50, 0x410260) reads 0
    int field_b0;                       // an entry of the group +0x10's +0x64 names, or -1
    WORD field_b4;                      // the shield, while +0xac isn't 0: GetShield's
    BYTE unknown_b6[0xbc - 0xb6];
    int field_bc;                       // 0x4cba20 takes it off that entry's value 0
    BYTE unknown_c0[2];
    BYTE field_c2;                      // 0 to 8: a part's record counts its vehicles by it
    BYTE unknown_c3;
    WORD field_c4;                      // players' bits: +0x60's before (0x41b370)
    BYTE unknown_c6[0xcb - 0xc6];
    BYTE field_cb;                      // shifted left by 4 a tick (0x41b370)
    BYTE unknown_cc[0xd4 - 0xcc];
    Class_0072dd94 *field_d4;           // the command it's carrying out, held: 0x40e4b0
                                        // takes the next from +0xdc's
    unsigned field_d8;                  // bit 2: carrying out +0xdc's commands; bit 3: they
                                        // repeat, each kept once done (0x40e4b0)
    Class_0072bca8 field_dc;            // its commands, in turn (0x40e4b0)
    int field_f0;                       // the one of them being carried out: -1 none, -2
                                        // the first next (0x40e4b0)
};

// A counted object held: its constructor (0x5fff60) clears it, its
// destructor (0x497010) releases it as the game does inline
struct Type_00537590 {
    Type_00537590 *FUN_00537590(Class_0073d150 *object);  // the old one released
                                        // (0x40bb50), the new one stored, not held

    Class_0073d150 *field_0;
};

// The null object the game stores in a Type_00537590 it clears: 0, in .rdata
extern "C" Class_0073d150 *const DAT_00736198;

// What a unit with a script is asked to do next (0x14 bytes; constructor
// 0x535210, destructor 0x535270): an action, by its number. The base's
// setters (0x535e10, 0x535e40, 0x535ef0, 0x535f40) take the number and the
// words each needs; the vehicles' slot 365 (0x4a8980) takes up actions 2 to
// 12 and the base's (0x535c60) action 1.
struct Type_00535210 {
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
    virtual int FUN_00535c00();         // its action's tick: 1 while it waits (state 1)
                                        // or does nothing (0); the vehicles' 0x4a7ef0
                                        // carries out the rest
    virtual int FUN_00535c60();         // the action asked for taken up (0x535db0)
    virtual int FUN_00535dd0();
    virtual int FUN_00536610(int a);    // 0 as it starts waiting, 1 as it's done: the
                                        // bit 0x800000 of +4 set and cleared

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
    void FUN_00535db0();                // taken up at once while it's in state 0
    int FUN_00535be0();                 // whether one is asked for
    void FUN_00535bf0(int state);
    int FUN_00535c50();                 // the state
    int FUN_00535c90();                 // the action asked for

    Type_006ce670 *field_f4;            // its script, running
    int field_f8;                       // its action's state: 0 none, 1 waiting
                                        // (action 1), 2 to 7 the vehicles' (0x4a7ef0)
    BYTE unknown_fc[0x100 - 0xfc];
    Type_00535210 field_100;            // the action asked for, until it's taken up
    int field_114;                      // ticks left to wait (0x535c00)
    BYTE unknown_118[0x11c - 0x118];
};

// An element of Class_00733594's list (0x18 bytes; 0x4c25a0 adds one): a
// unit, counted, and what goes with it
struct Type_004c25a0 {
    // Copied and assigned with its unit held, and released when done, as
    // the game has it inline (0x4c6970 swaps two)
    Type_004c25a0(const Type_004c25a0 &other)
    {
        field_0 = other.field_0;
        if (field_0)
            ++field_0->field_8;
        field_4 = other.field_4;
        field_6 = other.field_6;
        field_8 = other.field_8;
        field_c = other.field_c;
        field_10 = other.field_10;
        field_14 = other.field_14;
    }
    Type_004c25a0 &operator=(const Type_004c25a0 &other)
    {
        Class_00730aec *old = field_0;
        field_0 = other.field_0;
        if (field_0)
            ++field_0->field_8;
        release(old);
        field_4 = other.field_4;
        field_6 = other.field_6;
        field_8 = other.field_8;
        field_c = other.field_c;
        field_10 = other.field_10;
        field_14 = other.field_14;
        return *this;
    }
    ~Type_004c25a0()
    {
        release(field_0);
    }

    Class_00730aec *field_0;            // the unit, held
    short field_4;                      // 0x4c6830's; 0x4c67e0 sets it
    short field_6;                      // 0x4c6870's; 0x4c67e0 sets it
    short field_8;
    BYTE unknown_a[2];
    int field_c;
    int field_10;
    int field_14;
};

// A kind of unit with a list of others (0x160 bytes; constructor 0x4c12d0).
// The natives registered after the type at -0x21c get one (285 to 310).
// The slots are written by tools/vtable.py (00733594 0072b6fc).
class Class_00733594 : public Class_0072b6fc {
public:
    virtual int FUN_004c1520(int a, int b);
    virtual int FUN_004c14c0(int a);

    void FUN_004c6b00(int bits);        // 0x4c40e0 hands it bits 5 to 7
    void FUN_004c23d0(int index);       // 0x4c68b0's
    void FUN_004c3840(int a, int b, int c);   // 0x4c6220's
    void FUN_004107b0(int a, int b);    // 0x4c5bc0's, with 14 and 0
    void FUN_004c25a0(Class_0073d150 *unit, int a, int b, int c);   // a unit added to the list
    int FUN_004c54b0(int a);            // 0x4c5540's
    int FUN_004c1880(GUID script);      // the command 0x123's

    BYTE unknown_f4[0x118 - 0xf4];
    Type_004c25a0 *field_118;           // the list
    int field_11c;                      // how many
    BYTE unknown_120[0x138 - 0x120];
    int field_138;                      // with an empty list, what 0x4c62c0,
    int field_13c;                      // 0x4c6300 and 0x4c6340 return in place
    int field_140;                      // of the first unit's position
    BYTE unknown_144[0x154 - 0x144];
    unsigned field_154;                 // bits 0 to 2 and 28 to 30 read and set by natives;
                                        // 8 at first
    int field_158;                      // a part sorts them by it (0x4cd3a0)
    BYTE unknown_15c[0x160 - 0x15c];
};

#endif
