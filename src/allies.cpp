// The dialogs of the players (src/dialog.h): one chosen for what's selected,
// the alliances, one offered, units or money given to an ally, and the
// script of what's selected. And the texts they share: a player's name when
// it has none, a text in a player's colour.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "player.h"
#include "part.h"
#include "lists.h"
#include "repair.h"
#include "mission.h"
#include "resize.h"
#include "race.h"
#include "objectkind.h"

extern "C" BYTE g_fill_lists_statics_3, g_set_controls_statics, g_show_question_statics,
    g_set_buttons_for_statics, g_colour_text_called_statics;
extern "C" BYTE g_name_by_race_statics, g_gift_dialog_message_statics, g_fill_lists_statics_2,
    g_fill_lists_statics, g_refresh_statics;
extern "C" BYTE g_fill_player_list_statics;

// The players' colours (0xaabbggrr), by number
extern "C" unsigned g_player_text_colours[16];

// The amounts of money to give, and the one chosen
extern "C" int g_gift_amounts[4];
extern "C" int g_chosen_gift;

extern "C" void __stdcall name_by_race(WideText *name, int race);
extern "C" void __stdcall colour_text_called(WideText *text, int colour);

// What another player is to the one shown: 0 offered an alliance, 1 an
// ally, 2 neutral, 3 an enemy
static __forceinline int standing(int number)
{
    Player *player = g_interface->get_part()->player;
    int bit = 1 << number;
    int standing;
    if (player->alliances_offered & bit)
        standing = 0;
    else if (player->allies & bit)
        standing = 1;
    else {
        standing = 2;
        if (!(player->neutrals & bit))
            standing = 3;
    }
    return standing;
}

// --- a player chosen for what's selected ------------------------------------

PlayerChoiceDialog *PlayerChoiceDialog::construct()
{
    Dialog::construct();
    start_array(player_numbers);
    set_vftable(this, &PlayerChoiceDialog::vftable);
    return this;
}

PlayerChoiceDialog *PlayerChoiceDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &PlayerChoiceDialog::vftable);
    destroy_array(player_numbers, &NumberArrayBase::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall player_choice_procedure(Dialog *window, unsigned message, int a, int b);

int PlayerChoiceDialog::open_player_choice()
{
    open_dialog(this, 0x92, player_choice_procedure);
    return 1;
}

int PlayerChoiceDialog::own_class_bits()
{
    return 15;
}

extern "C" int __stdcall player_choice_procedure(Dialog *window, unsigned message, int a, int b)
{
    switch (message) {
    case 1:
        ((PlayerChoiceDialog *)window)->fill_player_list();
        return 1;
    case 0:
        switch (a) {
        case 1: {
            if (commands_are_blocked())
                break;
            PlayerChoiceDialog *dialog = (PlayerChoiceDialog *)window;
            ListControl *list = (ListControl *)dialog->control(0x509);
            if (list) {
                int index = list->selection();
                if (index != -1 && index < dialog->player_numbers.count)
                    g_interface->give_player_command(dialog->player_numbers.elements[index]);
            }
            dialog->close(-1);
            break;
        }
        case 2:
            window->close(-1);
            return 1;
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->close(-1);
            return 1;
        }
        default_dialog_procedure(window, 0x101, a, b);
        return 1;
    default:
        default_dialog_procedure(window, message, a, b);
        return 1;
    }
}

STATIC_TEXT(g_player_choice_name, destruct_player_choice_name)

// The players' names, the one's shown first, and the one what's selected paints
// with now selected, when it's the same for all
void PlayerChoiceDialog::fill_player_list()
{
    START_STATIC(g_player_choice_name, g_fill_player_list_statics, 1, destruct_player_choice_name)
    int own = g_interface->get_part()->player->colour;
    ListControl *list = (ListControl *)control(0x509);
    g_interface->get_part()->player->copy_name((WideText *)&g_player_choice_name);
    name_by_race(&g_player_choice_name, g_interface->get_part()->player->race);
    player_numbers.add_sized(own);
    list->append(g_player_choice_name.buffer->text, own + 1);
    for (Player **slot = g_players; slot < g_players + 16; slot++) {
        Player *player = *slot;
        if (!player || player->colour == own)
            continue;
        int number = player->colour;
        player->copy_name((WideText *)&g_player_choice_name);
        name_by_race(&g_player_choice_name, player->race);
        player_numbers.add_sized(number);
        list->append(g_player_choice_name.buffer->text, number + 1);
    }
    ObjectArray **selected = &g_interface->selected_here()->array;
    int i = -1;
    int painted = -1;
    int found = 0;
    while (List<ByDeleting>::next_live(*selected, i)) {
        RepairVehicle *unit = (RepairVehicle *)(*selected)->elements[i];
        if (!unit || !IS_A(unit, OBJECT_REPAIR_VEHICLE)
            || !unit->can_paint())
            continue;
        if (!found) {
            found = 1;
            painted = unit->repaint_number;
        } else if (painted != -1 && unit->repaint_number != painted)
            painted = -1;
    }
    if (painted != -1) {
        int n;
        for (n = 0; n < player_numbers.count; n++)
            if (player_numbers.elements[n] == painted)
                break;
        if (n < player_numbers.count)
            list->select_line(n);
    }
}

// --- the alliances ----------------------------------------------------------

AlliancesDialog *AlliancesDialog::construct()
{
    Dialog::construct();
    start_array(listed_players);
    start_array(listed_colours);
    start_array(listed_states);
    set_vftable(this, &AlliancesDialog::vftable);
    name_list = 0;
    race_list = 0;
    state_list = 0;
    action_buttons[0] = 0;
    action_buttons[1] = 0;
    action_buttons[2] = 0;
    action_buttons[3] = 0;
    return this;
}

AlliancesDialog *AlliancesDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &AlliancesDialog::vftable);
    destroy_array(listed_states, &NumberArrayBase::vftable);
    destroy_array(listed_colours, &NumberArrayBase::vftable);
    destroy_array(listed_players, &NumberArrayBase::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void AlliancesDialog::scroll_with_names()
{
    int first = name_list->first_line;
    if (first != -1) {
        race_list->scroll_to(first);
        state_list->scroll_to(first);
    }
}

void AlliancesDialog::scroll_with_races()
{
    int first = race_list->first_line;
    if (first != -1) {
        name_list->scroll_to(first);
        state_list->scroll_to(first);
    }
}

void AlliancesDialog::scroll_with_states()
{
    int first = state_list->first_line;
    if (first != -1) {
        name_list->scroll_to(first);
        race_list->scroll_to(first);
    }
}

// The first button that does nothing yet
__forceinline void AlliancesDialog::give(const WideText *text, int what)
{
    int i;
    for (i = 0; i < 4; i++)
        if (!button_actions[i])
            break;
    if (i < 4) {
        button_actions[i] = what;
        action_buttons[i]->set_text(text);
        action_buttons[i]->set_shown(5);
    }
}

void AlliancesDialog::offer_alliance()
{
    int index = name_list->selection();
    if (index != -1)
        g_interface->offer_alliance(listed_players.elements[index]);
}

void AlliancesDialog::make_neutral()
{
    int index = name_list->selection();
    if (index != -1)
        g_interface->make_neutral(listed_players.elements[index]);
}

void AlliancesDialog::make_enemy()
{
    int index = name_list->selection();
    if (index != -1)
        g_interface->make_enemy(listed_players.elements[index]);
}

extern "C" int __stdcall alliances_procedure(Dialog *window, unsigned message, int a, int b);

int AlliancesDialog::open_alliances()
{
    open_dialog(this, 0x96, alliances_procedure);
    return 1;
}

int AlliancesDialog::own_class_bits()
{
    return 16;
}

// AlliancesDialog::offer_alliance, inline: VC6 has it so for the second button alone
static __forceinline void offer(AlliancesDialog *dialog)
{
    int index = dialog->name_list->chosen_line();
    if (index != -1)
        g_interface->offer_alliance(dialog->listed_players.elements[index]);
}

// What a button does, while the player's commands are taken
static __forceinline void press(AlliancesDialog *dialog, int button)
{
    switch (dialog->button_actions[button]) {
    case 1:
        if (!commands_are_blocked()) {
            if (button == 1)
                offer(dialog);
            else
                dialog->offer_alliance();
        }
        break;
    case 2:
        if (!commands_are_blocked())
            dialog->make_neutral();
        break;
    case 3:
        if (!commands_are_blocked())
            dialog->make_enemy();
        break;
    case 4:
        dialog->close(-1);
        break;
    }
}

extern "C" int __stdcall alliances_procedure(Dialog *window, unsigned message, int a, int b)
{
    AlliancesDialog *dialog = (AlliancesDialog *)window;
    switch (message) {
    case 1:
        dialog->fill_lists();
        return 1;
    case 0:
        switch (a) {
        case 0x517:
            press(dialog, 0);
            return 1;
        case 0x518:
            press(dialog, 1);
            return 1;
        case 0x519:
            press(dialog, 2);
            return 1;
        case 0x51a:
            press(dialog, 3);
            return 1;
        }
        return 1;
    case 0x11:
        switch (a) {
        case 0x516: {
            int index = dialog->name_list->chosen_line();
            dialog->race_list->select_line(index);
            dialog->state_list->select_line(index);
            if (index != -1)
                dialog->set_buttons_for(dialog->listed_states.elements[index]);
            return 1;
        }
        case 0x51b: {
            int index = dialog->race_list->chosen_line();
            dialog->name_list->select_line(index);
            dialog->state_list->select_line(index);
            if (index != -1)
                dialog->set_buttons_for(dialog->listed_states.elements[index]);
            return 1;
        }
        case 0x469: {
            int index = dialog->state_list->chosen_line();
            dialog->name_list->select_line(index);
            dialog->race_list->select_line(index);
            if (index != -1)
                dialog->set_buttons_for(dialog->listed_states.elements[index]);
            return 1;
        }
        }
        return 1;
    case 0x115:
        if (a == 0x516)
            dialog->scroll_with_names();
        else if (a == 0x51b)
            dialog->scroll_with_races();
        else if (a == 0x469)
            dialog->scroll_with_states();
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->close(-1);
            return 1;
        }
        default_dialog_procedure(window, 0x101, a, b);
        return 1;
    default:
        default_dialog_procedure(window, message, a, b);
        return 1;
    }
}

STATIC_TEXT(g_alliance_status_waiting_in_allies_1_text, destruct_alliance_status_waiting_in_allies_1_text)
STATIC_TEXT(g_alliance_status_ally_in_allies_1_text, destruct_alliance_status_ally_in_allies_1_text)
STATIC_TEXT(g_alliance_status_neutral_in_allies_1_text, destruct_alliance_status_neutral_in_allies_1_text)
STATIC_TEXT(g_alliance_status_enemy_in_allies_1_text, destruct_alliance_status_enemy_in_allies_1_text)

// Those whose standing has changed have their entries put in again
void AlliancesDialog::refresh()
{
    int count = listed_players.count;
    for (int i = 0; i < count; i++) {
        int now = standing(listed_players.elements[i]);
        if (now == listed_states.elements[i])
            continue;
        WideText text;
        text.init();
        listed_states.elements[i] = now;
        switch (now) {
        case 0:
            START_STATIC(g_alliance_status_waiting_in_allies_1_text, g_refresh_statics, 1,
                         destruct_alliance_status_waiting_in_allies_1_text)
            look_up(g_alliance_status_waiting_in_allies_1_text, "translateAllianceStatusWaiting");
            text.release();
            text.buffer = g_alliance_status_waiting_in_allies_1_text.buffer;
            text.buffer->references++;
            break;
        case 1:
            START_STATIC(g_alliance_status_ally_in_allies_1_text, g_refresh_statics, 2,
                         destruct_alliance_status_ally_in_allies_1_text)
            look_up(g_alliance_status_ally_in_allies_1_text, "translateAllianceStatusAlly");
            text.release();
            text.buffer = g_alliance_status_ally_in_allies_1_text.buffer;
            text.buffer->references++;
            break;
        case 2:
            START_STATIC(g_alliance_status_neutral_in_allies_1_text, g_refresh_statics, 4,
                         destruct_alliance_status_neutral_in_allies_1_text)
            look_up(g_alliance_status_neutral_in_allies_1_text, "translateAllianceStatusNeutral");
            text.release();
            text.buffer = g_alliance_status_neutral_in_allies_1_text.buffer;
            text.buffer->references++;
            break;
        case 3:
            START_STATIC(g_alliance_status_enemy_in_allies_1_text, g_refresh_statics, 8,
                         destruct_alliance_status_enemy_in_allies_1_text)
            look_up(g_alliance_status_enemy_in_allies_1_text, "translateAllianceStatusEnemy");
            text.release();
            text.buffer = g_alliance_status_enemy_in_allies_1_text.buffer;
            text.buffer->references++;
            break;
        }
        int selected = state_list->selection() == i;
        state_list->remove_line(i);
        state_list->insert(i, text.buffer->text, listed_colours.elements[i] + 1);
        if (selected) {
            state_list->select_line(i);
            set_buttons_for(now);
        }
        int first = name_list->first_line;
        if (first != -1) {
            race_list->scroll_to(first);
            state_list->scroll_to(first);
        }
        text.release();
    }
}

STATIC_TEXT(g_alliances_name, destruct_alliances_name)
STATIC_TEXT(g_alliances_race, destruct_alliances_race)
STATIC_TEXT(g_alliances_state, destruct_alliances_state)
STATIC_TEXT(g_race_ed_in_allies_2_text, destruct_race_ed_in_allies_2_text)
STATIC_TEXT(g_race_ucs_in_allies_2_text, destruct_race_ucs_in_allies_2_text)
STATIC_TEXT(g_race_lc_in_allies_2_text, destruct_race_lc_in_allies_2_text)
STATIC_TEXT(g_alliance_status_waiting_in_allies_2_text, destruct_alliance_status_waiting_in_allies_2_text)
STATIC_TEXT(g_alliance_status_ally_in_allies_2_text, destruct_alliance_status_ally_in_allies_2_text)
STATIC_TEXT(g_alliance_status_neutral_in_allies_2_text, destruct_alliance_status_neutral_in_allies_2_text)
STATIC_TEXT(g_alliance_status_enemy_in_allies_2_text, destruct_alliance_status_enemy_in_allies_2_text)
STATIC_TEXT(g_dialog_button_close_in_allies_2_text, destruct_dialog_button_close_in_allies_2_text)

// --- a player's name when it has none ---------------------------------------

STATIC_TEXT(g_player_name_ed_in_allies_1_text, destruct_player_name_ed_in_allies_1_text)
STATIC_TEXT(g_player_name_ucs_text, destruct_player_name_ucs_text)
STATIC_TEXT(g_player_name_lc_text, destruct_player_name_lc_text)
STATIC_TEXT(g_player_name_ed_in_allies_2_text, destruct_player_name_ed_in_allies_2_text)

// A string shared with a static one, the count read once
static __forceinline void share_name(WideText *to, WideText &from)
{
    to->release();
    to->buffer = from.buffer;
    from.buffer->references++;
}

extern "C" void __stdcall name_by_race(WideText *name, int race)
{
    if (name->buffer->length)
        return;
    switch (race) {
    case RACE_UCS: {
        START_STATIC(g_player_name_ucs_text, g_name_by_race_statics, 2, destruct_player_name_ucs_text)
        look_up(g_player_name_ucs_text, "translatePlayerNameUCS");
        share_name(name, g_player_name_ucs_text);
        return;
    }
    case RACE_ED: {
        START_STATIC(g_player_name_ed_in_allies_1_text, g_name_by_race_statics, 1,
                     destruct_player_name_ed_in_allies_1_text)
        look_up(g_player_name_ed_in_allies_1_text, "translatePlayerNameED");
        share_name(name, g_player_name_ed_in_allies_1_text);
        return;
    }
    case RACE_LC: {
        START_STATIC(g_player_name_lc_text, g_name_by_race_statics, 4, destruct_player_name_lc_text)
        look_up(g_player_name_lc_text, "translatePlayerNameLC");
        share_name(name, g_player_name_lc_text);
        return;
    }
    default: {
        START_STATIC(g_player_name_ed_in_allies_2_text, g_name_by_race_statics, 8,
                     destruct_player_name_ed_in_allies_2_text)
        look_up(g_player_name_ed_in_allies_2_text, "translatePlayerNameED");
        share_name(name, g_player_name_ed_in_allies_2_text);
        return;
    }
    }
}

STATIC_TEXT(g_colour_tag, destruct_colour_tag)

// A text in a player's colour: the tags the library's texts have around it.
// It goes through the code page's bytes, where the closing tag is added
extern "C" void __stdcall colour_text_called(WideText *text, int colour)
{
    START_STATIC(g_colour_tag, g_colour_text_called_statics, 1, destruct_colour_tag)
    format_wide(&g_colour_tag, L"<0x%X>", g_player_text_colours[colour]);
    WideText joined, coloured;
    ByteText bytes, closed;
    join_wide_texts(&joined, &g_colour_tag, text)->to_bytes(&bytes);
    join_byte_texts(&closed, &bytes, "<*>")->to_wide(&coloured);
    text->release();
    text->buffer = coloured.buffer;
    text->buffer->references++;
    drop_text(coloured);
    coloured.buffer = 0;
    closed.destroy();
    bytes.destroy();
    drop_text(joined);
}

// --- the alliances' lists and buttons ---------------------------------------

STATIC_TEXT(g_dialog_alliance_neutral_text, destruct_dialog_alliance_neutral_text)
STATIC_TEXT(g_dialog_alliance_enemy_text, destruct_dialog_alliance_enemy_text)
STATIC_TEXT(g_dialog_alliance_ally_text, destruct_dialog_alliance_ally_text)
STATIC_TEXT(g_dialog_button_close_in_allies_1_text, destruct_dialog_button_close_in_allies_1_text)

void AlliancesDialog::set_buttons_for(int state)
{
    for (int i = 0; i < 4; i++) {
        button_actions[i] = 0;
        action_buttons[i]->set_shown(0);
    }
    START_STATIC(g_dialog_alliance_neutral_text, g_set_buttons_for_statics, 1,
                 destruct_dialog_alliance_neutral_text)
    START_STATIC(g_dialog_alliance_enemy_text, g_set_buttons_for_statics, 2,
                 destruct_dialog_alliance_enemy_text)
    START_STATIC(g_dialog_alliance_ally_text, g_set_buttons_for_statics, 4,
                 destruct_dialog_alliance_ally_text)
    START_STATIC(g_dialog_button_close_in_allies_1_text, g_set_buttons_for_statics, 8,
                 destruct_dialog_button_close_in_allies_1_text)
    if (!g_dialog_alliance_neutral_text.buffer->length) {
        look_up_text(&g_dialog_alliance_neutral_text, "translateDialogAllianceNeutral");
        look_up_text(&g_dialog_alliance_enemy_text, "translateDialogAllianceEnemy");
        look_up_text(&g_dialog_alliance_ally_text, "translateDialogAllianceAlly");
        look_up_text(&g_dialog_button_close_in_allies_1_text, "translateDialogButtonClose");
    }
    switch (state) {
    case 0:
        give(&g_dialog_alliance_neutral_text, 2);
        give(&g_dialog_alliance_enemy_text, 3);
        give(&g_dialog_button_close_in_allies_1_text, 4);
        return;
    case 1:
        give(&g_dialog_alliance_neutral_text, 2);
        give(&g_dialog_alliance_enemy_text, 3);
        give(&g_dialog_button_close_in_allies_1_text, 4);
        return;
    case 2:
        add_button(&g_dialog_alliance_ally_text, 1);
        add_button(&g_dialog_alliance_enemy_text, 3);
        break;
    case 3:
        add_button(&g_dialog_alliance_ally_text, 1);
        add_button(&g_dialog_alliance_neutral_text, 2);
        break;
    }
    add_button(&g_dialog_button_close_in_allies_1_text, 4);
}

void AlliancesDialog::add_button(const WideText *text, int what)
{
    give(text, what);
}

// --- an alliance offered ----------------------------------------------------

AllianceOfferDialog *AllianceOfferDialog::construct()
{
    Dialog::construct();
    set_vftable(this, &AllianceOfferDialog::vftable);
    return this;
}

AllianceOfferDialog *AllianceOfferDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &AllianceOfferDialog::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall alliance_offer_procedure(Dialog *window, unsigned message, int a, int b);

int AllianceOfferDialog::open_offer(int player)
{
    offering_player = player;
    open_dialog(this, 0x97, alliance_offer_procedure);
    return 1;
}

int AllianceOfferDialog::own_class_bits()
{
    return 17;
}

extern "C" int __stdcall alliance_offer_procedure(Dialog *window, unsigned message, int a, int b)
{
    switch (message) {
    case 1:
        ((AllianceOfferDialog *)window)->show_question();
        return 1;
    case 0:
        switch (a) {
        case 0x519: {
            if (commands_are_blocked())
                break;
            AllianceOfferDialog *dialog = (AllianceOfferDialog *)window;
            g_interface->answer_alliance_offer(dialog->offering_player, 1);
            dialog->close(-1);
            break;
        }
        case 2: {
            AllianceOfferDialog *dialog = (AllianceOfferDialog *)window;
            g_interface->answer_alliance_offer(dialog->offering_player, 0);
            dialog->close(-1);
            break;
        }
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            AllianceOfferDialog *dialog = (AllianceOfferDialog *)window;
            g_interface->answer_alliance_offer(dialog->offering_player, 0);
            dialog->close(-1);
            return 1;
        }
        default_dialog_procedure(window, 0x101, a, b);
        return 1;
    default:
        default_dialog_procedure(window, message, a, b);
        return 1;
    }
}

STATIC_TEXT(g_alliance_message_from_player_text, destruct_alliance_message_from_player_text)
STATIC_TEXT(g_offer_question, destruct_offer_question)
STATIC_TEXT(g_offer_name, destruct_offer_name)

// The question, and the name of the player who asks after it
void AllianceOfferDialog::show_question()
{
    if (!g_players[offering_player])
        return;
    START_STATIC(g_alliance_message_from_player_text, g_show_question_statics, 1,
                 destruct_alliance_message_from_player_text)
    look_up(g_alliance_message_from_player_text, "translateAllianceMessageFromPlayer");
    START_STATIC(g_offer_question, g_show_question_statics, 2, destruct_offer_question)
    START_STATIC(g_offer_name, g_show_question_statics, 4, destruct_offer_name)
    g_players[offering_player]->copy_name((WideText *)&g_offer_name);
    name_by_race(&g_offer_name, g_players[offering_player]->race);
    colour_text_called(&g_offer_name, g_players[offering_player]->colour);
    share_text(g_offer_question, g_alliance_message_from_player_text);
    append_text(g_offer_question, g_offer_name.buffer->text);
    ((Control *)control(0x51a))->set_text(&g_offer_question);
}

// --- units or money given to an ally ----------------------------------------

GiftDialog *GiftDialog::construct()
{
    Dialog::construct();
    start_array(ally_numbers, &NumberArrayBase::vftable);
    name_list = 0;
    race_list = 0;
    amount_button = 0;
    set_vftable(this, &GiftDialog::vftable);
    return this;
}

GiftDialog *GiftDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &GiftDialog::vftable);
    destroy_array(ally_numbers, &NumberArrayBase::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The first amount again, as a game begins
extern "C" void forget_gift_amount()
{
    g_chosen_gift = 0;
}

extern "C" int __stdcall gift_dialog_message(Dialog *window, unsigned message, int a, int b);

int GiftDialog::open_gift(int money)
{
    is_money = money;
    open_dialog(this, 0x98, gift_dialog_message);
    return 1;
}

int GiftDialog::own_class_bits()
{
    return 18;
}

STATIC_TEXT(g_next_gift_text, destruct_next_gift_text)

extern "C" int __stdcall gift_dialog_message(Dialog *window, unsigned message, int a, int b)
{
    GiftDialog *dialog = (GiftDialog *)window;
    switch (message) {
    case 1:
        dialog->set_controls();
        return 1;
    case 0:
        switch (a) {
        case 1: {
            if (commands_are_blocked())
                break;
            int index = dialog->name_list->selection();
            if (index != -1) {
                if (!dialog->is_money)
                    g_interface->give_units_to(dialog->ally_numbers.elements[index]);
                else
                    g_interface->give_money_to(dialog->ally_numbers.elements[index],
                                               g_gift_amounts[g_chosen_gift]);
            }
            if (dialog->is_money)
                break;
            dialog->close(-1);
            return 1;
        }
        case 8:
            dialog->close(-1);
            return 1;
        case 0x51c: {
            // The next amount, or the first past what the player has
            if (commands_are_blocked())
                break;
            int amount;
            if (g_chosen_gift >= 3
                || (amount = g_gift_amounts[++g_chosen_gift],
                    g_interface->get_part()->money < amount))
                g_chosen_gift = 0;
            START_STATIC(g_next_gift_text, g_gift_dialog_message_statics, 1, destruct_next_gift_text)
            format_wide(&g_next_gift_text, L"%d", g_gift_amounts[g_chosen_gift]);
            dialog->amount_button->set_text(&g_next_gift_text);
            return 1;
        }
        }
        return 1;
    case 0x11:
        switch (a) {
        case 0x516:
            dialog->race_list->select_line(dialog->name_list->selection());
            break;
        case 0x51b:
            dialog->name_list->select_line(dialog->race_list->selection());
            break;
        }
        return 1;
    case 0x115:
        if (a == 0x516) {
            int first = dialog->name_list->first_line;
            if (first != -1)
                dialog->race_list->scroll_to(first);
        } else if (a == 0x51b) {
            int first = dialog->race_list->first_line;
            if (first != -1)
                dialog->name_list->scroll_to(first);
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->close(-1);
            return 1;
        }
        default_dialog_procedure(window, 0x101, a, b);
        return 1;
    default:
        default_dialog_procedure(window, message, a, b);
        return 1;
    }
}

void GiftDialog::refresh()
{
    if (g_interface->get_part()->player->allies != listed_allies)
        fill_lists();
}

STATIC_TEXT(g_dialog_give_money_to_ally_text, destruct_dialog_give_money_to_ally_text)
STATIC_TEXT(g_first_gift_text, destruct_first_gift_text)
STATIC_TEXT(g_dialog_give_units_to_ally_text, destruct_dialog_give_units_to_ally_text)

void GiftDialog::set_controls()
{
    WideText title;
    title.init();
    name_list = (ListControl *)control(0x516);
    race_list = (ListControl *)control(0x51b);
    amount_button = (Control *)control(0x51c);
    if (is_money == 1) {
        START_STATIC(g_dialog_give_money_to_ally_text, g_set_controls_statics, 1,
                     destruct_dialog_give_money_to_ally_text)
        look_up(g_dialog_give_money_to_ally_text, "translateDialogGiveMoneyToAlly");
        share_text(title, g_dialog_give_money_to_ally_text);
        amount_button->set_shown(5);
        START_STATIC(g_first_gift_text, g_set_controls_statics, 2, destruct_first_gift_text)
        format_wide(&g_first_gift_text, L"%d", g_gift_amounts[g_chosen_gift]);
        amount_button->set_text(&g_first_gift_text);
    } else {
        START_STATIC(g_dialog_give_units_to_ally_text, g_set_controls_statics, 4,
                     destruct_dialog_give_units_to_ally_text)
        look_up(g_dialog_give_units_to_ally_text, "translateDialogGiveUnitsToAlly");
        share_text(title, g_dialog_give_units_to_ally_text);
        ((Control *)control(0x51c))->set_shown(0);
    }
    ((Control *)control(0x51d))->set_text(&title);
    fill_lists();
    drop_text(title);
}

STATIC_TEXT(g_gift_ally_name, destruct_gift_ally_name)
STATIC_TEXT(g_gift_ally_race, destruct_gift_ally_race)
STATIC_TEXT(g_race_ed_in_allies_1_text, destruct_race_ed_in_allies_1_text)
STATIC_TEXT(g_race_ucs_in_allies_1_text, destruct_race_ucs_in_allies_1_text)
STATIC_TEXT(g_race_lc_in_allies_1_text, destruct_race_lc_in_allies_1_text)

void GiftDialog::fill_lists()
{
    START_STATIC(g_gift_ally_name, g_fill_lists_statics_3, 1, destruct_gift_ally_name)
    START_STATIC(g_gift_ally_race, g_fill_lists_statics_3, 2, destruct_gift_ally_race)
    if (ally_numbers.count > 0)
        ally_numbers.count = 0;
    name_list->clear();
    race_list->clear();
    listed_allies = g_interface->get_part()->player->allies;
    int own = g_interface->get_part()->player_number;
    int level = g_interface->get_part()->get_level_index();
    for (Player **slot = g_players; slot < g_players + 16; slot++) {
        // A person's, or one the computer plays whose feature bit 0 is set
        Player *player = *slot;
        int number;
        if (!player || (number = player->number_in_game) == own
            || (player->part_in(level) && player->part_in(level)->get_ai()
                && !(player->part_in(level)->get_ai()->features & 1))
            || !(listed_allies & 1 << number))
            continue;
        ally_numbers.add_sized(number);
        player->copy_name((WideText *)&g_gift_ally_name);
        name_by_race(&g_gift_ally_name, player->race);
        name_list->append(g_gift_ally_name.buffer->text, player->colour + 1);
        switch (player->race) {
        case RACE_UCS:
            START_STATIC(g_race_ucs_in_allies_1_text, g_fill_lists_statics_3, 8,
                         destruct_race_ucs_in_allies_1_text)
            look_up(g_race_ucs_in_allies_1_text, "translateRaceUCS");
            share_text(g_gift_ally_race, g_race_ucs_in_allies_1_text);
            break;
        case RACE_ED:
            START_STATIC(g_race_ed_in_allies_1_text, g_fill_lists_statics_3, 4,
                         destruct_race_ed_in_allies_1_text)
            look_up(g_race_ed_in_allies_1_text, "translateRaceED");
            share_text(g_gift_ally_race, g_race_ed_in_allies_1_text);
            break;
        case RACE_LC:
            START_STATIC(g_race_lc_in_allies_1_text, g_fill_lists_statics_3, 0x10,
                         destruct_race_lc_in_allies_1_text)
            look_up(g_race_lc_in_allies_1_text, "translateRaceLC");
            share_text(g_gift_ally_race, g_race_lc_in_allies_1_text);
            break;
        }
        race_list->append(g_gift_ally_race.buffer->text, player->colour + 1);
    }
    if (name_list->texts.count == 1) {
        name_list->select_line(0);
        race_list->select_line(0);
    }
}

// Made last, for the function before the lists'
void AlliancesDialog::fill_lists()
{
    name_list = (ListControl *)control(0x516);
    race_list = (ListControl *)control(0x51b);
    state_list = (ListControl *)control(0x469);
    action_buttons[0] = (Control *)control(0x517);
    action_buttons[1] = (Control *)control(0x518);
    action_buttons[2] = (Control *)control(0x519);
    action_buttons[3] = (Control *)control(0x51a);
    START_STATIC(g_alliances_name, g_fill_lists_statics, 1, destruct_alliances_name)
    START_STATIC(g_alliances_race, g_fill_lists_statics, 2, destruct_alliances_race)
    START_STATIC(g_alliances_state, g_fill_lists_statics, 4, destruct_alliances_state)
    int own = g_interface->get_part()->player_number;
    int level = g_interface->get_part()->get_level_index();
    for (Player **slot = g_players; slot < g_players + 16; slot++) {
        // A person's, or one the computer plays whose feature bit 0 is set
        Player *player = *slot;
        int number;
        if (!player || (number = player->number_in_game) == own
            || (player->part_in(level) && player->part_in(level)->get_ai()
                && !(player->part_in(level)->get_ai()->features & 1)))
            continue;
        listed_players.add_sized(number);
        listed_colours.add_sized(player->colour);
        player->copy_name((WideText *)&g_alliances_name);
        name_by_race(&g_alliances_name, player->race);
        name_list->append(g_alliances_name.buffer->text, player->colour + 1);
        switch (player->race) {
        case RACE_UCS:
            START_STATIC(g_race_ucs_in_allies_2_text, g_fill_lists_statics, 0x10,
                         destruct_race_ucs_in_allies_2_text)
            look_up(g_race_ucs_in_allies_2_text, "translateRaceUCS");
            share_text(g_alliances_race, g_race_ucs_in_allies_2_text);
            break;
        case RACE_ED:
            START_STATIC(g_race_ed_in_allies_2_text, g_fill_lists_statics, 8,
                         destruct_race_ed_in_allies_2_text)
            look_up(g_race_ed_in_allies_2_text, "translateRaceED");
            share_text(g_alliances_race, g_race_ed_in_allies_2_text);
            break;
        case RACE_LC:
            START_STATIC(g_race_lc_in_allies_2_text, g_fill_lists_statics, 0x20,
                         destruct_race_lc_in_allies_2_text)
            look_up(g_race_lc_in_allies_2_text, "translateRaceLC");
            share_text(g_alliances_race, g_race_lc_in_allies_2_text);
            break;
        }
        race_list->append(g_alliances_race.buffer->text, player->colour + 1);
        int now = standing(number);
        switch (now) {
        case 0:
            START_STATIC(g_alliance_status_waiting_in_allies_2_text, g_fill_lists_statics, 0x40,
                         destruct_alliance_status_waiting_in_allies_2_text)
            look_up(g_alliance_status_waiting_in_allies_2_text, "translateAllianceStatusWaiting");
            share_text(g_alliances_state, g_alliance_status_waiting_in_allies_2_text);
            break;
        case 1:
            START_STATIC(g_alliance_status_ally_in_allies_2_text, g_fill_lists_statics, 0x80,
                         destruct_alliance_status_ally_in_allies_2_text)
            look_up(g_alliance_status_ally_in_allies_2_text, "translateAllianceStatusAlly");
            share_text(g_alliances_state, g_alliance_status_ally_in_allies_2_text);
            break;
        case 2:
            START_STATIC(g_alliance_status_neutral_in_allies_2_text, g_fill_lists_statics_2, 1,
                         destruct_alliance_status_neutral_in_allies_2_text)
            look_up(g_alliance_status_neutral_in_allies_2_text, "translateAllianceStatusNeutral");
            share_text(g_alliances_state, g_alliance_status_neutral_in_allies_2_text);
            break;
        case 3:
            START_STATIC(g_alliance_status_enemy_in_allies_2_text, g_fill_lists_statics_2, 2,
                         destruct_alliance_status_enemy_in_allies_2_text)
            look_up(g_alliance_status_enemy_in_allies_2_text, "translateAllianceStatusEnemy");
            share_text(g_alliances_state, g_alliance_status_enemy_in_allies_2_text);
            break;
        }
        state_list->append(g_alliances_state.buffer->text, player->colour + 1);
        listed_states.add_sized(now);
    }
    for (int i = 0; i < 4; i++) {
        button_actions[i] = 0;
        action_buttons[i]->set_shown(0);
    }
    START_STATIC(g_dialog_button_close_in_allies_2_text, g_fill_lists_statics_2, 4,
                 destruct_dialog_button_close_in_allies_2_text)
    look_up(g_dialog_button_close_in_allies_2_text, "translateDialogButtonClose");
    add_button(&g_dialog_button_close_in_allies_2_text, 4);
}

// --- a script for what's selected -------------------------------------------

ScriptChoiceDialog *ScriptChoiceDialog::construct()
{
    Dialog::construct();
    start_array(scripts);
    set_vftable(this, &ScriptChoiceDialog::vftable);
    present_entry = -1;
    return this;
}

ScriptChoiceDialog *ScriptChoiceDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &ScriptChoiceDialog::vftable);
    destroy_array(scripts, &HeldArrayBase::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall script_choice_procedure(Dialog *window, unsigned message, int a, int b);

int ScriptChoiceDialog::open_script_choice()
{
    open_dialog(this, 0x9f, script_choice_procedure);
    return 1;
}

int ScriptChoiceDialog::own_class_bits()
{
    return 23;
}

extern "C" int __stdcall script_choice_procedure(Dialog *window, unsigned message, int a, int b)
{
    switch (message) {
    case 1:
        ((ScriptChoiceDialog *)window)->fill_script_list();
        return 1;
    case 0:
        switch (a) {
        case 1: {
            if (commands_are_blocked())
                break;
            ScriptChoiceDialog *dialog = (ScriptChoiceDialog *)window;
            ListControl *list = (ListControl *)dialog->control(0x55e);
            if (list) {
                int index = list->selection();
                if (index != -1 && index != dialog->present_entry && index < dialog->scripts.count)
                    g_interface->give_script_to_units(
                        *(TransportOrder *)&dialog->scripts.elements[index]);
            }
            dialog->close(-1);
            break;
        }
        case 2:
            window->close(-1);
            return 1;
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->close(-1);
            return 1;
        }
        default_dialog_procedure(window, 0x101, a, b);
        return 1;
    default:
        default_dialog_procedure(window, message, a, b);
        return 1;
    }
}

// --- the scripts there are for what's selected ------------------------------

extern "C" BYTE g_fill_script_list_statics;
extern "C" IdArray g_unit_script_ids;       // the scripts: their ids,
extern "C" WideTextArrayInUse g_unit_script_names;  // what they're called,
extern "C" NumberArray g_unit_script_unit_kinds;  // the sorts of units they're for
extern "C" NumberArray g_unit_scripts_listed;  // and whether each is in the list

STATIC_TEXT(g_change_script_select_script_multiple_text, destruct_change_script_select_script_multiple_text)
STATIC_TEXT(g_change_script_select_script_single_text, destruct_change_script_select_script_single_text)

extern "C" void __cdecl destruct_unit_script_ids() { destroy_array(g_unit_script_ids,
                                                                   &HeldArrayBase::vftable); }
extern "C" void __cdecl destruct_unit_script_names() { g_unit_script_names.destruct(); }
extern "C" void __cdecl destruct_unit_script_unit_kinds() { destroy_array(g_unit_script_unit_kinds,
                                                                          &NumberArrayBase::vftable); }
extern "C" void __cdecl destruct_unit_scripts_listed() { destroy_array(g_unit_scripts_listed,
                                                                       &NumberArrayBase::vftable); }

#define START_ARRAY(array, bit, destroyed)                                     \
    if (!(g_fill_script_list_statics & bit)) {                                 \
        g_fill_script_list_statics |= bit;                                     \
        construct_array(&array);                                               \
        atexit(destroyed);                                                     \
    }

static __forceinline void empty_scripts()
{
    if (g_unit_script_ids.count > 0)
        g_unit_script_ids.count = 0;
    if (g_unit_script_names.count > 0) {
        destruct_strings((ByteText *)g_unit_script_names.elements, g_unit_script_names.count);
        g_unit_script_names.count = 0;
    }
    if (g_unit_script_unit_kinds.count > 0)
        g_unit_script_unit_kinds.count = 0;
    if (g_unit_scripts_listed.count > 0)
        g_unit_scripts_listed.count = 0;
}

extern "C" void __stdcall list_scripts(IdArray *ids, WideTextArray *titles,
                                       NumberArray *sorts);
extern "C" int __stdcall is_object_of_sort(MapObject *object, int sort);

// Whether an object is of the part the interface shows
static __forceinline int is_in_part(GameInterface *shown, MapObject *object)
{
    PlayerPart *part = object->player_part();
    return part == shown->get_part();
}

void ScriptChoiceDialog::fill_script_list()
{
    ObjectArray **selected = &g_interface->selected_here()->array;
    Control *title = (Control *)control(0x55f);
    WideText text;
    text.init();
    int i = -1;
    int several = 0;
    if (List<ByDeleting>::next_live(*selected, i) && List<ByDeleting>::next_live(*selected, i))
        several = 1;
    if (several) {
        START_STATIC(g_change_script_select_script_multiple_text, g_fill_script_list_statics, 1,
                     destruct_change_script_select_script_multiple_text)
        look_up(g_change_script_select_script_multiple_text, "translateChangeScriptSelectScriptMultiple");
        share_text(text, g_change_script_select_script_multiple_text);
    } else {
        START_STATIC(g_change_script_select_script_single_text, g_fill_script_list_statics, 2,
                     destruct_change_script_select_script_single_text)
        look_up(g_change_script_select_script_single_text, "translateChangeScriptSelectScriptSingle");
        share_text(text, g_change_script_select_script_single_text);
    }
    if (title)
        title->set_text(&text);
    i = -1;
    if (List<ByDestructor>::next_live(*selected, i)) {
        MapObject *first = (MapObject *)(*selected)->elements[0];
        if (first->player_part() && is_in_part(g_interface, first)) {
            ListControl *list = (ListControl *)control(0x55e);
            START_ARRAY(g_unit_script_ids, 4, destruct_unit_script_ids)
            START_ARRAY(g_unit_script_names, 8, destruct_unit_script_names)
            START_ARRAY(g_unit_script_unit_kinds, 0x10, destruct_unit_script_unit_kinds)
            START_ARRAY(g_unit_scripts_listed, 0x20, destruct_unit_scripts_listed)
            empty_scripts();
            list_scripts(&g_unit_script_ids, (WideTextArray *)&g_unit_script_names,
                         &g_unit_script_unit_kinds);
            g_interface->FUN_00479fe0(&g_unit_script_ids, &g_unit_script_names, &g_unit_script_unit_kinds);
            int count = g_unit_script_ids.count;
            for (int n = 0; n < count; n++)
                g_unit_scripts_listed.add_sized(0);
            int lines = 0;
            GUID chosen;
            present_entry = -1;
            i = -1;
            while (List<ByDestructor>::next_live(*selected, i)) {
                MapObject *object = (MapObject *)(*selected)->elements[i];
                GUID script;
                if ((object->class_bits() & 0x400101) == 0x400101)
                    ((ScriptedUnit *)object)->script_id_of(&script);
                else if (IS_A(object, OBJECT_UNIT_LIST))
                    ((UnitList *)object)->get_script_id(&script);
                else
                    continue;
                int known = 0;
                for (int k = 0; k < count; k++) {
                    int same = !memcmp(&script, &g_unit_script_ids.elements[k], sizeof(GUID));
                    if (same)
                        known = 1;
                    if (!is_object_of_sort(object, g_unit_script_unit_kinds.elements[k]))
                        continue;
                    if (!g_unit_scripts_listed.elements[k]) {
                        list->append(g_unit_script_names.elements[k].buffer->text, 0);
                        int at = scripts.count;
                        const GUID *id = &g_unit_script_ids.elements[k];
                        scripts.set_size(at + 1, -1, 1);
                        scripts.elements[at] = *id;
                        g_unit_scripts_listed.elements[k] = 1;
                        if (present_entry != -2 && same) {
                            if (present_entry >= 0)
                                present_entry = -2;
                            else {
                                present_entry = lines;
                                chosen = script;
                            }
                        }
                        lines++;
                    } else if (present_entry >= 0 && same && memcmp(&script, &chosen, sizeof(GUID)))
                        present_entry = -2;
                }
                if (!known)
                    present_entry = -2;
            }
            if (present_entry >= 0) {
                list->select_line(present_entry);
                list->scroll_to_line(present_entry);
            }
            empty_scripts();
        }
    }
    text.release();
}
