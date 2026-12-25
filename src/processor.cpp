// What the processor can do, by its own word; and that Windows isn't to turn
// the display off while the game runs.
#include <windows.h>
#include <string.h>

// Who made it, by the processor's own twelve letters
struct Vendor {
    DWORD field_0;
    DWORD field_4;
    DWORD field_8;
    char field_c;
};
extern "C" Vendor g_processor_vendor;
extern "C" int DAT_00a66d78;                // 0
extern "C" DWORD DAT_00a66d90;              // the features' bits
extern "C" DWORD DAT_00a66d8c;              // the extended ones'
extern "C" DWORD DAT_00a66d9c;              // the clock's counter can be read
extern "C" DWORD g_has_mmx;                 // MMX
extern "C" DWORD DAT_00a66da0;              // conditional moves
extern "C" int g_has_3dnow;                 // 3DNow!
extern "C" int g_has_sse;                   // SSE, once it's been tried
extern "C" const char g_authentic_amd_name[];  // AMD's name
extern "C" const char g_genuine_intel_name[];  // and Intel's

struct ProcessorCheck {
    ProcessorCheck *construct();        // the constructor
    void FUN_006f3270();

    BYTE unknown_00[4];
};

ProcessorCheck *ProcessorCheck::construct()
{
    DWORD features = 0;
    DWORD extended = 0;
    DWORD first = 0;
    DWORD second = 0;
    DWORD third = 0;
#ifndef PORT
    __asm {
        pusha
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
        popa
    }
#endif
    g_processor_vendor.field_0 = first;
    DAT_00a66d8c = extended;
    g_processor_vendor.field_4 = second;
    DAT_00a66d90 = features;
    DAT_00a66d78 = 0;
    g_processor_vendor.field_8 = third;
    if (!features)
        *(char *)&g_processor_vendor = 0;
    g_processor_vendor.field_c = 0;
    DAT_00a66d9c = features & 0x10;
    g_has_mmx = features & 0x800000;
    DAT_00a66da0 = features & 0x8000;
    if (!_stricmp((const char *)&g_processor_vendor, g_authentic_amd_name) && (int)DAT_00a66d8c < 0)
        g_has_3dnow = 1;
    if (!_stricmp((const char *)&g_processor_vendor, g_genuine_intel_name))
        FUN_006f3270();
    return this;
}

// SSE tried: without it, or without Windows' help for it, that fails
void ProcessorCheck::FUN_006f3270()
{
#ifndef PORT
    __try {
        __asm {                         // movups xmm1, xmm0
            _emit 0fh
            _emit 10h
            _emit 0c8h
        }
        g_has_sse = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
#endif
}

extern "C" const char g_kernel32_dll_name[];  // Windows' library,
extern "C" const char g_set_thread_execution_state_name[];  // and its function, absent before Windows 98

extern "C" void __stdcall FUN_00700ef0(DWORD state)
{
    HMODULE library = LoadLibraryA(g_kernel32_dll_name);
    if (library) {
        typedef DWORD (__stdcall *SetState)(DWORD state);
        SetState set = (SetState)GetProcAddress(library, g_set_thread_execution_state_name);
        if (set)
            set(state);
        FreeLibrary(library);
    }
}
