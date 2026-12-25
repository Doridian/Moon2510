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

struct CrashHandler {
    CrashHandler *construct(int argument); // the constructor: Windows is to tell it
    void destruct();                    // the destructor (src/setup.cpp)
};

struct Description {
    DWORD code;                         // the exception
    const char *text;                   // in words
};
extern "C" const Description g_exception_texts[21];
extern "C" int g_crash_handler_argument;  // what the constructor was given
extern "C" HWND g_crash_control;        // a control that's to show it too
extern "C" EXCEPTION_POINTERS *g_exception;
extern "C" char g_last_module_name[260];  // the last module told of
extern "C" char g_last_source_file[260];  // and source file
extern "C" char g_symbol_name[260];     // a symbol's name
// A module's debugging information (IMAGE_DEBUG_TYPE_COFF)
extern "C" int g_has_debug_information;  // there is some
extern "C" IMAGE_COFF_SYMBOLS_HEADER *g_symbols_header;
extern "C" const char *g_long_symbol_names;  // the long names
extern "C" int g_symbol_count;          // how many symbols
extern "C" const IMAGE_SYMBOL *g_symbols;
extern "C" const char *g_crash_line;    // a line between the parts
extern "C" HANDLE g_crash_file;         // the file, once there's something to write

// The formats of the lines
extern "C" const char g_exception_format[];  // the exception,
extern "C" const char g_exception_text_format[];  // in words,
extern "C" const char g_unknown_exception_text[];  // or when there are none
extern "C" const char g_exception_place_format[];  // where,
extern "C" const char g_registers_format_1[];  // the registers
extern "C" const char g_registers_format_2[];
extern "C" const char g_registers_format_3[];
extern "C" const char g_registers_format_4[];
extern "C" const char g_calls_text[];   // and the calls:
extern "C" const char g_module_format[];  // the module,
extern "C" const char g_source_file_format[];  // the source file,
extern "C" const char g_no_source_file_text[];  // or none
extern "C" const char g_function_format[];  // the function,
extern "C" const char g_no_function_text[];  // or none
extern "C" const char g_line_format[];  // the line,
extern "C" const char g_no_line_text[];  // or none
extern "C" const char g_no_symbols_text[];  // no symbols
extern "C" const char g_no_debug_information_text[]; // no debugging information
extern "C" const char g_address_format[];  // the address then
extern "C" const char g_code_section_name[];  // the code's section
extern "C" const char g_crash_file_ending[];  // the file's name ends so

extern "C" LONG __stdcall handle_crash(EXCEPTION_POINTERS *exception);
extern "C" void write_crash_log();
extern "C" void __stdcall write_call(const void *address, HMODULE module);
extern "C" void __stdcall name_place(DWORD offset);
extern "C" void __stdcall write_line_of_place(DWORD offset);
extern "C" void __cdecl write_log_line(const char *format, ...);

CrashHandler *CrashHandler::construct(int argument)
{
    g_crash_handler_argument = argument;
    SetUnhandledExceptionFilter(handle_crash);
    return this;
}

extern "C" LONG __stdcall handle_crash(EXCEPTION_POINTERS *exception)
{
    g_exception = exception;
    write_crash_log();
    return EXCEPTION_CONTINUE_SEARCH;
}

// The exception written to the crash log: what it is, where, the processor's registers, and the
// functions it was in, from the inside out
extern "C" void write_crash_log()
{
#ifndef PORT
    write_log_line(g_exception_format, g_exception->ExceptionRecord->ExceptionCode);
    int i;
    for (i = 20; i >= 0; i--)
        if (g_exception_texts[i].code == g_exception->ExceptionRecord->ExceptionCode)
            break;
    if (i >= 0)
        write_log_line(g_exception_text_format, g_exception_texts[i].text);
    else
        write_log_line(g_unknown_exception_text);
    write_log_line(g_exception_place_format, g_exception->ExceptionRecord->ExceptionAddress);
    CONTEXT *context = g_exception->ContextRecord;
    write_log_line(g_registers_format_1, context->Eax, context->Ebx, context->Ecx, context->Edx);
    context = g_exception->ContextRecord;
    write_log_line(g_registers_format_2, context->Esi, context->Edi, context->Ebp, context->Esp);
    context = g_exception->ContextRecord;
    write_log_line(g_registers_format_3, context->Eip, context->SegCs, context->SegSs, context->EFlags);
    context = g_exception->ContextRecord;
    write_log_line(g_registers_format_4, context->SegDs, context->SegEs, context->SegFs, context->SegGs);
    write_log_line(g_calls_text);
    write_log_line(g_crash_line);
    // Each function's frame begins with its caller's and where it returns to
    struct Frame {
        const Frame *caller;
        const void *return_address;
    };
    const Frame *frame = (const Frame *)g_exception->ContextRecord->Ebp;
    const void *address = (const void *)g_exception->ContextRecord->Eip;
    g_last_module_name[0] = 0;
    g_last_source_file[0] = 0;
    while (!((DWORD)frame & 3) && !IsBadReadPtr(frame, sizeof *frame)) {
        if (!address) {
            address = frame->return_address;
            frame = frame->caller;
        }
        MEMORY_BASIC_INFORMATION memory;
        VirtualQuery(address, &memory, sizeof memory);
        if (!memory.AllocationBase)
            break;
        write_call(address, (HMODULE)memory.AllocationBase);
        address = 0;
    }
    write_log_line(g_crash_line);
#endif
}

// A call told of
extern "C" void __stdcall write_call(const void *address, HMODULE module)
{
    char path[260];
    GetModuleFileNameA(module, path, sizeof path);
    if (_stricmp(path, g_last_module_name)) {
        strcpy(g_last_module_name, path);
        write_log_line(g_module_format, g_last_module_name);
    }
    if (g_has_debug_information) {
        try {
            DWORD offset = (const char *)address - (const char *)module;
            if (g_symbol_count && g_symbols) {
                name_place(offset);
                if (g_symbols_header)
                    write_line_of_place(offset);
            } else {
                write_log_line(g_no_symbols_text);
                write_log_line(g_address_format, address);
            }
        } catch (...) {
        }
    } else {
        write_log_line(g_no_debug_information_text);
        write_log_line(g_address_format, address);
    }
}

static __forceinline void name_symbol(const IMAGE_SYMBOL *symbol)
{
    if (symbol->N.Name.Short) {
        strncpy(g_symbol_name, (const char *)symbol->N.ShortName, 8);
        g_symbol_name[8] = 0;
    } else {
        strncpy(g_symbol_name, g_long_symbol_names + symbol->N.Name.Long, 260);
        g_symbol_name[259] = 0;
    }
}

// The source file and the function of a place in the module
extern "C" void __stdcall name_place(DWORD offset)
{
    const IMAGE_SYMBOL *symbol = g_symbols;
    const IMAGE_SYMBOL *function = 0;
    const IMAGE_SYMBOL *file = 0;           // the last file's symbol,
    const IMAGE_SYMBOL *found = 0;          // and that of the code that has the place
    DWORD nearest = 0;
    for (int i = 0; i < g_symbol_count; i++) {
        if (symbol->StorageClass == IMAGE_SYM_CLASS_FILE)
            file = symbol;
        name_symbol(symbol);
        if (!_strnicmp(g_symbol_name, g_code_section_name, 5) && symbol->Value <= offset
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
        if (_stricmp(g_last_source_file, name)) {
            strcpy(g_last_source_file, name);
            write_log_line(g_source_file_format, name);
        }
    } else {
        g_last_source_file[0] = 0;
        write_log_line(g_no_source_file_text);
    }
    if (function) {
        name_symbol(function);
        write_log_line(g_function_format, g_symbol_name);
    } else {
        write_log_line(g_no_function_text);
    }
}

// And the line
extern "C" void __stdcall write_line_of_place(DWORD offset)
{
    const IMAGE_LINENUMBER *line = (const IMAGE_LINENUMBER *)((const char *)g_symbols_header
                                                              + g_symbols_header->LvaToFirstLinenumber);
    DWORD nearest = 0;
    int number = -1;
    for (DWORD i = 0; i < g_symbols_header->NumberOfLinenumbers; i++, line++) {
        if (line->Linenumber && line->Type.VirtualAddress <= offset
            && line->Type.VirtualAddress > nearest) {
            nearest = line->Type.VirtualAddress;
            number = line->Linenumber;
        }
    }
    if (number != -1)
        write_log_line(g_line_format, number);
    else
        write_log_line(g_no_line_text);
}

// A line written; the first makes the file, and says when and which program
extern "C" void __cdecl write_log_line(const char *format, ...)
{
    char text[260];
    memset(text, 0, sizeof text);
    DWORD written;
    if (g_crash_file == INVALID_HANDLE_VALUE) {
        ByteText directory;
        directory.copy(&g_index.data_directory);
        strcpy(text, directory.buffer->text);
        directory.release();
        written = sizeof text - strlen(text);
        GetComputerNameA(text + strlen(text), &written);
        strncat(text, g_crash_file_ending, sizeof text);
        g_crash_file = CreateFileA(text, GENERIC_WRITE, FILE_SHARE_READ, 0, OPEN_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, 0);
        SetFilePointer(g_crash_file, 0, 0, FILE_END);
        memset(text, '*', strlen(g_crash_line) - 2);
        text[strlen(g_crash_line) - 2] = 0;
        strcat(text, "\r\n");
        WriteFile(g_crash_file, text, strlen(g_crash_line), &written, 0);
        GetModuleFileNameA(GetModuleHandleA(0), text, sizeof text);
        WriteFile(g_crash_file, text, strlen(text), &written, 0);
        WriteFile(g_crash_file, "\r\n", 2, &written, 0);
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
            WriteFile(g_crash_file, text, strlen(text), &written, 0);
        }
        time_t now = time(0);
        strcpy(text, asctime(localtime(&now)));
        text[strlen(text) - 1] = 0;
        strcat(text, "\r\n");
        WriteFile(g_crash_file, text, strlen(text), &written, 0);
        WriteFile(g_crash_file, g_crash_line, strlen(g_crash_line), &written, 0);
    }
    va_list arguments;
    va_start(arguments, format);
    _vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    WriteFile(g_crash_file, text, strlen(text), &written, 0);
    FlushFileBuffers(g_crash_file);
    if (g_crash_control)
        SendMessageA(g_crash_control, EM_REPLACESEL, 0, (LPARAM)text);
}

// Where Windows' OutputDebugStringA is, kept as the program starts; nothing
// reads it
extern "C" void (__stdcall *g_debug_output)(const char *text);
extern "C" void keep_debug_output()
{
    g_debug_output = OutputDebugStringA;
}
