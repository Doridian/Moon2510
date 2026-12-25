// The console's commands and variables of the interface, all registered by
// one function as the interface is made.
#include <windows.h>
#include "string.h"
#include "console.h"

extern "C" int LSDAT_00a5e3f8;          // whether all are

extern "C" const char g_game_interface_create_name[], g_game_interface_scheme_name[],
    g_game_interface_ground_name[], g_game_interface_panel_name[];
extern "C" const char g_game_interface_map_name[], g_game_interface_list_name[],
    g_game_interface_auto_flip_name[],
    g_interface_wide_vert_panel_name[];
extern "C" const char g_interface_wheel_zoom_factor_name[];

extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit
extern "C" int g_interface_wide_vert_panel;
extern "C" int g_interface_wheel_zoom_factor;  // how far a turn of the wheel takes the view

extern "C" int __stdcall create_game_screen(const char *scheme);
extern "C" int __stdcall set_panel_layout(int bits);
extern "C" void __stdcall show_surface(int surface);
extern "C" void __stdcall show_selection_panel(int shown);
extern "C" void __stdcall show_map(int shown);
extern "C" void __stdcall show_production_panel(int show);

extern "C" void add_interface_commands()
{
    int added = Command().set_int_text_function(g_game_interface_create_name, create_game_screen)->add();
    if (added)
        added = Command().set_int_int_function(g_game_interface_scheme_name, set_panel_layout)->add();
    if (added)
        added = Command().set_int_function(g_game_interface_ground_name, show_surface)->add();
    if (added)
        added = Command().set_int_function(g_game_interface_panel_name, show_selection_panel)->add();
    if (added)
        added = Command().set_int_function(g_game_interface_map_name, show_map)->add();
    if (added)
        added = Command().set_int_function(g_game_interface_list_name, show_production_panel)->add();
    if (added)
        added = Command().set_variable(g_game_interface_auto_flip_name,
                                       g_panels_shown)->set_bits(0x40000)->add();
    if (added)
        added = Command().add_int(g_interface_wide_vert_panel_name, g_interface_wide_vert_panel)->add();
    if (added)
        added = Command().add_int(g_interface_wheel_zoom_factor_name,
                                  g_interface_wheel_zoom_factor)->limits(1, 100)
                    ->add();
    LSDAT_00a5e3f8 = added != 0;
}
