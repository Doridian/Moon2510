// The console's commands and variables of the interface, all registered by
// one function as the interface is made.
#include <windows.h>
#include "string.h"
#include "console.h"

extern "C" int LSDAT_00a5e3f8;          // whether all are

extern "C" const char g_game_interface_create_name[], DAT_00752168[], DAT_00752150[], DAT_0075213c[];
extern "C" const char g_game_interface_map_name[], DAT_00752114[], DAT_007520fc[],
    g_interface_wide_vert_panel_name[];
extern "C" const char g_interface_wheel_zoom_factor_name[];

extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit
extern "C" int g_interface_wide_vert_panel;
extern "C" int g_interface_wheel_zoom_factor;  // how far a turn of the wheel takes the view

extern "C" int __stdcall FUN_0064dbe0(const char *scheme);
extern "C" int __stdcall FUN_0064f220(int bits);
extern "C" void __stdcall FUN_0064dc00(int surface);
extern "C" void __stdcall show_selection_panel(int shown);
extern "C" void __stdcall show_map(int shown);
extern "C" void __stdcall show_production_panel(int show);

extern "C" void FUN_0064dc30()
{
    int added = Command().set_int_text_function(g_game_interface_create_name, FUN_0064dbe0)->add();
    if (added)
        added = Command().set_int_int_function(DAT_00752168, FUN_0064f220)->add();
    if (added)
        added = Command().set_int_function(DAT_00752150, FUN_0064dc00)->add();
    if (added)
        added = Command().set_int_function(DAT_0075213c, show_selection_panel)->add();
    if (added)
        added = Command().set_int_function(g_game_interface_map_name, show_map)->add();
    if (added)
        added = Command().set_int_function(DAT_00752114, show_production_panel)->add();
    if (added)
        added = Command().set_variable(DAT_007520fc, g_panels_shown)->FUN_006f1430(0x40000)->add();
    if (added)
        added = Command().add_int(g_interface_wide_vert_panel_name, g_interface_wide_vert_panel)->add();
    if (added)
        added = Command().add_int(g_interface_wheel_zoom_factor_name,
                                  g_interface_wheel_zoom_factor)->limits(1, 100)
                    ->add();
    LSDAT_00a5e3f8 = added != 0;
}
