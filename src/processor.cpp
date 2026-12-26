// What the processor can do, by its own word; and that Windows isn't to turn
// the display off while the game runs.
#include <windows.h>
#include <string.h>

// Who made it, by the processor's own twelve letters
struct Vendor {
    DWORD first_letters;
    DWORD middle_letters;
    DWORD last_letters;
    char end;
};
extern "C" Vendor g_processor_vendor;
extern "C" int DAT_00a89d98;                // 0
extern "C" DWORD g_processor_features;      // the features' bits
extern "C" DWORD g_extended_processor_features;  // the extended ones'
extern "C" DWORD g_has_time_counter;        // the clock's counter can be read
extern "C" DWORD g_has_mmx;                 // MMX
extern "C" DWORD g_has_conditional_moves;   // conditional moves
extern "C" int g_has_3dnow;                 // 3DNow!
extern "C" int g_has_sse;                   // SSE, once it's been tried
extern "C" const char g_authentic_amd_name[];  // AMD's name
extern "C" const char g_genuine_intel_name[];  // and Intel's

struct ProcessorCheck {
    ProcessorCheck *construct();        // the constructor
    void try_sse();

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
    g_processor_vendor.first_letters = first;
    g_extended_processor_features = extended;
    g_processor_vendor.middle_letters = second;
    g_processor_features = features;
    DAT_00a89d98 = 0;
    g_processor_vendor.last_letters = third;
    if (!features)
        *(char *)&g_processor_vendor = 0;
    g_processor_vendor.end = 0;
    g_has_time_counter = features & 0x10;
    g_has_mmx = features & 0x800000;
    g_has_conditional_moves = features & 0x8000;
    if (!_stricmp((const char *)&g_processor_vendor, g_authentic_amd_name)
        && (int)g_extended_processor_features < 0)
        g_has_3dnow = 1;
    if (!_stricmp((const char *)&g_processor_vendor, g_genuine_intel_name))
        try_sse();
    return this;
}

// SSE tried: without it, or without Windows' help for it, that fails
void ProcessorCheck::try_sse()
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

extern "C" void __stdcall set_execution_state(DWORD state)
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
