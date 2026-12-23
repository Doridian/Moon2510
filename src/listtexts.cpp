// A list's texts in bytes, its size to hold them all, and a combo box's list
// made (Class_0073b8b0 and Class_0073c3d4, src/widgets.cpp).
#include <windows.h>
#include "widgets.h"
#include "mission.h"
#include "controls.h"
#include "pages.h"

int Class_0073b8b0::LS_006436b0(int line, Type_006fe590 *text)
{
    Text held;
    int length;
    if (line < 0 || line >= field_78.field_8) {
        length = -1;
    } else {
        Text taken(field_78.field_4[line]);
        held.ref(&taken);
        length = held.field_0->field_8;
    }
    {
        Type_006fe590 bytes;
        held.LS_00717cd0(&bytes);
        text->ref(&bytes);
        bytes.release();
    }
    return length;
}

int Class_0073b8b0::LS_006437e0(Class_00734fac *lines)
{
    for (int i = 0; i < lines->field_8; i++) {
        Type_006fe590 bytes;
        bytes.make(lines->field_4[i].chars());
        LSType_00715ff0 wide;
        bytes.LS_00717dd0(&wide);
        int added;
        {
            LSType_00715ff0::Buffer *held = wide.field_0;
            held->field_0++;
            added = add_last(held->field_c);
            if (--held->field_0 == 0)
                FUN_0071e2bc(held);
        }
        wide.destroy();
        bytes.destroy();
        if (added == -1)
            return 0;
    }
    return 1;
}

// Its place without the frame, then with the frame's pieces around
void Class_0073b8b0::LS_00641a50(int wide)
{
    RECT client = FUN_006676d0();
    client.right = client.left + wide;
    client.bottom = client.top;
    for (int i = 0; i < field_78.field_8; i++) {
        Class_0073c320 *line = field_cc.field_4[i];
        unsigned flags = field_64;
        const WCHAR *text = line->field_58.chars();
        Type_0065de70 *font = line->field_1c->FUN_006378e0(line->FUN_0049bd90_s10());
        SIZE size = FUN_00665980(text, flags, font,
                                 flags & 0x10 ? width(line->FUN_006676d0()) : -1, 0);
        client.bottom += size.cy;
    }
    FUN_00633cb0(&client, 0);
    client.left -= width(field_1c->held_piece(0, 3));
    client.right += width(field_1c->held_piece(0, 4));
    client.bottom += height(field_1c->held_piece(0, 2));
    client.top -= height(field_1c->held_piece(0, 1));
    LS_00674530(&client);
}

Class_0073c3d4 *Class_0073c3d4::LS_00643df0()
{
    FUN_006321b0();
    set_vftable(this, &vftable);
    return this;
}
