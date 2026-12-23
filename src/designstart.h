// A design from nothing, begun inline by what makes the constructor's
// controls and by its button (src/dialog.h's Class_00734658).
#ifndef E2150_DESIGNSTART_H
#define E2150_DESIGNSTART_H

#include "dialog.h"
#include "dialogtext.h"

extern "C" LSType_00715ff0 DAT_00780d28;
extern "C" void FUN_00503fe0();
extern "C" BYTE DAT_00780d2c;

// A design from nothing
__forceinline void Class_00734658::start_design()
{
    FUN_005066c0();
    field_9c = 0;
    field_a0 = -1;
    Type_004b9770 empty;
    field_a4 = *empty.FUN_004b9770();
    empty.field_68.release();
    START_STATIC(DAT_00780d28, DAT_00780d2c, 1, FUN_00503fe0)
    look_up(DAT_00780d28, "translateConstructorRadioChassis");
    FUN_00501470(0, &DAT_00780d28, -2);
    choose_kind(-2);
    field_94 = 2;
}

#endif
