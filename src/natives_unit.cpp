// The unit scripts' natives that call one slot of the script's unit, their
// hidden first argument (docs/HOOK.md, "The script natives"): nothing if the
// unit is 0, else the slot with the arguments, its value returned. Their
// slots' types in src/unit.h come from the natives' bindings.
#include <windows.h>
#include "unit.h"
#include "building.h"
#include "player.h"
#include "game.h"
#include "scripterror.h"
#include "names.h"
#include "port.h"
#include "objectkind.h"

extern "C" void __stdcall FUN_0044a5c0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s270();
}

extern "C" void __stdcall FUN_0044a5f0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s271();
}

extern "C" int __stdcall FUN_0044a620(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s272();
    return 0;
}

extern "C" void __stdcall FUN_0044a680(MapObject *unit, int a, int b, int c, int d, int e)
{
    if (unit)
        unit->FUN_0054b720_s273(a, b, c, d, e);
}

extern "C" void __stdcall FUN_0044a860(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s274(a);
}

extern "C" int __stdcall FUN_0044a8b0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s275();
    return 0;
}

extern "C" int __stdcall FUN_0044a8e0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s276();
    return 0;
}

extern "C" int __stdcall FUN_0044a930(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s277(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_0044aa00(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s278();
    return 0;
}

extern "C" int __stdcall FUN_0044aec0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s279();
    return 0;
}

extern "C" int __stdcall FUN_0044aef0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s280();
    return 0;
}

extern "C" int __stdcall FUN_0044b870(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s282(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_0044ba80(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s283(a, b, c);
    return 0;
}

extern "C" void __stdcall FUN_0044bbb0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s284();
}

extern "C" int __stdcall FUN_0044bbf0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s285();
    return 0;
}

extern "C" int __stdcall FUN_0044bcf0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s286();
    return 0;
}

extern "C" int __stdcall FUN_0044bdf0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s287();
    return 0;
}

extern "C" int __stdcall FUN_0044bea0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s288();
    return 0;
}

extern "C" int __stdcall FUN_0044bf40(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s289();
    return 0;
}

extern "C" void __stdcall FUN_0045b6a0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s197();
}

extern "C" void __stdcall FUN_0045b6d0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s198();
}

extern "C" void __stdcall FUN_0045b700(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s199(a, b, c);
}

extern "C" int __stdcall FUN_0045b770(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s200();
    return 0;
}

extern "C" int __stdcall FUN_0045b7d0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s201();
    return 0;
}

extern "C" int __stdcall FUN_0045b830(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s202();
    return 0;
}

extern "C" int __stdcall FUN_0045b860(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s203(a);
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0045b8e0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s204();
    return 0;
}

extern "C" int __stdcall FUN_0045b960(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s205();
    return 0;
}

extern "C" int __stdcall FUN_0045b9a0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s206();
    return 0;
}

extern "C" int __stdcall FUN_0045b9e0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s207();
    return 0;
}

extern "C" int __stdcall FUN_0045ba20(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s208(a);
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0045baa0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s209();
    return 0;
}

extern "C" int __stdcall FUN_0045bb20(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s210();
    return 0;
}

extern "C" int __stdcall FUN_0045bb60(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s211();
    return 0;
}

extern "C" int __stdcall FUN_0045bba0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s212();
    return 0;
}

extern "C" int __stdcall FUN_0045bbe0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s213(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_0045bd30(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s214(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_0045bd90(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s215(a, b, c);
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0045bdf0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s216();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0045be30(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s217();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0045be70(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s218();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0045beb0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s219();
    return 0;
}

extern "C" void __stdcall FUN_0049b460(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s178();
}

extern "C" void __stdcall FUN_0049b490(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s179();
}

extern "C" int __stdcall FUN_0049b4c0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s180();
    return 0;
}

extern "C" int __stdcall FUN_0049b510(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s181();
    return 0;
}

extern "C" int __stdcall FUN_0049b570(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s182(a);
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0049b640(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s183();
    return 0;
}

extern "C" void __stdcall FUN_0049b6c0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s184(a, b, c);
}

extern "C" void __stdcall FUN_0049b730(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s185();
}

extern "C" int __stdcall FUN_0049b760(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s186();
    return 0;
}

extern "C" int __stdcall FUN_0049b7a0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s187();
    return 0;
}

extern "C" int __stdcall FUN_0049b7e0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s188();
    return 0;
}

extern "C" int __stdcall FUN_0049b820(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s189();
    return 0;
}

extern "C" int __stdcall FUN_0049b860(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s190();
    return 0;
}

extern "C" int __stdcall FUN_0049b890(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s191();
    return 0;
}

extern "C" int __stdcall FUN_0049b920(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s192();
    return 0;
}

extern "C" int __stdcall FUN_0049b950(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s193();
    return 0;
}

extern "C" int __stdcall FUN_0049b980(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s194();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0049b9b0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s195();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0049b9f0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s196();
    return 0;
}

extern "C" void __stdcall MoveToPoint(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->MoveToPoint(a, b, c);
}

extern "C" void __stdcall FUN_004b5970(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s98(a, b, c);
}

extern "C" void __stdcall FUN_004b59e0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s99(a, b, c);
}

extern "C" void __stdcall FUN_004b5a50(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s100(a, b, c);
}

extern "C" void __stdcall FUN_004b5ac0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s101(a, b, c);
}

extern "C" void __stdcall FUN_004b5b30(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s102(a, b, c);
}

extern "C" void __stdcall FUN_004b5ba0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s103(a, b, c);
}

extern "C" void __stdcall FUN_004b5c10(MapObject *unit, int a, int b, int c, int d)
{
    if (unit)
        unit->FUN_004786d0_s104(a, b, c, d);
}

extern "C" void __stdcall MoveToObject(MapObject *unit, CountedObject *a)
{
    if (unit && a)
        unit->MoveToObject(a);
}

extern "C" void __stdcall StopMoving_63(MapObject *unit)
{
    if (unit)
        unit->StopMoving();
}

extern "C" void __stdcall Land(MapObject *unit)
{
    if (unit)
        unit->Land();
}

extern "C" void __stdcall FUN_004b5e50(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s108(a);
}

extern "C" void __stdcall FUN_004b5e90(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s109();
}

extern "C" int __stdcall IsMoving_59(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->IsMoving();
}

extern "C" int __stdcall FUN_004b5ef0(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->FUN_0049bd90_s111();
}

extern "C" int __stdcall GetHP_55(MapObject *unit)
{
    if (unit)
        return unit->GetHP();
    return 0;
}

extern "C" int __stdcall GetMaxHP_54(MapObject *unit)
{
    if (unit)
        return unit->max_hp();
    return 0;
}

extern "C" int __stdcall FUN_004b6040(MapObject *unit)
{
    if (unit)
        return unit->FUN_004786e0();
    return 0;
}

extern "C" int __stdcall FUN_004b6080(MapObject *unit)
{
    if (unit)
        return unit->FUN_004786f0();
    return 0;
}

extern "C" int __stdcall FUN_004b60b0(MapObject *unit)
{
    if (unit)
        return unit->FUN_00478700();
    return 0;
}

extern "C" int __stdcall FUN_004b60e0(MapObject *unit)
{
    if (unit)
        return unit->FUN_00478710();
    return 0;
}

extern "C" void __stdcall FUN_004b6110(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s116(a);
}

extern "C" int __stdcall FUN_004b6150(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s117(a, b, c);
    return 0;
}

extern "C" void __stdcall FUN_004b62c0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s118();
}

extern "C" int __stdcall FUN_004b6320(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->FUN_0049bd90_s119();
}

extern "C" int __stdcall FUN_004b63b0(MapObject *unit, int a)
{
    if (!unit)
        return 0;
    return unit->FUN_005463a0_s120(a);
}

extern "C" int __stdcall FUN_004b6400(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_005463a0_s121(a);
    return 0;
}

extern "C" int __stdcall FUN_004b6450(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_005463a0_s122(a);
    return 0;
}

extern "C" void __stdcall FUN_004b64a0(MapObject *unit, int a, CountedObject *b, int c)
{
    if (unit)
        unit->FUN_004c62b0_s123(a, b, c);
}

extern "C" void __stdcall FUN_004b6590(MapObject *unit, int a, int b, int c, int d, int e)
{
    if (unit)
        unit->FUN_0054b720(a, b, c, d, e);
}

extern "C" int __stdcall FUN_004b66b0(MapObject *unit, int a, CountedObject *b)
{
    if (unit)
        return unit->FUN_00630160_s125(a, b);
    return 0;
}

extern "C" int __stdcall FUN_004b6710(MapObject *unit, int a, int b, int c, int d)
{
    if (unit)
        return unit->FUN_00478720(a, b, c, d);
    return 0;
}

extern "C" void __stdcall FUN_004b6790(MapObject *unit, int a, int b)
{
    if (unit)
        unit->FUN_005e4480_s127(a, b);
}

extern "C" void __stdcall FUN_004b6850(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s128(a);
}

extern "C" int __stdcall FUN_004b6900(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_005463a0_s129(a);
    return 0;
}

extern "C" int __stdcall FUN_004b69c0(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_005463a0_s130(a);
    return 0;
}

extern "C" int __stdcall FUN_004b6a80(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s131();
    return 0;
}

extern "C" int __stdcall FUN_004b6b10(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s132();
    return 0;
}

extern "C" int __stdcall FUN_004b6ba0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s133();
    return 0;
}

extern "C" int __stdcall FUN_004b6c30(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s134();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_004b6cc0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s135();
    return 0;
}

extern "C" void __stdcall FUN_004b6cf0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s136();
}

extern "C" void __stdcall FUN_004b6d60(MapObject *unit, CountedObject *a)
{
    if (unit)
        unit->FUN_00547ac0_s137(a);
}

extern "C" void __stdcall FUN_004b6dd0(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s138(a);
}

extern "C" int __stdcall FUN_004b6e10(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s139(a);
    return 0;
}

extern "C" int __stdcall FUN_004b6fd0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s140(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_004b7190(MapObject *unit, int a, CountedObject *b)
{
    if (unit)
        return unit->FUN_00630160_s141(a, b);
    return 0;
}

extern "C" int __stdcall FUN_004b71f0(MapObject *unit, int a, int b, int c, int d)
{
    if (unit)
        return unit->FUN_00478720_s142(a, b, c, d);
    return 0;
}

extern "C" int __stdcall FUN_004b72a0(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_005463a0_s143(a);
    return 0;
}

extern "C" int __stdcall FUN_004b72e0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s144();
    return 0;
}

extern "C" int __stdcall GetAmmo_111(MapObject *unit)
{
    if (unit)
        return unit->GetAmmo();
    return 0;
}

extern "C" void __stdcall FUN_004b73b0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s69();
}

extern "C" int __stdcall FUN_004b73d0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s70();
    return 0;
}

extern "C" int __stdcall FUN_004b73f0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s71();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_004b7410(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s72();
    return 0;
}

extern "C" void __stdcall FUN_004b7430(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s73();
}

extern "C" void __stdcall FUN_004b74e0(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s146(a);
}

extern "C" int __stdcall FUN_004b7660(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s147();
    return 0;
}

extern "C" int __stdcall FUN_004b7690(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s148();
    return 0;
}

extern "C" int __stdcall FUN_004b7760(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s149();
    return 0;
}

extern "C" int __stdcall FUN_004b7790(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s150();
    return 0;
}

extern "C" int __stdcall FUN_004b77c0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s151();
    return 0;
}

extern "C" int __stdcall FUN_004b77f0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s152();
    return 0;
}

extern "C" int __stdcall FUN_004b7920(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s153();
    return 0;
}

extern "C" int __stdcall FUN_004b7950(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s154();
    return 0;
}

extern "C" int __stdcall FUN_004b7980(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s155();
    return 0;
}

extern "C" int __stdcall FUN_004b7a80(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s156(a, b, c);
    return 0;
}

extern "C" void __stdcall FUN_004c4950(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s79(a);
}

extern "C" int __stdcall FUN_004c49a0(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s87(a);
    return 0;
}

extern "C" int __stdcall FUN_004c4a20(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s88(a);
    return 0;
}

extern "C" int __stdcall FUN_004c4aa0(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s89(a);
    return 0;
}

extern "C" int __stdcall FUN_004c4b20(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s90(a);
    return 0;
}

extern "C" int __stdcall FUN_004c4b80(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s91();
    return 0;
}

extern "C" int __stdcall FUN_004c4be0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s92();
    return 0;
}

extern "C" int __stdcall FUN_004c4c40(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s93();
    return 0;
}

extern "C" int __stdcall FUN_004c4ca0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s94();
    return 0;
}

extern "C" void __stdcall FUN_00530ca0(MapObject *unit, CountedObject *a)
{
    if (unit)
        unit->FUN_00547ac0_s220(a);
}

extern "C" void __stdcall FUN_00530ce0(MapObject *unit, CountedObject *a)
{
    if (unit)
        unit->FUN_00547ac0_s221(a);
}

extern "C" void __stdcall FUN_00530d20(MapObject *unit, CountedObject *a, int b)
{
    if (unit)
        unit->FUN_005e4480_s222(a, b);
}

extern "C" void __stdcall FUN_00530d60(MapObject *unit, CountedObject *a)
{
    if (unit)
        unit->FUN_00547ac0_s223(a);
}

extern "C" int __stdcall FUN_00530da0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s224();
    return 0;
}

extern "C" int __stdcall FUN_00530e00(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s225();
    return 0;
}

extern "C" int __stdcall FUN_00530e60(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s226();
    return 0;
}

extern "C" int __stdcall FUN_00530ec0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s227();
    return 0;
}

extern "C" int __stdcall FUN_00530f20(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s228();
    return 0;
}

extern "C" int __stdcall FUN_00530f50(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s229();
    return 0;
}

extern "C" int __stdcall FUN_00530f80(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s230();
    return 0;
}

extern "C" int __stdcall FUN_00530fb0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s231();
    return 0;
}

extern "C" int __stdcall FUN_00531040(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s234(a);
    return 0;
}

extern "C" int __stdcall FUN_00531140(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s235(a);
    return 0;
}

extern "C" int __stdcall FUN_00531260(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s236(a);
    return 0;
}

extern "C" int __stdcall FUN_00531310(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s237(a);
    return 0;
}

extern "C" int __stdcall FUN_005313f0(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s238(a);
    return 0;
}

extern "C" int __stdcall FUN_00531470(MapObject *unit, CountedObject *a, int b, int c, int d)
{
    if (unit)
        return unit->FUN_00478720_s239(a, b, c, d);
    return 0;
}

extern "C" int __stdcall FUN_00531500(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s240(a);
    return 0;
}

extern "C" int __stdcall FUN_00531650(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s241(a);
    return 0;
}

extern "C" int __stdcall FUN_00531680(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s242(a);
    return 0;
}

extern "C" int __stdcall FUN_005316b0(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_005463a0_s243(a);
    return 0;
}

extern "C" void __stdcall FUN_00531730(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s244(a);
}

extern "C" void __stdcall FUN_00531780(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s245(a);
}

extern "C" void __stdcall FUN_005317d0(MapObject *unit, int a)
{
    if (unit)
        unit->FUN_00547ac0_s246(a);
}

extern "C" void __stdcall FUN_005342d0(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s157();
}

extern "C" int __stdcall FUN_00534300(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s158();
    return 0;
}

extern "C" int __stdcall FUN_00534350(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s159();
    return 0;
}

extern "C" int __stdcall FUN_00534380(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s160();
    return 0;
}

extern "C" int __stdcall FUN_005343b0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s161(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_00534af0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s166(a, b, c);
    return 0;
}

extern "C" void __stdcall FUN_00534e30(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s167();
}

extern "C" int __stdcall FUN_00534e90(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s168();
    return 0;
}

extern "C" int __stdcall FUN_00534ec0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s169();
    return 0;
}

extern "C" int __stdcall FUN_00534f20(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s170();
    return 0;
}

extern "C" int __stdcall FUN_00534f90(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s171();
    return 0;
}

extern "C" int __stdcall FUN_00535000(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s172();
    return 0;
}

extern "C" int __stdcall FUN_00535090(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s173();
    return 0;
}

extern "C" int __stdcall FUN_005350d0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s174();
    return 0;
}

extern "C" int __stdcall FUN_00535100(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s175();
    return 0;
}

extern "C" int __stdcall FUN_00535130(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s176();
    return 0;
}

extern "C" int __stdcall FUN_00535160(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s177();
    return 0;
}

extern "C" void __stdcall Wait(MapObject *unit, int a)
{
    if (unit)
        unit->Wait(a);
}

extern "C" int __stdcall IsWaiting(MapObject *unit)
{
    if (unit)
        return unit->IsWaiting();
    return 0;
}

extern "C" int __stdcall FUN_00536720(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s80();
    return 0;
}

extern "C" int __stdcall FUN_00536750(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s81();
    return 0;
}

extern "C" int __stdcall FUN_00536770(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s82();
    return 0;
}

extern "C" int __stdcall FUN_005367b0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s83(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_00536870(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s84(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_00536920(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s85(a, b, c);
    return 0;
}

extern "C" int __stdcall FUN_005369b0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->FUN_00667c90_s86(a, b, c);
    return 0;
}

extern "C" int __stdcall DistanceTo(MapObject *unit, int a, int b)
{
    if (unit)
        return unit->DistanceTo(a, b);
    return 0;
}

extern "C" void __stdcall FUN_00537500(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s96();
}

extern "C" void __stdcall FUN_0054e710(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s247();
}

extern "C" void __stdcall FUN_0054e740(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s248();
}

extern "C" int __stdcall FUN_0054e770(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s249();
    return 0;
}

extern "C" int __stdcall FUN_0054e7c0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s250();
    return 0;
}

extern "C" int __stdcall FUN_0054e820(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s251();
    return 0;
}

extern "C" int __stdcall FUN_0054e880(MapObject *unit, CountedObject *a)
{
    if (unit)
        return unit->FUN_005463a0_s252(a);
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0054e8c0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s253();
    return 0;
}

extern "C" int __stdcall FUN_0054e8e0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s254();
    return 0;
}

extern "C" int __stdcall FUN_0054e940(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s255();
    return 0;
}

extern "C" int __stdcall FUN_0054e970(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s256();
    return 0;
}

extern "C" int __stdcall FUN_0054e9a0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s257();
    return 0;
}

extern "C" int __stdcall FUN_0054ea10(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s258();
    return 0;
}

extern "C" int __stdcall FUN_0054ea40(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s259();
    return 0;
}

extern "C" CountedObject *__stdcall FUN_0054ea70(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s260();
    return 0;
}

extern "C" int __stdcall FUN_0054eac0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s261();
    return 0;
}

extern "C" int __stdcall FUN_0054ebc0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s262();
    return 0;
}

extern "C" int __stdcall FUN_0054ec20(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s263();
    return 0;
}

extern "C" int __stdcall FUN_0054ed50(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s264();
    return 0;
}

extern "C" int __stdcall FUN_0054eeb0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s265();
    return 0;
}

extern "C" int __stdcall FUN_0054eee0(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s266();
    return 0;
}

extern "C" int __stdcall FUN_0054ef10(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s267();
    return 0;
}

extern "C" void __stdcall FUN_0054ef50(MapObject *unit)
{
    if (unit)
        unit->FUN_004a7da0_s268();
}

extern "C" CountedObject *__stdcall FUN_0054f040(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s269();
    return 0;
}

// The others that read the unit's own fields

extern "C" int __stdcall FUN_004b5f30(MapObject *unit)
{
    if (unit)
        return unit->flags & 2;
    return 0;
}

extern "C" int __stdcall FUN_004b5f50(MapObject *unit)
{
    if (unit && (unit->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE)
        return unit->flags & 8;
    return 0;
}

extern "C" int __stdcall GetPositionX_53(MapObject *unit)
{
    if (!unit)
        return 0;
    return high_byte(unit->position.x);
}

extern "C" int __stdcall GetPositionY_52(MapObject *unit)
{
    if (!unit)
        return 0;
    return high_byte(unit->position.y);
}

extern "C" int __stdcall GetPositionZ_51(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->position.z >> 13;
}

extern "C" const char DAT_00749d18[];   // IsInWorld
extern "C" const char DAT_00749d3c[];   // ChangePlayer

// Whether the unit is in the level of this index
extern "C" int __stdcall IsInWorld(MapObject *unit, int level)
{
    if (unit) {
        if ((unit->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE && unit->player_part())
            return level_index(unit->player_part()->get_level()) == level;
    } else {
        ReportScriptError_V(DAT_00749d18, 0);
    }
    return 0;
}

extern "C" void __stdcall ChangePlayer(CActive *unit, PlayerPart *player)
{
    if (unit && player) {
        if ((unit->class_bits() & 0x40101) != 0x40101)
            unit->ChangePlayer(player, 1);
        return;
    }
    ReportScriptError_X(DAT_00749d3c, unit, SHOWN_ADDRESS(player));
}

// Slot 76 with its argument and what slot 39 returns
extern "C" CountedObject *__stdcall FUN_004b74b0(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_00630160_s76(a, unit->FUN_0049bd90());
    return 0;
}

// A unit's position words: from slot 330 when 0x536f50 or 0x536f60 says so,
// else its own (0x536f20). The three natives (registered without the
// script's object) each return one part.
#define POSITION_NATIVE(name, part)                                         \
    extern "C" int __stdcall name(CActive *unit)                            \
    {                                                                       \
        if (unit) {                                                         \
            if ((unit->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING                   \
                && (unit->FUN_00536f50() || unit->FUN_00536f60()         \
                    || unit->LS_00537a50())) {                              \
                Position position;                                          \
                int b;                                                      \
                unit->FUN_00410c40(&position, &b);                          \
                return part;                                                \
            } else {                                                        \
                Position position;                                          \
                unit->FUN_00536f20(&position);                              \
                return part;                                                \
            }                                                               \
        }                                                                   \
        return 0;                                                           \
    }

POSITION_NATIVE(GetPositionX_4, position.x >> 8)
POSITION_NATIVE(GetPositionY_3, position.y >> 8)
POSITION_NATIVE(GetPositionZ_2, position.z >> 13)

// The unit's player's number, or -1
extern "C" int __stdcall GetUnitPlayerNumber(CActive *unit)
{
    if (unit && (unit->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE)
        return unit->player_part()->FUN_005371e0();
    return -1;
}

// Whether the unit's +0x74 is set
extern "C" int __stdcall FUN_00537480(CActive *unit)
{
    if (unit && (unit->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE && unit->FUN_0040def0())
        return 1;
    return 0;
}

extern "C" int __stdcall FUN_00537630(const int &value);            // its size
extern "C" int __stdcall FUN_00537650(const int &a, const int &b);  // the larger and half the smaller

// The distance between two points, as 0x537650 counts it (registered
// without the script's object)
extern "C" int __stdcall Distance(int x1, int y1, int x2, int y2)
{
    return FUN_00537650(FUN_00537630(x1 - x2), FUN_00537630(y1 - y2));
}

// The natives on UnitList and its list

extern "C" int __stdcall FUN_004c6ae0(UnitList *unit)
{
    if (unit)
        return unit->native_flags & 7;
    return 0;
}

extern "C" void __stdcall FUN_004c40e0(UnitList *unit, int bits)
{
    unit->FUN_004c6b00(bits & 0xe0);
}

// Bits 28 to 30 set or cleared
extern "C" void __stdcall FUN_004c6920(UnitList *unit, unsigned bits, int set)
{
    if (unit) {
        if (set)
            unit->native_flags |= bits & 0x70000000;
        else
            unit->native_flags &= ~(bits & 0x70000000);
    }
}

// Whether the object is in the list
extern "C" int __stdcall IsInList(UnitList *unit, CountedObject *object)
{
    if (unit)
        for (int i = 0; i < unit->units.count; i++)
            if (unit->units.elements[i].listed_unit == object)
                return 1;
    return 0;
}

extern "C" void __stdcall FUN_004c68b0(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        unit->FUN_004c23d0(index);
}

extern "C" int __stdcall FUN_004c6870(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        return unit->units.elements[index].field_4.field_2;
    return 0;
}

extern "C" int __stdcall FUN_004c6830(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        return unit->units.elements[index].field_4.field_0;
    return 0;
}

extern "C" void __stdcall FUN_004c67e0(UnitList *unit, int index, int a, int b)
{
    if (unit && index >= 0 && index < unit->units.count) {
        unit->units.elements[index].field_4.field_0 = a;
        unit->units.elements[index].field_4.field_2 = b;
    }
}

extern "C" MapObject *__stdcall GetListUnit(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        return unit->units.elements[index].listed_unit;
    return 0;
}

extern "C" int __stdcall GetListSize(UnitList *unit)
{
    if (unit)
        return unit->units.count;
    return 0;
}

// Slot 142 of a unit in the list
extern "C" int __stdcall FUN_004c6500(UnitList *unit, int index, int a, int b, int c, int d)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->FUN_00478720_s142(a, b, c, d);
    return 0;
}

// Slot 141 of a unit in the list
extern "C" int __stdcall FUN_004c6550(UnitList *unit, int index, int a, CountedObject *b)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->FUN_00630160_s141(a, b);
    return 0;
}

// The first unit's position words (src/unit.h); without one, the unit's
// own +0x138 to +0x140, read even without the object
extern "C" int __stdcall GetPositionZ_301(UnitList *unit)
{
    if (unit && unit->units.count)
        return unit->units.elements[0].listed_unit->position.z >> 13;
    return unit->field_140;
}

extern "C" int __stdcall GetPositionY_302(UnitList *unit)
{
    if (unit && unit->units.count)
        return high_byte(unit->units.elements[0].listed_unit->position.y);
    return unit->field_13c;
}

extern "C" int __stdcall GetPositionX_303(UnitList *unit)
{
    if (unit && unit->units.count)
        return high_byte(unit->units.elements[0].listed_unit->position.x);
    return unit->field_138;
}

// Does nothing
extern "C" void __stdcall FUN_004c62b0(UnitList *, int, int)
{
}

extern "C" void __stdcall StopMoving_305(UnitList *unit)
{
    if (unit && unit->units.count)
        unit->StopMoving();
}

extern "C" int __stdcall IsMoving_306(UnitList *unit)
{
    if (unit && unit->units.count)
        return unit->IsMoving();
    return 0;
}

extern "C" void __stdcall FUN_004c6220(UnitList *unit, int a, int b, int c)
{
    if (unit && (unit->class_bits() & OBJECT_UNIT_LIST) == OBJECT_UNIT_LIST)
        unit->FUN_004c3840(a, b, c);
}

// Slot 68 with three arguments and what slot 39 gives
extern "C" void __stdcall FUN_004b7370(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->FUN_004786d0_s68(a, b, c, unit->FUN_0049bd90());
}

extern "C" int __stdcall FUN_0044af20(MapObject *unit, int a, int b, int c, int d, int e,
                                      int f)
{
    if (unit)
        return unit->FUN_00478730_s281(a, b, c, d, e, f);
    return 0;
}

// Slot 74 of what slot 39 gives
extern "C" CActive *__stdcall FUN_004b7450(MapObject *unit)
{
    if (unit)
        return unit->FUN_005463a0_s74(unit->FUN_0049bd90());
    return 0;
}

extern "C" CActive *__stdcall FUN_004b7330(MapObject *unit, int a, int b, int c, int d)
{
    if (unit)
        return unit->FUN_0049bd80_s67(a, b, c, d, unit->FUN_0049bd90());
    return 0;
}

extern "C" int __stdcall FUN_005372f0(CActive *unit)
{
    if (unit && (unit->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE && unit->FUN_00537280())
        return 1;
    return 0;
}

extern "C" const char LSDAT_007695c8[]; // SelectUnit

// The object to the game object's 0x47fe50 or 0x47fe00, none always to the last (registered without
// the script's object)
extern "C" void __stdcall FUN_005b55a0(CountedObject *object, int set)
{
    if ((!object || (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE) && g_interface) {
        if (object && set)
            g_interface->FUN_0047fe50(object);
        else
            g_interface->FUN_0047fe00(object);
    } else
        ReportScriptError_I(LSDAT_007695c8, object, set);
}

// Slot 127 of a unit in the list, or of each with -1
extern "C" void __stdcall FUN_004c6020(UnitList *unit, int index, int a, int b)
{
    if (unit && (index < unit->units.count && index >= 0 || index == -1)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->FUN_005e4480_s127(a, b);
        } else
            unit->units.elements[index].listed_unit->FUN_005e4480_s127(a, b);
    }
}

// Slot 67 of a unit in the list, with what slot 39 of the first gives
extern "C" CActive *__stdcall FUN_004c4ed0(UnitList *unit, int index, int a, int b, int c, int d)
{
    if (unit && index < unit->units.count && index >= 0) {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        return target->FUN_0049bd80_s67(a, b, c, d, first->FUN_0049bd90());
    }
    return 0;
}

extern "C" void __stdcall FUN_004c5bc0(UnitList *unit)
{
    if (unit) {
        unit->FUN_004107b0(14, 0);
        unit->flags &= ~2;
    }
}

extern "C" int __stdcall FUN_004c4d00(UnitList *unit, int a, int b)
{
    if (unit && unit->units.count)
        return unit->DistanceTo(a, b);
    return 0;
}

#define SLOT_NATIVE(name, slot)                                                         \
    extern "C" int __stdcall name(MapObject *unit, int a, int b, int c, int d, int e,        \
                                  int f)                                                \
    {                                                                                   \
        if (unit)                                                                       \
            return unit->slot(a, b, c, d, e, f);                                        \
        return 0;                                                                       \
    }

// Slots 162 to 165
SLOT_NATIVE(FUN_00534420, FUN_00478730)
SLOT_NATIVE(FUN_005344e0, FUN_00478730_s163)
SLOT_NATIVE(FUN_005345a0, FUN_00478730_s164)
SLOT_NATIVE(FUN_00534660, FUN_00478730_s165)

// An index into a unit's list, or -1 for all of it: valid?
static inline int index_or_all(UnitList *unit, int index)
{
    return index < unit->units.count && index >= 0 || index == -1;
}

// Slot 116 of one unit in the list, or of all of them (-1), the holder's
// +0xce set first then
extern "C" void __stdcall FUN_004c5bf0(UnitList *unit, int index, int a)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            unit->FUN_00410bf0((BYTE)a);
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->FUN_00547ac0_s116(a);
        } else
            unit->units.elements[index].listed_unit->FUN_00547ac0_s116(a);
    }
}

// Slot 118 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall FUN_004c5c80(UnitList *unit, int index)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->FUN_004a7da0_s118();
        } else
            unit->units.elements[index].listed_unit->FUN_004a7da0_s118();
    }
}

// Slot 125 of one unit in the list; 0 if there's none at the index
extern "C" int __stdcall FUN_004c5f80(UnitList *unit, int index, int a, CountedObject *b)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->FUN_00630160_s125(a, b);
    return 0;
}

// Slot 126 of one unit in the list; 0 if there's none at the index
extern "C" int __stdcall FUN_004c5fd0(UnitList *unit, int index, int a, int b, int c, int d)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->FUN_00478720(a, b, c, d);
    return 0;
}

// A unit of the kind 0xc00101 that's the holder's own put in its list
extern "C" void __stdcall FUN_004c61d0(UnitList *unit, CountedObject *object)
{
    if (unit && object && (object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
        && static_cast<CActive *>(object)->FUN_0040def0() == unit)
        unit->FUN_004c25a0(object, 0, 0, 0);
}

// Whether slot 78 of any unit in the list says so (a unit of the kind
// 0x20101 only)
extern "C" int __stdcall FUN_004c6380(UnitList *unit)
{
    if (unit && (unit->class_bits() & OBJECT_UNIT_LIST) == OBJECT_UNIT_LIST) {
        for (int i = 0; i < unit->units.count; i++)
            if (unit->units.elements[i].listed_unit->IsWaiting())
                return 1;
        return 0;
    }
    return 0;
}

// Slot 123 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall FUN_004c5e50(UnitList *unit, int index, int a, CountedObject *b, int c)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->FUN_004c62b0_s123(a, b, c);
        } else
            unit->units.elements[index].listed_unit->FUN_004c62b0_s123(a, b, c);
    }
}

// Slot 124 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall FUN_004c5ee0(UnitList *unit, int index, int a, int b, int c, int d, int e)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->FUN_0054b720(a, b, c, d, e);
        } else
            unit->units.elements[index].listed_unit->FUN_0054b720(a, b, c, d, e);
    }
}

// Slot 136 of one unit in the list, or of all of them for -1; but the index
// is tested against the list first, so -1 never gets that far
extern "C" void __stdcall FUN_004c6490(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->FUN_004a7da0_s136();
        } else
            unit->units.elements[index].listed_unit->FUN_004a7da0_s136();
    }
}

// Slot 135 of a unit in the list: for -1 (never, as 0x4c6490), the first
// that has one, asked again; for an index it's asked, and 0 returned
extern "C" CountedObject *__stdcall FUN_004c63f0(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                if (unit->units.elements[i].listed_unit->FUN_0049bd90_s135())
                    return unit->units.elements[i].listed_unit->FUN_0049bd90_s135();
        } else
            unit->units.elements[index].listed_unit->FUN_0049bd90_s135();
    }
    return 0;
}

// A unit of the kind 0xc00101 and of the same player handed to the game
// with the unit with a list (0x4895e0), if the unit takes it (slot 344),
// the holder says slot 295, and the game shows that player
extern "C" void __stdcall FUN_004c6130(UnitList *unit, CountedObject *object)
{
    if (unit && object && (object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        CActive *other = static_cast<CActive *>(object);
        if (other->player_part() == unit->player_part()
            && other->set_leader(unit, 1)
            && unit->FUN_0049bd90_s295()
            && unit->player_part()->FUN_004c8260())
            unit->player_part()->FUN_004c8260()->FUN_004895e0(unit, object);
    }
}

extern "C" void __stdcall FUN_004c5540(UnitList *unit, int a)
{
    unit->FUN_004c54b0(a);
}

// The unit's byte at +0x2e
extern "C" int __stdcall GetHeading(MapObject *unit)
{
    if (unit)
        return *unit->get_heading();
    return 0;
}

// Whether the object is of a kind, by its bits (slot 0)
#define KIND_NATIVE(name, bits)                                             \
    extern "C" int __stdcall name(CountedObject *object)                    \
    {                                                                       \
        if (object && (object->class_bits() & bits) == bits)                \
            return 1;                                                       \
        return 0;                                                           \
    }

KIND_NATIVE(FUN_00537450, OBJECT_SCENERY)
KIND_NATIVE(FUN_00537420, OBJECT_SUPPLY_VEHICLE)
KIND_NATIVE(FUN_005373f0, OBJECT_MINELAYER)
KIND_NATIVE(FUN_005373c0, OBJECT_REPAIR_VEHICLE)
KIND_NATIVE(FUN_00537390, 0x4c00101)
KIND_NATIVE(FUN_00537360, OBJECT_CARRIER)
KIND_NATIVE(FUN_00537330, OBJECT_BUILDER)
KIND_NATIVE(IsBuilding, OBJECT_BUILDING)

// A unit (0xc00101) for which 0x537280 says no
extern "C" int __stdcall FUN_005372b0(CountedObject *object)
{
    if (object && (object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
        && !static_cast<CActive *>(object)->FUN_00537280())
        return 1;
    return 0;
}

// A building's kind (+0xfc), or 0
extern "C" int __stdcall GetBuildingKind(CountedObject *object)
{
    if (object && (object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING)
        return static_cast<Building *>(object)->FUN_005374f0();
    return 0;
}

// The Get natives: a slot's word. Each Max one calls the same slot as its
// plain one.
#define GET_WORD_NATIVE(name, slot, text)                                   \
    extern "C" const char text[];                                           \
    extern "C" int __stdcall name(MapObject *unit)                          \
    {                                                                       \
        if (unit)                                                           \
            return unit->slot();                                            \
        ReportScriptError_V(text, 0);                                       \
        return 0;                                                           \
    }

GET_WORD_NATIVE(GetHP, GetHP, DAT_00749c40)
GET_WORD_NATIVE(GetMaxHP, GetHP, DAT_00749c48)
GET_WORD_NATIVE(GetAmmo, GetAmmo, DAT_00749c64)
GET_WORD_NATIVE(GetMaxAmmo, GetAmmo, DAT_00749c6c)
GET_WORD_NATIVE(GetShield, GetShield, DAT_00749c88)
GET_WORD_NATIVE(GetMaxShield, GetShield, DAT_00749c94)
GET_WORD_NATIVE(GetElectronics, GetElectronics, DAT_00749cb8)
GET_WORD_NATIVE(GetMaxElectronics, GetElectronics, DAT_00749cc8)
GET_WORD_NATIVE(GetTemperature, GetTemperature, DAT_00749cf4)
GET_WORD_NATIVE(GetMaxTemperature, GetTemperature, DAT_00749d04)

// The Regenerate natives: a unit's or building's (0x101) method
#define REGENERATE_NATIVE(name, method, text)                               \
    extern "C" const char text[];                                           \
    extern "C" void __stdcall name(CountedObject *object)                   \
    {                                                                       \
        if (object && (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE) {            \
            static_cast<CActive *>(object)->method();                       \
            return;                                                         \
        }                                                                   \
        ReportScriptError_V(text, object);                                  \
    }

REGENERATE_NATIVE(RegenerateHP, FUN_004152f0, DAT_00749c54)
REGENERATE_NATIVE(RegenerateAmmo, FUN_004153b0, DAT_00749c78)
REGENERATE_NATIVE(RegenerateShield, FUN_00415370, DAT_00749ca4)
REGENERATE_NATIVE(RegenerateElectronics, FUN_00415340, DAT_00749cdc)
REGENERATE_NATIVE(RegenerateTemperature, FUN_00415310, DAT_00749d24)

// Slots 69 to 73 of a unit in the list
extern "C" void __stdcall FUN_004c4f80(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->FUN_004a7da0_s69();
}

extern "C" int __stdcall FUN_004c4fc0(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->FUN_0049bd90_s70();
    return 0;
}

extern "C" int __stdcall FUN_004c5000(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->FUN_0049bd90_s71();
    return 0;
}

extern "C" int __stdcall FUN_004c5040(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->FUN_0049bd90_s72();
    return 0;
}

extern "C" void __stdcall FUN_004c5080(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->FUN_004a7da0_s73();
}

// Slot 81 of the first unit in the list, or 0
extern "C" int __stdcall FUN_004c4970(UnitList *unit)
{
    if (unit && unit->units.count)
        return unit->units.elements[0].listed_unit->FUN_0049bd90_s81();
    return 0;
}

// Slot 75 of the unit, with slot 39's answer
extern "C" CActive *__stdcall FUN_004b7480(MapObject *unit, int a)
{
    if (unit)
        return unit->FUN_00630160_s75(a, unit->FUN_0049bd90());
    return 0;
}

// Slots 120 to 122 of a unit in the list; 0 if there's none at the index
#define LIST_SLOT_NATIVE(name, slot)                                        \
    extern "C" int __stdcall name(UnitList *unit, int index, int a)         \
    {                                                                       \
        if (unit && index < unit->units.count && index >= 0)                        \
            return unit->units.elements[index].listed_unit->slot(a);                \
        return 0;                                                           \
    }

LIST_SLOT_NATIVE(FUN_004c5d90, FUN_005463a0_s120)
LIST_SLOT_NATIVE(FUN_004c5dd0, FUN_005463a0_s121)
LIST_SLOT_NATIVE(FUN_004c5e10, FUN_005463a0_s122)

// The word 0x536ad0 gives for the object's player's part
extern "C" int __stdcall FUN_00537160(CountedObject *object)
{
    if (object && (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE)
        return static_cast<MapObject *>(object)->player_part()->FUN_00536ad0();
    return 0;
}

extern "C" const char DAT_00749d4c[];   // Repaint

// A unit or building painted in a player's colours (its number)
extern "C" void __stdcall Repaint(CountedObject *object, PlayerPart *player)
{
    if (object && player && (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE) {
        static_cast<CActive *>(object)->FUN_0040deb0(player->player_number);
        return;
    }
    ReportScriptError_X(DAT_00749d4c, object, SHOWN_ADDRESS(player));
}

// Natives the game leaves empty: 0 for anything (also slots of the units')
extern "C" int __stdcall FUN_00630160(int a, int b)
{
    return 0;
}

extern "C" int __stdcall FUN_00667c90(int a, int b, int c)
{
    return 0;
}

// Slot 123 of each unit in the list, with the object between two -1s
extern "C" void __stdcall FUN_004c4100(UnitList *unit, CountedObject *object)
{
    if (unit)
        for (int i = 0; i < unit->units.count; i++)
            unit->units.elements[i].listed_unit->FUN_004c62b0_s123(-1, object, -1);
}

// Slots 74, 75 and 68 of a unit in the list, given slot 39 of the list's
// first unit; 0 (or nothing) if there's none at the index
extern "C" CActive *__stdcall FUN_004c50c0(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
    {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        return target->FUN_005463a0_s74(first->FUN_0049bd90());
    }
    return 0;
}

extern "C" CActive *__stdcall FUN_004c5110(UnitList *unit, int index, int a)
{
    if (unit && index < unit->units.count && index >= 0)
    {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        return target->FUN_00630160_s75(a, first->FUN_0049bd90());
    }
    return 0;
}

extern "C" void __stdcall FUN_004c4f30(UnitList *unit, int index, int a, int b, int c)
{
    if (unit && index < unit->units.count && index >= 0)
    {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        target->FUN_004786d0_s68(a, b, c, first->FUN_0049bd90());
    }
}

// A unit that 0x537280 says no to, a building, or a 0x201
extern "C" int __stdcall FUN_00537220(CountedObject *object)
{
    if (object
        && ((object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
                && !static_cast<CActive *>(object)->FUN_00537280()
            || (object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
            || (object->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY))
        return 1;
    return 0;
}

// Slot 128 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall FUN_004c60b0(UnitList *unit, int index, int a)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->FUN_00547ac0_s128(a);
        } else
            unit->units.elements[index].listed_unit->FUN_00547ac0_s128(a);
    }
}

// Slot 119 of one unit in the list, or its sum over all of them (-1)
extern "C" int __stdcall FUN_004c5d00(UnitList *unit, int index)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            int sum = 0;
            for (int i = 0; i < unit->units.count; i++)
                sum += unit->units.elements[i].listed_unit->FUN_0049bd90_s119();
            return sum;
        }
        return unit->units.elements[index].listed_unit->FUN_0049bd90_s119();
    }
    return 0;
}

// Two units of the list swapped, by their indices
extern "C" void __stdcall SwapListUnits(UnitList *unit, int a, int b)
{
    if (unit && a >= 0 && a < unit->units.count && b >= 0 && b < unit->units.count) {
        UnitListEntry *first = &unit->units.elements[a];
        UnitListEntry *second = &unit->units.elements[b];
        UnitListEntry kept(*first);
        *first = *second;
        *second = kept;
    }
}

// --- Lost Souls' own --------------------------------------------------------

extern "C" int __stdcall LS_004b7080(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s124();
    return 0;
}

extern "C" int __stdcall LS_004b7130(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s126();
    return 0;
}

extern "C" int __stdcall LS_004b78c0(MapObject *unit, int a)
{
    if (unit)
        return unit->LS_00478fe0_s139(a);
    return 0;
}

// Slot 70, as slot 69 with a position: the middle of a tile. The last is in
// quarters, rounded up.
extern "C" void __stdcall LS_004b8240(MapObject *unit, int a, int b, int c, int x, int y,
                                      int layer, int quarters)
{
    if (unit) {
        Position position((WORD)(x * 256 + 128), (WORD)(y * 256 + 128),
                          (WORD)(layer << 13));
        unit->LS_00479f80(a, b, c, &position, (quarters >> 2) + (quarters != (quarters & ~3)));
    }
}

// The tile found by the last call of the two below, which slots 155 to 157 give
extern "C" int LSDAT_0078de1c;          // x
extern "C" int LSDAT_0078de18;          // y
extern "C" int LSDAT_0078de14;          // the layer

// The tile of the object slot 80 finds within some quarters of a tile: 1. With
// none, the unit's own tile, and 0.
extern "C" int __stdcall LS_004b8410(MapObject *unit, int a, int quarters)
{
    if (unit) {
        MapObject *found = unit->LS_00479f90_s80(a, quarters >> 2);
        if (found) {
            LSDAT_0078de1c = high_byte(found->position.x);
            LSDAT_0078de18 = high_byte(found->position.y);
            LSDAT_0078de14 = found->position.z >> 13;
            return 1;
        }
        LSDAT_0078de1c = high_byte(unit->position.x);
        LSDAT_0078de18 = high_byte(unit->position.y);
        LSDAT_0078de14 = unit->position.z >> 13;
    }
    return 0;
}

// The same, as far as it sees (slot 40)
extern "C" int __stdcall LS_004b83e0(MapObject *unit, int a)
{
    if (unit)
        return LS_004b8410(unit, a, unit->FUN_0049bd90() * 4);
    return 0;
}

extern "C" int __stdcall LS_004b8490(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s155();
    return 0;
}

extern "C" int __stdcall LS_004b84c0(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s156();
    return 0;
}

extern "C" int __stdcall LS_004b84f0(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s157();
    return 0;
}

// A slot of a unit in the list

extern "C" int __stdcall LS_004c6980(UnitList *unit, int index, int a)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->FUN_005463a0_s129(a);
    return 0;
}

extern "C" int __stdcall LS_004c69c0(UnitList *unit, int index, int a)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->FUN_005463a0_s130(a);
    return 0;
}

extern "C" int __stdcall LS_004c6a00(UnitList *unit, int index, int a)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->LS_00478fe0_s139(a);
    return 0;
}

extern "C" int __stdcall LS_00531d60(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s232();
    return 0;
}

extern "C" int __stdcall LS_00531d90(MapObject *unit)
{
    if (unit)
        return unit->FUN_0049bd90_s233();
    return 0;
}

// Whether its kind has the bits 0x40c00101
extern "C" int __stdcall LS_00537f60(MapObject *unit)
{
    if (unit && (unit->class_bits() & OBJECT_TRANSPORTER) == OBJECT_TRANSPORTER)
        return 1;
    return 0;
}

int MapObject::LS_005380b0(unsigned bits)
{
    return flags & bits;
}

extern "C" int __stdcall LS_00538090(MapObject *unit)
{
    if (unit)
        return unit->LS_005380b0(0x4000000);
    return 0;
}

extern "C" void __stdcall LS_005380c0(MapObject *unit, const char *key)
{
    if (unit)
        unit->LS_006ccd70_s101(key);
}

extern "C" const WCHAR *__stdcall LS_00538120(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s102();
    return 0;
}

// Slots 304 to 320, the kind of object only Lost Souls has

extern "C" void __stdcall LS_00552790(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->LS_00479fe0_s304(a, b, c);
}

extern "C" void __stdcall LS_00552800(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->LS_00479fe0_s305(a, b, c);
}

extern "C" void __stdcall LS_00552870(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->LS_00479fe0_s306(a, b, c);
}

extern "C" int __stdcall LS_005528e0(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s307();
    return 0;
}

extern "C" int __stdcall LS_00552940(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s308();
    return 0;
}

extern "C" int __stdcall LS_005529a0(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s309();
    return 0;
}

extern "C" int __stdcall LS_00552a00(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s310();
    return 0;
}

extern "C" int __stdcall LS_00552a40(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->LS_00479fd0_s311(a, b, c);
    return 0;
}

extern "C" int __stdcall LS_00552bd0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        return unit->LS_00479fd0_s312(a, b, c);
    return 0;
}

extern "C" int __stdcall LS_00552cf0(MapObject *unit, int a, int b, int c, int d)
{
    if (unit)
        return unit->LS_00479fa0_s313(a, b, c, d);
    return 0;
}

extern "C" int __stdcall LS_00553290(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s314();
    return 0;
}

extern "C" int __stdcall LS_005532c0(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s315();
    return 0;
}

extern "C" int __stdcall LS_005532f0(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s316();
    return 0;
}

extern "C" void __stdcall LS_00553320(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->LS_00479fe0_s317(a, b, c);
}

extern "C" void __stdcall LS_00553390(MapObject *unit)
{
    if (unit)
        unit->LS_00479fc0_s318();
}

extern "C" void __stdcall LS_005533d0(MapObject *unit, int a, int b, int c)
{
    if (unit)
        unit->LS_00479fe0_s319(a, b, c);
}

extern "C" void __stdcall LS_00553440(MapObject *unit)
{
    if (unit)
        unit->LS_00479fc0_s320();
}

extern "C" const char LSDAT_00768abc[]; // SetObjectRecyclePercent
extern "C" const char LSDAT_00768ad4[]; // GetObjectRecyclePercent

extern "C" void __stdcall SetObjectRecyclePercent(CountedObject *object, int percent)
{
    if (object && (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE) {
        static_cast<CActive *>(object)->LS_00415d10(percent);
        return;
    }
    ReportScriptError_I(LSDAT_00768abc, object, percent);
}

extern "C" int __stdcall GetObjectRecyclePercent(CountedObject *object)
{
    if (object && (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE)
        return static_cast<CActive *>(object)->LS_00415d20();
    ReportScriptError_V(LSDAT_00768ad4, object);
    return 0;
}

// The script in the index under a name given to a vehicle
extern "C" void __stdcall LS_005912d0(CountedObject *unit, const char *name)
{
    if (unit && (unit->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        const GUID &id = file_id(name, true);
        GUID copy = id;
        if (memcmp(&copy, &g_no_guid, sizeof copy))
            static_cast<ScriptedUnit *>(unit)->FUN_00535fa0(id);
    }
}
