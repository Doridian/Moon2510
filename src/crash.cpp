// What's written of a crash, beside the game's data: what happened, the
// registers, and the calls that led there, by the debugging information of
// their modules where that's there.
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include "string.h"
#include "index.h"

struct Type_006f3310 {
    Type_006f3310 *construct(int a); // the constructor: Windows is to tell it
    void destruct();                    // the destructor (src/setup.cpp)
};

struct Description {
    DWORD field_0;                      // the exception
    const char *field_4;                // in words
};
extern "C" const Description DAT_00756b58[21];
extern "C" int DAT_00a66eb4;            // what the constructor was given
extern "C" HWND DAT_00a66eb8;           // a control that's to show it too
extern "C" EXCEPTION_POINTERS *DAT_00a66ecc;
extern "C" char DAT_00a66ff4[260];      // the last module told of
extern "C" char DAT_00a66ef0[260];      // and source file
extern "C" char DAT_00a670f8[260];      // a symbol's name
// A module's debugging information (IMAGE_DEBUG_TYPE_COFF)
extern "C" int DAT_00a66ee4;            // there is some
extern "C" IMAGE_COFF_SYMBOLS_HEADER *DAT_00a66ed0;
extern "C" const char *DAT_00a66ed4;    // the long names
extern "C" int DAT_00a66ed8;            // how many symbols
extern "C" const IMAGE_SYMBOL *DAT_00a66edc;
extern "C" const char *DAT_00756c00;    // a line between the parts
extern "C" HANDLE DAT_00756c04;         // the file, once there's something to write

// The formats of the lines
extern "C" const char DAT_00757018[];   // the exception,
extern "C" const char DAT_00756eac[];   // in words,
extern "C" const char DAT_00756ffc[];   // or when there are none
extern "C" const char DAT_00756fe0[];   // where,
extern "C" const char DAT_00756f9c[];   // the registers
extern "C" const char DAT_00756f58[];
extern "C" const char DAT_00756f14[];
extern "C" const char DAT_00756ed0[];
extern "C" const char DAT_00756ec0[];   // and the calls:
extern "C" const char DAT_007570b0[];   // the module,
extern "C" const char DAT_00757100[];   // the source file,
extern "C" const char DAT_007570ec[];   // or none
extern "C" const char DAT_007570d8[];   // the function,
extern "C" const char DAT_007570c0[];   // or none
extern "C" const char DAT_007570a0[];   // the line,
extern "C" const char DAT_0075708c[];   // or none
extern "C" const char DAT_00757070[];   // no symbols
extern "C" const char LSDAT_00775db0[]; // no debugging information
extern "C" const char DAT_00757058[];   // the address then
extern "C" const char DAT_00757110[];   // the code's section
extern "C" const char DAT_00757118[];   // the file's name ends so

extern "C" LONG __stdcall FUN_006f3350(EXCEPTION_POINTERS *exception);
extern "C" void FUN_006f3370();
extern "C" void __stdcall FUN_006f3550(const void *address, HMODULE module);
extern "C" void __stdcall name_place(DWORD offset);
extern "C" void __stdcall LS_0070b1f0(DWORD offset);
extern "C" void __cdecl write_log_line(const char *format, ...);

Type_006f3310 *Type_006f3310::construct(int a)
{
    DAT_00a66eb4 = a;
    SetUnhandledExceptionFilter(FUN_006f3350);
    return this;
}

extern "C" LONG __stdcall FUN_006f3350(EXCEPTION_POINTERS *exception)
{
    DAT_00a66ecc = exception;
    FUN_006f3370();
    return EXCEPTION_CONTINUE_SEARCH;
}

extern "C" void FUN_006f3370()
{
#ifndef PORT
    write_log_line(DAT_00757018, DAT_00a66ecc->ExceptionRecord->ExceptionCode);
    int i;
    for (i = 20; i >= 0; i--)
        if (DAT_00756b58[i].field_0 == DAT_00a66ecc->ExceptionRecord->ExceptionCode)
            break;
    if (i >= 0)
        write_log_line(DAT_00756eac, DAT_00756b58[i].field_4);
    else
        write_log_line(DAT_00756ffc);
    write_log_line(DAT_00756fe0, DAT_00a66ecc->ExceptionRecord->ExceptionAddress);
    CONTEXT *context = DAT_00a66ecc->ContextRecord;
    write_log_line(DAT_00756f9c, context->Eax, context->Ebx, context->Ecx, context->Edx);
    context = DAT_00a66ecc->ContextRecord;
    write_log_line(DAT_00756f58, context->Esi, context->Edi, context->Ebp, context->Esp);
    context = DAT_00a66ecc->ContextRecord;
    write_log_line(DAT_00756f14, context->Eip, context->SegCs, context->SegSs, context->EFlags);
    context = DAT_00a66ecc->ContextRecord;
    write_log_line(DAT_00756ed0, context->SegDs, context->SegEs, context->SegFs, context->SegGs);
    write_log_line(DAT_00756ec0);
    write_log_line(DAT_00756c00);
    // Each function's frame begins with its caller's and where it returns to
    struct Frame {
        const Frame *field_0;
        const void *field_4;
    };
    const Frame *frame = (const Frame *)DAT_00a66ecc->ContextRecord->Ebp;
    const void *address = (const void *)DAT_00a66ecc->ContextRecord->Eip;
    DAT_00a66ff4[0] = 0;
    DAT_00a66ef0[0] = 0;
    while (!((DWORD)frame & 3) && !IsBadReadPtr(frame, sizeof *frame)) {
        if (!address) {
            address = frame->field_4;
            frame = frame->field_0;
        }
        MEMORY_BASIC_INFORMATION memory;
        VirtualQuery(address, &memory, sizeof memory);
        if (!memory.AllocationBase)
            break;
        FUN_006f3550(address, (HMODULE)memory.AllocationBase);
        address = 0;
    }
    write_log_line(DAT_00756c00);
#endif
}

// A call told of
extern "C" void __stdcall FUN_006f3550(const void *address, HMODULE module)
{
    char path[260];
    GetModuleFileNameA(module, path, sizeof path);
    if (_stricmp(path, DAT_00a66ff4)) {
        strcpy(DAT_00a66ff4, path);
        write_log_line(DAT_007570b0, DAT_00a66ff4);
    }
    if (DAT_00a66ee4) {
        try {
            DWORD offset = (const char *)address - (const char *)module;
            if (DAT_00a66ed8 && DAT_00a66edc) {
                name_place(offset);
                if (DAT_00a66ed0)
                    LS_0070b1f0(offset);
            } else {
                write_log_line(DAT_00757070);
                write_log_line(DAT_00757058, address);
            }
        } catch (...) {
        }
    } else {
        write_log_line(LSDAT_00775db0);
        write_log_line(DAT_00757058, address);
    }
}

static __forceinline void name_symbol(const IMAGE_SYMBOL *symbol)
{
    if (symbol->N.Name.Short) {
        strncpy(DAT_00a670f8, (const char *)symbol->N.ShortName, 8);
        DAT_00a670f8[8] = 0;
    } else {
        strncpy(DAT_00a670f8, DAT_00a66ed4 + symbol->N.Name.Long, 260);
        DAT_00a670f8[259] = 0;
    }
}

// The source file and the function of a place in the module
extern "C" void __stdcall name_place(DWORD offset)
{
    const IMAGE_SYMBOL *symbol = DAT_00a66edc;
    const IMAGE_SYMBOL *function = 0;
    const IMAGE_SYMBOL *file = 0;           // the last file's symbol,
    const IMAGE_SYMBOL *found = 0;          // and that of the code that has the place
    DWORD nearest = 0;
    for (int i = 0; i < DAT_00a66ed8; i++) {
        if (symbol->StorageClass == IMAGE_SYM_CLASS_FILE)
            file = symbol;
        name_symbol(symbol);
        if (!_strnicmp(DAT_00a670f8, DAT_00757110, 5) && symbol->Value <= offset
            && symbol->Value + ((const IMAGE_AUX_SYMBOL *)(symbol + 1))->Section.Length >= offset)
            found = file;
        if ((symbol->Type & 0x30) == IMAGE_SYM_DTYPE_FUNCTION << 4
            && (symbol->StorageClass == IMAGE_SYM_CLASS_EXTERNAL
                || symbol->StorageClass == IMAGE_SYM_CLASS_STATIC)
            && symbol->Value <= offset && symbol->Value > nearest) {
            nearest = symbol->Value;
            function = symbol;
        }
        i += symbol->NumberOfAuxSymbols;
        symbol += symbol->NumberOfAuxSymbols + 1;
    }
    if (found) {
        const char *name = (const char *)((const IMAGE_AUX_SYMBOL *)(found + 1))->File.Name;
        if (_stricmp(DAT_00a66ef0, name)) {
            strcpy(DAT_00a66ef0, name);
            write_log_line(DAT_00757100, name);
        }
    } else {
        DAT_00a66ef0[0] = 0;
        write_log_line(DAT_007570ec);
    }
    if (function) {
        name_symbol(function);
        write_log_line(DAT_007570d8, DAT_00a670f8);
    } else {
        write_log_line(DAT_007570c0);
    }
}

// And the line
extern "C" void __stdcall LS_0070b1f0(DWORD offset)
{
    const IMAGE_LINENUMBER *line = (const IMAGE_LINENUMBER *)((const char *)DAT_00a66ed0
                                                              + DAT_00a66ed0->LvaToFirstLinenumber);
    DWORD nearest = 0;
    int number = -1;
    for (DWORD i = 0; i < DAT_00a66ed0->NumberOfLinenumbers; i++, line++) {
        if (line->Linenumber && line->Type.VirtualAddress <= offset
            && line->Type.VirtualAddress > nearest) {
            nearest = line->Type.VirtualAddress;
            number = line->Linenumber;
        }
    }
    if (number != -1)
        write_log_line(DAT_007570a0, number);
    else
        write_log_line(DAT_0075708c);
}

// A line written; the first makes the file, and says when and which program
extern "C" void __cdecl write_log_line(const char *format, ...)
{
    char text[260];
    memset(text, 0, sizeof text);
    DWORD written;
    if (DAT_00756c04 == INVALID_HANDLE_VALUE) {
        ByteText directory;
        directory.copy(&g_index.field_60);
        strcpy(text, directory.buffer->text);
        directory.release();
        written = sizeof text - strlen(text);
        GetComputerNameA(text + strlen(text), &written);
        strncat(text, DAT_00757118, sizeof text);
        DAT_00756c04 = CreateFileA(text, GENERIC_WRITE, FILE_SHARE_READ, 0, OPEN_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, 0);
        SetFilePointer(DAT_00756c04, 0, 0, FILE_END);
        memset(text, '*', strlen(DAT_00756c00) - 2);
        text[strlen(DAT_00756c00) - 2] = 0;
        strcat(text, "\r\n");
        WriteFile(DAT_00756c04, text, strlen(DAT_00756c00), &written, 0);
        GetModuleFileNameA(GetModuleHandleA(0), text, sizeof text);
        WriteFile(DAT_00756c04, text, strlen(text), &written, 0);
        WriteFile(DAT_00756c04, "\r\n", 2, &written, 0);
        HANDLE program = CreateFileA(text, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING,
                                     0, 0);
        if (program != INVALID_HANDLE_VALUE) {
            // The program's own time
            FILETIME file, local;
            SYSTEMTIME system;
            struct tm when;
            GetFileTime(program, 0, 0, &file);
            CloseHandle(program);
            FileTimeToLocalFileTime(&file, &local);
            FileTimeToSystemTime(&local, &system);
            when.tm_min = system.wMinute;
            when.tm_sec = system.wSecond;
            when.tm_hour = system.wHour;
            when.tm_mday = system.wDay;
            when.tm_mon = system.wMonth - 1;
            when.tm_year = system.wYear - 1900;
            when.tm_wday = system.wDayOfWeek;
            when.tm_isdst = 0;
            strcpy(text, asctime(&when));
            text[strlen(text) - 1] = 0;
            strcat(text, "\r\n");
            WriteFile(DAT_00756c04, text, strlen(text), &written, 0);
        }
        time_t now = time(0);
        strcpy(text, asctime(localtime(&now)));
        text[strlen(text) - 1] = 0;
        strcat(text, "\r\n");
        WriteFile(DAT_00756c04, text, strlen(text), &written, 0);
        WriteFile(DAT_00756c04, DAT_00756c00, strlen(DAT_00756c00), &written, 0);
    }
    va_list arguments;
    va_start(arguments, format);
    _vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    WriteFile(DAT_00756c04, text, strlen(text), &written, 0);
    FlushFileBuffers(DAT_00756c04);
    if (DAT_00a66eb8)
        SendMessageA(DAT_00a66eb8, EM_REPLACESEL, 0, (LPARAM)text);
}

// Where Windows' OutputDebugStringA is, kept as the program starts; nothing
// reads it
extern "C" void (__stdcall *DAT_00a66ea8)(const char *text);
extern "C" void FUN_006f32d0()
{
    DAT_00a66ea8 = OutputDebugStringA;
}
