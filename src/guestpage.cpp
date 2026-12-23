// The setup's page of a guest: what the host's game says shown on it
// (src/gamesetup.h, src/sessiongame.h).
#include <windows.h>
#include <string.h>
#include "setuppage.h"
#include "sessiongame.h"
#include "names.h"

extern "C" int DAT_0074119c;            // the resources are shown in steps of the first,
extern "C" int DAT_007411a0;            // as the second each
extern "C" const WCHAR LSDAT_00770e30[];    // how a number is written
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version);
extern "C" void __cdecl FUN_00407fa0(LSType_00715ff0 *out, const char *key, ...);
// A control's tip, with a text where the control's is too long to be seen
extern "C" void __stdcall FUN_00643fb0(Class_0073b310 *control, const LSType_00715ff0 *text);

enum { PLACES_TEXT_ID = 0x487 };        // how many can play on the map

static __forceinline void tip(Class_0073b1bc *page, int id, const LSType_00715ff0 *text)
{
    FUN_00643fb0((Class_0073b310 *)page->FUN_0062a140(id), text);
}

// The name the index has for a file, or 0
static __forceinline const char *title_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        ((Type_006cde90 &)entry.field_14).FUN_006cde90();
        entry.field_c.release();
        entry.field_c.field_0 = 0;
        return 0;
    }
    const char *title = entry.field_c.field_0->field_c;
    entry.FUN_00408670();
    return title;
}

static __forceinline void take_path(Type_006fe590 *path, GUID id)
{
    Type_006fe590 found;
    DAT_00759f58.FUN_006f7a70(&found, &id);
    path->ref(&found);
    found.release();
    found.field_0 = 0;
}

// The host's game shown, by the bits of what changed in it (1 its kind, 2 its
// map) and of the files the index has (0x10 the kind's, 0x40 and 0x20 the map's)
void Type_00644e90::FUN_0063e7f0(Class_0073b1bc *page, const Type_0063b7f0 *game, unsigned changed)
{
    Type_006fe590 name;
    name.init();
    Type_006fe590 path;
    path.init();
    LSType_00715ff0 text;
    text.field_0 = 0;
    text.init();
    if (changed & 1 || field_0 & 0x10) {
        Type_006ce670 *old = field_e4;
        if (old) {
            old->FUN_006ce200();
            FUN_0071e2bc(old);
            field_e4 = 0;
        }
        if (changed & 0x10) {
            take_path(&path, game->field_10.field_4[0]);
            name.assign(title_of(path.field_0->field_c));
            if (!name.field_0->field_8) {
                LSType_00715ff0 wide;
                path.LS_00717dd0(&wide);
                text.ref(&wide);
                wide.release();
            } else {
                look_up_text(&text, name.field_0->field_c);
            }
            Class_0073ceec *script = FUN_006cf060(path.field_0->field_c);
            if (script) {
                Type_006ce670_0 nobody;
                nobody.player = 0;
                field_e4 = FUN_006ce670(script, nobody);
            }
            if (field_e4)
                FUN_006ce230(field_e4, 2);
            if (script)
                script->FUN_006cef40();
        }
        tip(page, KINDS_ID, &text);
        GUID id = game->field_10.field_4[0];
        int i;
        for (i = 0; i < field_110.field_8; i++)
            if (field_110.field_4[i] == id)
                break;
        if (i >= field_110.field_8 && text.field_0->field_8) {
            Text marked;
            FUN_00407fa0(&marked, "translateUserGameTypeFormat", text.field_0->field_c);
            text.ref(&marked);
        }
        page->FUN_0062afc0(KINDS_ID, &text);
    }
    if (!(changed & 0x10)) {
        text.assign(LSDAT_0077ae2c);
        page->FUN_0062afc0(KINDS_ID, &text);
        tip(page, KINDS_ID, &text);
    }
    if ((changed & 2 || field_0 & 0x10) && changed & 0x20 && changed & 0x40) {
        GUID id = game->field_10.field_4[1];
        if (!FUN_005602e0(&id, &field_20, 0)) {
            changed &= ~0x60;
        } else {
            if (!strlen(field_20.field_a4.field_0->field_c)) {
                take_path(&path, game->field_10.field_4[1]);
                Type_006fe590 part;
                path.ref(path.FUN_006ff4c0(&part, path.field_0->field_8
                                                      - path.FUN_006ff580('\\', -1) - 1));
                part.release();
                path.ref(path.FUN_006ff440(&part, path.FUN_006ff540('.', -1)));
                part.release();
                page->LS_00637670(MAPS_ID, &path);
            } else {
                page->LS_00637590(MAPS_ID, field_20.field_a4.field_0->field_c);
            }
            look_up_text(&text, field_20.field_b8.field_0->field_c);
            page->FUN_0062afc0(TILES_ID, &text);
            tip(page, TILES_ID, &text);
            const char *size;
            if (field_20.field_0.field_1c <= 0x60)
                size = "translateEditorNewSmall";
            else if (field_20.field_0.field_1c <= 0xa0)
                size = "translateEditorNewMedium";
            else if (field_20.field_0.field_1c <= 0xc0)
                size = "translateEditorNewLarge";
            else
                size = "translateEditorNewExtraLarge";
            look_up_text(&text, size);
            page->FUN_0062afc0(SIZE_ID, &text);
            int steps = field_20.field_0.field_18 / DAT_0074119c;
            if (field_20.field_0.field_18 % DAT_0074119c)
                steps++;
            LS_00408f00(&text, LSDAT_00770e30, steps * DAT_007411a0);
            page->FUN_0062afc0(RESOURCES_ID, &text);
            LS_00408f00(&text, LSDAT_00770e30, field_20.field_0.FUN_00568b50());
            page->FUN_0062afc0(PLACES_TEXT_ID, &text);
        }
    }
    unsigned has_map = changed & 0x40;
    if (!has_map || !(changed & 0x20)) {
        text.assign(LSDAT_0077ae2c);
        page->FUN_0062afc0(MAPS_ID, &text);
        page->FUN_0062afc0(TILES_ID, &text);
        page->FUN_0062afc0(SIZE_ID, &text);
        page->FUN_0062afc0(RESOURCES_ID, &text);
        page->FUN_0062afc0(PLACES_TEXT_ID, &text);
        tip(page, TILES_ID, &text);
    }
    if (!field_e4 || game->field_8 != (int)field_e4->field_8.field_0->field_c0) {
        text.assign(LSDAT_0077ae2c);
        for (int i = 0; i < CHOICES; i++)
            tip(page, CHOICES_ID + i, &text);
    } else {
        memcpy(field_e4->variables(), game->field_c, field_e4->field_8.field_0->field_c0);
        int shown = 0;
        for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
            if (!has_choice(field_e4, slot))
                continue;
            box(page, CHOICE_TITLES_ID + shown)->FUN_0062b3e0(5);
            box(page, CHOICES_ID + shown)->FUN_0062b3e0(5);
            page->FUN_0062af90(CHOICE_TITLES_ID + shown, choice_title(field_e4, slot));
            text.assign(choice_state(field_e4, slot, choice(field_e4, slot)));
            page->FUN_0062afc0(CHOICES_ID + shown, &text);
            tip(page, CHOICES_ID + shown, &text);
            shown++;
        }
        for (; shown < CHOICES; shown++) {
            box(page, CHOICE_TITLES_ID + shown)->FUN_0062b3e0(0);
            box(page, CHOICES_ID + shown)->FUN_0062b3e0(0);
        }
    }
    int places = changed & 0x20 && has_map && field_e4 ? field_20.field_0.FUN_00568b50() : 0;
    int i;
    for (i = 0; i < PLACES; i++) {
        if (i < places) {
            box(page, PLAYERS_ID + i)->FUN_0062b3e0(5);
            box(page, RACES_ID + i)->FUN_0062b3e0(5);
        } else {
            box(page, PLAYERS_ID + i)->FUN_0062b3e0(0);
            box(page, RACES_ID + i)->FUN_0062b3e0(0);
        }
    }
    int chosen = field_e4 && FUN_006ce3a0(field_e4, EVENT_RACES);
    for (i = 0; i < PLACES; i++) {
        Class_0073b744 *race = box(page, RACES_ID + i);
        if (race->field_6c->field_64 & 0x4000) {
            if (!chosen)
                race->FUN_006391b0(field_20.field_0.field_24[i].field_4 & 1
                                       ? (int)field_20.field_0.field_24[i].field_4 >> 2 & 3 : 0);
            else
                race->FUN_006391b0((char)game->field_60[i]);
            race->FUN_0062b220(0);
        }
    }
    ((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d470(game->field_0 & 1);
    field_0 &= ~0x10;
    text.release();
    text.field_0 = 0;
    path.release();
    path.field_0 = 0;
    name.release();
}
