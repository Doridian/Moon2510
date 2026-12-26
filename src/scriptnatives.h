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

class CActive;
class MapObject;
class UnitList;
class PlayerPart;
class Mission;
class CountedObject;

extern "C" void __stdcall AIEnable(PlayerPart *, int);
extern "C" void __stdcall AIEnableFeatures(PlayerPart *, unsigned, int);
extern "C" void __stdcall AIEnableFeatures2(PlayerPart *, unsigned, int);
extern "C" void __stdcall AddBriefing_607(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_608(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_609(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_610(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_611(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_612(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_613(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_614(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_615(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_616(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_617(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_618(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_619(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_620(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_621(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_622(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall AddBriefing_623(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_624(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_625(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_626(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_627(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_628(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_629(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_630(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_631(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_632(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_633(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_634(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_635(Mission *, const char *, const WCHAR *, int, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_636(Mission *, const char *, const WCHAR *, int, int,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_637(Mission *, const char *, const WCHAR *, int, int,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_638(Mission *, const char *, const WCHAR *, int, int,
    int, int, int);
extern "C" void __stdcall AddBriefing_639(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_640(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_641(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_642(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_643(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_644(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_645(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_646(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_647(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_648(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_649(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_650(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_651(Mission *, const char *, int, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_652(Mission *, const char *, int, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_653(Mission *, const char *, int, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_654(Mission *, const char *, int, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall AddBriefing_655(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_656(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_657(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_658(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_659(Mission *, const char *, int, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_660(Mission *, const char *, int, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_661(Mission *, const char *, int, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_662(Mission *, const char *, int, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall AddBriefing_663(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_664(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_665(Mission *, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_666(Mission *, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_667(Mission *, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_668(Mission *, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_669(Mission *, const char *, int, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_670(Mission *, const char *, int, int, int, int, int,
    int);
extern "C" void __stdcall AddBriefing_671(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_672(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_673(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_674(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_675(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_676(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_677(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_678(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_679(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_680(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_681(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_682(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_683(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_684(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_685(Mission *, const char *, const WCHAR *, int, int,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_686(Mission *, const char *, const WCHAR *, int, int,
    int, int);
extern "C" void __stdcall AddBriefing_687(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_688(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_689(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_690(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_691(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_692(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_693(Mission *, const char *, int, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_694(Mission *, const char *, int, const WCHAR *, int,
    int, int);
extern "C" void __stdcall AddBriefing_695(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_696(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_697(Mission *, const char *, int, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_698(Mission *, const char *, int, int, const WCHAR *,
    int, int);
extern "C" void __stdcall AddBriefing_699(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_700(Mission *, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_701(Mission *, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_702(Mission *, const char *, int, int, int, int, int);
extern "C" void __stdcall AddBriefing_703(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_704(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_705(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_706(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_707(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_708(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_709(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_710(Mission *, const char *, const WCHAR *, int, int,
    int);
extern "C" void __stdcall AddBriefing_711(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_712(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_713(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_714(Mission *, const char *, int, const WCHAR *, int,
    int);
extern "C" void __stdcall AddBriefing_715(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_716(Mission *, const char *, int, int, const WCHAR *,
    int);
extern "C" void __stdcall AddBriefing_717(Mission *, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_718(Mission *, const char *, int, int, int, int);
extern "C" void __stdcall AddBriefing_719(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_720(Mission *, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_721(Mission *, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_722(Mission *, const char *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_723(Mission *, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_724(Mission *, const char *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_725(Mission *, const char *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_726(Mission *, const char *, int, int, int);
extern "C" void __stdcall AddBriefing_727(Mission *, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_728(Mission *, const char *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_729(Mission *, const char *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_730(Mission *, const char *, int, int);
extern "C" void __stdcall AddBriefing_731(Mission *, const char *, const WCHAR *);
extern "C" void __stdcall AddBriefing_732(Mission *, const char *, int);
extern "C" void __stdcall AddBriefing_733(Mission *, const char *);
extern "C" void __stdcall AddMoney(PlayerPart *, int);
extern "C" void __stdcall AddResearch(PlayerPart *, const char *);
extern "C" void __stdcall AddUnitToSpecialTab(PlayerPart *, CountedObject *, int, int);
extern "C" void __stdcall Attack_421(PlayerPart *, CountedObject *);
extern "C" void __stdcall Attack_422(PlayerPart *, int, int, int);
extern "C" void __stdcall BeginQuickRecord(CountedObject *);
extern "C" void __stdcall BeginRecord(CountedObject *);
extern "C" void __stdcall BuildingAutodestruction(CountedObject *);
extern "C" void __stdcall BuildingCreateMeteorRain(CountedObject *, int, int, int);
extern "C" void __stdcall BuildingCreateRain(CountedObject *, int, int, int);
extern "C" void __stdcall BuildingCreateRainStorm(CountedObject *, int, int, int);
extern "C" void __stdcall BuildingCreateSnow(CountedObject *, int, int, int);
extern "C" void __stdcall BuildingCreateWind(CountedObject *, int, int, int);
extern "C" void __stdcall BuildingRemoveCloud(CountedObject *, int, int, int);
extern "C" void __stdcall BuildingSuperAttack(CountedObject *, int, int, int);
extern "C" void __stdcall BuildingTurnOnOff(CountedObject *, int);
extern "C" void __stdcall CallCamera(Mission *);
extern "C" void __stdcall ChangePlayer(CActive *, PlayerPart *);
extern "C" void __stdcall ChooseEnemy(PlayerPart *, PlayerPart *);
extern "C" void __stdcall CommandAttack(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandAttackOnPoint(CountedObject *, int, int, int);
extern "C" void __stdcall CommandConvert(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandEnter(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandEscort(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandFlyForSupply(CountedObject *);
extern "C" void __stdcall CommandGetSingleContainer(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandHoldPosition(CountedObject *);
extern "C" void __stdcall CommandLand(CountedObject *);
extern "C" void __stdcall CommandMove(CountedObject *, int, int, int);
extern "C" void __stdcall CommandMoveToSupplyCenterForLoading(CountedObject *);
extern "C" void __stdcall CommandPatrol(CountedObject *, int, int, int);
extern "C" void __stdcall CommandRepaint(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandRepair(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandSendSupplyRequest(CountedObject *);
extern "C" void __stdcall CommandSetContainerDestination(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandSetContainerSource(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandSetHarvestPoint(CountedObject *, int, int, int);
extern "C" void __stdcall CommandSetTransporterSupplyCenter(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandStop(CountedObject *);
extern "C" void __stdcall CommandTransporterDropUnit(CountedObject *);
extern "C" void __stdcall CommandTransporterDropUnitToPoint(CountedObject *, int, int, int);
extern "C" void __stdcall CommandTransporterGetUnit(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandTransporterPutUnit(CountedObject *);
extern "C" void __stdcall CommandTransporterPutUnitToPoint(CountedObject *, int, int, int);
extern "C" void __stdcall CommandTransporterSetAutoGetUnit(CountedObject *, int, int, int);
extern "C" void __stdcall CommandTransporterSetAutoPutUnit(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUpgrade(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserArea0(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea1(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea2(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea3(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea4(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea5(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea6(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea7(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea8(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserArea9(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine0(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine1(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine2(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine3(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine4(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine5(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine6(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine7(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine8(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserDoubleLine9(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine0(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine1(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine2(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine3(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine4(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine5(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine6(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine7(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine8(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserLine9(CountedObject *, int, int, int, int, int, int);
extern "C" void __stdcall CommandUserNoParam0(CountedObject *);
extern "C" void __stdcall CommandUserNoParam1(CountedObject *);
extern "C" void __stdcall CommandUserNoParam2(CountedObject *);
extern "C" void __stdcall CommandUserNoParam3(CountedObject *);
extern "C" void __stdcall CommandUserNoParam4(CountedObject *);
extern "C" void __stdcall CommandUserNoParam5(CountedObject *);
extern "C" void __stdcall CommandUserNoParam6(CountedObject *);
extern "C" void __stdcall CommandUserNoParam7(CountedObject *);
extern "C" void __stdcall CommandUserNoParam8(CountedObject *);
extern "C" void __stdcall CommandUserNoParam9(CountedObject *);
extern "C" void __stdcall CommandUserObject0(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject1(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject2(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject3(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject4(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject5(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject6(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject7(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject8(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserObject9(CountedObject *, CountedObject *);
extern "C" void __stdcall CommandUserPoint0(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint1(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint2(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint3(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint4(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint5(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint6(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint7(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint8(CountedObject *, int, int, int);
extern "C" void __stdcall CommandUserPoint9(CountedObject *, int, int, int);
extern "C" void __stdcall CreateArtefact(Mission *, const char *, int, int, int, int, int);
extern "C" void __stdcall CreateArtefact2(Mission *, const char *, int, int, int, int, int,
    int);
extern "C" void __stdcall CreateDefaultUnit(PlayerPart *, int, int, int);
extern "C" void __stdcall DamageArea(Mission *, unsigned, int, int, int, int, int);
extern "C" void __stdcall Defeat(PlayerPart *);
extern "C" int __stdcall Distance(int, int, int, int);
extern "C" int __stdcall DistanceTo(MapObject *, int, int);
extern "C" void __stdcall EnableBuilding(PlayerPart *, const char *, int);
extern "C" void __stdcall EnableBuildingSounds(Mission *, int);
extern "C" void __stdcall EnableCommand(PlayerPart *, int, int);
extern "C" void __stdcall EnableEndMissionButton_872(Mission *, int, int);
extern "C" void __stdcall EnableEndMissionButton_873(Mission *, int);
extern "C" void __stdcall EnableGoal(Mission *, int, int);
extern "C" void __stdcall EnableMilitaryUnitsLimit(PlayerPart *, int);
extern "C" void __stdcall EnableMissionGoalsButton(Mission *, int);
extern "C" void __stdcall EnableResearch(PlayerPart *, const char *, int);
extern "C" void __stdcall EnableSendingToBase(PlayerPart *, int);
extern "C" void __stdcall EnableUnitSounds(Mission *, int);
extern "C" void __stdcall EndMission(Mission *, int);
extern "C" void __stdcall EndQuickRecord(CountedObject *);
extern "C" void __stdcall EndRecord(CountedObject *);
extern "C" void __stdcall ExecuteRecord(CountedObject *);
extern "C" void __stdcall native_put_building_down(MapObject *);
extern "C" void __stdcall native_start_ground_work(MapObject *);
extern "C" int __stdcall native_is_doing_work(MapObject *);
extern "C" void __stdcall native_set_building_to_put(MapObject *, int, int, int, int, int);
extern "C" void __stdcall native_set_ground_work(MapObject *, int);
extern "C" int __stdcall native_work(MapObject *);
extern "C" int __stdcall native_can_work_here(MapObject *);
extern "C" int __stdcall native_can_work_from(MapObject *, int, int, int);
extern "C" int __stdcall native_work_tile_x(MapObject *);
extern "C" int __stdcall native_work_tile_y(MapObject *);
extern "C" int __stdcall native_work_tile_layer(MapObject *);
extern "C" int __stdcall native_add_work_line(MapObject *, int, int, int, int, int, int);
extern "C" int __stdcall native_add_work_point(MapObject *, int, int, int);
extern "C" int __stdcall native_can_work_at_point(MapObject *, int, int, int);
extern "C" void __stdcall native_clear_work_points(MapObject *);
extern "C" int __stdcall native_work_point_x(MapObject *);
extern "C" int __stdcall native_work_point_y(MapObject *);
extern "C" int __stdcall native_work_point_layer(MapObject *);
extern "C" int __stdcall native_has_work_points(MapObject *);
extern "C" int __stdcall native_next_work_point(MapObject *);
extern "C" void __stdcall native_take_load(MapObject *);
extern "C" void __stdcall native_deliver_load(MapObject *);
extern "C" void __stdcall native_take_load_at_tile(MapObject *, int, int, int);
extern "C" int __stdcall native_is_taking_load(MapObject *);
extern "C" int __stdcall native_is_delivering_load(MapObject *);
extern "C" int __stdcall native_carries_load(MapObject *);
extern "C" int __stdcall native_set_source_building(MapObject *, CountedObject *);
extern "C" CountedObject *__stdcall native_source_building(MapObject *);
extern "C" int __stdcall native_source_place_x(MapObject *);
extern "C" int __stdcall native_source_place_y(MapObject *);
extern "C" int __stdcall native_source_place_layer(MapObject *);
extern "C" int __stdcall native_set_receiving_building(MapObject *, CountedObject *);
extern "C" CountedObject *__stdcall native_receiving_building(MapObject *);
extern "C" int __stdcall native_receiving_place_x(MapObject *);
extern "C" int __stdcall native_receiving_place_y(MapObject *);
extern "C" int __stdcall native_receiving_place_layer(MapObject *);
extern "C" int __stdcall native_load_place_x(MapObject *, int, int, int);
extern "C" int __stdcall native_load_place_y(MapObject *, int, int, int);
extern "C" int __stdcall native_load_place_layer(MapObject *, int, int, int);
extern "C" CountedObject *__stdcall native_nearest_mine(MapObject *);
extern "C" CountedObject *__stdcall native_nearest_refinery(MapObject *);
extern "C" CountedObject *__stdcall native_nearest_transport_base(MapObject *);
extern "C" CountedObject *__stdcall native_find_nearest_load(MapObject *);
extern "C" void __stdcall native_start_loading(MapObject *);
extern "C" void __stdcall native_start_unloading(MapObject *);
extern "C" int __stdcall native_is_loading(MapObject *);
extern "C" int __stdcall native_is_unloading(MapObject *);
extern "C" int __stdcall native_set_harvest_building(MapObject *, CountedObject *);
extern "C" CountedObject *__stdcall native_harvest_building(MapObject *);
extern "C" void __stdcall native_set_harvest_tile(MapObject *, int, int, int);
extern "C" void __stdcall native_clear_harvest_tile(MapObject *);
extern "C" int __stdcall native_harvest_place_x(MapObject *);
extern "C" int __stdcall native_harvest_place_y(MapObject *);
extern "C" int __stdcall native_harvest_place_layer(MapObject *);
extern "C" int __stdcall native_is_harvester_full(MapObject *);
extern "C" int __stdcall native_has_harvest(MapObject *);
extern "C" int __stdcall native_find_harvest_tile(MapObject *);
extern "C" int __stdcall native_found_harvest_x(MapObject *);
extern "C" int __stdcall native_found_harvest_y(MapObject *);
extern "C" int __stdcall native_found_harvest_layer(MapObject *);
extern "C" CountedObject *__stdcall native_nearest_unloading_refinery(MapObject *);
extern "C" CountedObject *__stdcall native_nearest_unloading_base(MapObject *);
extern "C" void __stdcall native_move_to_exact_point(MapObject *, int, int, int);
extern "C" void __stdcall native_land_at_point(MapObject *, int, int, int);
extern "C" void __stdcall native_land_at_exact_point(MapObject *, int, int, int);
extern "C" void __stdcall native_fly_to_point(MapObject *, int, int, int);
extern "C" void __stdcall native_fly_to_exact_point(MapObject *, int, int, int);
extern "C" void __stdcall native_move_one_step_towards(MapObject *, int, int, int);
extern "C" void __stdcall native_move_steps_towards(MapObject *, int, int, int, int);
extern "C" void __stdcall native_turn_to_angle(MapObject *, int);
extern "C" void __stdcall native_enter_supply_building(MapObject *);
extern "C" int __stdcall native_is_entering_building(MapObject *);
extern "C" int __stdcall native_does_exist(MapObject *);
extern "C" int __stdcall native_is_disabled(MapObject *);
extern "C" int __stdcall native_next_tile_x(MapObject *);
extern "C" int __stdcall native_next_tile_y(MapObject *);
extern "C" int __stdcall native_next_tile_layer(MapObject *);
extern "C" int __stdcall native_next_tile_angle(MapObject *);
extern "C" void __stdcall native_change_light_mode(MapObject *, int);
extern "C" int __stdcall native_can_stand_on_tile(MapObject *, int, int, int);
extern "C" void __stdcall native_ask_for_supply(MapObject *);
extern "C" int __stdcall native_weapon_count(MapObject *);
extern "C" int __stdcall native_firing_kind_of_weapon(MapObject *, int);
extern "C" int __stdcall native_range_of_weapon(MapObject *, int);
extern "C" int __stdcall FUN_004b6450(MapObject *, int);
extern "C" void __stdcall native_fire_weapon_at_object(MapObject *, int, CountedObject *, int);
extern "C" void __stdcall native_fire_weapon_at_tile(MapObject *, int, int, int, int, int);
extern "C" int __stdcall native_check_shot_at_object(MapObject *, int, CountedObject *);
extern "C" int __stdcall native_check_shot_at_tile(MapObject *, int, int, int, int);
extern "C" void __stdcall native_set_weapon_seeks_targets(MapObject *, int, int);
extern "C" void __stdcall native_clear_weapon_target(MapObject *, int);
extern "C" int __stdcall native_weapon_waits_for_ammunition(MapObject *, int);
extern "C" int __stdcall FUN_004b69c0(MapObject *, int);
extern "C" int __stdcall native_raises_ranks(MapObject *);
extern "C" int __stdcall native_has_radar(MapObject *);
extern "C" int __stdcall native_jams_enemies(MapObject *);
extern "C" int __stdcall native_hides_friends(MapObject *);
extern "C" CountedObject *__stdcall native_last_shooter(MapObject *);
extern "C" void __stdcall native_forget_last_shooter(MapObject *);
extern "C" void __stdcall native_set_followed(MapObject *, CountedObject *);
extern "C" void __stdcall native_say_by_number(MapObject *, int);
extern "C" int __stdcall native_direction_to_object(MapObject *, CountedObject *);
extern "C" int __stdcall native_direction_to_tile(MapObject *, int, int, int);
extern "C" int __stdcall native_weapon_direction_to_object(MapObject *, int, CountedObject *);
extern "C" int __stdcall native_weapon_direction_to_tile(MapObject *, int, int, int, int);
extern "C" int __stdcall native_weapon_turns_all_round(MapObject *, int);
extern "C" int __stdcall native_lacks_ammunition(MapObject *);
extern "C" CActive *__stdcall native_find_unit_in_sight(MapObject *, int, int, int, int);
extern "C" void __stdcall native_find_units_around_it(MapObject *, int, int, int);
extern "C" void __stdcall native_after_finding_units(MapObject *);
extern "C" int __stdcall native_found_unit_count(MapObject *);
extern "C" int __stdcall native_start_found_units(MapObject *);
extern "C" CountedObject *__stdcall native_next_found_unit(MapObject *);
extern "C" void __stdcall native_clear_found_units(MapObject *);
extern "C" CActive *__stdcall native_find_nearest_enemy(MapObject *);
extern "C" CActive *__stdcall native_find_nearest_enemy_of_kinds(MapObject *, int);
extern "C" CountedObject *__stdcall native_find_target(MapObject *, int);
extern "C" void __stdcall native_set_makes_room(MapObject *, int);
extern "C" int __stdcall native_makes_room(MapObject *);
extern "C" int __stdcall native_find_supply_place(MapObject *);
extern "C" int __stdcall native_supply_place_x(MapObject *);
extern "C" int __stdcall native_supply_place_y(MapObject *);
extern "C" int __stdcall native_supply_place_layer(MapObject *);
extern "C" int __stdcall native_supply_exit_x(MapObject *);
extern "C" int __stdcall native_supply_exit_y(MapObject *);
extern "C" int __stdcall native_supply_exit_layer(MapObject *);
extern "C" int __stdcall native_is_in_supply_building(MapObject *);
extern "C" int __stdcall native_is_supply_building_at(MapObject *, int, int, int);
extern "C" void __stdcall native_turn_places(UnitList *, int);
extern "C" void __stdcall native_all_fire_at_object(UnitList *, CountedObject *);
extern "C" void __stdcall native_command_done(MapObject *, int);
extern "C" int __stdcall native_list_player_number(UnitList *);
extern "C" int __stdcall native_is_object_enemy(MapObject *, CountedObject *);
extern "C" int __stdcall native_is_object_neutral(MapObject *, CountedObject *);
extern "C" int __stdcall native_is_object_friend(MapObject *, CountedObject *);
extern "C" int __stdcall native_is_object_seen(MapObject *, CountedObject *);
extern "C" int __stdcall native_level_left(MapObject *);
extern "C" int __stdcall native_level_top(MapObject *);
extern "C" int __stdcall native_level_right(MapObject *);
extern "C" int __stdcall native_level_bottom(MapObject *);
extern "C" int __stdcall native_list_distance_to(UnitList *, int, int);
extern "C" CActive *__stdcall native_find_unit_in_sight_of(UnitList *, int, int, int, int, int);
extern "C" void __stdcall native_find_units_around_unit(UnitList *, int, int, int, int);
extern "C" void __stdcall native_after_finding_units_of(UnitList *, int);
extern "C" int __stdcall native_list_found_unit_count(UnitList *, int);
extern "C" int __stdcall native_list_start_found_units(UnitList *, int);
extern "C" int __stdcall native_list_next_found_unit(UnitList *, int);
extern "C" void __stdcall native_list_clear_found_units(UnitList *, int);
extern "C" CActive *__stdcall native_find_nearest_enemy_of(UnitList *, int);
extern "C" CActive *__stdcall native_find_nearest_enemy_of_kinds_of(UnitList *, int, int);
extern "C" void __stdcall native_set_places_kept(UnitList *, int);
extern "C" void __stdcall native_list_say_message(UnitList *);
extern "C" void __stdcall native_change_light_mode_of(UnitList *, int, int);
extern "C" void __stdcall native_list_ask_for_supply(UnitList *, int);
extern "C" int __stdcall native_list_weapon_count(UnitList *, int);
extern "C" int __stdcall native_firing_kind_of_weapon_of(UnitList *, int, int);
extern "C" int __stdcall native_range_of_weapon_of(UnitList *, int, int);
extern "C" int __stdcall FUN_004c5e10(UnitList *, int, int);
extern "C" void __stdcall native_fire_weapon_at_object_of(UnitList *, int, int, CountedObject *, int);
extern "C" void __stdcall native_list_fire_weapon_at_tile(UnitList *, int, int, int, int, int, int);
extern "C" int __stdcall native_list_check_shot_at_object(UnitList *, int, int, CountedObject *);
extern "C" int __stdcall native_list_check_shot_at_tile(UnitList *, int, int, int, int, int);
extern "C" void __stdcall native_list_set_weapon_seeks_targets(UnitList *, int, int, int);
extern "C" void __stdcall native_list_clear_weapon_target(UnitList *, int, int);
extern "C" void __stdcall native_take_unit(UnitList *, CountedObject *);
extern "C" void __stdcall native_let_go_of_unit(UnitList *, CountedObject *);
extern "C" void __stdcall native_send_to_places(UnitList *, int, int, int);
extern "C" void __stdcall FUN_004c62b0(UnitList *, int, int);
extern "C" int __stdcall native_is_any_unit_waiting(UnitList *);
extern "C" CountedObject *__stdcall native_list_last_shooter(UnitList *, int);
extern "C" void __stdcall native_list_forget_last_shooter(UnitList *, int);
extern "C" int __stdcall native_list_weapon_direction_to_tile(UnitList *, int, int, int, int, int);
extern "C" int __stdcall native_list_weapon_direction_to_object(UnitList *, int, int, CountedObject *);
extern "C" void __stdcall native_set_place_offset(UnitList *, int, int, int);
extern "C" int __stdcall native_place_offset_x(UnitList *, int);
extern "C" int __stdcall native_place_offset_y(UnitList *, int);
extern "C" void __stdcall native_list_make_first(UnitList *, int);
extern "C" void __stdcall native_set_unit_list_flags(UnitList *, unsigned, int);
extern "C" int __stdcall native_unit_list_movement(UnitList *);
extern "C" void __stdcall native_repair_object(MapObject *, CountedObject *);
extern "C" void __stdcall native_capture_object(MapObject *, CountedObject *);
extern "C" void __stdcall native_paint_object(MapObject *, CountedObject *, int);
extern "C" void __stdcall native_improve_object(MapObject *, CountedObject *);
extern "C" int __stdcall native_is_repairing(MapObject *);
extern "C" int __stdcall native_is_capturing(MapObject *);
extern "C" int __stdcall native_is_painting(MapObject *);
extern "C" int __stdcall native_is_improving(MapObject *);
extern "C" int __stdcall native_can_repair_units(MapObject *);
extern "C" int __stdcall native_can_repair_buildings(MapObject *);
extern "C" int __stdcall native_can_capture_disabled_vehicles(MapObject *);
extern "C" int __stdcall native_can_capture_disabled_buildings(MapObject *);
extern "C" int __stdcall native_can_repair_object(MapObject *, CountedObject *);
extern "C" int __stdcall native_can_capture_object(MapObject *, CountedObject *);
extern "C" int __stdcall native_can_paint_object(MapObject *, CountedObject *);
extern "C" int __stdcall native_can_improve_object(MapObject *, CountedObject *);
extern "C" int __stdcall native_reaches_object(MapObject *, CountedObject *);
extern "C" int __stdcall native_reaches_object_from(MapObject *, CountedObject *, int, int, int);
extern "C" int __stdcall native_repair_place_x(MapObject *, CountedObject *);
extern "C" int __stdcall native_repair_place_y(MapObject *, CountedObject *);
extern "C" int __stdcall native_repair_place_layer(MapObject *, CountedObject *);
extern "C" int __stdcall native_set_paint_number(MapObject *, int);
extern "C" void __stdcall native_set_improves_weapons(MapObject *, int);
extern "C" void __stdcall native_set_improves_chassis(MapObject *, int);
extern "C" void __stdcall native_set_improves_shield(MapObject *, int);
extern "C" void __stdcall native_start_laying(MapObject *);
extern "C" int __stdcall native_is_laying(MapObject *);
extern "C" int __stdcall native_has_mines(MapObject *);
extern "C" int __stdcall native_mines_left(MapObject *);
extern "C" int __stdcall native_can_lay_mine_at(MapObject *, int, int, int);
extern "C" int __stdcall native_lay_in_rows(MapObject *, int, int, int, int, int, int);
extern "C" int __stdcall native_lay_every_other(MapObject *, int, int, int, int, int, int);
extern "C" int __stdcall native_lay_by_chance(MapObject *, int, int, int, int, int, int);
extern "C" int __stdcall native_lay_along_line(MapObject *, int, int, int, int, int, int);
extern "C" int __stdcall native_add_tile_to_lay(MapObject *, int, int, int);
extern "C" void __stdcall native_clear_tiles_to_lay(MapObject *);
extern "C" int __stdcall native_has_tiles_to_lay(MapObject *);
extern "C" int __stdcall native_next_laying_x(MapObject *);
extern "C" int __stdcall native_next_laying_y(MapObject *);
extern "C" int __stdcall native_next_laying_layer(MapObject *);
extern "C" int __stdcall native_find_next_laying_tile(MapObject *);
extern "C" int __stdcall native_is_laying_area(MapObject *);
extern "C" int __stdcall native_is_laying_in_rows(MapObject *);
extern "C" int __stdcall native_is_laying_every_other(MapObject *);
extern "C" int __stdcall native_is_laying_by_chance(MapObject *);
extern "C" int __stdcall native_is_laying_tiles(MapObject *);
extern "C" int __stdcall native_has_no_asked_action(MapObject *);
extern "C" int __stdcall native_player_number(MapObject *);
extern "C" int __stdcall native_player_colour(MapObject *);
extern "C" int __stdcall native_is_tile_unexplored(MapObject *, int, int, int);
extern "C" int __stdcall native_has_resources_at(MapObject *, int, int, int);
extern "C" int __stdcall native_resources_seen_at(MapObject *, int, int, int);
extern "C" int __stdcall native_has_load_at(MapObject *, int, int, int);
extern "C" int __stdcall native_player_bit_of(CountedObject *);
extern "C" int __stdcall native_is_ground_object(CountedObject *);
extern "C" int __stdcall native_is_ground_vehicle(CountedObject *);
extern "C" int __stdcall native_is_flying_vehicle(CActive *);
extern "C" int __stdcall native_is_builder(CountedObject *);
extern "C" int __stdcall native_is_carrier(CountedObject *);
extern "C" int __stdcall native_is_harvester(CountedObject *);
extern "C" int __stdcall native_is_repair_vehicle(CountedObject *);
extern "C" int __stdcall native_is_minelayer(CountedObject *);
extern "C" int __stdcall native_is_supply_vehicle(CountedObject *);
extern "C" int __stdcall native_is_scenery(CountedObject *);
extern "C" int __stdcall native_has_leader(CActive *);
extern "C" void __stdcall native_mark_changed(MapObject *);
extern "C" void __stdcall FUN_00547ac0(int);
extern "C" void __stdcall native_load_supplies(MapObject *);
extern "C" void __stdcall native_bring_supplies(MapObject *);
extern "C" int __stdcall native_is_loading_supplies(MapObject *);
extern "C" int __stdcall native_is_bringing_supplies(MapObject *);
extern "C" int __stdcall native_has_units_to_supply(MapObject *);
extern "C" int __stdcall native_set_loading_building(MapObject *, CountedObject *);
extern "C" CountedObject *__stdcall native_loading_building(MapObject *);
extern "C" int __stdcall native_loading_place_x(MapObject *);
extern "C" int __stdcall native_loading_place_y(MapObject *);
extern "C" int __stdcall native_loading_place_layer(MapObject *);
extern "C" int __stdcall native_waiting_place_x(MapObject *);
extern "C" int __stdcall native_waiting_place_y(MapObject *);
extern "C" int __stdcall native_waiting_place_layer(MapObject *);
extern "C" CountedObject *__stdcall native_unit_to_supply(MapObject *);
extern "C" int __stdcall native_can_reach_unit_to_supply(MapObject *);
extern "C" int __stdcall native_is_unit_to_supply_gone(MapObject *);
extern "C" int __stdcall native_end_unit_to_supply(MapObject *);
extern "C" int __stdcall native_unit_to_supply_x(MapObject *);
extern "C" int __stdcall native_unit_to_supply_y(MapObject *);
extern "C" int __stdcall native_unit_to_supply_layer(MapObject *);
extern "C" int __stdcall native_is_at_unit_to_supply(MapObject *);
extern "C" void __stdcall native_hold_unit_to_supply(MapObject *);
extern "C" CountedObject *__stdcall native_find_supply_building(MapObject *);
extern "C" unsigned __stdcall native_world_tick();
extern "C" void __stdcall native_add_mission_with_four_next(int, const char *, const char *, const char *,
                                                            int, int, int,
    int, int, int, int, int, int, int);
extern "C" void __stdcall native_add_mission_with_three_next(int, const char *, const char *, const char *,
                                                             int, int, int,
    int, int, int, int, int, int);
extern "C" void __stdcall native_add_mission_with_two_next(int, const char *, const char *, const char *, int,
                                                           int, int,
    int, int, int, int, int);
extern "C" void __stdcall native_add_mission_with_next(int, const char *, const char *, const char *, int,
                                                       int, int,
    int, int, int, int);
extern "C" void __stdcall native_add_mission(int, const char *, const char *, const char *, int, int, int,
    int, int, int);
extern "C" void __stdcall native_offer_mission(int, int);
extern "C" void __stdcall native_open_mission(int, int);
extern "C" void __stdcall native_offer_missions_matching(unsigned, unsigned, int);
extern "C" void __stdcall native_offer_missions_with_any(unsigned, int);
extern "C" void __stdcall native_open_missions_matching(unsigned, unsigned, int);
extern "C" void __stdcall native_open_missions_with_any(unsigned, int);
extern "C" int __stdcall native_has_open_mission_with_any(unsigned);
extern "C" int __stdcall native_has_offered_mission_with_any(unsigned);
extern "C" int __stdcall native_has_open_mission_matching(unsigned, unsigned);
extern "C" int __stdcall native_has_offered_mission_matching(unsigned, unsigned);
extern "C" int __stdcall native_next_mission(int, int);
extern "C" void __stdcall native_set_campaign_timer(int, int);
extern "C" int __stdcall native_is_mission_open(int);
extern "C" int __stdcall native_is_mission_offered(int);
extern "C" int __stdcall native_present_mission();
extern "C" void __stdcall native_load_mission(int, int);
extern "C" void __stdcall native_load_mission_for_player(int, int, int);
extern "C" void __stdcall native_show_player(int, int);
extern "C" void __stdcall native_make_player(int, int, int, const char *);
extern "C" void __stdcall native_show_film(const char *);
extern "C" void __stdcall native_show_message(const char *);
extern "C" void __stdcall native_end_game_with_film(const char *);
extern "C" void __stdcall native_set_can_choose_mission(int);
extern "C" void __stdcall native_set_levels_taking_part(int);
extern "C" void __stdcall native_keep_camera();
extern "C" void __stdcall native_restore_camera();
extern "C" void __stdcall native_keep_camera_of_view(int);
extern "C" void __stdcall native_restore_camera_of_view(int);
extern "C" void __stdcall native_put_camera(int, int, int, int, int, int, int);
extern "C" void __stdcall native_put_camera_of_view(int, int, int, int, int, int, int, int);
extern "C" void __stdcall native_send_camera(int, int, int, int, int, int, int, int, int);
extern "C" void __stdcall native_send_camera_of_view(int, int, int, int, int, int, int, int, int, int);
extern "C" int __stdcall open_level_bits();
extern "C" int __stdcall native_computer_level();
extern "C" void __stdcall native_set_time_of_day(int);
extern "C" void __stdcall native_set_campaign_meshes(int);
extern "C" int __stdcall native_campaign_meshes();
extern "C" int __stdcall native_money_sent_to_orbit();
extern "C" void __stdcall native_set_mission_outcome(int, unsigned);
extern "C" int __stdcall native_get_mission_outcome(int);
extern "C" void __stdcall native_call_event_in_all_scripts(int, int, int, int, int);
extern "C" void __stdcall native_put_player_camera(PlayerPart *, int, int, int, int, int, int);
extern "C" void __stdcall native_send_player_camera(PlayerPart *, int, int, int, int, int, int, int, int);
extern "C" CountedObject *__stdcall native_make_unit(PlayerPart *, int, int, int, const char *,
    const char *, const char *, const char *, const char *, const char *);
extern "C" CountedObject *__stdcall native_make_unit_with_shield(PlayerPart *, int, int, int, const char *,
    const char *, const char *, const char *, const char *, const char *, int);
extern "C" CountedObject *__stdcall native_put_at_tile(PlayerPart *, int, int, int, const char *,
    const char *, const char *, const char *, const char *, const char *);
extern "C" void __stdcall native_set_attack_group_units(PlayerPart *, int);
extern "C" void __stdcall native_set_air_attack_group_units(PlayerPart *, int);
extern "C" void __stdcall native_set_ship_attack_group_units(PlayerPart *, int);
extern "C" void __stdcall native_set_attack_group_count(PlayerPart *, int);
extern "C" void __stdcall native_set_ship_attack_group_count(PlayerPart *, int);
extern "C" void __stdcall native_set_air_attack_group_count(PlayerPart *, int);
extern "C" void __stdcall native_set_defence_group_count(PlayerPart *, int);
extern "C" void __stdcall native_set_ship_defence_group_count(PlayerPart *, int);
extern "C" void __stdcall native_set_air_defence_group_count(PlayerPart *, int);
extern "C" void __stdcall native_add_building_to_attack(PlayerPart *, CountedObject *);
extern "C" void __stdcall native_clear_buildings_to_attack(PlayerPart *);
extern "C" void __stdcall native_add_building_kind_to_attack(PlayerPart *, int);
extern "C" void __stdcall native_clear_building_kinds_to_attack(PlayerPart *);
extern "C" void __stdcall native_set_in_statistics(PlayerPart *, int);
extern "C" void __stdcall native_take_over_research(PlayerPart *, PlayerPart *);
extern "C" void __stdcall native_set_build_interval(PlayerPart *, int);
extern "C" int __stdcall native_build_interval(PlayerPart *);
extern "C" int __stdcall native_has_ai_feature_0(PlayerPart *);
extern "C" PlayerPart *__stdcall native_chosen_enemy_part(PlayerPart *);
extern "C" void __stdcall native_set_can_give_units(PlayerPart *, int);
extern "C" int __stdcall native_can_give_units(PlayerPart *);
extern "C" void __stdcall native_set_can_give_money(PlayerPart *, int);
extern "C" int __stdcall native_can_give_money(PlayerPart *);
extern "C" void __stdcall native_tell_campaign(int, int);
extern "C" void __stdcall native_set_resource_load(int);
extern "C" void __stdcall native_set_price_divisor(int);
extern "C" void __stdcall native_set_research_divisor(int);
extern "C" void __stdcall native_select_unit(CountedObject *, int);
extern "C" int __stdcall FUN_00630160(int, int);
extern "C" int __stdcall FUN_00667c90(int, int, int);
extern "C" int __stdcall GetAmmo(MapObject *);
extern "C" int __stdcall GetAmmo_111(MapObject *);
extern "C" int __stdcall GetBottom(Mission *);
extern "C" int __stdcall GetBuildingKind(CountedObject *);
extern "C" int __stdcall GetBuildingTypeRecyclePercent(PlayerPart *, int);
extern "C" int __stdcall GetDefaultUnitsRecyclePercent(PlayerPart *);
extern "C" int __stdcall GetElectronics(MapObject *);
extern "C" int __stdcall GetGoalState(Mission *, int);
extern "C" int __stdcall GetHP(MapObject *);
extern "C" int __stdcall GetHP_55(MapObject *);
extern "C" int __stdcall GetHeading(MapObject *);
extern "C" int __stdcall GetHighestPlayerNumber();
extern "C" int __stdcall GetIFF(PlayerPart *);
extern "C" int __stdcall GetLeft(Mission *);
extern "C" int __stdcall GetListSize(UnitList *);
extern "C" MapObject *__stdcall GetListUnit(UnitList *, int);
extern "C" int __stdcall GetMaxAmmo(MapObject *);
extern "C" int __stdcall GetMaxElectronics(MapObject *);
extern "C" int __stdcall GetMaxHP(MapObject *);
extern "C" int __stdcall GetMaxHP_54(MapObject *);
extern "C" int __stdcall GetMaxShield(MapObject *);
extern "C" int __stdcall GetMaxTemperature(MapObject *);
extern "C" int __stdcall GetMilitaryUnitsLimit(PlayerPart *);
extern "C" int __stdcall GetMissionTime(Mission *);
extern "C" int __stdcall GetMoney(PlayerPart *);
extern "C" int __stdcall GetMoneyCollectedByNow(PlayerPart *);
extern "C" int __stdcall GetMoneySentToBase(PlayerPart *);
extern "C" int __stdcall GetMoneySentToOrbit_1003(PlayerPart *);
extern "C" int __stdcall GetMoneySentToOrbit_440(PlayerPart *);
extern "C" const WCHAR *__stdcall GetName(PlayerPart *);
extern "C" int __stdcall GetNumber(PlayerPart *);
extern "C" int __stdcall GetNumberOfBuildings_456(PlayerPart *, int, int, int);
extern "C" int __stdcall GetNumberOfBuildings_457(PlayerPart *, int);
extern "C" int __stdcall GetNumberOfBuildings_458(PlayerPart *);
extern "C" int __stdcall GetNumberOfUnits_459(PlayerPart *, int, int, int);
extern "C" int __stdcall GetNumberOfUnits_460(PlayerPart *, int);
extern "C" int __stdcall GetNumberOfUnits_461(PlayerPart *);
extern "C" int __stdcall GetObjectRecyclePercent(CountedObject *);
extern "C" PlayerPart *__stdcall GetPlayer(Mission *, int);
extern "C" int __stdcall GetPointX(Mission *, unsigned);
extern "C" int __stdcall GetPointY(Mission *, unsigned);
extern "C" unsigned __stdcall GetPointZ(Mission *, unsigned);
extern "C" int __stdcall GetPositionX_303(UnitList *);
extern "C" int __stdcall GetPositionX_4(CActive *);
extern "C" int __stdcall GetPositionX_53(MapObject *);
extern "C" int __stdcall GetPositionY_3(CActive *);
extern "C" int __stdcall GetPositionY_302(UnitList *);
extern "C" int __stdcall GetPositionY_52(MapObject *);
extern "C" int __stdcall GetPositionZ_2(CActive *);
extern "C" int __stdcall GetPositionZ_301(UnitList *);
extern "C" int __stdcall GetPositionZ_51(MapObject *);
extern "C" int __stdcall GetRace(PlayerPart *);
extern "C" int __stdcall GetRight(Mission *);
extern "C" int __stdcall GetScriptData(PlayerPart *, int);
extern "C" CountedObject *__stdcall GetScriptUnit_467(PlayerPart *, int);
extern "C" void __stdcall GetScriptUnit_468(PlayerPart *, int, CountedObject *);
extern "C" int __stdcall GetShield(MapObject *);
extern "C" int __stdcall GetSideColor(PlayerPart *);
extern "C" int __stdcall GetStartingPointX(PlayerPart *);
extern "C" int __stdcall GetStartingPointY(PlayerPart *);
extern "C" int __stdcall GetTemperature(MapObject *);
extern "C" int __stdcall GetTerrainType(Mission *);
extern "C" int __stdcall GetTop(Mission *);
extern "C" int __stdcall GetUnitPlayerNumber(CActive *);
extern "C" CountedObject *__stdcall GetUnit_878(Mission *, int, int, int);
extern "C" CountedObject *__stdcall GetUnit_879(Mission *, int, int);
extern "C" int __stdcall GetWorldNum(Mission *);
extern "C" void __stdcall GiveAllBuildingsTo_463(PlayerPart *, PlayerPart *, int, int, int);
extern "C" void __stdcall GiveAllBuildingsTo_464(PlayerPart *, PlayerPart *);
extern "C" void __stdcall GiveAllUnitsTo_465(PlayerPart *, PlayerPart *, int, int, int);
extern "C" void __stdcall GiveAllUnitsTo_466(PlayerPart *, PlayerPart *);
extern "C" void __stdcall GiveTo(PlayerPart *, PlayerPart *, CActive *);
extern "C" void __stdcall HideArea(Mission *, unsigned, int, int, int, int);
extern "C" int __stdcall IsAlly(PlayerPart *, PlayerPart *);
extern "C" int __stdcall IsBuilding(CountedObject *);
extern "C" int __stdcall IsCommandDisabled(PlayerPart *, int);
extern "C" int __stdcall IsCommandEnabled(PlayerPart *, int);
extern "C" int __stdcall IsEnemy(PlayerPart *, PlayerPart *);
extern "C" int __stdcall IsGoalEnabled(Mission *, int);
extern "C" int __stdcall IsInList(UnitList *, CountedObject *);
extern "C" int __stdcall IsInWorld(MapObject *, int);
extern "C" int __stdcall IsMoving_306(UnitList *);
extern "C" int __stdcall IsMoving_59(MapObject *);
extern "C" int __stdcall IsNeutral(PlayerPart *, PlayerPart *);
extern "C" int __stdcall IsPlayer(int);
extern "C" int __stdcall IsPointLocated_449(PlayerPart *, int, int);
extern "C" int __stdcall IsPointLocated_450(PlayerPart *, int, int, int);
extern "C" int __stdcall IsWaiting(MapObject *);
extern "C" void __stdcall KillArea(Mission *, unsigned, int, int, int, int);
extern "C" void __stdcall FUN_004a7da0();
extern "C" int __stdcall native_is_on_ground(MapObject *);
extern "C" int __stdcall native_can_be_transported(MapObject *);
extern "C" int __stdcall native_can_weapon_hit_ground(MapObject *, int);
extern "C" void __stdcall native_find_units_around(MapObject *, int, int, int, int, int, int, int);
extern "C" int __stdcall native_find_artefact_in_sight(MapObject *, int);
extern "C" int __stdcall native_find_nearest_artefact(MapObject *, int, int);
extern "C" int __stdcall native_found_object_x(MapObject *);
extern "C" int __stdcall native_found_object_y(MapObject *);
extern "C" int __stdcall native_found_object_layer(MapObject *);
extern "C" int __stdcall native_list_weapon_waits_for_ammunition(UnitList *, int, int);
extern "C" int __stdcall LS_004c69c0(UnitList *, int, int);
extern "C" int __stdcall LS_004c6a00(UnitList *, int, int);
extern "C" int __stdcall native_can_capture_vehicles(MapObject *);
extern "C" int __stdcall native_can_capture_buildings(MapObject *);
extern "C" int __stdcall native_can_paint(MapObject *);
extern "C" int __stdcall native_can_improve(MapObject *);
extern "C" int __stdcall native_is_transporter(MapObject *);
extern "C" int __stdcall native_is_carried(MapObject *);
extern "C" void __stdcall native_set_script_name(MapObject *, const char *);
extern "C" const WCHAR *__stdcall native_script_name(MapObject *);
extern "C" void __stdcall native_take_unit_at(MapObject *, int, int, int);
extern "C" void __stdcall native_put_unit_at(MapObject *, int, int, int);
extern "C" void __stdcall native_drop_unit_at(MapObject *, int, int, int);
extern "C" int __stdcall native_is_taking_unit(MapObject *);
extern "C" int __stdcall native_is_putting_unit(MapObject *);
extern "C" int __stdcall native_is_dropping_unit(MapObject *);
extern "C" int __stdcall native_carries_unit(MapObject *);
extern "C" int __stdcall native_can_put_unit_at(MapObject *, int, int, int);
extern "C" int __stdcall native_can_take_unit_at(MapObject *, int, int, int);
extern "C" int __stdcall native_find_tile_to_put(MapObject *, int, int, int, int);
extern "C" int __stdcall native_found_put_tile_x(MapObject *);
extern "C" int __stdcall native_found_put_tile_y(MapObject *);
extern "C" int __stdcall native_found_put_tile_layer(MapObject *);
extern "C" void __stdcall native_set_taking_tile(MapObject *, int, int, int);
extern "C" void __stdcall native_clear_taking_tile(MapObject *);
extern "C" void __stdcall native_set_putting_tile(MapObject *, int, int, int);
extern "C" void __stdcall native_clear_putting_tile(MapObject *);
extern "C" void __stdcall native_keep_progress_for_levels(int);
extern "C" void __stdcall native_hide_progress_after_level();
extern "C" void __stdcall native_keep_briefing_picture();
extern "C" int __stdcall native_colour_of_player(int);
extern "C" void __stdcall native_set_colour_of_player(int, int);
extern "C" void __stdcall native_enable_map_clicks(int);
extern "C" void __stdcall native_enable_view_mouse(int);
extern "C" void __stdcall native_play_track(const char *);
extern "C" void __stdcall native_play_sound(const char *);
extern "C" void __stdcall native_play_sound_at_volume(const char *, int);
extern "C" void __stdcall native_forbid_commands(unsigned, int);
extern "C" void __stdcall native_set_script_unit(PlayerPart *, int, CountedObject *, int);
extern "C" void __stdcall native_set_script_by_name(CountedObject *, const char *);
extern "C" void __stdcall native_set_starting_place_distance(PlayerPart *, int);
extern "C" int __stdcall native_starting_place_distance(PlayerPart *);
extern "C" void __stdcall native_show_area_of_kinds(Mission *, unsigned, int, int, int, int, int);
extern "C" void __stdcall Land(MapObject *);
extern "C" void __stdcall Lighting(Mission *, int, int, int);
extern "C" void __stdcall Meteor(Mission *, int, int, int);
extern "C" void __stdcall MeteorRain(Mission *, int, int, int, int, int, int, int, int);
extern "C" void __stdcall MoveToObject(MapObject *, CountedObject *);
extern "C" void __stdcall MoveToPoint(MapObject *, int, int, int);
extern "C" int __stdcall PointExist(Mission *, unsigned);
extern "C" void __stdcall PrintNumber(int);
extern "C" void __stdcall PrintString(const char *);
extern "C" void __stdcall Rain(Mission *, int, int, int, int, int, int, int);
extern "C" int __stdcall Random(int);
extern "C" void __stdcall RegenerateAmmo(CountedObject *);
extern "C" void __stdcall RegenerateElectronics(CountedObject *);
extern "C" void __stdcall RegenerateHP(CountedObject *);
extern "C" void __stdcall RegenerateShield(CountedObject *);
extern "C" void __stdcall RegenerateTemperature(CountedObject *);
extern "C" void __stdcall RegisterGoal_734(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_735(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_736(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_737(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_738(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_739(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_740(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_741(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_742(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_743(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_744(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_745(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_746(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_747(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_748(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_749(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall RegisterGoal_750(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_751(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_752(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_753(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_754(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_755(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_756(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_757(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_758(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_759(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_760(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_761(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_762(Mission *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_763(Mission *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_764(Mission *, int, const char *, const WCHAR *, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_765(Mission *, int, const char *, const WCHAR *, int,
    int, int, int, int);
extern "C" void __stdcall RegisterGoal_766(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_767(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_768(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_769(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_770(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_771(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_772(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_773(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_774(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_775(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_776(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_777(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_778(Mission *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_779(Mission *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_780(Mission *, int, const char *, int, const WCHAR *,
    int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_781(Mission *, int, const char *, int, const WCHAR *,
    int, int, int, int);
extern "C" void __stdcall RegisterGoal_782(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_783(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_784(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_785(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_786(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_787(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_788(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_789(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_790(Mission *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_791(Mission *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_792(Mission *, int, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_793(Mission *, int, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_794(Mission *, int, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_795(Mission *, int, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_796(Mission *, int, const char *, int, int, int, int,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_797(Mission *, int, const char *, int, int, int, int,
    int, int);
extern "C" void __stdcall RegisterGoal_798(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_799(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_800(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_801(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_802(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_803(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_804(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_805(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_806(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_807(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_808(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_809(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_810(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_811(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_812(Mission *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_813(Mission *, int, const char *, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall RegisterGoal_814(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_815(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_816(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_817(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_818(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_819(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_820(Mission *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_821(Mission *, int, const char *, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall RegisterGoal_822(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_823(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_824(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_825(Mission *, int, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_826(Mission *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_827(Mission *, int, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_828(Mission *, int, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_829(Mission *, int, const char *, int, int, int, int,
    int);
extern "C" void __stdcall RegisterGoal_830(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_831(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_832(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_833(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_834(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_835(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_836(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_837(Mission *, int, const char *, const WCHAR *, int,
    int, int);
extern "C" void __stdcall RegisterGoal_838(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_839(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_840(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_841(Mission *, int, const char *, int, const WCHAR *,
    int, int);
extern "C" void __stdcall RegisterGoal_842(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_843(Mission *, int, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_844(Mission *, int, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_845(Mission *, int, const char *, int, int, int, int);
extern "C" void __stdcall RegisterGoal_846(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_847(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_848(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_849(Mission *, int, const char *, const WCHAR *, int,
    int);
extern "C" void __stdcall RegisterGoal_850(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_851(Mission *, int, const char *, int, const WCHAR *,
    int);
extern "C" void __stdcall RegisterGoal_852(Mission *, int, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_853(Mission *, int, const char *, int, int, int);
extern "C" void __stdcall RegisterGoal_854(Mission *, int, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_855(Mission *, int, const char *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_856(Mission *, int, const char *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_857(Mission *, int, const char *, int, int);
extern "C" void __stdcall RegisterGoal_858(Mission *, int, const char *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_859(Mission *, int, const char *, int);
extern "C" void __stdcall RegisterGoal_862(Mission *, int, const char *);
extern "C" void __stdcall Repaint(CountedObject *, PlayerPart *);
extern "C" void __stdcall RepeatRecordExecution(CountedObject *);
extern "C" int __stdcall ResourcesLeftInMoney(Mission *);
extern "C" void __stdcall RussianAttack_420(PlayerPart *, CountedObject *);
extern "C" void __stdcall RussianAttack_423(PlayerPart *, int, int, int);
extern "C" void __stdcall ScriptHelper_Hold(CountedObject *);
extern "C" void __stdcall ScriptHelper_Release(CountedObject *);
extern "C" void __stdcall ScriptHelper_SerializeCounted(ADDRESS_FIELD(CountedObject) *);
extern "C" void __stdcall ScriptHelper_SerializeInt(int *);
extern "C" void __stdcall ScriptHelper_SerializePlayer(ADDRESS_FIELD(CountedObject) *);
extern "C" void __stdcall SetAIScript(PlayerPart *, const char *);
extern "C" void __stdcall SetAlly(PlayerPart *, PlayerPart *);
extern "C" void __stdcall SetBuildingTypeRecyclePercent(PlayerPart *, int, int);
extern "C" void __stdcall SetConsoleText(Mission *, const char *);
extern "C" void __stdcall SetConsoleText2_481(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_482(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_483(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_484(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_485(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_486(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_487(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_488(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_489(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_490(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_491(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_492(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_493(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_494(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_495(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_496(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleText2_497(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_498(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_499(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_500(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_501(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_502(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_503(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_504(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_505(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_506(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_507(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_508(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_509(Mission *, const char *, const WCHAR *, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_510(Mission *, const char *, const WCHAR *, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_511(Mission *, const char *, const WCHAR *, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_512(Mission *, const char *, const WCHAR *, int,
    int, int, int, int);
extern "C" void __stdcall SetConsoleText2_513(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_514(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_515(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_516(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_517(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_518(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_519(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_520(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_521(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_522(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_523(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_524(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_525(Mission *, const char *, int, const WCHAR *,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_526(Mission *, const char *, int, const WCHAR *,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_527(Mission *, const char *, int, const WCHAR *,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_528(Mission *, const char *, int, const WCHAR *,
    int, int, int, int);
extern "C" void __stdcall SetConsoleText2_529(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_530(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_531(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_532(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_533(Mission *, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_534(Mission *, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_535(Mission *, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_536(Mission *, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_537(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_538(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_539(Mission *, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_540(Mission *, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_541(Mission *, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_542(Mission *, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_543(Mission *, const char *, int, int, int, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_544(Mission *, const char *, int, int, int, int,
    int, int);
extern "C" void __stdcall SetConsoleText2_545(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_546(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_547(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_548(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_549(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_550(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_551(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_552(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_553(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_554(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_555(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_556(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_557(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_558(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_559(Mission *, const char *, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_560(Mission *, const char *, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall SetConsoleText2_561(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_562(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_563(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_564(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_565(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_566(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_567(Mission *, const char *, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_568(Mission *, const char *, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall SetConsoleText2_569(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_570(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_571(Mission *, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_572(Mission *, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_573(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_574(Mission *, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_575(Mission *, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_576(Mission *, const char *, int, int, int, int,
    int);
extern "C" void __stdcall SetConsoleText2_577(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_578(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_579(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_580(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_581(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_582(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_583(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_584(Mission *, const char *, const WCHAR *, int,
    int, int);
extern "C" void __stdcall SetConsoleText2_585(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_586(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_587(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_588(Mission *, const char *, int, const WCHAR *,
    int, int);
extern "C" void __stdcall SetConsoleText2_589(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_590(Mission *, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_591(Mission *, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_592(Mission *, const char *, int, int, int, int);
extern "C" void __stdcall SetConsoleText2_593(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_594(Mission *, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_595(Mission *, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_596(Mission *, const char *, const WCHAR *, int,
    int);
extern "C" void __stdcall SetConsoleText2_597(Mission *, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_598(Mission *, const char *, int, const WCHAR *,
    int);
extern "C" void __stdcall SetConsoleText2_599(Mission *, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_600(Mission *, const char *, int, int, int);
extern "C" void __stdcall SetConsoleText2_601(Mission *, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_602(Mission *, const char *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_603(Mission *, const char *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_604(Mission *, const char *, int, int);
extern "C" void __stdcall SetConsoleText2_605(Mission *, const char *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_606(Mission *, const char *, int);
extern "C" void __stdcall SetConsoleTextCol(Mission *, int, const char *);
extern "C" void __stdcall SetConsoleTextCol2_1009(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1010(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1011(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1012(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1013(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1014(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1015(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1016(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1017(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1018(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1019(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1020(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1021(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1022(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1023(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1024(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1025(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1026(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1027(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1028(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1029(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1030(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1031(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1032(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1033(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1034(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1035(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1036(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1037(Mission *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1038(Mission *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1039(Mission *, int, const char *,
    const WCHAR *, int, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1040(Mission *, int, const char *,
    const WCHAR *, int, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1041(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1042(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1043(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1044(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1045(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1046(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1047(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1048(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1049(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1050(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1051(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1052(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1053(Mission *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1054(Mission *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1055(Mission *, int, const char *, int,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1056(Mission *, int, const char *, int,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1057(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1058(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1059(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1060(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1061(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1062(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1063(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1064(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1065(Mission *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1066(Mission *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1067(Mission *, int, const char *, int, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1068(Mission *, int, const char *, int, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1069(Mission *, int, const char *, int, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1070(Mission *, int, const char *, int, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1071(Mission *, int, const char *, int, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1072(Mission *, int, const char *, int, int,
    int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1073(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1074(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1075(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1076(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1077(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1078(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1079(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1080(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1081(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1082(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1083(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1084(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1085(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1086(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1087(Mission *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1088(Mission *, int, const char *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1089(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1090(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1091(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1092(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1093(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1094(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1095(Mission *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1096(Mission *, int, const char *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1097(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1098(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1099(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1100(Mission *, int, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1101(Mission *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1102(Mission *, int, const char *, int, int,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1103(Mission *, int, const char *, int, int,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1104(Mission *, int, const char *, int, int,
    int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1105(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1106(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1107(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1108(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1109(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1110(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1111(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1112(Mission *, int, const char *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1113(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1114(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1115(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1116(Mission *, int, const char *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1117(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1118(Mission *, int, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1119(Mission *, int, const char *, int, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1120(Mission *, int, const char *, int, int,
    int, int);
extern "C" void __stdcall SetConsoleTextCol2_1121(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1122(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1123(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1124(Mission *, int, const char *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1125(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1126(Mission *, int, const char *, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1127(Mission *, int, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1128(Mission *, int, const char *, int, int,
    int);
extern "C" void __stdcall SetConsoleTextCol2_1129(Mission *, int, const char *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1130(Mission *, int, const char *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_1131(Mission *, int, const char *, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1132(Mission *, int, const char *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_1133(Mission *, int, const char *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_1134(Mission *, int, const char *, int);
extern "C" void __stdcall SetDefaultUnitsRecyclePercent(PlayerPart *, int);
extern "C" void __stdcall SetEnemy(PlayerPart *, PlayerPart *);
extern "C" void __stdcall SetGoalState(Mission *, int, int);
extern "C" void __stdcall SetMilitaryUnitsLimit(PlayerPart *, int);
extern "C" void __stdcall SetMoney(PlayerPart *, int);
extern "C" void __stdcall SetName(PlayerPart *, const char *);
extern "C" void __stdcall SetNeutral(PlayerPart *, PlayerPart *);
extern "C" void __stdcall SetObjectRecyclePercent(CountedObject *, int);
extern "C" void __stdcall SetPointToAssemble(PlayerPart *, int, int, int, int);
extern "C" void __stdcall SetPointToAvoid(PlayerPart *, int, int, int, int);
extern "C" void __stdcall SetPointToGuard(PlayerPart *, int, int, int, int);
extern "C" void __stdcall SetPointToQuarter(PlayerPart *, int, int, int, int);
extern "C" void __stdcall SetScriptData(PlayerPart *, int, int);
extern "C" void __stdcall SetSideColor(PlayerPart *, int);
extern "C" void __stdcall SetTimer(Mission *, int, int);
extern "C" void __stdcall ShowArea(Mission *, unsigned, int, int, int, int);
extern "C" void __stdcall Snow(Mission *, int, int, int, int, int, int, int);
extern "C" void __stdcall SoldBuilding(CountedObject *);
extern "C" void __stdcall StopMoving_305(UnitList *);
extern "C" void __stdcall StopMoving_63(MapObject *);
extern "C" void __stdcall Storm(Mission *, int, int, int, int, int, int, int, int, int);
extern "C" void __stdcall SwapListUnits(UnitList *, int, int);
extern "C" void __stdcall Victory(PlayerPart *);
extern "C" void __stdcall Wait(MapObject *, int);
extern "C" void __stdcall Wind(Mission *, int, int, int, int, int);

#endif
