// The film on a texture that the console's Graph.Video.* commands show.
#ifndef E2150_FILM_H
#define E2150_FILM_H

#include <windows.h>
#include "mesh.h"

// A film shown on a texture, by DirectShow: its interfaces and its pictures
class Type_006790b0 {
public:
    int FUN_00678880() const { return field_0 != 0; }   // whether one is shown
    void FUN_00678e90();                // its next picture drawn
    void FUN_006790b0();                // let go of
    int FUN_00678890(const char *file); // one shown
    int FUN_00678df0(float part);       // at a part of it, 0 to 1
    int FUN_00678e40(int on);           // going on, or held still

    IUnknown *field_0;
    IUnknown *field_4;
    IUnknown *field_8;
    IUnknown *field_c;
    IUnknown *field_10;
    Class_0073ae70 *field_14;
    Class_0073ae70 *field_18;
    BYTE unknown_1c[4];
    __int64 field_20;                   // how long it is
    int field_28;                       // whether it goes on
    float field_2c[4];                  // where it's shown
};
extern "C" Type_006790b0 DAT_009db808;

#endif
