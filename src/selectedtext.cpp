// The selection's panel (src/pages.h, SelectionPage): what's selected named,
// texts broken into lines, its messages, and the panel brought up to date.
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
#include "selectedtext.h"
#include "options.h"
#include "newcontrols.h"

extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit
extern "C" int g_shortcuts_in_tips;     // the keys in them,
extern "C" int g_shows_building_numbers;  // the buildings' numbers
extern "C" CommandType *__stdcall command_type_of(int type);    // a command's type, or 0
extern "C" const WCHAR g_line_end[];    // the end of a line
extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

// --- what an object is called -----------------------------------------------

// An object's name: a unit's own, the one of what a building of kind 0x1a is
// to become, a building's text, or its record's
extern "C" void __stdcall name_of_object(CountedObject *object, WideText *name)
{
    if (!object) {
        empty_text(*name);
        return;
    }
    if (IS_A(object, OBJECT_UNIT_LIST)) {
        ((UnitList *)object)->get_title(name);
        return;
    }
    int id;
    if (IS_A(object, OBJECT_BUILDING)) {
        Building *building = (Building *)object;
        if (building->building_kind == BUILDING_COPULA && building->raised_building
            && building->raised_building->entry_id != -1) {
            name_of(building->raised_building->entry_id, *name);
            return;
        }
        name_of(((MapObject *)object)->entry_id, *name);
        return;
    }
    if ((object->class_bits() & 0x400101) == 0x400101) {
        name->ref(&((ScriptedUnit *)object)->unit_name);
        return;
    }
    id = ((MapObject *)object)->entry_id;
    name_of(id, *name);
}

// --- a text broken into lines -----------------------------------------------

// The words of the text broken now
extern "C" WideTextArrayInUse g_broken_words;
extern "C" BYTE g_wrap_text_statics;

void __cdecl destruct_broken_words()
{
    g_broken_words.destruct();
}

static __forceinline void forget_words()
{
    if (g_broken_words.count > 0) {
        destruct_strings((ByteText *)g_broken_words.elements, g_broken_words.count);
        g_broken_words.count = 0;
    }
}

static __forceinline void add_word(const WideText *word)
{
    int index = g_broken_words.count;
    g_broken_words.set_size(index + 1, -1, 1);
    g_broken_words.elements[index].ref(word);
}

// A text broken with line feeds, between its words, so that no line is wider
// than this in a look's font, in at most so many lines (-1: as many as it
// takes); how many it makes. Its own line feeds stay
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look,
                                   int most_lines, int marked)
{
    if (!(g_wrap_text_statics & 1)) {
        g_wrap_text_statics |= 1;
        g_broken_words.construct();
        set_vftable(&g_broken_words, &WideTextArrayInUse::vftable);
        register_exit(destruct_broken_words);
    }
    GameFont *font = look->called_font_first(0);
    forget_words();
    unsigned flags = marked ? 0x40 : 0;       // TEXT_MARKED (src/text.cpp)
    if (measure_text(text->buffer->text, flags, font, -1, 0).cx <= width) {
        forget_words();
        return 1;
    }
    text->trim_left();
    text->trim_right();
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
        text->trim_left();
    }
    empty_text(*text);
    int space = font->glyphs[' '].glyph_width;
    int x = 0;
    int lines = 1;
    for (int i = 0; i < g_broken_words.count; i++) {
        int at = g_broken_words.elements[i].find('\n', -1);
        if (at == -1) {
            int wide = measure_text(g_broken_words.elements[i].buffer->text, flags, font, -1, 0).cx;
            if ((x > 0 ? space : 0) + wide + x > width && (most_lines == -1 || lines < most_lines)) {
                if (text->buffer->length > 0) {
                    lines++;
                    text->append(L"\n");
                }
                text->append(g_broken_words.elements[i].buffer->text);
                x = wide;
            } else {
                if (x > 0) {
                    text->append(L" ");
                    x += space;
                }
                text->append(g_broken_words.elements[i].buffer->text);
                x += wide;
            }
        } else {
            WideText part;
            g_broken_words.elements[i].left(&part, at);
            int wide = measure_text(part.buffer->text, flags, font, -1, 0).cx;
            if ((x > 0 ? space : 0) + wide + x > width && (most_lines == -1 || lines < most_lines)) {
                if (text->buffer->length > 0) {
                    lines++;
                    text->append(L"\n");
                }
            } else if (x > 0)
                text->append(L" ");
            text->append(part.buffer->text);
            {
                WideText rest;
                part.ref(g_broken_words.elements[i].from(&rest, at + 1));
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
    START_STATIC(name, g_refresh_command_texts_statics, bit, destroyed)        \
    name.ref(&command->description);                                           \
    wrap_text(&name, half_tip_width * 2, g_looks[19], -1, 0);                  \
    if (command->works_by_key && g_shortcuts_in_tips) {                        \
        int place = g_command_places[command->command_type];                   \
        if (place != -1 && g_command_keys[place].command_number && g_command_keys[place].key) { \
            START_STATIC(keys, g_refresh_command_texts_statics, bit_2, destroyed_2) \
            format_command_keys(place, g_command_keys[place].key, g_command_keys[place].held_key, \
                                &keys, 1);                                     \
            name.append(g_line_end);                                           \
            name.append(keys.buffer->text);                                    \
        }                                                                      \
    }                                                                          \
    command_tip_texts.elements[i].ref(&name);                                  \
    changed = 1;

STATIC_TEXT(g_former_command_text, destruct_former_command_text)
STATIC_TEXT(g_command_name_text, destruct_command_name_text)
STATIC_TEXT(g_command_keys_text, destruct_command_keys_text)
STATIC_TEXT(g_other_command_name_text, destruct_other_command_name_text)
STATIC_TEXT(g_other_command_keys_text, destruct_other_command_keys_text)

// The commands' buttons' texts, as the commands have them now: short, or
// pressed; and with a, their tips
void SelectionPage::refresh_command_texts(int tips_too)
{
    START_STATIC(g_former_command_text, g_refresh_command_texts_statics, 1, destruct_former_command_text)
    int changed = 0;
    int count = 0;
    if (commands) {
        count = commands->count;
        if (command_buttons.count < count)
            count = command_buttons.count;
    }
    for (int i = 0; i < count; i++) {
        Button *button = command_buttons.elements[i];
        button->get_text(&g_former_command_text);
        WORD index = ((WORD *)command_indices.elements)[i];
        if (index >= commands->count)
            continue;
        MenuCommand *command = &commands->elements[index];
        if (!command->units_differ) {
            if (same(command->command_name, g_former_command_text.buffer->text))
                continue;
            button->set_text(&command->command_name);
            if (!tips_too || !g_command_tips_shown)
                continue;
            NAME_WITH_KEYS(command, g_command_name_text, 2, destruct_command_name_text, g_command_keys_text,
                           4, destruct_command_keys_text)
        } else {
            if (same(command->second_name, g_former_command_text.buffer->text))
                continue;
            button->set_text(&command->second_name);
            if (!tips_too || !g_command_tips_shown)
                continue;
            NAME_WITH_KEYS(command, g_other_command_name_text, 8, destruct_other_command_name_text,
                           g_other_command_keys_text, 0x10, destruct_other_command_keys_text)
        }
    }
    if (changed)
        make_tips();
}

STATIC_TEXT(g_object_description_text, destruct_object_description_text)
STATIC_TEXT(g_interface_our_base_prefix_in_selectedtext_text,
            destruct_interface_our_base_prefix_in_selectedtext_text)

// The texts and bars of an object
void SelectionPage::show_object_texts(CountedObject *object)
{
    if (g_picture_replaces_texts) {
        START_STATIC(g_object_description_text, g_show_object_texts_statics, 1,
                     destruct_object_description_text)
        name_of_object(object, &g_object_description_text);
        if (g_items_have_tips && picture) {
            int shown = ((TabControl *)parent())->current()
                && ((TabControl *)parent())->current() == this && !g_statistics_open;
            {
                WideText empty;
                empty.init();
                picture_text->set_text(&empty);
                empty.release();
            }
            RECT rect = { 0, 0, 0, 0 };
            picture->place_inside_frame(&rect);
            wrap_text(&g_object_description_text, picture_text_width * 2, g_looks[19], -1, 0);
            close_tip_called(picture_tip);
            empty_text(picture_tip_text);
            ControlTip *tip = new_tip();
            tip->make_for_control(g_object_description_text.buffer->text, picture, 1, 0, 0);
            if (!shown)
                tip->set_on(0);
            assign_window(picture_tip, tip);
            picture_tip_text.ref(&g_object_description_text);
        } else {
            wrap_text(&g_object_description_text, picture_text_width, g_looks[52], -1, 0);
            picture_text->set_text(&g_object_description_text);
        }
        if (IS_A(object, OBJECT_BUILDING)
            && ((Building *)object)->number != -1 && is_own && g_shows_building_numbers) {
            if (g_interface->get_part()->is_base == 1) {
                FORMAT(g_interface_our_base_prefix_in_selectedtext_text, g_show_object_texts_statics, 2,
                       destruct_interface_our_base_prefix_in_selectedtext_text,
                       "translateInterfaceOurBasePrefix")
                format_wide(&g_object_description_text, L"%s%d",
                            g_interface_our_base_prefix_in_selectedtext_text.buffer->text,
                             ((Building *)object)->number);
            } else
                format_wide(&g_object_description_text, L"%d", ((Building *)object)->number);
            name_text->set_text(&g_object_description_text);
        } else {
            WideText empty;
            empty.init();
            name_text->set_text(&empty);
            empty.release();
        }
        if (!is_unit_list) {
            MapObject *hit = (MapObject *)object;
            shown_hit_points = 0xdefabcde;
            shown_shield = 0xefabcdef;
            shown_most_shield = 0xfabcdefa;
            shown_armour = 0xabcdefab;
            shown_hit_points = hit->GetHP();
            shown_shield = hit->max_hp();
            shown_most_shield = hit->GetShield();
            shown_armour = hit->get_max_shield();
            set_bars(shown_hit_points, shown_shield, shown_most_shield, shown_armour);
        }
    } else if (!is_unit_list) {
        show_object_values((MapObject *)object);
    } else {
        shown_state = 0xabcdefab;
        field_220 = 0xbcdefabc;
        field_224 = 0xcdefabcd;
        shown_hit_points = 0xdefabcde;
        shown_shield = 0xefabcdef;
        shown_most_shield = 0xfabcdefa;
        shown_armour = 0xabcdefab;
        shown_damage = 0xbcdefabc;
        shown_range = 0xcdefabcd;
        shown_ammunition = 0xdefabcde;
        shown_mines = 0xefabcdef;
        shown_resources = 0xfabcdefa;
        ((UnitList *)object)->add_up(&shown_shield, &shown_most_shield, &shown_hit_points, &shown_armour);
        show_group_texts(shown_hit_points, shown_shield, shown_most_shield, shown_armour);
    }
}

// Brought up to date: made again if the options have changed, else what's
// shown of the selection where it has
void SelectionPage::refresh()
{
    if (had_orders_shown != g_orders_shown || had_command_tips != g_command_tips_shown || had_tips
        != g_items_have_tips
        || had_hit_point_bars != g_hit_point_bars_shown || had_shield_bars != g_shield_bars_shown) {
        close_children();
        had_orders_shown = g_orders_shown;
        had_command_tips = g_command_tips_shown;
        had_tips = g_items_have_tips;
        had_hit_point_bars = g_hit_point_bars_shown;
        had_shield_bars = g_shield_bars_shown;
        make_controls();
        return;
    }
    if (had_hidden_arrows != g_hide_unusable_arrows) {
        had_hidden_arrows = g_hide_unusable_arrows;
        if (shown_kind && is_own) {
            back_button->enable(1);
            forward_button->enable(1);
            if (!g_hide_unusable_arrows && shown_kind && is_own) {
                back_button->set_shown(5);
                forward_button->set_shown(5);
            }
            if (first_command == 0)
                enable_back_called(0);
            else
                enable_back_called(1);
            if (last_command >= command_count - 1)
                enable_forward_called(0);
            else
                enable_forward_called(1);
        }
    }
    if (had_tab_tips != g_tab_tips_shown) {
        had_tab_tips = g_tab_tips_shown;
        make_tab_tips();
    }
    if (!shown_kind)
        return;
    if (shown_kind != 2) {
        if (g_picture_replaces_texts) {
            if (!is_unit_list) {
#ifdef PORT
                int hp = 0, most = 0, shield = 0, most_shield = 0;     // with nothing selected
#else
                int hp, most, shield, most_shield;
#endif
                if (g_selected_object) {
                    MapObject *object = (MapObject *)g_selected_object;
                    hp = object->GetHP();
                    most = object->max_hp();
                    shield = object->GetShield();
                    most_shield = object->get_max_shield();
                }
                if (shown_hit_points != hp || shown_shield != most || shown_most_shield != shield
                    || shown_armour != most_shield) {
                    shown_hit_points = hp;
                    shown_shield = most;
                    shown_most_shield = shield;
                    shown_armour = most_shield;
                    set_bars(hp, most, shield, most_shield);
                }
            }
        } else if (!is_unit_list) {
            int state, hp, shield, max_shield, armour, damage, range, ammo, mines, resources;
            get_object_values((MapObject *)g_selected_object, &state, &hp, &shield, &max_shield, &armour,
                              &damage, &range, &ammo, &mines, &resources);
            if (shown_state != state || shown_hit_points != hp || shown_shield != shield
                || shown_most_shield != max_shield || shown_armour != armour || shown_damage != damage
                || shown_range != range || shown_ammunition != ammo
                || shown_mines != mines || shown_resources != resources) {
                shown_state = state;
                shown_hit_points = hp;
                shown_shield = shield;
                shown_most_shield = max_shield;
                shown_armour = armour;
                shown_damage = damage;
                shown_range = range;
                shown_ammunition = ammo;
                shown_mines = mines;
                shown_resources = resources;
                show_values(state, hp, shield, max_shield, armour, damage, range, ammo, mines, resources);
            }
        } else {
            int hp, most, count, ammo;
            ((UnitList *)g_selected_object)->add_up(&hp, &most, &count, &ammo);
            if (shown_hit_points != count || shown_shield != hp || shown_most_shield != most || shown_armour
                != ammo) {
                shown_hit_points = count;
                shown_shield = hp;
                shown_most_shield = most;
                shown_armour = ammo;
                show_group_texts(count, hp, most, ammo);
            }
        }
    }
    if ((shown_kind == 1 && is_own) || shown_kind == 2) {
        if (g_orders_shown && g_selected_object) {
            CActive *object = (CActive *)g_selected_object;
            int order = object->command_index;
            if (object->commands.count != order_count || (object->command_flags & 8) != orders_repeat)
                fill_order_list();
            else if (order != current_order) {
                current_order = order;
                if (order >= 0)
                    order_list->select_line(order);
                else
                    order_list->select_line(-1);
            }
        }
    } else if (shown_kind == 3 && is_own)
        refresh_building_text();
    else if (shown_kind == 4 && is_own)
        refresh_transporter_text();
}

// Its messages (Windows' numbers): its buttons (0), a line chosen in its two
// lists (0x11), and the right button let go (0x205)
int SelectionPage::page_told(unsigned message, unsigned id, unsigned position)
{
    int pressed;
    switch (message) {
    case 2:
        clear(g_selected_object, 0);
        return 1;
    case 0:
        switch (id) {
        case 0x6000:
            switch_picture_and_texts();
            return 1;
        case 0x6008:
            if (!g_orders_shown)
                return 1;
            pressed = record_button->is_checked();
            g_interface->record_orders(pressed);
            if (pressed)
                quick_record_button->set_checked(0);
            return 1;
        case 0x6009:
            if (!g_orders_shown)
                return 1;
            pressed = quick_record_button->is_checked();
            g_interface->record_orders_quickly(pressed);
            if (pressed)
                record_button->set_checked(0);
            return 1;
        case 0x600a:
            if (!g_orders_shown)
                return 1;
            g_interface->repeat_recorded_orders();
            record_button->set_checked(0);
            quick_record_button->set_checked(0);
            return 1;
        case 0x600b:
            if (!g_orders_shown)
                return 1;
            g_interface->carry_out_recorded_orders();
            record_button->set_checked(0);
            quick_record_button->set_checked(0);
            return 1;
        case 0x600c:
            if (first_command) {
                if (is_wide) {
                    first_command -= commands_at_once;
                    if (first_command < 0)
                        first_command = 0;
                } else
                    first_command--;
                show_commands_from(first_command);
            }
            refresh_arrows();
            return 1;
        case 0x600d:
            if (last_command < command_count - 1) {
                if (is_wide)
                    first_command += commands_at_once;
                else
                    first_command++;
                show_commands_from(first_command);
            }
            refresh_arrows();
            return 1;
        }
        if (commands && id >= (unsigned)(first_command + 0x6180)
            && id < (unsigned)(command_buttons.count + first_command + 0x6180)) {
            WORD index = ((WORD *)command_indices.elements)[id - first_command - 0x6180];
            MenuCommand *command = &commands->elements[index];
            if (command_type_of(command->command_type))
                g_interface->press_menu_command(command, index);
            return 1;
        }
        break;
    case 0x11:
        switch (id) {
        case 0x6006:
            if (!(selected_list->control_flags & 0x300000) && selected_list->selected_line >= 0
                && selected_list->selected_line != -1)
                g_interface->select_one_of_selected(selected_list->selected_line);
            return 1;
        case 0x6007:
            if (g_orders_shown) {
                if (current_order >= 0)
                    order_list->select_line(current_order);
                else
                    order_list->select_line(-1);
            }
            return 1;
        }
        break;
    case 0x205:
        if (shown_kind == 1 || shown_kind == 3 || shown_kind == 4) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&picture->screen_place, point)) {
                g_interface->look_at_first_selected();
                return 1;
            }
        }
        if (shown_kind == 2) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&selected_list->screen_place, point)) {
                int line = selected_list->line_at(&point);
                if (line == -1) {
                    if (selected_list->texts.count <= 0)
                        return 1;
                    line = selected_list->texts.count - 1;
                }
                g_interface->look_at_selected(line);
                return 1;
            }
        }
        if ((shown_kind == 1 || shown_kind == 2) && g_orders_shown && order_list) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&order_list->screen_place, point)) {
                int line = order_list->line_at(&point);
                if (line != -1) {
                    g_interface->look_at_order(line);
                    return 1;
                }
            }
        }
        if (g_right_button_switches_tab && outermost()) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(TEMPORARY(outermost()->inner_place()), point)) {
                show_next_tab();
                return 1;
            }
        }
        break;
    }
    return 0;
}

STATIC_TEXT(g_tab_tip_text, destruct_tab_tip_text)
STATIC_TEXT(g_tab_units_tip_text, destruct_tab_units_tip_text)
STATIC_TEXT(g_tab_build_tip_text, destruct_tab_build_tip_text)
STATIC_TEXT(g_tab_buildings_tip_text, destruct_tab_buildings_tip_text)
STATIC_TEXT(g_tab_platoons_tip_in_selectedtext_1_text, destruct_tab_platoons_tip_in_selectedtext_1_text)
STATIC_TEXT(g_tab_selection_tip_text, destruct_tab_selection_tip_text)
STATIC_TEXT(g_tab_platoons_tip_in_selectedtext_2_text, destruct_tab_platoons_tip_in_selectedtext_2_text)

#define TAB_TIP(text, bit, destroyed, key)                                     \
    FORMAT(text, g_make_tab_tips_statics, bit, destroyed, key)                 \
    g_tab_tip_text.ref(&text);

// The tips of the panel's tabs made again, if the options have them and the
// panel is across the screen
void SelectionPage::make_tab_tips()
{
    CLOSE_TIPS_CALLED(tab_tips)
    if (!(g_panels_shown & 0x10) || !g_tab_tips_shown
        || ((g_panels_shown & 3) != 2 && (g_panels_shown & 3) != 3))
        return;
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(g_tab_tip_text, g_make_tab_tips_statics, 1, destruct_tab_tip_text)
    TabControl *tabs = (TabControl *)parent();
    Dialog *page;
    for (int i = 0; (page = tabs->page(i)) != 0; i++) {
        switch (page->class_bits()) {
        case 1:
            TAB_TIP(g_tab_units_tip_text, 2, destruct_tab_units_tip_text, "translateTabUnitsTip")
            break;
        case 2:
            TAB_TIP(g_tab_build_tip_text, 4, destruct_tab_build_tip_text, "translateTabBuildTip")
            break;
        case 3:
            TAB_TIP(g_tab_buildings_tip_text, 8, destruct_tab_buildings_tip_text, "translateTabBuildingsTip")
            break;
        case 4:
            TAB_TIP(g_tab_platoons_tip_in_selectedtext_1_text, 0x10,
                    destruct_tab_platoons_tip_in_selectedtext_1_text, "translateTabPlatoonsTip")
            break;
        case 5:
            TAB_TIP(g_tab_selection_tip_text, 0x20, destruct_tab_selection_tip_text,
                    "translateTabSelectionTip")
            break;
        default:
            TAB_TIP(g_tab_platoons_tip_in_selectedtext_2_text, 0x40,
                    destruct_tab_platoons_tip_in_selectedtext_2_text, "translateTabPlatoonsTip")
            break;
        }
        {
            HeldWindow label((Window *)((TabControl *)outer_window)->labels.elements[i]);
            rect = label.window->screen_place;
        }
        ControlTip *tip = new_tip();
        tip->make_tip(g_tab_tip_text.buffer->text, &rect, 1, 0, 0, 0);
        if (g_statistics_open)
            tip->set_on(0);
        ADD_TIP(tab_tips, tip)
    }
}

// --- the commands' buttons --------------------------------------------------

STATIC_TEXT(g_command_group_default_text, destruct_command_group_default_text)
STATIC_TEXT(g_command_tip_text, destruct_command_tip_text)
STATIC_TEXT(g_command_tip_keys_text, destruct_command_tip_keys_text)
extern "C" WORD g_later_commands[8];    // the commands that have buttons elsewhere

static __forceinline int elsewhere(WORD command)
{
    for (const WORD *other = g_later_commands; other < g_later_commands + 8; other++)
        if (*other == command)
            return 1;
    return 0;
}

static __forceinline void add_text(WideTextArrayInUse *texts, const WideText *text)
{
    int index = texts->count;
    texts->set_size(index + 1, -1, 1);
    texts->elements[index].ref(text);
}

// The commands' buttons made again, from one on, as many as there's room
// for: one under another, and when it's across, in columns
void SelectionPage::show_commands_from(int first)
{
    RECT all = { 0, 0, 0, 0 };
    int on = tabs()->current() && tabs()->current() == this && !g_statistics_open;
    tabs()->place_inside_frame(&all);
    RECT room;
    room.left = commands_left + all.left;
    room.top = commands_top + all.top;
    if (shown_kind == 3 || shown_kind == 4) {
        room.right = building_commands_room.right - building_commands_room.left + room.left;
        room.bottom = building_commands_room.bottom - building_commands_room.top + room.top;
    } else {
        room.right = commands_room.right - commands_room.left + room.left;
        room.bottom = commands_room.bottom - commands_room.top + room.top;
    }
    close_command_buttons();
    RECT place = { 0, 0, 0, 0 };
    int height = g_looks[3]->height;
    int x, y;
    if (is_wide) {
        int margin = (int)(g_screen_scale * 4.0f) / 2;
        x = room.left + margin;
        y = room.top + margin;
    } else {
        x = (room.right - half_tip_width - room.left) / 2 + room.left;
        y = room.top - (int)(g_screen_scale * -4.0f) / 2;
    }
    SelectionCommandArray *commands = this->commands;
    first_command = first;
    int shown = 0;
    int before = 0;
    int i;
    for (i = 0; i < commands->count; i++) {
        if (elsewhere(commands->elements[i].command_type) || commands->elements[i].is_hidden)
            continue;
        if (before == first)
            break;
        before++;
    }
    int id = first + 0x6180;
    for (; i < commands->count; i++) {
        MenuCommand *command = &commands->elements[i];
        if (elsewhere(command->command_type) || command->is_hidden)
            continue;
        place.left = x;
        place.right = half_tip_width + x;
        place.top = y;
        place.bottom = y + height;
        START_STATIC(g_command_group_default_text, g_show_commands_from_statics, 1,
                     destruct_command_group_default_text)
        if (!command->units_differ)
            g_command_group_default_text.ref(&command->command_name);
        else if (command->second_name.buffer->length)
            g_command_group_default_text.ref(&command->second_name);
        else
            look_up_text(&g_command_group_default_text, "translateCommandGroupDefault");
        Button *button = new_button();
        button->make_by_text(g_command_group_default_text.buffer->text, 0x90000000, &place, this, id,
                             g_looks[3]);
        command_buttons.add(button);
        if (g_command_tips_shown) {
            if (!command->description.buffer->length) {
                command_tips.add_window(0);
                commands_with_tip.add(0);
                WideText empty;
                empty.init();
                add_text((WideTextArrayInUse *)&command_tip_texts, &empty);
                empty.release();
            } else {
                START_STATIC(g_command_tip_text, g_show_commands_from_statics, 2, destruct_command_tip_text)
                g_command_tip_text.ref(&command->description);
                ControlTip *tip = new_tip();
                wrap_text(&g_command_tip_text, half_tip_width * 2, g_looks[19], -1, 0);
                if (command->works_by_key && g_shortcuts_in_tips) {
                    int key = g_command_places[command->command_type];
                    if (key != -1 && g_command_keys[key].command_number && g_command_keys[key].key) {
                        START_STATIC(g_command_tip_keys_text, g_show_commands_from_statics, 4,
                                     destruct_command_tip_keys_text)
                        format_command_keys(key, g_command_keys[key].key, g_command_keys[key].held_key,
                                            &g_command_tip_keys_text, 1);
                        g_command_tip_text.append(g_line_end);
                        g_command_tip_text.append(g_command_tip_keys_text.buffer->text);
                    }
                }
                tip->make_for_control(g_command_tip_text.buffer->text, button, 0, 0, 0);
                if (!on)
                    tip->set_on(0);
                command_tips.add_window(tip);
                commands_with_tip.add(1);
                add_text((WideTextArrayInUse *)&command_tip_texts, &g_command_tip_text);
            }
        }
        ShortArray *indices = (ShortArray *)&command_indices;
        int last = indices->count;
        indices->set_size(last + 1, -1, 1);
        indices->elements[last] = (WORD)i;
        shown++;
        id++;
        int gap;
        if (is_wide) {
            gap = -((int)(g_screen_scale * 4.0f) / 2);
            y += height - gap;
            if (y - gap + height > room.bottom) {
                x += half_tip_width - gap;
                y = room.top - gap;
            }
        } else {
            x = (room.right - half_tip_width - room.left) / 2 + room.left;
            gap = -((int)(g_screen_scale * 4.0f) / 2);
            y += height - gap;
        }
        if (is_wide ? half_tip_width - gap + x > room.right : y - gap + height > room.bottom)
            break;
    }
    last_command = shown - 1 + first_command;
}

// --- a transporter's texts --------------------------------------------------

STATIC_TEXT(g_transporter_format_text, destruct_transporter_format_text)
STATIC_TEXT(g_transporter_line_text, destruct_transporter_line_text)
STATIC_TEXT(g_transporter_text, destruct_transporter_text)
STATIC_TEXT(g_transporter_unloading_long_text, destruct_transporter_unloading_long_text)
STATIC_TEXT(g_transporter_unloading_short_text, destruct_transporter_unloading_short_text)
STATIC_TEXT(g_transporter_waiting_long_text, destruct_transporter_waiting_long_text)
STATIC_TEXT(g_transporter_waiting_short_text, destruct_transporter_waiting_short_text)
STATIC_TEXT(g_transporter_count_units_long_text, destruct_transporter_count_units_long_text)
STATIC_TEXT(g_transporter_count_units_short_text, destruct_transporter_count_units_short_text)
STATIC_TEXT(g_transporter_money_inside_long_text, destruct_transporter_money_inside_long_text)
STATIC_TEXT(g_transporter_money_inside_short_text, destruct_transporter_money_inside_short_text)

// The text shown at the end of its page, in place of the one there was
#define SHOW_TEXT(text_)                                                       \
    {                                                                          \
        RECT all = { 0, 0, 0, 0 };                                             \
        RECT place = { 0, 0, 0, 0 };                                           \
        tabs()->place_inside_frame(&all);                                      \
        int margin = (int)(g_screen_scale * -2.0f);                            \
        int left = texts_left - margin + all.left;                             \
        int right = texts_room.right - (int)(g_screen_scale * 2.0f) - texts_room.left + left;   \
        int top = texts_top - margin + all.top;                                \
        int bottom = texts_room.bottom - texts_room.top + margin + top;        \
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
void SelectionPage::refresh_transporter_text()
{
    START_STATIC(g_transporter_format_text, g_refresh_transporter_text_statics, 1,
                 destruct_transporter_format_text)
    START_STATIC(g_transporter_line_text, g_refresh_transporter_text_statics, 2,
                 destruct_transporter_line_text)
    START_STATIC(g_transporter_text, g_refresh_transporter_text_statics, 4, destruct_transporter_text)
    int changed = 0;
    g_transporter_text.assign(g_empty_wide_text);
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
        LONG_OR_SHORT(g_transporter_format_text, g_transporter_unloading_long_text, 8,
                      destruct_transporter_unloading_long_text,
                      "translateTransporterUnloadingLong", g_transporter_unloading_short_text,
                      g_refresh_transporter_text_statics, 0x10,
                      destruct_transporter_unloading_short_text, "translateTransporterUnloadingShort",
                      g_refresh_transporter_text_statics)
        g_transporter_text.append(g_transporter_format_text.buffer->text);
        g_transporter_text.append(L"\n");
    } else if (shown_values[0] == 1) {
        LONG_OR_SHORT(g_transporter_format_text, g_transporter_waiting_long_text, 0x20,
                      destruct_transporter_waiting_long_text,
                      "translateTransporterWaitingLong", g_transporter_waiting_short_text,
                      g_refresh_transporter_text_statics, 0x40,
                      destruct_transporter_waiting_short_text, "translateTransporterWaitingShort",
                      g_refresh_transporter_text_statics)
        g_transporter_text.append(g_transporter_format_text.buffer->text);
        g_transporter_text.append(L"\n");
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
    LONG_OR_SHORT(g_transporter_format_text, g_transporter_count_units_long_text, 0x80,
                  destruct_transporter_count_units_long_text,
                  "translateTransporterCountUnitsLong", g_transporter_count_units_short_text,
                  g_refresh_transporter_text_statics_2, 1,
                  destruct_transporter_count_units_short_text, "translateTransporterCountUnitsShort",
                  g_refresh_transporter_text_statics)
    format_wide(&g_transporter_line_text, g_transporter_format_text.buffer->text, shown_values[3],
                shown_values[4]);
    g_transporter_text.append(g_transporter_line_text.buffer->text);
    g_transporter_text.append(L"\n");
    if (transporter->money != shown_values[5]) {
        changed = 1;
        shown_values[5] = transporter->money;
    }
    LONG_OR_SHORT(g_transporter_format_text, g_transporter_money_inside_long_text, 2,
                  destruct_transporter_money_inside_long_text,
                  "translateTransporterMoneyInsideLong", g_transporter_money_inside_short_text,
                  g_refresh_transporter_text_statics_2,
                  4,
                  destruct_transporter_money_inside_short_text, "translateTransporterMoneyInsideShort",
                  g_refresh_transporter_text_statics_2)
    format_wide(&g_transporter_line_text, g_transporter_format_text.buffer->text, shown_values[5]);
    g_transporter_text.append(g_transporter_line_text.buffer->text);
    g_transporter_text.append(L"\n");
    if (changed)
        SHOW_TEXT(g_transporter_text)
}
