// The messages over the game's views: lines of text, the last the newest
// (src/messages.cpp)
#ifndef E2150_MESSAGES_H
#define E2150_MESSAGES_H

#include "widgets.h"

// A line held by an argument by value. The constructor, which VC6 calls where
// it's pushed, is 0x65b360, whose address its name gives to tools/hook.py
struct Type_0065b360 {
    Type_0065b360(Class_0073bcb0 *line);
    Type_0065b360 *construct(Class_0073bcb0 *line);
    __forceinline ~Type_0065b360()
    {
        if (field_0)
            field_0->give_up();
    }

    Class_0073bcb0 *field_0;
};

// Their array
class Class_0073c738 : public WindowArray<Class_0073bcb0> {
public:
    virtual Class_0073c738 *deleting_destructor(unsigned flags);  // the deleting destructor

    void FUN_0065b5a0(int index, Type_0065b360 line, int count);   // MFC's InsertAt
    __forceinline void insert(int index, const Type_0065b360 &line, int count);     // the same in line

    static const Vftable vftable;

private:
    static __forceinline void destroy(Class_0073bcb0 **lines, int count);
    __forceinline void size(int size);
};

extern "C" Class_0073c738 DAT_00a3d1f0;
extern "C" int DAT_0075207c;            // how many there can be

// A text cut into lines no wider than this in a font, by its words
extern "C" int __stdcall FUN_006598d0(const WCHAR *text, int width, int a, GameFont *font,
                                      LSClass_0074faa4 *lines);
// A text shown, as many lines as it takes: 0 without the panel
extern "C" int __stdcall show_message(const WCHAR *text);

#endif
