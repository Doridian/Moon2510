// What the processor can do, by its own word; and that Windows isn't to turn
// the display off while the game runs.
#include <windows.h>
#include <string.h>

#pragma function(strcmp)            // the CRT's, called

// Who made it, by the processor's own twelve letters
struct Vendor {
    DWORD field_0;
    DWORD field_4;
    DWORD field_8;
    char field_c;
};
extern "C" Vendor DAT_00a66d7c;
extern "C" int DAT_00a66d78;                // 0
extern "C" DWORD DAT_00a66d90;              // the features' bits
extern "C" DWORD DAT_00a66d8c;              // the extended ones'
extern "C" DWORD DAT_00a66d9c;              // the clock's counter can be read
extern "C" DWORD DAT_00a66d98;              // MMX
extern "C" DWORD DAT_00a66da0;              // conditional moves
extern "C" int DAT_00a66d94;                // 3DNow!
extern "C" int DAT_00a66da4;                // SSE, once it's been tried
extern "C" const char DAT_00756b48[];       // AMD's name
extern "C" const char DAT_00756b38[];       // and Intel's

struct Type_006f2f30 {
    Type_006f2f30 *FUN_006f2f30();      // the constructor
    void FUN_006f3270();

    BYTE unknown_00[4];
};

Type_006f2f30 *Type_006f2f30::FUN_006f2f30()
{
    DWORD features = 0;
    DWORD extended = 0;
    DWORD first = 0;
    DWORD second = 0;
    DWORD third = 0;
#ifndef PORT
    __asm {
        pushad
        pushfd
        pop eax
        mov ebx, eax
        xor eax, 200000h        // the flag that can only be changed where cpuid is
        push eax
        popfd
        pushfd
        pop eax
        xor eax, ebx
        jz done
        xor eax, eax
        cpuid
        cmp eax, 1
        jl done
        mov first, ebx
        mov second, edx
        mov third, ecx
        mov eax, 1
        cpuid
        mov features, edx
        mov eax, 80000000h
        cpuid
        cmp eax, 80000001h
        jl done
        mov eax, 80000001h
        cpuid
        mov extended, edx
    done:
        popad
    }
#endif
    DAT_00a66d7c.field_0 = first;
    DAT_00a66d8c = extended;
    DAT_00a66d7c.field_4 = second;
    DAT_00a66d90 = features;
    DAT_00a66d78 = 0;
    DAT_00a66d7c.field_8 = third;
    if (!features)
        *(char *)&DAT_00a66d7c = 0;
    DAT_00a66d7c.field_c = 0;
    DAT_00a66d9c = features & 0x10;
    DAT_00a66d98 = features & 0x800000;
    DAT_00a66da0 = features & 0x8000;
    if (!strcmp((const char *)&DAT_00a66d7c, DAT_00756b48) && (int)DAT_00a66d8c < 0)
        DAT_00a66d94 = 1;
    if (!strcmp((const char *)&DAT_00a66d7c, DAT_00756b38))
        FUN_006f3270();
    return this;
}

// SSE tried: without it, or without Windows' help for it, that fails
void Type_006f2f30::FUN_006f3270()
{
#ifndef PORT
    __try {
        __asm {                         // movups xmm1, xmm0
            _emit 0fh
            _emit 10h
            _emit 0c8h
        }
        DAT_00a66da4 = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
#endif
}

extern "C" const char DAT_00757644[];       // Windows' library,
extern "C" const char DAT_0075762c[];       // and its function, absent before Windows 98

extern "C" void __stdcall FUN_00700ef0(DWORD state)
{
    HMODULE library = LoadLibraryA(DAT_00757644);
    if (library) {
        typedef DWORD (__stdcall *SetState)(DWORD state);
        SetState set = (SetState)GetProcAddress(library, DAT_0075762c);
        if (set)
            set(state);
        FreeLibrary(library);
    }
}
