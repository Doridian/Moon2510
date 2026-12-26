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
extern "C" void __stdcall AddBriefing_814(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_815(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_816(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_817(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_818(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_819(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_820(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_821(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_822(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_823(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_824(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_825(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_826(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_827(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_828(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_829(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall AddBriefing_830(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_831(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_832(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_833(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_834(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_835(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_836(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_837(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_838(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_839(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_840(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_841(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_842(Mission *, const char *, const WCHAR *, int, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_843(Mission *, const char *, const WCHAR *, int, int,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_844(Mission *, const char *, const WCHAR *, int, int,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_845(Mission *, const char *, const WCHAR *, int, int,
    int, int, int);
extern "C" void __stdcall AddBriefing_846(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_847(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_848(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_849(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_850(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_851(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_852(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_853(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_854(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_855(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_856(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_857(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_858(Mission *, const char *, int, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_859(Mission *, const char *, int, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_860(Mission *, const char *, int, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_861(Mission *, const char *, int, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall AddBriefing_862(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_863(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_864(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_865(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_866(Mission *, const char *, int, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_867(Mission *, const char *, int, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_868(Mission *, const char *, int, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_869(Mission *, const char *, int, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall AddBriefing_870(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_871(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_872(Mission *, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_873(Mission *, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_874(Mission *, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_875(Mission *, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_876(Mission *, const char *, int, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_877(Mission *, const char *, int, int, int, int, int,
    int);
extern "C" void __stdcall AddBriefing_878(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_879(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_880(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_881(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_882(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_883(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_884(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_885(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall AddBriefing_886(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_887(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_888(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_889(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_890(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_891(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_892(Mission *, const char *, const WCHAR *, int, int,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_893(Mission *, const char *, const WCHAR *, int, int,
    int, int);
extern "C" void __stdcall AddBriefing_894(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_895(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_896(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_897(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_898(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_899(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_900(Mission *, const char *, int, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_901(Mission *, const char *, int, const WCHAR *, int,
    int, int);
extern "C" void __stdcall AddBriefing_902(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_903(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_904(Mission *, const char *, int, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall AddBriefing_905(Mission *, const char *, int, int, const WCHAR *,
    int, int);
extern "C" void __stdcall AddBriefing_906(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_907(Mission *, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_908(Mission *, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_909(Mission *, const char *, int, int, int, int, int);
extern "C" void __stdcall AddBriefing_910(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_911(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_912(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_913(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_914(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_915(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_916(Mission *, const char *, const WCHAR *, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_917(Mission *, const char *, const WCHAR *, int, int,
    int);
extern "C" void __stdcall AddBriefing_918(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_919(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_920(Mission *, const char *, int, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_921(Mission *, const char *, int, const WCHAR *, int,
    int);
extern "C" void __stdcall AddBriefing_922(Mission *, const char *, int, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_923(Mission *, const char *, int, int, const WCHAR *,
    int);
extern "C" void __stdcall AddBriefing_924(Mission *, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_925(Mission *, const char *, int, int, int, int);
extern "C" void __stdcall AddBriefing_926(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall AddBriefing_927(Mission *, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall AddBriefing_928(Mission *, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_929(Mission *, const char *, const WCHAR *, int, int);
extern "C" void __stdcall AddBriefing_930(Mission *, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_931(Mission *, const char *, int, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_932(Mission *, const char *, int, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_933(Mission *, const char *, int, int, int);
extern "C" void __stdcall AddBriefing_934(Mission *, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall AddBriefing_935(Mission *, const char *, const WCHAR *, int);
extern "C" void __stdcall AddBriefing_936(Mission *, const char *, int, const WCHAR *);
extern "C" void __stdcall AddBriefing_937(Mission *, const char *, int, int);
extern "C" void __stdcall AddBriefing_938(Mission *, const char *, const WCHAR *);
extern "C" void __stdcall AddBriefing_939(Mission *, const char *, int);
extern "C" void __stdcall AddBriefing_1071(Mission *, const char *);
extern "C" void __stdcall AddMoney(PlayerPart *, int);
extern "C" void __stdcall AddResearch(PlayerPart *, const char *);
extern "C" void __stdcall AddUnitToSpecialTab(PlayerPart *, CountedObject *, int, int);
extern "C" void __stdcall Attack_492(PlayerPart *, CountedObject *);
extern "C" void __stdcall Attack_493(PlayerPart *, int, int, int);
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
extern "C" void __stdcall EnableEndMissionButton_1087(Mission *, int, int);
extern "C" void __stdcall EnableEndMissionButton_1088(Mission *, int);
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
extern "C" int __stdcall FUN_004b7290(MapObject *, int);
extern "C" void __stdcall native_fire_weapon_at_object(MapObject *, int, CountedObject *, int);
extern "C" void __stdcall native_fire_weapon_at_tile(MapObject *, int, int, int, int, int);
extern "C" int __stdcall native_check_shot_at_object(MapObject *, int, CountedObject *);
extern "C" int __stdcall native_check_shot_at_tile(MapObject *, int, int, int, int);
extern "C" void __stdcall native_set_weapon_seeks_targets(MapObject *, int, int);
extern "C" void __stdcall native_clear_weapon_target(MapObject *, int);
extern "C" int __stdcall native_weapon_waits_for_ammunition(MapObject *, int);
extern "C" int __stdcall FUN_004b7800(MapObject *, int);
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
extern "C" int __stdcall FUN_004c6660(UnitList *, int, int);
extern "C" void __stdcall native_fire_weapon_at_object_of(UnitList *, int, int, CountedObject *, int);
extern "C" void __stdcall native_list_fire_weapon_at_tile(UnitList *, int, int, int, int, int, int);
extern "C" int __stdcall native_list_check_shot_at_object(UnitList *, int, int, CountedObject *);
extern "C" int __stdcall native_list_check_shot_at_tile(UnitList *, int, int, int, int, int);
extern "C" void __stdcall native_list_set_weapon_seeks_targets(UnitList *, int, int, int);
extern "C" void __stdcall native_list_clear_weapon_target(UnitList *, int, int);
extern "C" void __stdcall native_take_unit(UnitList *, CountedObject *);
extern "C" void __stdcall native_let_go_of_unit(UnitList *, CountedObject *);
extern "C" void __stdcall native_send_to_places(UnitList *, int, int, int);
extern "C" void __stdcall FUN_00479fe0(UnitList *, int, int);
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
extern "C" void __stdcall FUN_006ccd70(int);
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
extern "C" int __stdcall FUN_00479f90(int, int);
extern "C" int __stdcall FUN_00479fd0(int, int, int);
extern "C" int __stdcall GetAmmo(MapObject *);
extern "C" int __stdcall GetAmmo_132(MapObject *);
extern "C" int __stdcall GetBottom(Mission *);
extern "C" int __stdcall GetBuildingKind(CountedObject *);
extern "C" int __stdcall GetBuildingTypeRecyclePercent(PlayerPart *, int);
extern "C" int __stdcall GetDefaultUnitsRecyclePercent(PlayerPart *);
extern "C" int __stdcall GetElectronics(MapObject *);
extern "C" int __stdcall GetGoalState(Mission *, int);
extern "C" int __stdcall GetHP(MapObject *);
extern "C" int __stdcall GetHP_69(MapObject *);
extern "C" int __stdcall GetHeading(MapObject *);
extern "C" int __stdcall GetHighestPlayerNumber();
extern "C" int __stdcall GetIFF(PlayerPart *);
extern "C" int __stdcall GetLeft(Mission *);
extern "C" int __stdcall GetListSize(UnitList *);
extern "C" MapObject *__stdcall GetListUnit(UnitList *, int);
extern "C" int __stdcall GetMaxAmmo(MapObject *);
extern "C" int __stdcall GetMaxElectronics(MapObject *);
extern "C" int __stdcall GetMaxHP(MapObject *);
extern "C" int __stdcall GetMaxHP_68(MapObject *);
extern "C" int __stdcall GetMaxShield(MapObject *);
extern "C" int __stdcall GetMaxTemperature(MapObject *);
extern "C" int __stdcall GetMilitaryUnitsLimit(PlayerPart *);
extern "C" int __stdcall GetMissionTime(Mission *);
extern "C" int __stdcall GetMoney(PlayerPart *);
extern "C" int __stdcall GetMoneyCollectedByNow(PlayerPart *);
extern "C" int __stdcall GetMoneySentToBase(PlayerPart *);
extern "C" int __stdcall GetMoneySentToOrbit_465(PlayerPart *);
extern "C" int __stdcall GetMoneySentToOrbit_521(PlayerPart *);
extern "C" const WCHAR *__stdcall GetName(PlayerPart *);
extern "C" int __stdcall GetNumber(PlayerPart *);
extern "C" int __stdcall GetNumberOfBuildings_537(PlayerPart *, int, int, int);
extern "C" int __stdcall GetNumberOfBuildings_538(PlayerPart *, int);
extern "C" int __stdcall GetNumberOfBuildings_539(PlayerPart *);
extern "C" int __stdcall GetNumberOfUnits_540(PlayerPart *, int, int, int);
extern "C" int __stdcall GetNumberOfUnits_541(PlayerPart *, int);
extern "C" int __stdcall GetNumberOfUnits_542(PlayerPart *);
extern "C" int __stdcall GetObjectRecyclePercent(CountedObject *);
extern "C" PlayerPart *__stdcall GetPlayer(Mission *, int);
extern "C" int __stdcall GetPointX(Mission *, unsigned);
extern "C" int __stdcall GetPointY(Mission *, unsigned);
extern "C" unsigned __stdcall GetPointZ(Mission *, unsigned);
extern "C" int __stdcall GetPositionX_347(UnitList *);
extern "C" int __stdcall GetPositionX_4(CActive *);
extern "C" int __stdcall GetPositionX_67(MapObject *);
extern "C" int __stdcall GetPositionY_3(CActive *);
extern "C" int __stdcall GetPositionY_346(UnitList *);
extern "C" int __stdcall GetPositionY_66(MapObject *);
extern "C" int __stdcall GetPositionZ_2(CActive *);
extern "C" int __stdcall GetPositionZ_345(UnitList *);
extern "C" int __stdcall GetPositionZ_65(MapObject *);
extern "C" int __stdcall GetRace(PlayerPart *);
extern "C" int __stdcall GetRight(Mission *);
extern "C" int __stdcall GetScriptData(PlayerPart *, int);
extern "C" CountedObject *__stdcall GetScriptUnit_548(PlayerPart *, int);
extern "C" void __stdcall GetScriptUnit_550(PlayerPart *, int, CountedObject *);
extern "C" int __stdcall GetShield(MapObject *);
extern "C" int __stdcall GetSideColor(PlayerPart *);
extern "C" int __stdcall GetStartingPointX(PlayerPart *);
extern "C" int __stdcall GetStartingPointY(PlayerPart *);
extern "C" int __stdcall GetTemperature(MapObject *);
extern "C" int __stdcall GetTerrainType(Mission *);
extern "C" int __stdcall GetTop(Mission *);
extern "C" int __stdcall GetUnitPlayerNumber(CActive *);
extern "C" CountedObject *__stdcall GetUnit_1093(Mission *, int, int, int);
extern "C" CountedObject *__stdcall GetUnit_1094(Mission *, int, int);
extern "C" int __stdcall GetWorldNum(Mission *);
extern "C" void __stdcall GiveAllBuildingsTo_544(PlayerPart *, PlayerPart *, int, int, int);
extern "C" void __stdcall GiveAllBuildingsTo_545(PlayerPart *, PlayerPart *);
extern "C" void __stdcall GiveAllUnitsTo_546(PlayerPart *, PlayerPart *, int, int, int);
extern "C" void __stdcall GiveAllUnitsTo_547(PlayerPart *, PlayerPart *);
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
extern "C" int __stdcall IsMoving_350(UnitList *);
extern "C" int __stdcall IsMoving_73(MapObject *);
extern "C" int __stdcall IsNeutral(PlayerPart *, PlayerPart *);
extern "C" int __stdcall IsPlayer(int);
extern "C" int __stdcall IsPointLocated_530(PlayerPart *, int, int);
extern "C" int __stdcall IsPointLocated_531(PlayerPart *, int, int, int);
extern "C" int __stdcall IsWaiting(MapObject *);
extern "C" void __stdcall KillArea(Mission *, unsigned, int, int, int, int);
extern "C" void __stdcall FUN_00479fc0_twin();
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
extern "C" int __stdcall FUN_004c69c0(UnitList *, int, int);
extern "C" int __stdcall FUN_004c6a00(UnitList *, int, int);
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
extern "C" void __stdcall RegisterGoal_940(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_941(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_942(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_943(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_944(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_945(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_946(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_947(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_948(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_949(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_950(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_951(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_952(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_953(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_954(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_955(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall RegisterGoal_956(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_957(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_958(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_959(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_960(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_961(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_962(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_963(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_964(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_965(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_966(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_967(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_968(Mission *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_969(Mission *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_970(Mission *, int, const char *, const WCHAR *, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_971(Mission *, int, const char *, const WCHAR *, int,
    int, int, int, int);
extern "C" void __stdcall RegisterGoal_972(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_973(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_974(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_975(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_976(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_977(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_978(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_979(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_980(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_981(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_982(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_983(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_984(Mission *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_985(Mission *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_986(Mission *, int, const char *, int, const WCHAR *,
    int, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_987(Mission *, int, const char *, int, const WCHAR *,
    int, int, int, int);
extern "C" void __stdcall RegisterGoal_988(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_989(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_990(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_991(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_992(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_993(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_994(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_995(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_996(Mission *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_997(Mission *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_998(Mission *, int, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_999(Mission *, int, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_1000(Mission *, int, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1001(Mission *, int, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1002(Mission *, int, const char *, int, int, int, int,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1003(Mission *, int, const char *, int, int, int, int,
    int, int);
extern "C" void __stdcall RegisterGoal_1004(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1005(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1006(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1007(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_1008(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1009(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1010(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1011(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall RegisterGoal_1012(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1013(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1014(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1015(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_1016(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1017(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1018(Mission *, int, const char *, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1019(Mission *, int, const char *, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall RegisterGoal_1020(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1021(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1022(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1023(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_1024(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1025(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1026(Mission *, int, const char *, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1027(Mission *, int, const char *, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall RegisterGoal_1028(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1029(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1030(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1031(Mission *, int, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_1032(Mission *, int, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1033(Mission *, int, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1034(Mission *, int, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_1035(Mission *, int, const char *, int, int, int, int,
    int);
extern "C" void __stdcall RegisterGoal_1036(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1037(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1038(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1039(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall RegisterGoal_1040(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1041(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1042(Mission *, int, const char *, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1043(Mission *, int, const char *, const WCHAR *, int,
    int, int);
extern "C" void __stdcall RegisterGoal_1044(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1045(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1046(Mission *, int, const char *, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1047(Mission *, int, const char *, int, const WCHAR *,
    int, int);
extern "C" void __stdcall RegisterGoal_1048(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1049(Mission *, int, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1050(Mission *, int, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_1051(Mission *, int, const char *, int, int, int, int);
extern "C" void __stdcall RegisterGoal_1052(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1053(Mission *, int, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1054(Mission *, int, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_1055(Mission *, int, const char *, const WCHAR *, int,
    int);
extern "C" void __stdcall RegisterGoal_1056(Mission *, int, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_1057(Mission *, int, const char *, int, const WCHAR *,
    int);
extern "C" void __stdcall RegisterGoal_1058(Mission *, int, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_1059(Mission *, int, const char *, int, int, int);
extern "C" void __stdcall RegisterGoal_1060(Mission *, int, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall RegisterGoal_1061(Mission *, int, const char *, const WCHAR *, int);
extern "C" void __stdcall RegisterGoal_1062(Mission *, int, const char *, int, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1063(Mission *, int, const char *, int, int);
extern "C" void __stdcall RegisterGoal_1064(Mission *, int, const char *, const WCHAR *);
extern "C" void __stdcall RegisterGoal_1065(Mission *, int, const char *, int);
extern "C" void __stdcall RegisterGoal_1072(Mission *, int, const char *);
extern "C" void __stdcall Repaint(CountedObject *, PlayerPart *);
extern "C" void __stdcall RepeatRecordExecution(CountedObject *);
extern "C" int __stdcall ResourcesLeftInMoney(Mission *);
extern "C" void __stdcall RussianAttack_491(PlayerPart *, CountedObject *);
extern "C" void __stdcall RussianAttack_494(PlayerPart *, int, int, int);
extern "C" void __stdcall ScriptHelper_Hold(CountedObject *);
extern "C" void __stdcall ScriptHelper_Release(CountedObject *);
extern "C" void __stdcall ScriptHelper_SerializeCounted(ADDRESS_FIELD(CountedObject) *);
extern "C" void __stdcall ScriptHelper_SerializeInt(int *);
extern "C" void __stdcall ScriptHelper_SerializePlayer(ADDRESS_FIELD(CountedObject) *);
extern "C" void __stdcall SetAIScript(PlayerPart *, const char *);
extern "C" void __stdcall SetAlly(PlayerPart *, PlayerPart *);
extern "C" void __stdcall SetBuildingTypeRecyclePercent(PlayerPart *, int, int);
extern "C" void __stdcall SetConsoleText(Mission *, const char *);
extern "C" void __stdcall SetConsoleText2_688(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_689(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_690(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_691(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_692(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_693(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_694(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_695(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_696(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_697(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_698(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_699(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_700(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_701(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_702(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_703(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleText2_704(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_705(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_706(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_707(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_708(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_709(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_710(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_711(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_712(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_713(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_714(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_715(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_716(Mission *, const char *, const WCHAR *, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_717(Mission *, const char *, const WCHAR *, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_718(Mission *, const char *, const WCHAR *, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_719(Mission *, const char *, const WCHAR *, int,
    int, int, int, int);
extern "C" void __stdcall SetConsoleText2_720(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_721(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_722(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_723(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_724(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_725(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_726(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_727(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_728(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_729(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_730(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_731(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_732(Mission *, const char *, int, const WCHAR *,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_733(Mission *, const char *, int, const WCHAR *,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_734(Mission *, const char *, int, const WCHAR *,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_735(Mission *, const char *, int, const WCHAR *,
    int, int, int, int);
extern "C" void __stdcall SetConsoleText2_736(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_737(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_738(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_739(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_740(Mission *, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_741(Mission *, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_742(Mission *, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_743(Mission *, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_744(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_745(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_746(Mission *, const char *, int, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_747(Mission *, const char *, int, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_748(Mission *, const char *, int, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_749(Mission *, const char *, int, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_750(Mission *, const char *, int, int, int, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_751(Mission *, const char *, int, int, int, int,
    int, int);
extern "C" void __stdcall SetConsoleText2_752(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_753(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_754(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_755(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_756(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_757(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_758(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_759(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleText2_760(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_761(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_762(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_763(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_764(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_765(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_766(Mission *, const char *, const WCHAR *, int,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_767(Mission *, const char *, const WCHAR *, int,
    int, int, int);
extern "C" void __stdcall SetConsoleText2_768(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_769(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_770(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_771(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_772(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_773(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_774(Mission *, const char *, int, const WCHAR *,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_775(Mission *, const char *, int, const WCHAR *,
    int, int, int);
extern "C" void __stdcall SetConsoleText2_776(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_777(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_778(Mission *, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_779(Mission *, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_780(Mission *, const char *, int, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_781(Mission *, const char *, int, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_782(Mission *, const char *, int, int, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_783(Mission *, const char *, int, int, int, int,
    int);
extern "C" void __stdcall SetConsoleText2_784(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_785(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_786(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_787(Mission *, const char *, const WCHAR *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleText2_788(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_789(Mission *, const char *, const WCHAR *, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_790(Mission *, const char *, const WCHAR *, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_791(Mission *, const char *, const WCHAR *, int,
    int, int);
extern "C" void __stdcall SetConsoleText2_792(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_793(Mission *, const char *, int, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_794(Mission *, const char *, int, const WCHAR *,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_795(Mission *, const char *, int, const WCHAR *,
    int, int);
extern "C" void __stdcall SetConsoleText2_796(Mission *, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_797(Mission *, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_798(Mission *, const char *, int, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_799(Mission *, const char *, int, int, int, int);
extern "C" void __stdcall SetConsoleText2_800(Mission *, const char *, const WCHAR *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_801(Mission *, const char *, const WCHAR *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_802(Mission *, const char *, const WCHAR *, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_803(Mission *, const char *, const WCHAR *, int,
    int);
extern "C" void __stdcall SetConsoleText2_804(Mission *, const char *, int, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_805(Mission *, const char *, int, const WCHAR *,
    int);
extern "C" void __stdcall SetConsoleText2_806(Mission *, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_807(Mission *, const char *, int, int, int);
extern "C" void __stdcall SetConsoleText2_808(Mission *, const char *, const WCHAR *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleText2_809(Mission *, const char *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleText2_810(Mission *, const char *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_811(Mission *, const char *, int, int);
extern "C" void __stdcall SetConsoleText2_812(Mission *, const char *, const WCHAR *);
extern "C" void __stdcall SetConsoleText2_813(Mission *, const char *, int);
extern "C" void __stdcall SetConsoleTextCol(Mission *, int, const char *);
extern "C" void __stdcall SetConsoleTextCol2_562(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_563(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_564(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_565(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_566(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_567(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_568(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_569(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_570(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_571(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_572(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_573(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_574(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_575(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_576(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_577(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_578(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_579(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_580(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_581(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_582(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_583(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_584(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_585(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_586(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_587(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_588(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_589(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_590(Mission *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_591(Mission *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_592(Mission *, int, const char *,
    const WCHAR *, int, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_593(Mission *, int, const char *,
    const WCHAR *, int, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_594(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_595(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_596(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_597(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_598(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_599(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_600(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_601(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_602(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_603(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_604(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_605(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_606(Mission *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_607(Mission *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_608(Mission *, int, const char *, int,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_609(Mission *, int, const char *, int,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_610(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_611(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_612(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_613(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_614(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_615(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_616(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_617(Mission *, int, const char *, int, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_618(Mission *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_619(Mission *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_620(Mission *, int, const char *, int, int,
    int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_621(Mission *, int, const char *, int, int,
    int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_622(Mission *, int, const char *, int, int,
    int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_623(Mission *, int, const char *, int, int,
    int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_624(Mission *, int, const char *, int, int,
    int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_625(Mission *, int, const char *, int, int,
    int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_626(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_627(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_628(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_629(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_630(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_631(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_632(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_633(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_634(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_635(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_636(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_637(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_638(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_639(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_640(Mission *, int, const char *,
    const WCHAR *, int, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_641(Mission *, int, const char *,
    const WCHAR *, int, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_642(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_643(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_644(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_645(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_646(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_647(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_648(Mission *, int, const char *, int,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_649(Mission *, int, const char *, int,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_650(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_651(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_652(Mission *, int, const char *, int, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_653(Mission *, int, const char *, int, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_654(Mission *, int, const char *, int, int,
    int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_655(Mission *, int, const char *, int, int,
    int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_656(Mission *, int, const char *, int, int,
    int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_657(Mission *, int, const char *, int, int,
    int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_658(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_659(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_660(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_661(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_662(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_663(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_664(Mission *, int, const char *,
    const WCHAR *, int, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_665(Mission *, int, const char *,
    const WCHAR *, int, int, int);
extern "C" void __stdcall SetConsoleTextCol2_666(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_667(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_668(Mission *, int, const char *, int,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_669(Mission *, int, const char *, int,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_670(Mission *, int, const char *, int, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_671(Mission *, int, const char *, int, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_672(Mission *, int, const char *, int, int,
    int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_673(Mission *, int, const char *, int, int,
    int, int);
extern "C" void __stdcall SetConsoleTextCol2_674(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_675(Mission *, int, const char *,
    const WCHAR *, const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_676(Mission *, int, const char *,
    const WCHAR *, int, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_677(Mission *, int, const char *,
    const WCHAR *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_678(Mission *, int, const char *, int,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_679(Mission *, int, const char *, int,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_680(Mission *, int, const char *, int, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_681(Mission *, int, const char *, int, int,
    int);
extern "C" void __stdcall SetConsoleTextCol2_682(Mission *, int, const char *,
    const WCHAR *, const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_683(Mission *, int, const char *,
    const WCHAR *, int);
extern "C" void __stdcall SetConsoleTextCol2_684(Mission *, int, const char *, int,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_685(Mission *, int, const char *, int, int);
extern "C" void __stdcall SetConsoleTextCol2_686(Mission *, int, const char *,
    const WCHAR *);
extern "C" void __stdcall SetConsoleTextCol2_687(Mission *, int, const char *, int);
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
extern "C" void __stdcall StopMoving_349(UnitList *);
extern "C" void __stdcall StopMoving_77(MapObject *);
extern "C" void __stdcall Storm(Mission *, int, int, int, int, int, int, int, int, int);
extern "C" void __stdcall SwapListUnits(UnitList *, int, int);
extern "C" void __stdcall Victory(PlayerPart *);
extern "C" void __stdcall Wait(MapObject *, int);
extern "C" void __stdcall Wind(Mission *, int, int, int, int, int);

#endif
