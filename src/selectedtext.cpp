// The selection's panel (src/pages.h, Class_00733ce4): what's selected named,
// texts broken into lines, its messages, and the panel brought up to date
// (0x4d5780 to 0x4e3fa0; Lost Souls' 0x4d6380 to 0x4e3710)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "window.h"
#include "widgets.h"
#include "building.h"
#include "command.h"
#include "keys.h"

extern "C" Class_0073d150 *DAT_00781414;    // the one shown, counted
extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" unsigned DAT_00752078;       // which panels are shown and where, by bit
extern "C" int DAT_00746578;            // interface.: the commands' tips,
extern "C" int DAT_00746580;            // the keys in them,
extern "C" int DAT_00746590;            // the buildings' numbers
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // a command's type, or 0
extern "C" const WCHAR DAT_00745ccc[];  // a space
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// --- what an object is called -----------------------------------------------

// An object's name: a unit's own, the one of what a building of kind 0x1a is
// to become, a building's text, or its record's
extern "C" void __stdcall FUN_004e1fd0(Class_0073d150 *object, LSType_00715ff0 *name)
{
    if (!object) {
        empty_text(*name);
        return;
    }
    if ((object->FUN_00404110() & 0x20101) == 0x20101) {
        ((Class_00733594 *)object)->FUN_004c15a0(name);
        return;
    }
    int id;
    if ((object->FUN_00404110() & 0x10101) == 0x10101) {
        Class_0072c744 *building = (Class_0072c744 *)object;
        if (building->field_fc == 0x1a && building->field_238 && building->field_238->field_c != -1) {
            name_of(building->field_238->field_c, *name);
            return;
        }
        name_of(((Class_00730aec *)object)->field_c, *name);
        return;
    }
    if ((object->FUN_00404110() & 0x400101) == 0x400101) {
        name->ref(&((Class_0073619c *)object)->field_118);
        return;
    }
    id = ((Class_00730aec *)object)->field_c;
    name_of(id, *name);
}

// --- a text broken into lines -----------------------------------------------

// The words of the text broken now
extern "C" LSClass_0074facc DAT_00781180;
extern "C" BYTE DAT_00781194;

void __cdecl FUN_004e1f80()
{
    DAT_00781180.destruct();
}

static __forceinline void forget_words()
{
    if (DAT_00781180.field_8 > 0) {
        FUN_006ffd10((Type_006fe590 *)DAT_00781180.field_4, DAT_00781180.field_8);
        DAT_00781180.field_8 = 0;
    }
}

static __forceinline void add_word(const LSType_00715ff0 *word)
{
    int index = DAT_00781180.field_8;
    DAT_00781180.FUN_004095a0(index + 1, -1, 1);
    DAT_00781180.field_4[index].ref(word);
}

// A text broken with line feeds, between its words, so that no line is wider
// than this in a look's font, in at most so many lines (-1: as many as it
// takes); how many it makes. Its own line feeds stay. a: it's measured with
// bit 6
extern "C" int __stdcall FUN_004e16a0(LSType_00715ff0 *text, int width, Class_0073c898 *look,
                                      int most, int a)
{
    if (!(DAT_00781194 & 1)) {
        DAT_00781194 |= 1;
        DAT_00781180.construct();
        set_vftable(&DAT_00781180, &LSClass_0074facc::vftable);
        FUN_0071e4c5(FUN_004e1f80);
    }
    Type_0065de70 *font = look->called_font_first(0);
    forget_words();
    unsigned flags = a ? 0x40 : 0;
    if (FUN_00665980(text->field_0->field_c, flags, font, -1, 0).cx <= width) {
        forget_words();
        return 1;
    }
    text->LS_00716b70();
    text->LS_00716b00();
    while (text->field_0->field_8 > 0) {
        int at = text->LS_00716da0(' ', -1);
        if (at == -1) {
            add_word(text);
            break;
        }
        {
            LSType_00715ff0 cut;
            add_word(text->LS_00716ca0(&cut, at));
            cut.release();
        }
        LSType_00715ff0 rest;
        text->ref(text->LS_00716bf0(&rest, at + 1));
        rest.release();
        text->LS_00716b70();
    }
    empty_text(*text);
    int space = font->field_5c[' '].field_2;
    int x = 0;
    int lines = 1;
    for (int i = 0; i < DAT_00781180.field_8; i++) {
        int at = DAT_00781180.field_4[i].LS_00716da0('\n', -1);
        if (at == -1) {
            int wide = FUN_00665980(DAT_00781180.field_4[i].field_0->field_c, flags, font, -1, 0).cx;
            if ((x > 0 ? space : 0) + wide + x > width && (most == -1 || lines < most)) {
                if (text->field_0->field_8 > 0) {
                    lines++;
                    text->append(L"\n");
                }
                text->append(DAT_00781180.field_4[i].field_0->field_c);
                x = wide;
            } else {
                if (x > 0) {
                    text->append(DAT_00745ccc);
                    x += space;
                }
                text->append(DAT_00781180.field_4[i].field_0->field_c);
                x += wide;
            }
        } else {
            LSType_00715ff0 part;
            DAT_00781180.field_4[i].LS_00716ca0(&part, at);
            int wide = FUN_00665980(part.field_0->field_c, flags, font, -1, 0).cx;
            if ((x > 0 ? space : 0) + wide + x > width && (most == -1 || lines < most)) {
                if (text->field_0->field_8 > 0) {
                    lines++;
                    text->append(L"\n");
                }
            } else if (x > 0)
                text->append(DAT_00745ccc);
            text->append(part.field_0->field_c);
            {
                LSType_00715ff0 rest;
                part.ref(DAT_00781180.field_4[i].LS_00716bf0(&rest, at + 1));
                rest.release();
            }
            lines++;
            text->append(L"\n");
            text->append(part.field_0->field_c);
            x = FUN_00665980(part.field_0->field_c, flags, font, -1, 0).cx;
            part.release();
        }
    }
    forget_words();
    return lines;
}

// --- the panel --------------------------------------------------------------

// A command's name with its keys, broken into lines
#define NAME_WITH_KEYS(command, name, bit, destroyed, keys, bit_2, destroyed_2)                \
    START_STATIC(name, DAT_007813f4, bit, destroyed)                           \
    name.ref(&command->field_24);                                              \
    FUN_004e16a0(&name, field_108 * 2, DAT_00a3d2ec[19], -1, 0);               \
    if (command->field_10 && DAT_00746580) {                                   \
        int place = DAT_0075e3c8[command->field_0];                            \
        if (place != -1 && DAT_0075eb70[place].field_0 && DAT_0075eb70[place].field_4) {       \
            START_STATIC(keys, DAT_007813f4, bit_2, destroyed_2)               \
            FUN_00408990(place, DAT_0075eb70[place].field_4, DAT_0075eb70[place].field_8,      \
                         &keys, 1);                                            \
            name.append(DAT_00745ccc);                                         \
            name.append(keys.field_0->field_c);                                \
        }                                                                      \
    }                                                                          \
    field_174.field_4[i].ref(&name);                                           \
    changed = 1;

STATIC_TEXT(DAT_007813f0, FUN_004d5ed0)
STATIC_TEXT(DAT_007813ec, FUN_004d5ea0)
STATIC_TEXT(DAT_007813e8, FUN_004d5e70)
STATIC_TEXT(DAT_007813e4, FUN_004d5e40)
STATIC_TEXT(DAT_007813e0, FUN_004d5e10)
extern "C" BYTE DAT_007813f4;

// The commands' buttons' texts, as the commands have them now: short, or
// pressed; and with a, their tips
void Class_00733ce4::FUN_004d5780(int a)
{
    START_STATIC(DAT_007813f0, DAT_007813f4, 1, FUN_004d5ed0)
    int changed = 0;
    int count = 0;
    if (field_1f0) {
        count = field_1f0->field_8;
        if (field_134.field_8 < count)
            count = field_134.field_8;
    }
    for (int i = 0; i < count; i++) {
        Class_0073b264 *button = field_134.field_4[i];
        button->FUN_0062b830(&DAT_007813f0);
        WORD index = ((WORD *)field_188.field_4)[i];
        if (index >= field_1f0->field_8)
            continue;
        Type_0047ae00 *command = &field_1f0->field_4[index];
        if (!command->field_8) {
            if (same(command->field_14, DAT_007813f0.field_0->field_c))
                continue;
            button->FUN_0062b8c0(&command->field_14);
            if (!a || !DAT_00746578)
                continue;
            NAME_WITH_KEYS(command, DAT_007813ec, 2, FUN_004d5ea0, DAT_007813e8, 4, FUN_004d5e70)
        } else {
            if (same(command->field_1c, DAT_007813f0.field_0->field_c))
                continue;
            button->FUN_0062b8c0(&command->field_1c);
            if (!a || !DAT_00746578)
                continue;
            NAME_WITH_KEYS(command, DAT_007813e4, 8, FUN_004d5e40, DAT_007813e0, 0x10, FUN_004d5e10)
        }
    }
    if (changed)
        FUN_004e3940();
}

STATIC_TEXT(DAT_007813d0, FUN_004d7ec0)
STATIC_TEXT(DAT_007813cc, FUN_004d7e90)
extern "C" BYTE DAT_007813d4;

// The texts and bars of an object
void Class_00733ce4::FUN_004d7990(Class_0073d150 *object)
{
    if (DAT_00746570) {
        START_STATIC(DAT_007813d0, DAT_007813d4, 1, FUN_004d7ec0)
        FUN_004e1fd0(object, &DAT_007813d0);
        if (DAT_00781450 && field_94) {
            int shown = ((Class_0073b520 *)FUN_0049bd90())->current()
                && ((Class_0073b520 *)FUN_0049bd90())->current() == this && !DAT_00781454;
            {
                LSType_00715ff0 empty;
                empty.init();
                field_98->FUN_0062b8c0(&empty);
                empty.release();
            }
            RECT rect = { 0, 0, 0, 0 };
            field_94->FUN_00667850(&rect);
            FUN_004e16a0(&DAT_007813d0, field_c0 * 2, DAT_00a3d2ec[19], -1, 0);
            close_tip_called(field_dc);
            empty_text(field_a0);
            Class_0073c668 *tip = new_tip();
            tip->FUN_0063a7c0(DAT_007813d0.field_0->field_c, field_94, 1, 0, 0);
            if (!shown)
                tip->FUN_0063ac10(0);
            assign_window(field_dc, tip);
            field_a0.ref(&DAT_007813d0);
        } else {
            FUN_004e16a0(&DAT_007813d0, field_c0, DAT_00a3d2ec[52], -1, 0);
            field_98->FUN_0062b8c0(&DAT_007813d0);
        }
        if ((object->FUN_00404110() & 0x10101) == 0x10101 && ((Class_0072c744 *)object)->field_f8 != -1
            && field_1dc && DAT_00746590) {
            if (DAT_00767a68->FUN_0047e0a0()->field_24 == 1) {
                FORMAT(DAT_007813cc, DAT_007813d4, 2, FUN_004d7e90, "translateInterfaceOurBasePrefix")
                FUN_00408c50(&DAT_007813d0, L"%s%d", DAT_007813cc.field_0->field_c,
                             ((Class_0072c744 *)object)->field_f8);
            } else
                FUN_00408c50(&DAT_007813d0, L"%d", ((Class_0072c744 *)object)->field_f8);
            field_a4->FUN_0062b8c0(&DAT_007813d0);
        } else {
            LSType_00715ff0 empty;
            empty.init();
            field_a4->FUN_0062b8c0(&empty);
            empty.release();
        }
        if (!field_1d9) {
            Class_00730aec *hit = (Class_00730aec *)object;
            field_228 = 0xdefabcde;
            field_22c = 0xefabcdef;
            field_230 = 0xfabcdefa;
            field_234 = 0xabcdefab;
            field_228 = hit->GetHP();
            field_22c = hit->FUN_005463b0_s49();
            field_230 = hit->GetShield();
            field_234 = hit->FUN_005463b0_s51();
            FUN_004d95a0(field_228, field_22c, field_230, field_234);
        }
    } else if (!field_1d9) {
        FUN_004d8c50((Class_00730aec *)object);
    } else {
        field_21c = 0xabcdefab;
        field_220 = 0xbcdefabc;
        field_224 = 0xcdefabcd;
        field_228 = 0xdefabcde;
        field_22c = 0xefabcdef;
        field_230 = 0xfabcdefa;
        field_234 = 0xabcdefab;
        field_238 = 0xbcdefabc;
        field_23c = 0xcdefabcd;
        field_240 = 0xdefabcde;
        field_244 = 0xefabcdef;
        field_248 = 0xfabcdefa;
        ((Class_00733594 *)object)->FUN_004c2eb0(&field_22c, &field_230, &field_228, &field_234);
        FUN_004d9630(field_228, field_22c, field_230, field_234);
    }
}

// Brought up to date: made again if the options have changed, else what's
// shown of the selection where it has
void Class_00733ce4::FUN_004e25c0()
{
    if (field_1ec != DAT_00746574 || field_148 != DAT_00746578 || field_9c != DAT_00781450
        || field_d0 != DAT_00746588 || field_d4 != DAT_0074658c) {
        FUN_00627990();
        field_1ec = DAT_00746574;
        field_148 = DAT_00746578;
        field_9c = DAT_00781450;
        field_d0 = DAT_00746588;
        field_d4 = DAT_0074658c;
        FUN_004d3b80();
        return;
    }
    if (field_1d4 != DAT_0078144c) {
        field_1d4 = DAT_0078144c;
        if (field_1d8 && field_1dc) {
            field_124->FUN_0062b220(1);
            field_128->FUN_0062b220(1);
            if (!DAT_0078144c && field_1d8 && field_1dc) {
                field_124->FUN_0062b3e0(5);
                field_128->FUN_0062b3e0(5);
            }
            if (field_1f8 == 0)
                FUN_004e3e70(0);
            else
                FUN_004e3e70(1);
            if (field_1fc >= field_1f4 - 1)
                FUN_004e3eb0(0);
            else
                FUN_004e3eb0(1);
        }
    }
    if (field_104 != DAT_0074657c) {
        field_104 = DAT_0074657c;
        FUN_004e3fa0();
    }
    if (!field_1d8)
        return;
    if (field_1d8 != 2) {
        if (DAT_00746570) {
            if (!field_1d9) {
                int hp, most, shield, most_shield;
                if (DAT_00781414) {
                    Class_00730aec *object = (Class_00730aec *)DAT_00781414;
                    hp = object->GetHP();
                    most = object->FUN_005463b0_s49();
                    shield = object->GetShield();
                    most_shield = object->FUN_005463b0_s51();
                }
                if (field_228 != hp || field_22c != most || field_230 != shield
                    || field_234 != most_shield) {
                    field_228 = hp;
                    field_22c = most;
                    field_230 = shield;
                    field_234 = most_shield;
                    FUN_004d95a0(hp, most, shield, most_shield);
                }
            }
        } else if (!field_1d9) {
            int state, hp, shield, b, armour, c, d, e, f, g;
            FUN_004d8d50((Class_00730aec *)DAT_00781414, &state, &hp, &shield, &b, &armour, &c, &d, &e,
                         &f, &g);
            if (field_21c != state || field_228 != hp || field_22c != shield || field_230 != b
                || field_234 != armour || field_238 != c || field_23c != d || field_240 != e
                || field_244 != f || field_248 != g) {
                field_21c = state;
                field_228 = hp;
                field_22c = shield;
                field_230 = b;
                field_234 = armour;
                field_238 = c;
                field_23c = d;
                field_240 = e;
                field_244 = f;
                field_248 = g;
                FUN_004d8ea0(state, hp, shield, b, armour, c, d, e, f, g);
            }
        } else {
            int hp, most, count, ammo;
            ((Class_00733594 *)DAT_00781414)->FUN_004c2eb0(&hp, &most, &count, &ammo);
            if (field_228 != count || field_22c != hp || field_230 != most || field_234 != ammo) {
                field_228 = count;
                field_22c = hp;
                field_230 = most;
                field_234 = ammo;
                FUN_004d9630(count, hp, most, ammo);
            }
        }
    }
    if ((field_1d8 == 1 && field_1dc) || field_1d8 == 2) {
        if (DAT_00746574 && DAT_00781414) {
            Class_0072b6fc *object = (Class_0072b6fc *)DAT_00781414;
            int order = object->field_f0;
            if (object->field_dc.field_8 != field_1e0 || (object->field_d8 & 8) != field_1e8)
                FUN_004d7ef0();
            else if (order != field_1e4) {
                field_1e4 = order;
                if (order >= 0)
                    field_110->FUN_00634dc0(order);
                else
                    field_110->FUN_00634dc0(-1);
            }
        }
    } else if (field_1d8 == 3 && field_1dc)
        FUN_004da780();
    else if (field_1d8 == 4 && field_1dc)
        FUN_004e09a0();
}

// Its messages (Windows' numbers): its buttons (0), a line chosen in its two
// lists (0x11), and the right button let go (0x205)
int Class_00733ce4::FUN_004e2b60(unsigned message, unsigned id, unsigned position)
{
    int pressed;
    switch (message) {
    case 2:
        clear(DAT_00781414, 0);
        return 1;
    case 0:
        switch (id) {
        case 0x6000:
            FUN_004d9880();
            return 1;
        case 0x6008:
            if (!DAT_00746574)
                return 1;
            pressed = field_114->FUN_0062d460();
            DAT_00767a68->FUN_0048af30(pressed);
            if (pressed)
                field_118->FUN_0062d470(0);
            return 1;
        case 0x6009:
            if (!DAT_00746574)
                return 1;
            pressed = field_118->FUN_0062d460();
            DAT_00767a68->FUN_0048b010(pressed);
            if (pressed)
                field_114->FUN_0062d470(0);
            return 1;
        case 0x600a:
            if (!DAT_00746574)
                return 1;
            DAT_00767a68->FUN_0048b0f0();
            field_114->FUN_0062d470(0);
            field_118->FUN_0062d470(0);
            return 1;
        case 0x600b:
            if (!DAT_00746574)
                return 1;
            DAT_00767a68->FUN_0048b160();
            field_114->FUN_0062d470(0);
            field_118->FUN_0062d470(0);
            return 1;
        case 0x600c:
            if (field_1f8) {
                if (field_19c) {
                    field_1f8 -= field_200;
                    if (field_1f8 < 0)
                        field_1f8 = 0;
                } else
                    field_1f8--;
                FUN_004d9e10(field_1f8);
            }
            FUN_004e3ef0();
            return 1;
        case 0x600d:
            if (field_1fc < field_1f4 - 1) {
                if (field_19c)
                    field_1f8 += field_200;
                else
                    field_1f8++;
                FUN_004d9e10(field_1f8);
            }
            FUN_004e3ef0();
            return 1;
        }
        if (field_1f0 && id >= (unsigned)(field_1f8 + 0x6180)
            && id < (unsigned)(field_134.field_8 + field_1f8 + 0x6180)) {
            WORD index = ((WORD *)field_188.field_4)[id - field_1f8 - 0x6180];
            Type_0047ae00 *command = &field_1f0->field_4[index];
            if (FUN_00458a60(command->field_0))
                DAT_00767a68->FUN_0048c900(command, index);
            return 1;
        }
        break;
    case 0x11:
        switch (id) {
        case 0x6006:
            if (!(field_10c->field_64 & 0x300000) && field_10c->field_c8 >= 0
                && field_10c->field_c8 != -1)
                DAT_00767a68->FUN_0048b1c0(field_10c->field_c8);
            return 1;
        case 0x6007:
            if (DAT_00746574) {
                if (field_1e4 >= 0)
                    field_110->FUN_00634dc0(field_1e4);
                else
                    field_110->FUN_00634dc0(-1);
            }
            return 1;
        }
        break;
    case 0x205:
        if (field_1d8 == 1 || field_1d8 == 3 || field_1d8 == 4) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&field_94->field_20, point)) {
                DAT_00767a68->FUN_0048b820();
                return 1;
            }
        }
        if (field_1d8 == 2) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&field_10c->field_20, point)) {
                int line = field_10c->FUN_006354a0(&point);
                if (line == -1) {
                    if (field_10c->field_78.field_8 <= 0)
                        return 1;
                    line = field_10c->field_78.field_8 - 1;
                }
                DAT_00767a68->FUN_0048b5c0(line);
                return 1;
            }
        }
        if ((field_1d8 == 1 || field_1d8 == 2) && DAT_00746574 && field_110) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&field_110->field_20, point)) {
                int line = field_110->FUN_006354a0(&point);
                if (line != -1) {
                    DAT_00767a68->FUN_0048c620(line);
                    return 1;
                }
            }
        }
        if (DAT_007465b4 && outermost()) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&outermost()->FUN_006676d0(), point)) {
                FUN_004e64d0();
                return 1;
            }
        }
        break;
    }
    return 0;
}

STATIC_TEXT(DAT_00781158, FUN_004e4790)
STATIC_TEXT(DAT_00781154, FUN_004e4760)
STATIC_TEXT(DAT_00781150, FUN_004e4730)
STATIC_TEXT(DAT_0078114c, FUN_004e4700)
STATIC_TEXT(DAT_00781148, FUN_004e46d0)
STATIC_TEXT(DAT_00781144, FUN_004e46a0)
STATIC_TEXT(DAT_00781140, FUN_004e4670)
extern "C" BYTE DAT_0078115c;

#define TAB_TIP(text, bit, destroyed, key)                                     \
    FORMAT(text, DAT_0078115c, bit, destroyed, key)                            \
    DAT_00781158.ref(&text);

// The tips of the panel's tabs made again, if the options have them and the
// panel is across the screen
void Class_00733ce4::FUN_004e3fa0()
{
    CLOSE_TIPS_CALLED(field_f0)
    if (!(DAT_00752078 & 0x10) || !DAT_0074657c
        || ((DAT_00752078 & 3) != 2 && (DAT_00752078 & 3) != 3))
        return;
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(DAT_00781158, DAT_0078115c, 1, FUN_004e4790)
    Class_0073b520 *tabs = (Class_0073b520 *)FUN_0049bd90();
    Class_0073b1bc *page;
    for (int i = 0; (page = tabs->page(i)) != 0; i++) {
        switch (page->FUN_00404110()) {
        case 1:
            TAB_TIP(DAT_00781154, 2, FUN_004e4760, "translateTabUnitsTip")
            break;
        case 2:
            TAB_TIP(DAT_00781150, 4, FUN_004e4730, "translateTabBuildTip")
            break;
        case 3:
            TAB_TIP(DAT_0078114c, 8, FUN_004e4700, "translateTabBuildingsTip")
            break;
        case 4:
            TAB_TIP(DAT_00781148, 0x10, FUN_004e46d0, "translateTabPlatoonsTip")
            break;
        case 5:
            TAB_TIP(DAT_00781144, 0x20, FUN_004e46a0, "translateTabSelectionTip")
            break;
        default:
            TAB_TIP(DAT_00781140, 0x40, FUN_004e4670, "translateTabPlatoonsTip")
            break;
        }
        {
            HeldWindow label((Class_0073c8d0 *)((Class_0073b520 *)field_90)->field_7c.field_4[i]);
            rect = label.field_0->field_20;
        }
        Class_0073c668 *tip = new_tip();
        tip->FUN_0063a850(DAT_00781158.field_0->field_c, &rect, 1, 0, 0, 0);
        if (DAT_00781454)
            tip->FUN_0063ac10(0);
        ADD_TIP(field_f0, tip)
    }
}
