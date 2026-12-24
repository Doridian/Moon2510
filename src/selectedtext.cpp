// The selection's panel (src/pages.h, SelectionPage): what's selected named,
// texts broken into lines, its messages, and the panel brought up to date
// (0x4d5780 to 0x4e3fa0; Lost Souls' 0x4d6380 to 0x4e3710)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "window.h"
#include "widgets.h"
#include "building.h"
#include "transport.h"
#include "pagestrings.h"
#include "command.h"
#include "keys.h"
#include "port.h"
#include "buildingkind.h"
#include "objectkind.h"

extern "C" CountedObject *g_selected_object;  // the one shown, counted
extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit
extern "C" int DAT_00746578;            // interface.: the commands' tips,
extern "C" int DAT_00746580;            // the keys in them,
extern "C" int DAT_00746590;            // the buildings' numbers
extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's type, or 0
extern "C" const WCHAR DAT_00745ccc[];  // the end of a line
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// --- what an object is called -----------------------------------------------

// An object's name: a unit's own, the one of what a building of kind 0x1a is
// to become, a building's text, or its record's
extern "C" void __stdcall name_of_object(CountedObject *object, WideText *name)
{
    if (!object) {
        empty_text(*name);
        return;
    }
    if ((object->class_bits() & OBJECT_UNIT_LIST) == OBJECT_UNIT_LIST) {
        ((UnitList *)object)->FUN_004c15a0(name);
        return;
    }
    int id;
    if ((object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        Building *building = (Building *)object;
        if (building->building_kind == BUILDING_COPULA && building->field_238
            && building->field_238->entry_id != -1) {
            name_of(building->field_238->entry_id, *name);
            return;
        }
        name_of(((MapObject *)object)->entry_id, *name);
        return;
    }
    if ((object->class_bits() & 0x400101) == 0x400101) {
        name->ref(&((ScriptedUnit *)object)->field_118);
        return;
    }
    id = ((MapObject *)object)->entry_id;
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
    if (DAT_00781180.count > 0) {
        destruct_strings((ByteText *)DAT_00781180.elements, DAT_00781180.count);
        DAT_00781180.count = 0;
    }
}

static __forceinline void add_word(const WideText *word)
{
    int index = DAT_00781180.count;
    DAT_00781180.FUN_004095a0(index + 1, -1, 1);
    DAT_00781180.elements[index].ref(word);
}

// A text broken with line feeds, between its words, so that no line is wider
// than this in a look's font, in at most so many lines (-1: as many as it
// takes); how many it makes. Its own line feeds stay. a: it's measured with
// bit 6
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look,
                                   int most, int a)
{
    if (!(DAT_00781194 & 1)) {
        DAT_00781194 |= 1;
        DAT_00781180.construct();
        set_vftable(&DAT_00781180, &LSClass_0074facc::vftable);
        FUN_0071e4c5(FUN_004e1f80);
    }
    GameFont *font = look->called_font_first(0);
    forget_words();
    unsigned flags = a ? 0x40 : 0;
    if (measure_text(text->buffer->text, flags, font, -1, 0).cx <= width) {
        forget_words();
        return 1;
    }
    text->LS_00716b70();
    text->LS_00716b00();
    while (text->buffer->length > 0) {
        int at = text->find(' ', -1);
        if (at == -1) {
            add_word(text);
            break;
        }
        {
            WideText cut;
            add_word(text->left(&cut, at));
            cut.release();
        }
        WideText rest;
        text->ref(text->from(&rest, at + 1));
        rest.release();
        text->LS_00716b70();
    }
    empty_text(*text);
    int space = font->glyphs[' '].glyph_width;
    int x = 0;
    int lines = 1;
    for (int i = 0; i < DAT_00781180.count; i++) {
        int at = DAT_00781180.elements[i].find('\n', -1);
        if (at == -1) {
            int wide = measure_text(DAT_00781180.elements[i].buffer->text, flags, font, -1, 0).cx;
            if ((x > 0 ? space : 0) + wide + x > width && (most == -1 || lines < most)) {
                if (text->buffer->length > 0) {
                    lines++;
                    text->append(L"\n");
                }
                text->append(DAT_00781180.elements[i].buffer->text);
                x = wide;
            } else {
                if (x > 0) {
                    text->append(L" ");
                    x += space;
                }
                text->append(DAT_00781180.elements[i].buffer->text);
                x += wide;
            }
        } else {
            WideText part;
            DAT_00781180.elements[i].left(&part, at);
            int wide = measure_text(part.buffer->text, flags, font, -1, 0).cx;
            if ((x > 0 ? space : 0) + wide + x > width && (most == -1 || lines < most)) {
                if (text->buffer->length > 0) {
                    lines++;
                    text->append(L"\n");
                }
            } else if (x > 0)
                text->append(L" ");
            text->append(part.buffer->text);
            {
                WideText rest;
                part.ref(DAT_00781180.elements[i].from(&rest, at + 1));
                rest.release();
            }
            lines++;
            text->append(L"\n");
            text->append(part.buffer->text);
            x = measure_text(part.buffer->text, flags, font, -1, 0).cx;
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
    wrap_text(&name, field_108 * 2, g_looks[19], -1, 0);                       \
    if (command->field_10 && DAT_00746580) {                                   \
        int place = DAT_0075e3c8[command->command_type];                       \
        if (place != -1 && DAT_0075eb70[place].field_0 && DAT_0075eb70[place].field_4) {       \
            START_STATIC(keys, DAT_007813f4, bit_2, destroyed_2)               \
            FUN_00408990(place, DAT_0075eb70[place].field_4, DAT_0075eb70[place].field_8,      \
                         &keys, 1);                                            \
            name.append(DAT_00745ccc);                                         \
            name.append(keys.buffer->text);                                    \
        }                                                                      \
    }                                                                          \
    field_174.elements[i].ref(&name);                                          \
    changed = 1;

STATIC_TEXT(DAT_007813f0, FUN_004d5ed0)
STATIC_TEXT(DAT_007813ec, FUN_004d5ea0)
STATIC_TEXT(DAT_007813e8, FUN_004d5e70)
STATIC_TEXT(DAT_007813e4, FUN_004d5e40)
STATIC_TEXT(DAT_007813e0, FUN_004d5e10)
extern "C" BYTE DAT_007813f4;

// The commands' buttons' texts, as the commands have them now: short, or
// pressed; and with a, their tips
void SelectionPage::FUN_004d5780(int a)
{
    START_STATIC(DAT_007813f0, DAT_007813f4, 1, FUN_004d5ed0)
    int changed = 0;
    int count = 0;
    if (field_1f0) {
        count = field_1f0->count;
        if (field_134.count < count)
            count = field_134.count;
    }
    for (int i = 0; i < count; i++) {
        Button *button = field_134.elements[i];
        button->get_text(&DAT_007813f0);
        WORD index = ((WORD *)field_188.elements)[i];
        if (index >= field_1f0->count)
            continue;
        MenuCommand *command = &field_1f0->elements[index];
        if (!command->field_8) {
            if (same(command->command_name, DAT_007813f0.buffer->text))
                continue;
            button->set_text(&command->command_name);
            if (!a || !DAT_00746578)
                continue;
            NAME_WITH_KEYS(command, DAT_007813ec, 2, FUN_004d5ea0, DAT_007813e8, 4, FUN_004d5e70)
        } else {
            if (same(command->field_1c, DAT_007813f0.buffer->text))
                continue;
            button->set_text(&command->field_1c);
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
void SelectionPage::FUN_004d7990(CountedObject *object)
{
    if (DAT_00746570) {
        START_STATIC(DAT_007813d0, DAT_007813d4, 1, FUN_004d7ec0)
        name_of_object(object, &DAT_007813d0);
        if (g_items_have_tips && field_94) {
            int shown = ((TabControl *)parent())->current()
                && ((TabControl *)parent())->current() == this && !DAT_00781454;
            {
                WideText empty;
                empty.init();
                field_98->set_text(&empty);
                empty.release();
            }
            RECT rect = { 0, 0, 0, 0 };
            field_94->place_inside_frame(&rect);
            wrap_text(&DAT_007813d0, field_c0 * 2, g_looks[19], -1, 0);
            close_tip_called(field_dc);
            empty_text(field_a0);
            ControlTip *tip = new_tip();
            tip->FUN_0063a7c0(DAT_007813d0.buffer->text, field_94, 1, 0, 0);
            if (!shown)
                tip->FUN_0063ac10(0);
            assign_window(field_dc, tip);
            field_a0.ref(&DAT_007813d0);
        } else {
            wrap_text(&DAT_007813d0, field_c0, g_looks[52], -1, 0);
            field_98->set_text(&DAT_007813d0);
        }
        if ((object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
            && ((Building *)object)->number != -1 && field_1dc && DAT_00746590) {
            if (g_interface->get_part()->is_base == 1) {
                FORMAT(DAT_007813cc, DAT_007813d4, 2, FUN_004d7e90, "translateInterfaceOurBasePrefix")
                format_wide(&DAT_007813d0, L"%s%d", DAT_007813cc.buffer->text,
                             ((Building *)object)->number);
            } else
                format_wide(&DAT_007813d0, L"%d", ((Building *)object)->number);
            field_a4->set_text(&DAT_007813d0);
        } else {
            WideText empty;
            empty.init();
            field_a4->set_text(&empty);
            empty.release();
        }
        if (!field_1d9) {
            MapObject *hit = (MapObject *)object;
            field_228 = 0xdefabcde;
            field_22c = 0xefabcdef;
            field_230 = 0xfabcdefa;
            field_234 = 0xabcdefab;
            field_228 = hit->GetHP();
            field_22c = hit->max_hp();
            field_230 = hit->GetShield();
            field_234 = hit->FUN_005463b0_s51();
            FUN_004d95a0(field_228, field_22c, field_230, field_234);
        }
    } else if (!field_1d9) {
        FUN_004d8c50((MapObject *)object);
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
        ((UnitList *)object)->FUN_004c2eb0(&field_22c, &field_230, &field_228, &field_234);
        FUN_004d9630(field_228, field_22c, field_230, field_234);
    }
}

// Brought up to date: made again if the options have changed, else what's
// shown of the selection where it has
void SelectionPage::FUN_004e25c0()
{
    if (field_1ec != DAT_00746574 || field_148 != DAT_00746578 || field_9c != g_items_have_tips
        || field_d0 != DAT_00746588 || field_d4 != DAT_0074658c) {
        FUN_00627990();
        field_1ec = DAT_00746574;
        field_148 = DAT_00746578;
        field_9c = g_items_have_tips;
        field_d0 = DAT_00746588;
        field_d4 = DAT_0074658c;
        FUN_004d3b80();
        return;
    }
    if (field_1d4 != DAT_0078144c) {
        field_1d4 = DAT_0078144c;
        if (shown_kind && field_1dc) {
            field_124->enable(1);
            field_128->enable(1);
            if (!DAT_0078144c && shown_kind && field_1dc) {
                field_124->set_shown(5);
                field_128->set_shown(5);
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
    if (!shown_kind)
        return;
    if (shown_kind != 2) {
        if (DAT_00746570) {
            if (!field_1d9) {
                int hp, most, shield, most_shield;
                if (g_selected_object) {
                    MapObject *object = (MapObject *)g_selected_object;
                    hp = object->GetHP();
                    most = object->max_hp();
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
            FUN_004d8d50((MapObject *)g_selected_object, &state, &hp, &shield, &b, &armour, &c, &d, &e,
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
            ((UnitList *)g_selected_object)->FUN_004c2eb0(&hp, &most, &count, &ammo);
            if (field_228 != count || field_22c != hp || field_230 != most || field_234 != ammo) {
                field_228 = count;
                field_22c = hp;
                field_230 = most;
                field_234 = ammo;
                FUN_004d9630(count, hp, most, ammo);
            }
        }
    }
    if ((shown_kind == 1 && field_1dc) || shown_kind == 2) {
        if (DAT_00746574 && g_selected_object) {
            CActive *object = (CActive *)g_selected_object;
            int order = object->command_index;
            if (object->commands.count != field_1e0 || (object->command_flags & 8) != field_1e8)
                FUN_004d7ef0();
            else if (order != field_1e4) {
                field_1e4 = order;
                if (order >= 0)
                    field_110->select_line(order);
                else
                    field_110->select_line(-1);
            }
        }
    } else if (shown_kind == 3 && field_1dc)
        FUN_004da780();
    else if (shown_kind == 4 && field_1dc)
        FUN_004e09a0();
}

// Its messages (Windows' numbers): its buttons (0), a line chosen in its two
// lists (0x11), and the right button let go (0x205)
int SelectionPage::FUN_004e2b60(unsigned message, unsigned id, unsigned position)
{
    int pressed;
    switch (message) {
    case 2:
        clear(g_selected_object, 0);
        return 1;
    case 0:
        switch (id) {
        case 0x6000:
            FUN_004d9880();
            return 1;
        case 0x6008:
            if (!DAT_00746574)
                return 1;
            pressed = field_114->is_checked();
            g_interface->FUN_0048af30(pressed);
            if (pressed)
                field_118->set_checked(0);
            return 1;
        case 0x6009:
            if (!DAT_00746574)
                return 1;
            pressed = field_118->is_checked();
            g_interface->FUN_0048b010(pressed);
            if (pressed)
                field_114->set_checked(0);
            return 1;
        case 0x600a:
            if (!DAT_00746574)
                return 1;
            g_interface->FUN_0048b0f0();
            field_114->set_checked(0);
            field_118->set_checked(0);
            return 1;
        case 0x600b:
            if (!DAT_00746574)
                return 1;
            g_interface->FUN_0048b160();
            field_114->set_checked(0);
            field_118->set_checked(0);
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
            && id < (unsigned)(field_134.count + field_1f8 + 0x6180)) {
            WORD index = ((WORD *)field_188.elements)[id - field_1f8 - 0x6180];
            MenuCommand *command = &field_1f0->elements[index];
            if (FUN_00458a60(command->command_type))
                g_interface->FUN_0048c900(command, index);
            return 1;
        }
        break;
    case 0x11:
        switch (id) {
        case 0x6006:
            if (!(field_10c->control_flags & 0x300000) && field_10c->selected_line >= 0
                && field_10c->selected_line != -1)
                g_interface->FUN_0048b1c0(field_10c->selected_line);
            return 1;
        case 0x6007:
            if (DAT_00746574) {
                if (field_1e4 >= 0)
                    field_110->select_line(field_1e4);
                else
                    field_110->select_line(-1);
            }
            return 1;
        }
        break;
    case 0x205:
        if (shown_kind == 1 || shown_kind == 3 || shown_kind == 4) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&field_94->screen_place, point)) {
                g_interface->FUN_0048b820();
                return 1;
            }
        }
        if (shown_kind == 2) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&field_10c->screen_place, point)) {
                int line = field_10c->FUN_006354a0(&point);
                if (line == -1) {
                    if (field_10c->texts.count <= 0)
                        return 1;
                    line = field_10c->texts.count - 1;
                }
                g_interface->FUN_0048b5c0(line);
                return 1;
            }
        }
        if ((shown_kind == 1 || shown_kind == 2) && DAT_00746574 && field_110) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&field_110->screen_place, point)) {
                int line = field_110->FUN_006354a0(&point);
                if (line != -1) {
                    g_interface->FUN_0048c620(line);
                    return 1;
                }
            }
        }
        if (DAT_007465b4 && outermost()) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(TEMPORARY(outermost()->inner_place()), point)) {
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
void SelectionPage::FUN_004e3fa0()
{
    CLOSE_TIPS_CALLED(field_f0)
    if (!(g_panels_shown & 0x10) || !DAT_0074657c
        || ((g_panels_shown & 3) != 2 && (g_panels_shown & 3) != 3))
        return;
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(DAT_00781158, DAT_0078115c, 1, FUN_004e4790)
    TabControl *tabs = (TabControl *)parent();
    Dialog *page;
    for (int i = 0; (page = tabs->page(i)) != 0; i++) {
        switch (page->class_bits()) {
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
            HeldWindow label((Window *)((TabControl *)field_90)->labels.elements[i]);
            rect = label.field_0->screen_place;
        }
        ControlTip *tip = new_tip();
        tip->FUN_0063a850(DAT_00781158.buffer->text, &rect, 1, 0, 0, 0);
        if (DAT_00781454)
            tip->FUN_0063ac10(0);
        ADD_TIP(field_f0, tip)
    }
}

// --- the commands' buttons --------------------------------------------------

STATIC_TEXT(DAT_00781354, FUN_004da700)
STATIC_TEXT(DAT_00781350, FUN_004da6d0)
STATIC_TEXT(DAT_0078134c, FUN_004da6a0)
extern "C" BYTE DAT_00781358;
extern "C" float g_screen_scale;        // the interface's scale
extern "C" WORD DAT_00746684[8];        // the commands that have buttons elsewhere

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline int elsewhere(WORD command)
{
    for (const WORD *other = DAT_00746684; other < DAT_00746684 + 8; other++)
        if (*other == command)
            return 1;
    return 0;
}

static __forceinline void add_text(LSClass_0074facc *texts, const WideText *text)
{
    int index = texts->count;
    texts->FUN_004095a0(index + 1, -1, 1);
    texts->elements[index].ref(text);
}

// The commands' buttons made again, from one on, as many as there's room
// for: one under another, and when it's across, in columns
void SelectionPage::FUN_004d9e10(int first)
{
    RECT all = { 0, 0, 0, 0 };
    int on = tabs()->current() && tabs()->current() == this && !DAT_00781454;
    tabs()->place_inside_frame(&all);
    RECT room;
    room.left = field_1c0 + all.left;
    room.top = field_1c4 + all.top;
    if (shown_kind == 3 || shown_kind == 4) {
        room.right = field_1b0.right - field_1b0.left + room.left;
        room.bottom = field_1b0.bottom - field_1b0.top + room.top;
    } else {
        room.right = field_1a0.right - field_1a0.left + room.left;
        room.bottom = field_1a0.bottom - field_1a0.top + room.top;
    }
    FUN_004e33b0();
    RECT place = { 0, 0, 0, 0 };
    int height = g_looks[3]->height;
    int x, y;
    if (field_19c) {
        int margin = (int)(g_screen_scale * 4.0f) / 2;
        x = room.left + margin;
        y = room.top + margin;
    } else {
        x = (room.right - field_108 - room.left) / 2 + room.left;
        y = room.top - (int)(g_screen_scale * -4.0f) / 2;
    }
    SelectionCommandArray *commands = field_1f0;
    field_1f8 = first;
    int shown = 0;
    int before = 0;
    int i;
    for (i = 0; i < commands->count; i++) {
        if (elsewhere(commands->elements[i].command_type) || commands->elements[i].field_c)
            continue;
        if (before == first)
            break;
        before++;
    }
    int id = first + 0x6180;
    for (; i < commands->count; i++) {
        MenuCommand *command = &commands->elements[i];
        if (elsewhere(command->command_type) || command->field_c)
            continue;
        place.left = x;
        place.right = field_108 + x;
        place.top = y;
        place.bottom = y + height;
        START_STATIC(DAT_00781354, DAT_00781358, 1, FUN_004da700)
        if (!command->field_8)
            DAT_00781354.ref(&command->command_name);
        else if (command->field_1c.buffer->length)
            DAT_00781354.ref(&command->field_1c);
        else
            look_up_text(&DAT_00781354, "translateCommandGroupDefault");
        Button *button = new_button();
        button->LS_00639810(DAT_00781354.buffer->text, 0x90000000, &place, this, id,
                            g_looks[3]);
        field_134.add(button);
        if (DAT_00746578) {
            if (!command->field_24.buffer->length) {
                field_14c.add_window(0);
                field_160.add(0);
                WideText empty;
                empty.init();
                add_text((LSClass_0074facc *)&field_174, &empty);
                empty.release();
            } else {
                START_STATIC(DAT_00781350, DAT_00781358, 2, FUN_004da6d0)
                DAT_00781350.ref(&command->field_24);
                ControlTip *tip = new_tip();
                wrap_text(&DAT_00781350, field_108 * 2, g_looks[19], -1, 0);
                if (command->field_10 && DAT_00746580) {
                    int key = DAT_0075e3c8[command->command_type];
                    if (key != -1 && DAT_0075eb70[key].field_0 && DAT_0075eb70[key].field_4) {
                        START_STATIC(DAT_0078134c, DAT_00781358, 4, FUN_004da6a0)
                        FUN_00408990(key, DAT_0075eb70[key].field_4, DAT_0075eb70[key].field_8,
                                     &DAT_0078134c, 1);
                        DAT_00781350.append(DAT_00745ccc);
                        DAT_00781350.append(DAT_0078134c.buffer->text);
                    }
                }
                tip->FUN_0063a7c0(DAT_00781350.buffer->text, button, 0, 0, 0);
                if (!on)
                    tip->FUN_0063ac10(0);
                field_14c.add_window(tip);
                field_160.add(1);
                add_text((LSClass_0074facc *)&field_174, &DAT_00781350);
            }
        }
        Class_0073a9b8 *indices = (Class_0073a9b8 *)&field_188;
        int last = indices->count;
        indices->FUN_00525b90(last + 1, -1, 1);
        indices->elements[last] = (WORD)i;
        shown++;
        id++;
        int gap;
        if (field_19c) {
            gap = -((int)(g_screen_scale * 4.0f) / 2);
            y += height - gap;
            if (y - gap + height > room.bottom) {
                x += field_108 - gap;
                y = room.top - gap;
            }
        } else {
            x = (room.right - field_108 - room.left) / 2 + room.left;
            gap = -((int)(g_screen_scale * 4.0f) / 2);
            y += height - gap;
        }
        if (field_19c ? field_108 - gap + x > room.right : y - gap + height > room.bottom)
            break;
    }
    field_1fc = shown - 1 + field_1f8;
}

// --- a transporter's texts --------------------------------------------------

STATIC_TEXT(DAT_007811c0, FUN_004e1670)
STATIC_TEXT(LSDAT_007a239c, FUN_004e1640)
STATIC_TEXT(LSDAT_007a2398, FUN_004e1610)
STATIC_TEXT(DAT_007811b4, FUN_004e15e0)
STATIC_TEXT(DAT_007811b0, FUN_004e15b0)
STATIC_TEXT(DAT_007811ac, FUN_004e1580)
STATIC_TEXT(LSDAT_007a2388, FUN_004e1550)
STATIC_TEXT(LSDAT_007a2384, FUN_004e1520)
STATIC_TEXT(LSDAT_007a237c, LS_004e0e40)
STATIC_TEXT(DAT_0078119c, FUN_004e14f0)
STATIC_TEXT(DAT_00781198, FUN_004e14c0)
extern "C" BYTE DAT_007811c4;
extern "C" BYTE DAT_007811a0;

// The text shown at the end of its page, in place of the one there was
#define SHOW_TEXT(text_)                                                       \
    {                                                                          \
        RECT all = { 0, 0, 0, 0 };                                             \
        RECT place = { 0, 0, 0, 0 };                                           \
        tabs()->place_inside_frame(&all);                                      \
        int margin = (int)(g_screen_scale * -2.0f);                            \
        int left = field_214 - margin + all.left;                              \
        int right = field_204.right - (int)(g_screen_scale * 2.0f) - field_204.left + left;     \
        int top = field_218 - margin + all.top;                                \
        int bottom = field_204.bottom - field_204.top + margin + top;          \
        int length = text_.buffer->length;                                     \
        if (text_.own_char(length - 1) == '\n')                               \
            text_.own_char(text_.buffer->length - 1) = 0;                      \
        SIZE size = measure_text(text_.buffer->text, 0, g_looks[2]->found_font(0), -1, 0);              \
        place.left = left;                                                     \
        place.right = left + size.cx;                                          \
        place.top = top;                                                       \
        if (place.right > right) {                                             \
            place.right = right;                                               \
            place.bottom = bottom;                                             \
        } else {                                                               \
            place.bottom = top + size.cy;                                      \
            if (place.bottom > bottom)                                         \
                place.bottom = bottom;                                         \
        }                                                                      \
        Control *old = (Control *)control(0x600f);                                           \
        if (old)                                                               \
            old->close();                                                      \
        new_label()->make_text(text_.buffer->text, 0x90000000, &place, this, 0x600f,            \
                               g_looks[2]);                                    \
    }

// What it's doing, its units and its money, shown again if any has changed
void SelectionPage::FUN_004e09a0()
{
    START_STATIC(DAT_007811c0, DAT_007811c4, 1, FUN_004e1670)
    START_STATIC(LSDAT_007a239c, DAT_007811c4, 2, FUN_004e1640)
    START_STATIC(LSDAT_007a2398, DAT_007811c4, 4, FUN_004e1610)
    int changed = 0;
    LSDAT_007a2398.assign(g_empty_wide_text);
    Transport *transporter = (Transport *)g_selected_object;
    if (!transporter)
        return;
    int state;
    if (transporter->transport_state == 4)
        state = 0;
    else if (transporter->transport_state == 3 || transporter->transport_state == 5)
        state = 1;
    else
        state = 2;
    if (state != shown_values[0]) {
        shown_values[0] = state;
        changed = 1;
    }
    if (shown_values[0] == 0) {
        LONG_OR_SHORT(DAT_007811c0, DAT_007811b4, 8, FUN_004e15e0,
                      "translateTransporterUnloadingLong", DAT_007811b0, DAT_007811c4, 0x10,
                      FUN_004e15b0, "translateTransporterUnloadingShort", DAT_007811c4)
        LSDAT_007a2398.append(DAT_007811c0.buffer->text);
        LSDAT_007a2398.append(L"\n");
    } else if (shown_values[0] == 1) {
        LONG_OR_SHORT(DAT_007811c0, DAT_007811ac, 0x20, FUN_004e1580,
                      "translateTransporterWaitingLong", LSDAT_007a2388, DAT_007811c4, 0x40,
                      FUN_004e1550, "translateTransporterWaitingShort", DAT_007811c4)
        LSDAT_007a2398.append(DAT_007811c0.buffer->text);
        LSDAT_007a2398.append(L"\n");
    }
    if (transporter->carried_vehicles.count != shown_values[3]) {
        changed = 1;
        shown_values[3] = transporter->carried_vehicles.count;
    }
    int most = (int)transporter->entry_values[0x84 / 4];
    if (most != shown_values[4]) {
        changed = 1;
        shown_values[4] = most;
    }
    LONG_OR_SHORT(DAT_007811c0, LSDAT_007a2384, 0x80, FUN_004e1520,
                  "translateTransporterCountUnitsLong", LSDAT_007a237c, DAT_007811a0, 1,
                  LS_004e0e40, "translateTransporterCountUnitsShort", DAT_007811c4)
    format_wide(&LSDAT_007a239c, DAT_007811c0.buffer->text, shown_values[3], shown_values[4]);
    LSDAT_007a2398.append(LSDAT_007a239c.buffer->text);
    LSDAT_007a2398.append(L"\n");
    if (transporter->field_150 != shown_values[5]) {
        changed = 1;
        shown_values[5] = transporter->field_150;
    }
    LONG_OR_SHORT(DAT_007811c0, DAT_0078119c, 2, FUN_004e14f0,
                  "translateTransporterMoneyInsideLong", DAT_00781198, DAT_007811a0, 4,
                  FUN_004e14c0, "translateTransporterMoneyInsideShort", DAT_007811a0)
    format_wide(&LSDAT_007a239c, DAT_007811c0.buffer->text, shown_values[5]);
    LSDAT_007a2398.append(LSDAT_007a239c.buffer->text);
    LSDAT_007a2398.append(L"\n");
    if (changed)
        SHOW_TEXT(LSDAT_007a2398)
}
