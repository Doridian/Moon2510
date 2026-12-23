// The map editor's panel: its pages made, and what they show (0x6b2c40 to
// 0x6c33d0).
#include <windows.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"

extern "C" const WCHAR DAT_007536a8[];  // %u

static __forceinline Class_0073b264 *button(Class_0073b1bc *page, int id)
{
    return (Class_0073b264 *)page->FUN_0062a140(id);
}

static __forceinline Class_0073b690 *slider(Class_0073b1bc *page, int id)
{
    return (Class_0073b690 *)page->FUN_0062a140(id);
}

static __forceinline Class_0073b520 *panel_tabs()
{
    return (Class_0073b520 *)child(DAT_00a3d25c, 0x210d);
}

// A slider's range, and what a step and a page of it are
static __forceinline void set_range(Class_0073b1bc *page, int id, int low, int high, int step)
{
    slider(page, id)->FUN_00630700(low, high, 0);
    slider(page, id)->field_88 = step;
    slider(page, id)->field_8c = step;
}

// The panel's pages made, and each control shown as the editor's state is
void Class_0073cd9c::FUN_006b2c40()
{
    LSType_00715ff0 text;
    RECT place = {0, 0, 0, 0};
    int i;
    text.init();
    for (i = 0; i < 9; i++)
        set_window(field_14d4[i], (Class_0073b1bc *)DAT_0073cd98);
    panel_tabs()->FUN_006679c0(&place);
    if (place.bottom - place.top > place.right - place.left || !FUN_006b6ca0(field_14d4)) {
        text.release();
        return;
    }
    panel_tabs()->FUN_00639e80(field_14f8);

    // The ground's kinds
    button(field_14d4[0], field_8a8 + 0x4d8)->FUN_0062d470(1);
    set_range(field_14d4[0], 0x420, 0, 4, 1);
    slider(field_14d4[0], 0x420)->FUN_006307c0(DAT_00753b80);

    // Its heights
    button(field_14d4[1], field_894 + 0x430)->FUN_0062d470(1);
    set_range(field_14d4[1], 0x449, 0, 4, 1);
    slider(field_14d4[1], 0x449)->FUN_006307c0(DAT_00753b80);
    slider(field_14d4[1], 0x421)->FUN_006307c0(5);
    set_range(field_14d4[1], 0x421, 5, 30, 5);
    slider(field_14d4[1], 0x421)->FUN_006307c0(field_89c);

    // What's laid on it
    set_range(field_14d4[3], 0x48e, 1, 4, 1);
    slider(field_14d4[3], 0x48e)->FUN_006307c0(DAT_00753b80 >= 1 ? DAT_00753b80 : 1);

    // The objects; choosing the first group mustn't change the mode
    Class_0073b744 *groups = (Class_0073b744 *)field_14d4[2]->FUN_0062a140(0x52a);
    field_8b8 = 0;
    groups->FUN_006391b0(0);
    unsigned mode = DAT_00a66a1c & 0x3ffc0;
    FUN_006c0620(field_14d4[2], 0x52a);
    if ((DAT_00a66a1c & 0x3ffc0) != mode)
        FUN_006a7110(mode);
    switch (field_8e4) {
    case 25:
        button(field_14d4[2], 0x455)->FUN_0062d470(1);
        break;
    case 50:
        button(field_14d4[2], 0x456)->FUN_0062d470(1);
        break;
    case 100:
        button(field_14d4[2], 0x457)->FUN_0062d470(1);
        break;
    }
    button(field_14d4[2], 0x454)->FUN_0062d470(field_8e8);

    if (DAT_00a66a1c & 0x8000) {
        for (i = 0; i < 5; i++)
            if (field_b7c & 1 << i)
                button(field_14d4[3], i + 0x4e9)->FUN_0062d470(1);
    } else if (DAT_00a66a1c & 0x10000) {
        for (i = 0; i < 5; i++)
            if (field_e00 & 1 << i)
                button(field_14d4[3], i + 0x4ee)->FUN_0062d470(1);
    } else if (DAT_00a66a1c & 0x2000)
        button(field_14d4[3], field_f7c + 0x506)->FUN_0062d470(1);
    else if (DAT_00a66a1c & 0x800)
        button(field_14d4[3], field_1018 + 0x51f)->FUN_0062d470(1);
    else if (DAT_00a66a1c & 0x40)
        button(field_14d4[3], 0x4e0)->FUN_0062d470(1);
    else if (DAT_00a66a1c & 0x4000)
        button(field_14d4[3], 0x4f3)->FUN_0062d470(1);
    LS_00408f00(&text, DAT_007536a8, (unsigned)(field_8f4 * DAT_007411a0) / DAT_0074119c);
    field_14d4[3]->FUN_0062afc0(0x52d, &text);

    // The tunnels
    button(field_14d4[4], 0x4b9)->FUN_0062d470(1);
    button(field_14d4[4], 0x4cd)->FUN_0062d470(1);

    set_range(field_14d4[5], 0x519, 100, 1000, 100);
    slider(field_14d4[5], 0x519)->FUN_006307c0(1000);
    set_range(field_14d4[5], 0x51b, 1, 10, 1);
    slider(field_14d4[5], 0x51b)->FUN_006307c0(5);
    button(field_14d4[6], 0x51c)->FUN_0062d470(1);
    button(field_14d4[6], 0x51e)->FUN_0062d470(1);
    text.release();
}
