// The natives, the C++ functions the scripts can call, which src/natives_*.cpp
// and others define: what src/scriptregister.cpp registers. Those registered
// WITH_OWNER get what the script belongs to first.
#ifndef E2150_SCRIPTNATIVES_H
#define E2150_SCRIPTNATIVES_H

#include "address.h"

// Windows' SetTimer, which isn't used, keeps another name
#define SetTimer Win32_SetTimer
#include <windows.h>
#undef SetTimer

class Class_0072b6fc;
class Class_00730aec;
class Class_00733594;
class Class_00733b90;
class Class_0073ac24;
class Class_0073d150;

extern "C" void __stdcall AIEnable(Class_00733b90 *, int);
extern "C" void __stdcall AIEnableFeatures(Class_00733b90 *, unsigned, int);
extern "C" void __stdcall AIEnableFeatures2(Class_00733b90 *, unsigned, int);
extern "C" void __stdcall AddBriefing_607(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_608(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_609(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_610(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_611(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_612(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_613(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_614(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_615(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_616(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_617(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_618(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_619(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_620(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_621(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_622(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall AddBriefing_623(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_624(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_625(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_626(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_627(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_628(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_629(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_630(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_631(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_632(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_633(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_634(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_635(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_636(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_637(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_638(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    int, int, int);
extern "C" void __stdcall AddBriefing_639(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_640(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_641(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_642(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_643(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_644(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_645(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_646(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_647(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_648(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_649(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_650(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_651(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_652(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_653(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_654(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall AddBriefing_655(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_656(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_657(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_658(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_659(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_660(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_661(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_662(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall AddBriefing_663(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_664(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_665(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_666(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_667(Class_0073ac24 *, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_668(Class_0073ac24 *, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_669(Class_0073ac24 *, const char *, int, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_670(Class_0073ac24 *, const char *, int, int, int, int, int,
    int);
extern "C" void __stdcall AddBriefing_671(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_672(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_673(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_674(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_675(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_676(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_677(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_678(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_679(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_680(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_681(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_682(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_683(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_684(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_685(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_686(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    int, int);
extern "C" void __stdcall AddBriefing_687(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_688(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_689(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_690(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_691(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_692(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_693(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_694(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    int, int);
extern "C" void __stdcall AddBriefing_695(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_696(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_697(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_698(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    int, int);
extern "C" void __stdcall AddBriefing_699(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_700(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_701(Class_0073ac24 *, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_702(Class_0073ac24 *, const char *, int, int, int, int, int);
extern "C" void __stdcall AddBriefing_703(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_704(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_705(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_706(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_707(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_708(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_709(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_710(Class_0073ac24 *, const char *, const WCHAR *, int, int,
    int);
extern "C" void __stdcall AddBriefing_711(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_712(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_713(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_714(Class_0073ac24 *, const char *, int, const WCHAR *, int,
    int);
extern "C" void __stdcall AddBriefing_715(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_716(Class_0073ac24 *, const char *, int, int, const WCHAR *,
    int);
extern "C" void __stdcall AddBriefing_717(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_718(Class_0073ac24 *, const char *, int, int, int, int);
extern "C" void __stdcall AddBriefing_719(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_720(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_721(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_722(Class_0073ac24 *, const char *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_723(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_724(Class_0073ac24 *, const char *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_725(Class_0073ac24 *, const char *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_726(Class_0073ac24 *, const char *, int, int, int);
extern "C" void __stdcall AddBriefing_727(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_728(Class_0073ac24 *, const char *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_729(Class_0073ac24 *, const char *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_730(Class_0073ac24 *, const char *, int, int);
extern "C" void __stdcall AddBriefing_731(Class_0073ac24 *, const char *, const WCHAR *);
extern "C" void __stdcall AddBriefing_732(Class_0073ac24 *, const char *, int);
extern "C" void __stdcall AddBriefing_733(Class_0073ac24 *, const char *);
extern "C" void __stdcall AddMoney(Class_00733b90 *, int);
extern "C" void __stdcall AddResearch(Class_00733b90 *, const char *);
extern "C" void __stdcall AddUnitToSpecialTab(Class_00733b90 *, Class_0073d150 *, int, int);
extern "C" void __stdcall Attack_421(Class_00733b90 *, Class_0073d150 *);
extern "C" void __stdcall Attack_422(Class_00733b90 *, int, int, int);
extern "C" void __stdcall BeginQuickRecord(Class_0073d150 *);
extern "C" void __stdcall BeginRecord(Class_0073d150 *);
extern "C" void __stdcall BuildingAutodestruction(Class_0073d150 *);
extern "C" void __stdcall BuildingCreateMeteorRain(Class_0073d150 *, int, int, int);
extern "C" void __stdcall BuildingCreateRain(Class_0073d150 *, int, int, int);
extern "C" void __stdcall BuildingCreateRainStorm(Class_0073d150 *, int, int, int);
extern "C" void __stdcall BuildingCreateSnow(Class_0073d150 *, int, int, int);
extern "C" void __stdcall BuildingCreateWind(Class_0073d150 *, int, int, int);
extern "C" void __stdcall BuildingRemoveCloud(Class_0073d150 *, int, int, int);
extern "C" void __stdcall BuildingSuperAttack(Class_0073d150 *, int, int, int);
extern "C" void __stdcall BuildingTurnOnOff(Class_0073d150 *, int);
extern "C" void __stdcall CallCamera(Class_0073ac24 *);
extern "C" void __stdcall ChangePlayer(Class_0072b6fc *, Class_00733b90 *);
extern "C" void __stdcall ChooseEnemy(Class_00733b90 *, Class_00733b90 *);
extern "C" void __stdcall CommandAttack(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandAttackOnPoint(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandConvert(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandEnter(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandEscort(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandFlyForSupply(Class_0073d150 *);
extern "C" void __stdcall CommandGetSingleContainer(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandHoldPosition(Class_0073d150 *);
extern "C" void __stdcall CommandLand(Class_0073d150 *);
extern "C" void __stdcall CommandMove(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandMoveToSupplyCenterForLoading(Class_0073d150 *);
extern "C" void __stdcall CommandPatrol(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandRepaint(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandRepair(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandSendSupplyRequest(Class_0073d150 *);
extern "C" void __stdcall CommandSetContainerDestination(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandSetContainerSource(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandSetHarvestPoint(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandSetTransporterSupplyCenter(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandStop(Class_0073d150 *);
extern "C" void __stdcall CommandTransporterDropUnit(Class_0073d150 *);
extern "C" void __stdcall CommandTransporterDropUnitToPoint(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandTransporterGetUnit(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandTransporterPutUnit(Class_0073d150 *);
extern "C" void __stdcall CommandTransporterPutUnitToPoint(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandTransporterSetAutoGetUnit(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandTransporterSetAutoPutUnit(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUpgrade(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserArea0(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea1(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea2(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea3(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea4(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea5(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea6(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea7(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea8(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea9(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine0(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine1(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine2(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine3(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine4(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine5(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine6(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine7(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine8(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine9(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine0(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine1(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine2(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine3(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine4(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine5(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine6(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine7(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine8(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine9(Class_0073d150 *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserNoParam0(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam1(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam2(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam3(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam4(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam5(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam6(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam7(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam8(Class_0073d150 *);
extern "C" void __stdcall CommandUserNoParam9(Class_0073d150 *);
extern "C" void __stdcall CommandUserObject0(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject1(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject2(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject3(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject4(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject5(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject6(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject7(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject8(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserObject9(Class_0073d150 *, Class_0073d150 *);
extern "C" void __stdcall CommandUserPoint0(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint1(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint2(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint3(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint4(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint5(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint6(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint7(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint8(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CommandUserPoint9(Class_0073d150 *, int, int, int);
extern "C" void __stdcall CreateArtefact(Class_0073ac24 *, const char *, int, int, int, int, int);
extern "C" void __stdcall CreateArtefact2(Class_0073ac24 *, const char *, int, int, int, int, int,
    int);
extern "C" void __stdcall CreateDefaultUnit(Class_00733b90 *, int, int, int);
extern "C" void __stdcall DamageArea(Class_0073ac24 *, unsigned, int, int, int, int, int);
extern "C" void __stdcall Defeat(Class_00733b90 *);
extern "C" int __stdcall Distance(int, int, int, int);
extern "C" int __stdcall DistanceTo(Class_00730aec *, int, int);
extern "C" void __stdcall EnableBuilding(Class_00733b90 *, const char *, int);
extern "C" void __stdcall EnableBuildingSounds(Class_0073ac24 *, int);
extern "C" void __stdcall EnableCommand(Class_00733b90 *, int, int);
extern "C" void __stdcall EnableEndMissionButton_872(Class_0073ac24 *, int, int);
extern "C" void __stdcall EnableEndMissionButton_873(Class_0073ac24 *, int);
extern "C" void __stdcall EnableGoal(Class_0073ac24 *, int, int);
extern "C" void __stdcall EnableMilitaryUnitsLimit(Class_00733b90 *, int);
extern "C" void __stdcall EnableMissionGoalsButton(Class_0073ac24 *, int);
extern "C" void __stdcall EnableResearch(Class_00733b90 *, const char *, int);
extern "C" void __stdcall EnableSendingToBase(Class_00733b90 *, int);
extern "C" void __stdcall EnableUnitSounds(Class_0073ac24 *, int);
extern "C" void __stdcall EndMission(Class_0073ac24 *, int);
extern "C" void __stdcall EndQuickRecord(Class_0073d150 *);
extern "C" void __stdcall EndRecord(Class_0073d150 *);
extern "C" void __stdcall ExecuteRecord(Class_0073d150 *);
extern "C" void __stdcall FUN_0044a5c0(Class_00730aec *);
extern "C" void __stdcall FUN_0044a5f0(Class_00730aec *);
extern "C" int __stdcall FUN_0044a620(Class_00730aec *);
extern "C" void __stdcall FUN_0044a680(Class_00730aec *, int, int, int, int, int);
extern "C" void __stdcall FUN_0044a860(Class_00730aec *, int);
extern "C" int __stdcall FUN_0044a8b0(Class_00730aec *);
extern "C" int __stdcall FUN_0044a8e0(Class_00730aec *);
extern "C" int __stdcall FUN_0044a930(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_0044aa00(Class_00730aec *);
extern "C" int __stdcall FUN_0044aec0(Class_00730aec *);
extern "C" int __stdcall FUN_0044aef0(Class_00730aec *);
extern "C" int __stdcall FUN_0044af20(Class_00730aec *, int, int, int, int, int, int);
extern "C" int __stdcall FUN_0044b870(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_0044ba80(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_0044bbb0(Class_00730aec *);
extern "C" int __stdcall FUN_0044bbf0(Class_00730aec *);
extern "C" int __stdcall FUN_0044bcf0(Class_00730aec *);
extern "C" int __stdcall FUN_0044bdf0(Class_00730aec *);
extern "C" int __stdcall FUN_0044bea0(Class_00730aec *);
extern "C" int __stdcall FUN_0044bf40(Class_00730aec *);
extern "C" void __stdcall FUN_0045b6a0(Class_00730aec *);
extern "C" void __stdcall FUN_0045b6d0(Class_00730aec *);
extern "C" void __stdcall FUN_0045b700(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_0045b770(Class_00730aec *);
extern "C" int __stdcall FUN_0045b7d0(Class_00730aec *);
extern "C" int __stdcall FUN_0045b830(Class_00730aec *);
extern "C" int __stdcall FUN_0045b860(Class_00730aec *, Class_0073d150 *);
extern "C" Class_0073d150 *__stdcall FUN_0045b8e0(Class_00730aec *);
extern "C" int __stdcall FUN_0045b960(Class_00730aec *);
extern "C" int __stdcall FUN_0045b9a0(Class_00730aec *);
extern "C" int __stdcall FUN_0045b9e0(Class_00730aec *);
extern "C" int __stdcall FUN_0045ba20(Class_00730aec *, Class_0073d150 *);
extern "C" Class_0073d150 *__stdcall FUN_0045baa0(Class_00730aec *);
extern "C" int __stdcall FUN_0045bb20(Class_00730aec *);
extern "C" int __stdcall FUN_0045bb60(Class_00730aec *);
extern "C" int __stdcall FUN_0045bba0(Class_00730aec *);
extern "C" int __stdcall FUN_0045bbe0(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_0045bd30(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_0045bd90(Class_00730aec *, int, int, int);
extern "C" Class_0073d150 *__stdcall FUN_0045bdf0(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_0045be30(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_0045be70(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_0045beb0(Class_00730aec *);
extern "C" void __stdcall FUN_0049b460(Class_00730aec *);
extern "C" void __stdcall FUN_0049b490(Class_00730aec *);
extern "C" int __stdcall FUN_0049b4c0(Class_00730aec *);
extern "C" int __stdcall FUN_0049b510(Class_00730aec *);
extern "C" int __stdcall FUN_0049b570(Class_00730aec *, Class_0073d150 *);
extern "C" Class_0073d150 *__stdcall FUN_0049b640(Class_00730aec *);
extern "C" void __stdcall FUN_0049b6c0(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_0049b730(Class_00730aec *);
extern "C" int __stdcall FUN_0049b760(Class_00730aec *);
extern "C" int __stdcall FUN_0049b7a0(Class_00730aec *);
extern "C" int __stdcall FUN_0049b7e0(Class_00730aec *);
extern "C" int __stdcall FUN_0049b820(Class_00730aec *);
extern "C" int __stdcall FUN_0049b860(Class_00730aec *);
extern "C" int __stdcall FUN_0049b890(Class_00730aec *);
extern "C" int __stdcall FUN_0049b920(Class_00730aec *);
extern "C" int __stdcall FUN_0049b950(Class_00730aec *);
extern "C" int __stdcall FUN_0049b980(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_0049b9b0(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_0049b9f0(Class_00730aec *);
extern "C" void __stdcall FUN_004b5970(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b59e0(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b5a50(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b5ac0(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b5b30(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b5ba0(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b5c10(Class_00730aec *, int, int, int, int);
extern "C" void __stdcall FUN_004b5e50(Class_00730aec *, int);
extern "C" void __stdcall FUN_004b5e90(Class_00730aec *);
extern "C" int __stdcall FUN_004b5ef0(Class_00730aec *);
extern "C" int __stdcall FUN_004b5f30(Class_00730aec *);
extern "C" int __stdcall FUN_004b5f50(Class_00730aec *);
extern "C" int __stdcall FUN_004b6040(Class_00730aec *);
extern "C" int __stdcall FUN_004b6080(Class_00730aec *);
extern "C" int __stdcall FUN_004b60b0(Class_00730aec *);
extern "C" int __stdcall FUN_004b60e0(Class_00730aec *);
extern "C" void __stdcall FUN_004b6110(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b6150(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b62c0(Class_00730aec *);
extern "C" int __stdcall FUN_004b6320(Class_00730aec *);
extern "C" int __stdcall FUN_004b63b0(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b6400(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b6450(Class_00730aec *, int);
extern "C" void __stdcall FUN_004b64a0(Class_00730aec *, int, Class_0073d150 *, int);
extern "C" void __stdcall FUN_004b6590(Class_00730aec *, int, int, int, int, int);
extern "C" int __stdcall FUN_004b66b0(Class_00730aec *, int, Class_0073d150 *);
extern "C" int __stdcall FUN_004b6710(Class_00730aec *, int, int, int, int);
extern "C" void __stdcall FUN_004b6790(Class_00730aec *, int, int);
extern "C" void __stdcall FUN_004b6850(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b6900(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b69c0(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b6a80(Class_00730aec *);
extern "C" int __stdcall FUN_004b6b10(Class_00730aec *);
extern "C" int __stdcall FUN_004b6ba0(Class_00730aec *);
extern "C" int __stdcall FUN_004b6c30(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_004b6cc0(Class_00730aec *);
extern "C" void __stdcall FUN_004b6cf0(Class_00730aec *);
extern "C" void __stdcall FUN_004b6d60(Class_00730aec *, Class_0073d150 *);
extern "C" void __stdcall FUN_004b6dd0(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b6e10(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_004b6fd0(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_004b7190(Class_00730aec *, int, Class_0073d150 *);
extern "C" int __stdcall FUN_004b71f0(Class_00730aec *, int, int, int, int);
extern "C" int __stdcall FUN_004b72a0(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b72e0(Class_00730aec *);
extern "C" Class_0072b6fc *__stdcall FUN_004b7330(Class_00730aec *, int, int, int, int);
extern "C" void __stdcall FUN_004b7370(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004b73b0(Class_00730aec *);
extern "C" int __stdcall FUN_004b73d0(Class_00730aec *);
extern "C" int __stdcall FUN_004b73f0(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_004b7410(Class_00730aec *);
extern "C" void __stdcall FUN_004b7430(Class_00730aec *);
extern "C" Class_0072b6fc *__stdcall FUN_004b7450(Class_00730aec *);
extern "C" Class_0072b6fc *__stdcall FUN_004b7480(Class_00730aec *, int);
extern "C" Class_0073d150 *__stdcall FUN_004b74b0(Class_00730aec *, int);
extern "C" void __stdcall FUN_004b74e0(Class_00730aec *, int);
extern "C" int __stdcall FUN_004b7660(Class_00730aec *);
extern "C" int __stdcall FUN_004b7690(Class_00730aec *);
extern "C" int __stdcall FUN_004b7760(Class_00730aec *);
extern "C" int __stdcall FUN_004b7790(Class_00730aec *);
extern "C" int __stdcall FUN_004b77c0(Class_00730aec *);
extern "C" int __stdcall FUN_004b77f0(Class_00730aec *);
extern "C" int __stdcall FUN_004b7920(Class_00730aec *);
extern "C" int __stdcall FUN_004b7950(Class_00730aec *);
extern "C" int __stdcall FUN_004b7980(Class_00730aec *);
extern "C" int __stdcall FUN_004b7a80(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_004c40e0(Class_00733594 *, int);
extern "C" void __stdcall FUN_004c4100(Class_00733594 *, Class_0073d150 *);
extern "C" void __stdcall FUN_004c4950(Class_00730aec *, int);
extern "C" int __stdcall FUN_004c4970(Class_00733594 *);
extern "C" int __stdcall FUN_004c49a0(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_004c4a20(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_004c4aa0(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_004c4b20(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_004c4b80(Class_00730aec *);
extern "C" int __stdcall FUN_004c4be0(Class_00730aec *);
extern "C" int __stdcall FUN_004c4c40(Class_00730aec *);
extern "C" int __stdcall FUN_004c4ca0(Class_00730aec *);
extern "C" int __stdcall FUN_004c4d00(Class_00733594 *, int, int);
extern "C" Class_0072b6fc *__stdcall FUN_004c4ed0(Class_00733594 *, int, int, int, int, int);
extern "C" void __stdcall FUN_004c4f30(Class_00733594 *, int, int, int, int);
extern "C" void __stdcall FUN_004c4f80(Class_00733594 *, int);
extern "C" int __stdcall FUN_004c4fc0(Class_00733594 *, int);
extern "C" int __stdcall FUN_004c5000(Class_00733594 *, int);
extern "C" int __stdcall FUN_004c5040(Class_00733594 *, int);
extern "C" void __stdcall FUN_004c5080(Class_00733594 *, int);
extern "C" Class_0072b6fc *__stdcall FUN_004c50c0(Class_00733594 *, int);
extern "C" Class_0072b6fc *__stdcall FUN_004c5110(Class_00733594 *, int, int);
extern "C" void __stdcall FUN_004c5540(Class_00733594 *, int);
extern "C" void __stdcall FUN_004c5bc0(Class_00733594 *);
extern "C" void __stdcall FUN_004c5bf0(Class_00733594 *, int, int);
extern "C" void __stdcall FUN_004c5c80(Class_00733594 *, int);
extern "C" int __stdcall FUN_004c5d00(Class_00733594 *, int);
extern "C" int __stdcall FUN_004c5d90(Class_00733594 *, int, int);
extern "C" int __stdcall FUN_004c5dd0(Class_00733594 *, int, int);
extern "C" int __stdcall FUN_004c5e10(Class_00733594 *, int, int);
extern "C" void __stdcall FUN_004c5e50(Class_00733594 *, int, int, Class_0073d150 *, int);
extern "C" void __stdcall FUN_004c5ee0(Class_00733594 *, int, int, int, int, int, int);
extern "C" int __stdcall FUN_004c5f80(Class_00733594 *, int, int, Class_0073d150 *);
extern "C" int __stdcall FUN_004c5fd0(Class_00733594 *, int, int, int, int, int);
extern "C" void __stdcall FUN_004c6020(Class_00733594 *, int, int, int);
extern "C" void __stdcall FUN_004c60b0(Class_00733594 *, int, int);
extern "C" void __stdcall FUN_004c6130(Class_00733594 *, Class_0073d150 *);
extern "C" void __stdcall FUN_004c61d0(Class_00733594 *, Class_0073d150 *);
extern "C" void __stdcall FUN_004c6220(Class_00733594 *, int, int, int);
extern "C" void __stdcall FUN_004c62b0(Class_00733594 *, int, int);
extern "C" int __stdcall FUN_004c6380(Class_00733594 *);
extern "C" Class_0073d150 *__stdcall FUN_004c63f0(Class_00733594 *, int);
extern "C" void __stdcall FUN_004c6490(Class_00733594 *, int);
extern "C" int __stdcall FUN_004c6500(Class_00733594 *, int, int, int, int, int);
extern "C" int __stdcall FUN_004c6550(Class_00733594 *, int, int, Class_0073d150 *);
extern "C" void __stdcall FUN_004c67e0(Class_00733594 *, int, int, int);
extern "C" int __stdcall FUN_004c6830(Class_00733594 *, int);
extern "C" int __stdcall FUN_004c6870(Class_00733594 *, int);
extern "C" void __stdcall FUN_004c68b0(Class_00733594 *, int);
extern "C" void __stdcall FUN_004c6920(Class_00733594 *, unsigned, int);
extern "C" int __stdcall FUN_004c6ae0(Class_00733594 *);
extern "C" void __stdcall FUN_00530ca0(Class_00730aec *, Class_0073d150 *);
extern "C" void __stdcall FUN_00530ce0(Class_00730aec *, Class_0073d150 *);
extern "C" void __stdcall FUN_00530d20(Class_00730aec *, Class_0073d150 *, int);
extern "C" void __stdcall FUN_00530d60(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_00530da0(Class_00730aec *);
extern "C" int __stdcall FUN_00530e00(Class_00730aec *);
extern "C" int __stdcall FUN_00530e60(Class_00730aec *);
extern "C" int __stdcall FUN_00530ec0(Class_00730aec *);
extern "C" int __stdcall FUN_00530f20(Class_00730aec *);
extern "C" int __stdcall FUN_00530f50(Class_00730aec *);
extern "C" int __stdcall FUN_00530f80(Class_00730aec *);
extern "C" int __stdcall FUN_00530fb0(Class_00730aec *);
extern "C" int __stdcall FUN_00531040(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_00531140(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_00531260(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_00531310(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_005313f0(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_00531470(Class_00730aec *, Class_0073d150 *, int, int, int);
extern "C" int __stdcall FUN_00531500(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_00531650(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_00531680(Class_00730aec *, Class_0073d150 *);
extern "C" int __stdcall FUN_005316b0(Class_00730aec *, int);
extern "C" void __stdcall FUN_00531730(Class_00730aec *, int);
extern "C" void __stdcall FUN_00531780(Class_00730aec *, int);
extern "C" void __stdcall FUN_005317d0(Class_00730aec *, int);
extern "C" void __stdcall FUN_005342d0(Class_00730aec *);
extern "C" int __stdcall FUN_00534300(Class_00730aec *);
extern "C" int __stdcall FUN_00534350(Class_00730aec *);
extern "C" int __stdcall FUN_00534380(Class_00730aec *);
extern "C" int __stdcall FUN_005343b0(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_00534420(Class_00730aec *, int, int, int, int, int, int);
extern "C" int __stdcall FUN_005344e0(Class_00730aec *, int, int, int, int, int, int);
extern "C" int __stdcall FUN_005345a0(Class_00730aec *, int, int, int, int, int, int);
extern "C" int __stdcall FUN_00534660(Class_00730aec *, int, int, int, int, int, int);
extern "C" int __stdcall FUN_00534af0(Class_00730aec *, int, int, int);
extern "C" void __stdcall FUN_00534e30(Class_00730aec *);
extern "C" int __stdcall FUN_00534e90(Class_00730aec *);
extern "C" int __stdcall FUN_00534ec0(Class_00730aec *);
extern "C" int __stdcall FUN_00534f20(Class_00730aec *);
extern "C" int __stdcall FUN_00534f90(Class_00730aec *);
extern "C" int __stdcall FUN_00535000(Class_00730aec *);
extern "C" int __stdcall FUN_00535090(Class_00730aec *);
extern "C" int __stdcall FUN_005350d0(Class_00730aec *);
extern "C" int __stdcall FUN_00535100(Class_00730aec *);
extern "C" int __stdcall FUN_00535130(Class_00730aec *);
extern "C" int __stdcall FUN_00535160(Class_00730aec *);
extern "C" int __stdcall FUN_00536720(Class_00730aec *);
extern "C" int __stdcall FUN_00536750(Class_00730aec *);
extern "C" int __stdcall FUN_00536770(Class_00730aec *);
extern "C" int __stdcall FUN_005367b0(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_00536870(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_00536920(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_005369b0(Class_00730aec *, int, int, int);
extern "C" int __stdcall FUN_00537160(Class_0073d150 *);
extern "C" int __stdcall FUN_00537220(Class_0073d150 *);
extern "C" int __stdcall FUN_005372b0(Class_0073d150 *);
extern "C" int __stdcall FUN_005372f0(Class_0072b6fc *);
extern "C" int __stdcall FUN_00537330(Class_0073d150 *);
extern "C" int __stdcall FUN_00537360(Class_0073d150 *);
extern "C" int __stdcall FUN_00537390(Class_0073d150 *);
extern "C" int __stdcall FUN_005373c0(Class_0073d150 *);
extern "C" int __stdcall FUN_005373f0(Class_0073d150 *);
extern "C" int __stdcall FUN_00537420(Class_0073d150 *);
extern "C" int __stdcall FUN_00537450(Class_0073d150 *);
extern "C" int __stdcall FUN_00537480(Class_0072b6fc *);
extern "C" void __stdcall FUN_00537500(Class_00730aec *);
extern "C" void __stdcall FUN_00547ac0(int);
extern "C" void __stdcall FUN_0054e710(Class_00730aec *);
extern "C" void __stdcall FUN_0054e740(Class_00730aec *);
extern "C" int __stdcall FUN_0054e770(Class_00730aec *);
extern "C" int __stdcall FUN_0054e7c0(Class_00730aec *);
extern "C" int __stdcall FUN_0054e820(Class_00730aec *);
extern "C" int __stdcall FUN_0054e880(Class_00730aec *, Class_0073d150 *);
extern "C" Class_0073d150 *__stdcall FUN_0054e8c0(Class_00730aec *);
extern "C" int __stdcall FUN_0054e8e0(Class_00730aec *);
extern "C" int __stdcall FUN_0054e940(Class_00730aec *);
extern "C" int __stdcall FUN_0054e970(Class_00730aec *);
extern "C" int __stdcall FUN_0054e9a0(Class_00730aec *);
extern "C" int __stdcall FUN_0054ea10(Class_00730aec *);
extern "C" int __stdcall FUN_0054ea40(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_0054ea70(Class_00730aec *);
extern "C" int __stdcall FUN_0054eac0(Class_00730aec *);
extern "C" int __stdcall FUN_0054ebc0(Class_00730aec *);
extern "C" int __stdcall FUN_0054ec20(Class_00730aec *);
extern "C" int __stdcall FUN_0054ed50(Class_00730aec *);
extern "C" int __stdcall FUN_0054eeb0(Class_00730aec *);
extern "C" int __stdcall FUN_0054eee0(Class_00730aec *);
extern "C" int __stdcall FUN_0054ef10(Class_00730aec *);
extern "C" void __stdcall FUN_0054ef50(Class_00730aec *);
extern "C" Class_0073d150 *__stdcall FUN_0054f040(Class_00730aec *);
extern "C" unsigned __stdcall FUN_005715c0();
extern "C" void __stdcall FUN_005718c0(int, const char *, const char *, const char *, int, int, int,
    int, int, int, int, int, int, int);
extern "C" void __stdcall FUN_00571a50(int, const char *, const char *, const char *, int, int, int,
    int, int, int, int, int, int);
extern "C" void __stdcall FUN_00571aa0(int, const char *, const char *, const char *, int, int, int,
    int, int, int, int, int);
extern "C" void __stdcall FUN_00571ae0(int, const char *, const char *, const char *, int, int, int,
    int, int, int, int);
extern "C" void __stdcall FUN_00571b20(int, const char *, const char *, const char *, int, int, int,
    int, int, int);
extern "C" void __stdcall FUN_00571b60(int, int);
extern "C" void __stdcall FUN_00571bb0(int, int);
extern "C" void __stdcall FUN_00571c00(unsigned, unsigned, int);
extern "C" void __stdcall FUN_00571c70(unsigned, int);
extern "C" void __stdcall FUN_00571cd0(unsigned, unsigned, int);
extern "C" void __stdcall FUN_00571d40(unsigned, int);
extern "C" int __stdcall FUN_00571da0(unsigned);
extern "C" int __stdcall FUN_00571de0(unsigned);
extern "C" int __stdcall FUN_00571e20(unsigned, unsigned);
extern "C" int __stdcall FUN_00571e70(unsigned, unsigned);
extern "C" int __stdcall FUN_00571ec0(int, int);
extern "C" void __stdcall FUN_00571f00(int, int);
extern "C" int __stdcall FUN_00571f20(int);
extern "C" int __stdcall FUN_00571f40(int);
extern "C" int __stdcall FUN_00571f60();
extern "C" void __stdcall FUN_00572240(int, int);
extern "C" void __stdcall FUN_00572280(int, int, int);
extern "C" void __stdcall FUN_00572340(int, int);
extern "C" void __stdcall FUN_005723a0(int, int, int, const char *);
extern "C" void __stdcall FUN_005723f0(const char *);
extern "C" void __stdcall FUN_00572470(const char *);
extern "C" void __stdcall FUN_005724d0(const char *);
extern "C" void __stdcall FUN_00572540(int);
extern "C" void __stdcall FUN_00572550(int);
extern "C" void __stdcall FUN_00572560();
extern "C" void __stdcall FUN_00572570();
extern "C" void __stdcall FUN_00572580(int);
extern "C" void __stdcall FUN_005725a0(int);
extern "C" void __stdcall FUN_005725c0(int, int, int, int, int, int, int);
extern "C" void __stdcall FUN_005726a0(int, int, int, int, int, int, int, int);
extern "C" void __stdcall FUN_005727c0(int, int, int, int, int, int, int, int, int);
extern "C" void __stdcall FUN_005728a0(int, int, int, int, int, int, int, int, int, int);
extern "C" int __stdcall FUN_005729d0();
extern "C" int __stdcall FUN_00572a00();
extern "C" void __stdcall FUN_00572a10(int);
extern "C" void __stdcall FUN_00572a30(int);
extern "C" int __stdcall FUN_00572a50();
extern "C" int __stdcall FUN_00572a60();
extern "C" void __stdcall FUN_00572a90(int, unsigned);
extern "C" int __stdcall FUN_00572ae0(int);
extern "C" void __stdcall FUN_00572b10(int, int, int, int, int);
extern "C" void __stdcall FUN_005884b0(Class_00733b90 *, int, int, int, int, int, int);
extern "C" void __stdcall FUN_00588510(Class_00733b90 *, int, int, int, int, int, int, int, int);
extern "C" Class_0073d150 *__stdcall FUN_005885f0(Class_00733b90 *, int, int, int, const char *,
    const char *, const char *, const char *, const char *, const char *);
extern "C" Class_0073d150 *__stdcall FUN_00588630(Class_00733b90 *, int, int, int, const char *,
    const char *, const char *, const char *, const char *, const char *, int);
extern "C" Class_0073d150 *__stdcall FUN_00588740(Class_00733b90 *, int, int, int, const char *,
    const char *, const char *, const char *, const char *, const char *);
extern "C" void __stdcall FUN_0058d2b0(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d2e0(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d310(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d340(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d380(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d3c0(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d400(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d440(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d480(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058d690(Class_00733b90 *, Class_0073d150 *);
extern "C" void __stdcall FUN_0058d8f0(Class_00733b90 *);
extern "C" void __stdcall FUN_0058d980(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058dad0(Class_00733b90 *);
extern "C" void __stdcall FUN_0058db20(Class_00733b90 *, int);
extern "C" void __stdcall FUN_0058db40(Class_00733b90 *, Class_00733b90 *);
extern "C" void __stdcall FUN_0058dfc0(Class_00733b90 *, int);
extern "C" int __stdcall FUN_0058dff0(Class_00733b90 *);
extern "C" int __stdcall FUN_0058e180(Class_00733b90 *);
extern "C" Class_00733b90 *__stdcall FUN_0058e1b0(Class_00733b90 *);
extern "C" void __stdcall FUN_0058e230(Class_00733b90 *, int);
extern "C" int __stdcall FUN_0058e250(Class_00733b90 *);
extern "C" void __stdcall FUN_0058e280(Class_00733b90 *, int);
extern "C" int __stdcall FUN_0058e2a0(Class_00733b90 *);
extern "C" void __stdcall FUN_00590740(int, int);
extern "C" void __stdcall FUN_005912e0(int);
extern "C" void __stdcall FUN_005912f0(int);
extern "C" void __stdcall FUN_00591310(int);
extern "C" void __stdcall FUN_005b55a0(Class_0073d150 *, int);
extern "C" int __stdcall FUN_00630160(int, int);
extern "C" int __stdcall FUN_00667c90(int, int, int);
extern "C" int __stdcall GetAmmo(Class_00730aec *);
extern "C" int __stdcall GetAmmo_111(Class_00730aec *);
extern "C" int __stdcall GetBottom(Class_0073ac24 *);
extern "C" int __stdcall GetBuildingKind(Class_0073d150 *);
extern "C" int __stdcall GetBuildingTypeRecyclePercent(Class_00733b90 *, int);
extern "C" int __stdcall GetDefaultUnitsRecyclePercent(Class_00733b90 *);
extern "C" int __stdcall GetElectronics(Class_00730aec *);
extern "C" int __stdcall GetGoalState(Class_0073ac24 *, int);
extern "C" int __stdcall GetHP(Class_00730aec *);
extern "C" int __stdcall GetHP_55(Class_00730aec *);
extern "C" int __stdcall GetHeading(Class_00730aec *);
extern "C" int __stdcall GetHighestPlayerNumber();
extern "C" int __stdcall GetIFF(Class_00733b90 *);
extern "C" int __stdcall GetLeft(Class_0073ac24 *);
extern "C" int __stdcall GetListSize(Class_00733594 *);
extern "C" Class_00730aec *__stdcall GetListUnit(Class_00733594 *, int);
extern "C" int __stdcall GetMaxAmmo(Class_00730aec *);
extern "C" int __stdcall GetMaxElectronics(Class_00730aec *);
extern "C" int __stdcall GetMaxHP(Class_00730aec *);
extern "C" int __stdcall GetMaxHP_54(Class_00730aec *);
extern "C" int __stdcall GetMaxShield(Class_00730aec *);
extern "C" int __stdcall GetMaxTemperature(Class_00730aec *);
extern "C" int __stdcall GetMilitaryUnitsLimit(Class_00733b90 *);
extern "C" int __stdcall GetMissionTime(Class_0073ac24 *);
extern "C" int __stdcall GetMoney(Class_00733b90 *);
extern "C" int __stdcall GetMoneyCollectedByNow(Class_00733b90 *);
extern "C" int __stdcall GetMoneySentToBase(Class_00733b90 *);
extern "C" int __stdcall GetMoneySentToOrbit_1003(Class_00733b90 *);
extern "C" int __stdcall GetMoneySentToOrbit_440(Class_00733b90 *);
extern "C" const WCHAR *__stdcall GetName(Class_00733b90 *);
extern "C" int __stdcall GetNumber(Class_00733b90 *);
extern "C" int __stdcall GetNumberOfBuildings_456(Class_00733b90 *, int, int, int);
extern "C" int __stdcall GetNumberOfBuildings_457(Class_00733b90 *, int);
extern "C" int __stdcall GetNumberOfBuildings_458(Class_00733b90 *);
extern "C" int __stdcall GetNumberOfUnits_459(Class_00733b90 *, int, int, int);
extern "C" int __stdcall GetNumberOfUnits_460(Class_00733b90 *, int);
extern "C" int __stdcall GetNumberOfUnits_461(Class_00733b90 *);
extern "C" int __stdcall GetObjectRecyclePercent(Class_0073d150 *);
extern "C" Class_00733b90 *__stdcall GetPlayer(Class_0073ac24 *, int);
extern "C" int __stdcall GetPointX(Class_0073ac24 *, unsigned);
extern "C" int __stdcall GetPointY(Class_0073ac24 *, unsigned);
extern "C" unsigned __stdcall GetPointZ(Class_0073ac24 *, unsigned);
extern "C" int __stdcall GetPositionX_303(Class_00733594 *);
extern "C" int __stdcall GetPositionX_4(Class_0072b6fc *);
extern "C" int __stdcall GetPositionX_53(Class_00730aec *);
extern "C" int __stdcall GetPositionY_3(Class_0072b6fc *);
extern "C" int __stdcall GetPositionY_302(Class_00733594 *);
extern "C" int __stdcall GetPositionY_52(Class_00730aec *);
extern "C" int __stdcall GetPositionZ_2(Class_0072b6fc *);
extern "C" int __stdcall GetPositionZ_301(Class_00733594 *);
extern "C" int __stdcall GetPositionZ_51(Class_00730aec *);
extern "C" int __stdcall GetRace(Class_00733b90 *);
extern "C" int __stdcall GetRight(Class_0073ac24 *);
extern "C" int __stdcall GetScriptData(Class_00733b90 *, int);
extern "C" Class_0073d150 *__stdcall GetScriptUnit_467(Class_00733b90 *, int);
extern "C" void __stdcall GetScriptUnit_468(Class_00733b90 *, int, Class_0073d150 *);
extern "C" int __stdcall GetShield(Class_00730aec *);
extern "C" int __stdcall GetSideColor(Class_00733b90 *);
extern "C" int __stdcall GetStartingPointX(Class_00733b90 *);
extern "C" int __stdcall GetStartingPointY(Class_00733b90 *);
extern "C" int __stdcall GetTemperature(Class_00730aec *);
extern "C" int __stdcall GetTerrainType(Class_0073ac24 *);
extern "C" int __stdcall GetTop(Class_0073ac24 *);
extern "C" int __stdcall GetUnitPlayerNumber(Class_0072b6fc *);
extern "C" Class_0073d150 *__stdcall GetUnit_878(Class_0073ac24 *, int, int, int);
extern "C" Class_0073d150 *__stdcall GetUnit_879(Class_0073ac24 *, int, int);
extern "C" int __stdcall GetWorldNum(Class_0073ac24 *);
extern "C" void __stdcall GiveAllBuildingsTo_463(Class_00733b90 *, Class_00733b90 *, int, int, int);
extern "C" void __stdcall GiveAllBuildingsTo_464(Class_00733b90 *, Class_00733b90 *);
extern "C" void __stdcall GiveAllUnitsTo_465(Class_00733b90 *, Class_00733b90 *, int, int, int);
extern "C" void __stdcall GiveAllUnitsTo_466(Class_00733b90 *, Class_00733b90 *);
extern "C" void __stdcall GiveTo(Class_00733b90 *, Class_00733b90 *, Class_0072b6fc *);
extern "C" void __stdcall HideArea(Class_0073ac24 *, unsigned, int, int, int, int);
extern "C" int __stdcall IsAlly(Class_00733b90 *, Class_00733b90 *);
extern "C" int __stdcall IsBuilding(Class_0073d150 *);
extern "C" int __stdcall IsCommandDisabled(Class_00733b90 *, int);
extern "C" int __stdcall IsCommandEnabled(Class_00733b90 *, int);
extern "C" int __stdcall IsEnemy(Class_00733b90 *, Class_00733b90 *);
extern "C" int __stdcall IsGoalEnabled(Class_0073ac24 *, int);
extern "C" int __stdcall IsInList(Class_00733594 *, Class_0073d150 *);
extern "C" int __stdcall IsInWorld(Class_00730aec *, int);
extern "C" int __stdcall IsMoving_306(Class_00733594 *);
extern "C" int __stdcall IsMoving_59(Class_00730aec *);
extern "C" int __stdcall IsNeutral(Class_00733b90 *, Class_00733b90 *);
extern "C" int __stdcall IsPlayer(int);
extern "C" int __stdcall IsPointLocated_449(Class_00733b90 *, int, int);
extern "C" int __stdcall IsPointLocated_450(Class_00733b90 *, int, int, int);
extern "C" int __stdcall IsWaiting(Class_00730aec *);
extern "C" void __stdcall KillArea(Class_0073ac24 *, unsigned, int, int, int, int);
extern "C" void __stdcall FUN_004a7da0();
extern "C" int __stdcall LS_004b7080(Class_00730aec *);
extern "C" int __stdcall LS_004b7130(Class_00730aec *);
extern "C" int __stdcall LS_004b78c0(Class_00730aec *, int);
extern "C" void __stdcall LS_004b8240(Class_00730aec *, int, int, int, int, int, int, int);
extern "C" int __stdcall LS_004b83e0(Class_00730aec *, int);
extern "C" int __stdcall LS_004b8410(Class_00730aec *, int, int);
extern "C" int __stdcall LS_004b8490(Class_00730aec *);
extern "C" int __stdcall LS_004b84c0(Class_00730aec *);
extern "C" int __stdcall LS_004b84f0(Class_00730aec *);
extern "C" int __stdcall LS_004c6980(Class_00733594 *, int, int);
extern "C" int __stdcall LS_004c69c0(Class_00733594 *, int, int);
extern "C" int __stdcall LS_004c6a00(Class_00733594 *, int, int);
extern "C" int __stdcall LS_00531d00(Class_00730aec *);
extern "C" int __stdcall LS_00531d30(Class_00730aec *);
extern "C" int __stdcall FUN_00530fe0(Class_00730aec *);
extern "C" int __stdcall FUN_00531010(Class_00730aec *);
extern "C" int __stdcall LS_00537f60(Class_00730aec *);
extern "C" int __stdcall LS_00538090(Class_00730aec *);
extern "C" void __stdcall LS_005380c0(Class_00730aec *, const char *);
extern "C" const WCHAR *__stdcall LS_00538120(Class_00730aec *);
extern "C" void __stdcall LS_00552790(Class_00730aec *, int, int, int);
extern "C" void __stdcall LS_00552800(Class_00730aec *, int, int, int);
extern "C" void __stdcall LS_00552870(Class_00730aec *, int, int, int);
extern "C" int __stdcall LS_005528e0(Class_00730aec *);
extern "C" int __stdcall LS_00552940(Class_00730aec *);
extern "C" int __stdcall LS_005529a0(Class_00730aec *);
extern "C" int __stdcall LS_00552a00(Class_00730aec *);
extern "C" int __stdcall LS_00552a40(Class_00730aec *, int, int, int);
extern "C" int __stdcall LS_00552bd0(Class_00730aec *, int, int, int);
extern "C" int __stdcall LS_00552cf0(Class_00730aec *, int, int, int, int);
extern "C" int __stdcall LS_00553290(Class_00730aec *);
extern "C" int __stdcall LS_005532c0(Class_00730aec *);
extern "C" int __stdcall LS_005532f0(Class_00730aec *);
extern "C" void __stdcall LS_00553320(Class_00730aec *, int, int, int);
extern "C" void __stdcall LS_00553390(Class_00730aec *);
extern "C" void __stdcall LS_005533d0(Class_00730aec *, int, int, int);
extern "C" void __stdcall LS_00553440(Class_00730aec *);
extern "C" void __stdcall LS_00574210(int);
extern "C" void __stdcall LS_00574220();
extern "C" void __stdcall LS_00574230();
extern "C" int __stdcall LS_00574370(int);
extern "C" void __stdcall LS_00574390(int, int);
extern "C" void __stdcall LS_00574520(int);
extern "C" void __stdcall LS_00574550(int);
extern "C" void __stdcall LS_00574bc0(const char *);
extern "C" void __stdcall LS_00574be0(const char *);
extern "C" void __stdcall LS_00574c10(const char *, int);
extern "C" void __stdcall LS_00574c50(unsigned, int);
extern "C" void __stdcall LS_00588e40(Class_00733b90 *, int, Class_0073d150 *, int);
extern "C" void __stdcall LS_005912d0(Class_0073d150 *, const char *);
extern "C" void __stdcall LS_005913f0(Class_00733b90 *, int);
extern "C" int __stdcall LS_00591410(Class_00733b90 *);
extern "C" void __stdcall LS_00593d70(Class_0073ac24 *, unsigned, int, int, int, int, int);
extern "C" void __stdcall Land(Class_00730aec *);
extern "C" void __stdcall Lighting(Class_0073ac24 *, int, int, int);
extern "C" void __stdcall Meteor(Class_0073ac24 *, int, int, int);
extern "C" void __stdcall MeteorRain(Class_0073ac24 *, int, int, int, int, int, int, int, int);
extern "C" void __stdcall MoveToObject(Class_00730aec *, Class_0073d150 *);
extern "C" void __stdcall MoveToPoint(Class_00730aec *, int, int, int);
extern "C" int __stdcall PointExist(Class_0073ac24 *, unsigned);
extern "C" void __stdcall PrintNumber(int);
extern "C" void __stdcall PrintString(const char *);
extern "C" void __stdcall Rain(Class_0073ac24 *, int, int, int, int, int, int, int);
extern "C" int __stdcall Random(int);
extern "C" void __stdcall RegenerateAmmo(Class_0073d150 *);
extern "C" void __stdcall RegenerateElectronics(Class_0073d150 *);
extern "C" void __stdcall RegenerateHP(Class_0073d150 *);
extern "C" void __stdcall RegenerateShield(Class_0073d150 *);
extern "C" void __stdcall RegenerateTemperature(Class_0073d150 *);
extern "C" void __stdcall RegisterGoal_734(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_735(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_736(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_737(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_738(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_739(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_740(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_741(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_742(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_743(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_744(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_745(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_746(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_747(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_748(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_749(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall RegisterGoal_750(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_751(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_752(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_753(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_754(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_755(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_756(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_757(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_758(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_759(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_760(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_761(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_762(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_763(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_764(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_765(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, int, int, int);
extern "C" void __stdcall RegisterGoal_766(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_767(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_768(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_769(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_770(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_771(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_772(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_773(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_774(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_775(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_776(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_777(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_778(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_779(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_780(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_781(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, int, int, int);
extern "C" void __stdcall RegisterGoal_782(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_783(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_784(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_785(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_786(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_787(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_788(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_789(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_790(Class_0073ac24 *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_791(Class_0073ac24 *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_792(Class_0073ac24 *, int, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_793(Class_0073ac24 *, int, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_794(Class_0073ac24 *, int, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_795(Class_0073ac24 *, int, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_796(Class_0073ac24 *, int, const char *, int, int, int, int,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_797(Class_0073ac24 *, int, const char *, int, int, int, int,
    int, int);
extern "C" void __stdcall RegisterGoal_798(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_799(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_800(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_801(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_802(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_803(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_804(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_805(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_806(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_807(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_808(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_809(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_810(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_811(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_812(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_813(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall RegisterGoal_814(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_815(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_816(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_817(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_818(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_819(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_820(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_821(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall RegisterGoal_822(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_823(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_824(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_825(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_826(Class_0073ac24 *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_827(Class_0073ac24 *, int, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_828(Class_0073ac24 *, int, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_829(Class_0073ac24 *, int, const char *, int, int, int, int,
    int);
extern "C" void __stdcall RegisterGoal_830(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_831(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_832(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_833(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_834(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_835(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_836(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_837(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int, int);
extern "C" void __stdcall RegisterGoal_838(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_839(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_840(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_841(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int, int);
extern "C" void __stdcall RegisterGoal_842(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_843(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_844(Class_0073ac24 *, int, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_845(Class_0073ac24 *, int, const char *, int, int, int, int);
extern "C" void __stdcall RegisterGoal_846(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_847(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_848(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_849(Class_0073ac24 *, int, const char *, const WCHAR *, int,
    int);
extern "C" void __stdcall RegisterGoal_850(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_851(Class_0073ac24 *, int, const char *, int, const WCHAR *,
    int);
extern "C" void __stdcall RegisterGoal_852(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_853(Class_0073ac24 *, int, const char *, int, int, int);
extern "C" void __stdcall RegisterGoal_854(Class_0073ac24 *, int, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_855(Class_0073ac24 *, int, const char *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_856(Class_0073ac24 *, int, const char *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_857(Class_0073ac24 *, int, const char *, int, int);
extern "C" void __stdcall RegisterGoal_858(Class_0073ac24 *, int, const char *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_859(Class_0073ac24 *, int, const char *, int);
extern "C" void __stdcall RegisterGoal_862(Class_0073ac24 *, int, const char *);
extern "C" void __stdcall Repaint(Class_0073d150 *, Class_00733b90 *);
extern "C" void __stdcall RepeatRecordExecution(Class_0073d150 *);
extern "C" int __stdcall ResourcesLeftInMoney(Class_0073ac24 *);
extern "C" void __stdcall RussianAttack_420(Class_00733b90 *, Class_0073d150 *);
extern "C" void __stdcall RussianAttack_423(Class_00733b90 *, int, int, int);
extern "C" void __stdcall ScriptHelper_Hold(Class_0073d150 *);
extern "C" void __stdcall ScriptHelper_Release(Class_0073d150 *);
extern "C" void __stdcall ScriptHelper_SerializeCounted(ADDRESS_FIELD(Class_0073d150) *);
extern "C" void __stdcall ScriptHelper_SerializeInt(int *);
extern "C" void __stdcall ScriptHelper_SerializePlayer(ADDRESS_FIELD(Class_0073d150) *);
extern "C" void __stdcall SetAIScript(Class_00733b90 *, const char *);
extern "C" void __stdcall SetAlly(Class_00733b90 *, Class_00733b90 *);
extern "C" void __stdcall SetBuildingTypeRecyclePercent(Class_00733b90 *, int, int);
extern "C" void __stdcall SetConsoleText(Class_0073ac24 *, const char *);
extern "C" void __stdcall SetConsoleText2_481(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_482(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_483(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_484(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_485(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_486(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_487(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_488(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_489(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_490(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_491(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_492(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_493(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_494(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_495(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_496(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleText2_497(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_498(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_499(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_500(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_501(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_502(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_503(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_504(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_505(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_506(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_507(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_508(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_509(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_510(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_511(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_512(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, int, int, int);
extern "C" void __stdcall SetConsoleText2_513(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_514(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_515(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_516(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_517(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_518(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_519(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_520(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_521(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_522(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_523(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_524(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_525(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_526(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_527(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_528(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, int, int, int);
extern "C" void __stdcall SetConsoleText2_529(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_530(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_531(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_532(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_533(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_534(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_535(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_536(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_537(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_538(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_539(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_540(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_541(Class_0073ac24 *, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_542(Class_0073ac24 *, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_543(Class_0073ac24 *, const char *, int, int, int, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_544(Class_0073ac24 *, const char *, int, int, int, int,
    int, int);
extern "C" void __stdcall SetConsoleText2_545(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_546(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_547(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_548(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_549(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_550(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_551(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_552(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_553(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_554(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_555(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_556(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_557(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_558(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_559(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_560(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall SetConsoleText2_561(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_562(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_563(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_564(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_565(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_566(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_567(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_568(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall SetConsoleText2_569(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_570(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_571(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_572(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_573(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_574(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_575(Class_0073ac24 *, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_576(Class_0073ac24 *, const char *, int, int, int, int,
    int);
extern "C" void __stdcall SetConsoleText2_577(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_578(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_579(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_580(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_581(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_582(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_583(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_584(Class_0073ac24 *, const char *, const WCHAR *, int,
    int, int);
extern "C" void __stdcall SetConsoleText2_585(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_586(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_587(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_588(Class_0073ac24 *, const char *, int, const WCHAR *,
    int, int);
extern "C" void __stdcall SetConsoleText2_589(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_590(Class_0073ac24 *, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_591(Class_0073ac24 *, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_592(Class_0073ac24 *, const char *, int, int, int, int);
extern "C" void __stdcall SetConsoleText2_593(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_594(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_595(Class_0073ac24 *, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_596(Class_0073ac24 *, const char *, const WCHAR *, int,
    int);
extern "C" void __stdcall SetConsoleText2_597(Class_0073ac24 *, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_598(Class_0073ac24 *, const char *, int, const WCHAR *,
    int);
extern "C" void __stdcall SetConsoleText2_599(Class_0073ac24 *, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_600(Class_0073ac24 *, const char *, int, int, int);
extern "C" void __stdcall SetConsoleText2_601(Class_0073ac24 *, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_602(Class_0073ac24 *, const char *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_603(Class_0073ac24 *, const char *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_604(Class_0073ac24 *, const char *, int, int);
extern "C" void __stdcall SetConsoleText2_605(Class_0073ac24 *, const char *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_606(Class_0073ac24 *, const char *, int);
extern "C" void __stdcall SetConsoleTextCol(Class_0073ac24 *, int, const char *);
extern "C" void __stdcall SetConsoleTextCol2_1009(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1010(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1011(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1012(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1013(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1014(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1015(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1016(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1017(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1018(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1019(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1020(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1021(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1022(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1023(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1024(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1025(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1026(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1027(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1028(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1029(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1030(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1031(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1032(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1033(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1034(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1035(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1036(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1037(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1038(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1039(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1040(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1041(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1042(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1043(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1044(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1045(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1046(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1047(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1048(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1049(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1050(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1051(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1052(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1053(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1054(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1055(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1056(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1057(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1058(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1059(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1060(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1061(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1062(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1063(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1064(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1065(Class_0073ac24 *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1066(Class_0073ac24 *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1067(Class_0073ac24 *, int, const char *, int, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1068(Class_0073ac24 *, int, const char *, int, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1069(Class_0073ac24 *, int, const char *, int, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1070(Class_0073ac24 *, int, const char *, int, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1071(Class_0073ac24 *, int, const char *, int, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1072(Class_0073ac24 *, int, const char *, int, int,
    int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1073(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1074(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1075(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1076(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1077(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1078(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1079(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1080(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1081(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1082(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1083(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1084(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1085(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1086(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1087(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1088(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1089(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1090(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1091(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1092(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1093(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1094(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1095(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1096(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1097(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1098(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1099(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1100(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1101(Class_0073ac24 *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1102(Class_0073ac24 *, int, const char *, int, int,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1103(Class_0073ac24 *, int, const char *, int, int,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1104(Class_0073ac24 *, int, const char *, int, int,
    int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1105(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1106(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1107(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1108(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1109(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1110(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1111(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1112(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1113(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1114(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1115(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1116(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1117(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1118(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1119(Class_0073ac24 *, int, const char *, int, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1120(Class_0073ac24 *, int, const char *, int, int,
    int, int);
extern "C" void __stdcall SetConsoleTextCol2_1121(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1122(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1123(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1124(Class_0073ac24 *, int, const char *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1125(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1126(Class_0073ac24 *, int, const char *, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1127(Class_0073ac24 *, int, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1128(Class_0073ac24 *, int, const char *, int, int,
    int);
extern "C" void __stdcall SetConsoleTextCol2_1129(Class_0073ac24 *, int, const char *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1130(Class_0073ac24 *, int, const char *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1131(Class_0073ac24 *, int, const char *, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1132(Class_0073ac24 *, int, const char *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1133(Class_0073ac24 *, int, const char *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1134(Class_0073ac24 *, int, const char *, int);
extern "C" void __stdcall SetDefaultUnitsRecyclePercent(Class_00733b90 *, int);
extern "C" void __stdcall SetEnemy(Class_00733b90 *, Class_00733b90 *);
extern "C" void __stdcall SetGoalState(Class_0073ac24 *, int, int);
extern "C" void __stdcall SetMilitaryUnitsLimit(Class_00733b90 *, int);
extern "C" void __stdcall SetMoney(Class_00733b90 *, int);
extern "C" void __stdcall SetName(Class_00733b90 *, const char *);
extern "C" void __stdcall SetNeutral(Class_00733b90 *, Class_00733b90 *);
extern "C" void __stdcall SetObjectRecyclePercent(Class_0073d150 *, int);
extern "C" void __stdcall SetPointToAssemble(Class_00733b90 *, int, int, int, int);
extern "C" void __stdcall SetPointToAvoid(Class_00733b90 *, int, int, int, int);
extern "C" void __stdcall SetPointToGuard(Class_00733b90 *, int, int, int, int);
extern "C" void __stdcall SetPointToQuarter(Class_00733b90 *, int, int, int, int);
extern "C" void __stdcall SetScriptData(Class_00733b90 *, int, int);
extern "C" void __stdcall SetSideColor(Class_00733b90 *, int);
extern "C" void __stdcall SetTimer(Class_0073ac24 *, int, int);
extern "C" void __stdcall ShowArea(Class_0073ac24 *, unsigned, int, int, int, int);
extern "C" void __stdcall Snow(Class_0073ac24 *, int, int, int, int, int, int, int);
extern "C" void __stdcall SoldBuilding(Class_0073d150 *);
extern "C" void __stdcall StopMoving_305(Class_00733594 *);
extern "C" void __stdcall StopMoving_63(Class_00730aec *);
extern "C" void __stdcall Storm(Class_0073ac24 *, int, int, int, int, int, int, int, int, int);
extern "C" void __stdcall SwapListUnits(Class_00733594 *, int, int);
extern "C" void __stdcall Victory(Class_00733b90 *);
extern "C" void __stdcall Wait(Class_00730aec *, int);
extern "C" void __stdcall Wind(Class_0073ac24 *, int, int, int, int, int);

#endif
