// A design from nothing, begun inline by what makes the constructor's
// controls and by its button (src/dialog.h's ConstructionDialog).
#ifndef E2150_DESIGNSTART_H
#define E2150_DESIGNSTART_H

#include "dialog.h"
#include "dialogtext.h"

extern "C" WideText g_constructor_radio_chassis_in_designstart_text;
extern "C" void destruct_constructor_radio_chassis_in_designstart_text();
extern "C" BYTE g_name_chassis_in_designstart_statics;

// A design from nothing
__forceinline void ConstructionDialog::start_design()
{
    clear_design_shown();
    changes_record = 0;
    changed_record_id = -1;
    VehicleDesign empty;
    original_design = *empty.construct();
    empty.design_name.release();
    START_STATIC(g_constructor_radio_chassis_in_designstart_text, g_name_chassis_in_designstart_statics, 1,
                 destruct_constructor_radio_chassis_in_designstart_text)
    look_up(g_constructor_radio_chassis_in_designstart_text, "translateConstructorRadioChassis");
    make_kind_button(0, &g_constructor_radio_chassis_in_designstart_text, -2);
    choose_kind(-2);
    shown_source = 2;
}

#endif
