"""The full LC roster, including the ten study meshes and two shared ED wrecks."""

import unit_lc as study
import unit_lc_air as air
import unit_lc_carriers as carriers
import unit_lc_equipment as equipment
import unit_lc_weapons as weapons
from unit_geometry import Part

PENDING = carriers.HULLS + air.HULLS + weapons.WEAPONS + equipment.SUPPORT + carriers.WRECKS + air.WRECKS
CUSTOM = study.BUILT + PENDING
SHARED = ("NEXEDW1", "NEXEDW2")
BUILT = CUSTOM + SHARED
DEEP = frozenset(("LCULU1", "LCUMO1", "LCSREG2", "NEXLCUMO", "LCWCH1", "LCWSL1"))


def parts(name: str) -> tuple[Part, ...]:
    if name in study.BUILT:
        return study.parts(name)
    if name in carriers.HULLS + carriers.WRECKS:
        return carriers.parts(name)
    if name in air.HULLS + air.WRECKS:
        return air.parts(name)
    if name in weapons.WEAPONS:
        return weapons.parts(name)
    return equipment.parts(name)


LABELS = {
    **study.STUDY,
    "LCULU2": "Lunar m2",
    "LCULU3": "Lunar m3",
    "LCUHT1": "Crion",
    "LCUNH": "New Hope",
    "LCUHERO": "Fang",
    "LCUCR1": "Crater m1",
    "LCUCR2": "Crater m2",
    "LCUCR3": "Crater m3",
    "LCUCU1": "Crusher m1",
    "LCUCU2": "Crusher m2",
    "LCUCU3": "Crusher m3",
    "LCUFG1": "Fat Girl c2",
    "LCUFG2": "Fat Girl c3",
    "LCUFG3": "Fat Girl c4",
    "LCUME1": "Meteor m1",
    "LCUME2": "Meteor m2",
    "LCUME3": "Meteor m3",
    "LCUSF1": "Super Fighter",
    "LCUSF2": "Super Fighter m2",
    "LCUBO1": "Thunderer m1",
    "LCUBO2": "Thunderer m2",
    "LCUUT": "Unit Transporter",
    "LCUUFO": "Alien craft",
    "LCUAS": "Mercury",
    "LCUTD": "Tunnel Gouger",
    "LCCCH1": "20 mm Chaingun · Fixed",
    "LCCCH2": "20 mm Double Chaingun · Fixed",
    "LCCSR1": "Rocket Launcher · Fixed",
    "LCCSR2": "Rocket Launcher upg.1 · Fixed",
    "LCCSR3": "Rocket Launcher upg.2 · Fixed",
    "LCCMR1": "Heavy Rocket Launcher · Fixed",
    "LCCMR2": "Heavy Rocket Launcher upg.1 · Fixed",
    "LCCMR3": "Heavy Rocket Launcher upg.2 · Fixed",
    "LCCAA1": "AA Rocket Launcher · Fixed",
    "LCCSL1": "Electro-Cannon · Fixed",
    "LCCSL2": "Electro-Cannon upg.1 · Fixed",
    "LCCSS1": "Sonic Cannon · Fixed",
    "LCCSS2": "Sonic Cannon upg.1 · Fixed",
    "LCCHL1": "Heavy Electro-Cannon · Fixed",
    "LCCHL2": "Heavy Electro-Cannon upg.1 · Fixed",
    "LCCHS1": "Heavy Sonic Cannon · Fixed",
    "LCCHS2": "Heavy Sonic Cannon upg.1 · Fixed",
    "LCWCH2": "20 mm Double Chaingun",
    "LCWSR2": "Rocket Launcher upg.1",
    "LCWSR3": "Rocket Launcher upg.2",
    "LCWMR1": "Heavy Rocket Launcher",
    "LCWMR2": "Heavy Rocket Launcher upg.1",
    "LCWMR3": "Heavy Rocket Launcher upg.2",
    "LCWAA1": "AA Rocket Launcher",
    "LCWSL2": "Electro-Cannon upg.1",
    "LCWSS1": "Sonic Cannon",
    "LCWSS2": "Sonic Cannon upg.1",
    "LCWHL1": "Heavy Electro-Cannon",
    "LCWHL2": "Heavy Electro-Cannon upg.1",
    "LCWHS1": "Heavy Sonic Cannon",
    "LCWHS2": "Heavy Sonic Cannon upg.1",
    "LCWEQ1": "Earthquake gen.",
    "LCWEQ2": "Earthquake gen.upg.1",
    "LCWHC1": "Plasma Cannon",
    "LCWHERO": "Plasma Beam Projector",
    "LCWAC1": "Chaingun · Aircraft",
    "LCWAC2": "Chaingun upg.1 · Aircraft",
    "LCWAR1": "Rocket Launcher · Aircraft",
    "LCWAR2": "Rocket Launcher upg.1 · Aircraft",
    "LCWAMR1": "Heavy Rocket Launcher · Aircraft",
    "LCWAMR2": "Heavy Rocket Launcher upg.1 · Aircraft",
    "LCWAS1": "Heavy Sonic Cannon · Aircraft",
    "LCWAS2": "Heavy Sonic Cannon upg.1 · Aircraft",
    "LCWUFO1": "Alien Weapon",
    "LCWAN1": "Antimissile",
    "LCCART": "Artillery · Fixed",
    "LCSOB1": "Detector m1",
    "LCSOB2": "Detector m2",
    "LCSREG1": "Regenerator m1",
    "LCSREG3": "Regenerator m3",
    "LCSSHR1": "Shield Recharger m1",
    "LCSSHR2": "Shield Recharger m2",
    "LCSBC1": "Building Grabber",
    "LCSUT": "Transport hook",
    "LCCSB": "Solar Cell",
    "NEACTFLC": "CTF Flag",
    "UCSCBAN": "Banner",
    "UCSWBAN": "Banner",
    "LCCSD": "LC SDI Defense",
    "NEXLCUCR": "Crater wreck",
    "NEXLCUCU": "Crusher wreck",
    "NEXLCULU": "Lunar wreck",
    "NEXUCSUBU1": "Tunnel Gouger wreck",
}
