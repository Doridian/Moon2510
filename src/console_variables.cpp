// The console's variables of the interface (src/console.h), each added as the
// program starts: where the turning picture on a page's button stands
// (SelectionPage::show_picture), and what the panels show.
#include <windows.h>
#include "console.h"

// function adds the variable under name, and done says whether it's there. record
// is the kind of variable (Command, src/console.h)
#define VARIABLE(function, done, record, name, type, variable)                  \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" type variable;                                                   \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, variable)->add();                         \
    }

VARIABLE(add_animbutton_useconsole_variable, g_animbutton_useconsole_added, add_int,
         g_animbutton_useconsole_name, int, g_animbutton_useconsole)
VARIABLE(add_animbutton_x_variable, g_animbutton_x_added, add_float, g_animbutton_x_name, float,
         g_animbutton_x)
VARIABLE(add_animbutton_y_variable, g_animbutton_y_added, add_float, g_animbutton_y_name, float,
         g_animbutton_y)
VARIABLE(add_animbutton_z_variable, g_animbutton_z_added, add_float, g_animbutton_z_name, float,
         g_animbutton_z)
VARIABLE(add_animbutton_alpha_variable, g_animbutton_alpha_added, add_float, g_animbutton_alpha_name, float,
         g_animbutton_alpha)
VARIABLE(add_animbutton_beta_variable, g_animbutton_beta_added, add_float, g_animbutton_beta_name, float,
         g_animbutton_beta)
VARIABLE(add_animbutton_speed_alpha_variable, g_animbutton_speed_alpha_added, add_float,
         g_animbutton_speed_alpha_name, float, g_animbutton_speed_alpha)
VARIABLE(add_animbutton_speed_beta_variable, g_animbutton_speed_beta_added, add_float,
         g_animbutton_speed_beta_name, float, g_animbutton_speed_beta)
VARIABLE(add_animbutton_speed_phi_variable, g_animbutton_speed_phi_added, add_float,
         g_animbutton_speed_phi_name, float, g_animbutton_speed_phi)

// What the interface shows as a game starts, and its texts
VARIABLE(add_interface_show_map_at_start_variable, g_interface_show_map_at_start_added, add_int,
         g_interface_show_map_at_start_name, int, g_interface_show_map_at_start)
VARIABLE(add_interface_show_panel_at_start_variable, g_interface_show_panel_at_start_added, add_int,
         g_interface_show_panel_at_start_name, int, g_interface_show_panel_at_start)
VARIABLE(add_interface_rest_money_in_building_tooltip_variable,
         g_interface_rest_money_in_building_tooltip_added, add_int,
         g_interface_rest_money_in_building_tooltip_name, int, g_interface_rest_money_in_building_tooltip)
VARIABLE(add_interface_show_set_speed_text_in_single_variable,
         g_interface_show_set_speed_text_in_single_added, add_int,
         g_interface_show_set_speed_text_in_single_name, int, g_interface_show_set_speed_text_in_single)
VARIABLE(add_interface_switch_to_selection_tab_on_dbl_click_variable,
         g_interface_switch_to_selection_tab_on_dbl_click_added, add_int,
         g_interface_switch_to_selection_tab_on_dbl_click_name, int,
         g_interface_switch_to_selection_tab_on_dbl_click)

// The panels' settings: which tips, numbers and buttons they have. Each is added
// only if the one before it was
extern "C" int LSDAT_007a25f4;
extern "C" int g_tab_tips_shown;
extern "C" int g_shortcuts_in_tips;
extern "C" int g_controls_have_tips;
extern "C" int g_research_tree_tips_shown;
extern "C" int g_research_tree_first;
extern "C" int DAT_00781460;
extern "C" int DAT_00746590;
extern "C" int LSDAT_007650ac;
extern "C" int LSDAT_007650c0;
extern "C" int LSDAT_007a263c;
extern "C" int LSDAT_007650b0;
extern "C" int LSDAT_007a2640;
extern "C" void __stdcall FUN_004d3330(int value);
extern "C" void __stdcall FUN_004d3340(int value);
extern "C" void __stdcall FUN_004d3350(int value);

// Adds one, or gives up
#define ADDED(command)                                                          \
    if (!command->add())                                                        \
        return 0;

static __forceinline int add_settings()
{
    ADDED(Command().set_int_function("interface.ShowResearchToolTips", FUN_004d3340))
    ADDED(Command().set_int_function("interface.ShowResearchNumbers", FUN_004d3350))
    ADDED(Command().set_int_function("interface.UseRightListClickToSwitchNextTab", FUN_004d3330))
    ADDED(Command().add_int("interface.ShowTabToolTips", g_tab_tips_shown))
    ADDED(Command().add_int("interface.ShowShortcutsInToolTips", g_shortcuts_in_tips))
    ADDED(Command().add_int("interface.ShowOtherToolTips", g_controls_have_tips))
    ADDED(Command().add_int("interface.ShowResearchTreeToolTips", g_research_tree_tips_shown))
    ADDED(Command().add_int("interface.ShowResearchTreeDialogFirst", g_research_tree_first))
    ADDED(Command().add_int("interface.OldResearchNextDialogButton", DAT_00781460))
    ADDED(Command().add_int("interface.ShowBuildingNumbers", DAT_00746590))
    ADDED(Command().add_int("interface.ShowPauseProductionButton", LSDAT_007650ac))
    ADDED(Command().add_int("interface.ShowPauseResearchButton", LSDAT_007650c0))
    ADDED(Command().add_int("interface.OldPauseResProdButton", LSDAT_007a263c))
    ADDED(Command().add_int("interface.ShowUpgradeAllShieldsButton", LSDAT_007650b0))
    ADDED(Command().add_int("interface.OldUpgradeAllShieldsButton", LSDAT_007a2640))
    return 1;
}

extern "C" void FUN_004d3000()
{
    LSDAT_007a25f4 = add_settings();
}
