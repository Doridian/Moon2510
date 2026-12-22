// The types of the commands (Type_004589d0, src/command.h): what the game knows
// of each, put in their sorted array as it starts. src/command.cpp has the
// array and what reads it.
#include <windows.h>
#include "command.h"

extern "C" Class_0072ddb0 DAT_0075e3b0;
extern "C" void __stdcall FUN_00455f50(Class_0072ddb0 *array, const Type_004589d0 *element);
extern "C" void FUN_00458a90();         // the keys' codes by character
extern "C" void FUN_00458ad0();         // the places in the table of names by command

// One, by its fields +0, +4, +6 and +5; and with +8 or +8 and +0xc set too
#define TYPE(type, a, b, c)                                                                       \
    made.FUN_00458a40();                                                                          \
    made.field_0 = type;                                                                          \
    made.field_4 = a;                                                                             \
    made.field_6 = b;                                                                             \
    made.field_5 = c;                                                                             \
    FUN_00455f50(&DAT_0075e3b0, &made);
#define TYPE_8(type, a, b, c, d)                                                                  \
    made.FUN_00458a40();                                                                          \
    made.field_0 = type;                                                                          \
    made.field_4 = a;                                                                             \
    made.field_6 = b;                                                                             \
    made.field_5 = c;                                                                             \
    made.field_8 = d;                                                                             \
    FUN_00455f50(&DAT_0075e3b0, &made);
#define TYPE_C(type, a, b, c, d, e)                                                               \
    made.FUN_00458a40();                                                                          \
    made.field_0 = type;                                                                          \
    made.field_4 = a;                                                                             \
    made.field_6 = b;                                                                             \
    made.field_5 = c;                                                                             \
    made.field_c = e;                                                                             \
    made.field_8 = d;                                                                             \
    FUN_00455f50(&DAT_0075e3b0, &made);

extern "C" void FUN_00456050()
{
    Type_004589d0 made;
    made.FUN_004589d0();
    FUN_00458a90();
    FUN_00458ad0();
    DAT_0075e3b0.FUN_00458e90();
    TYPE(0x5, 0, 0, 3) TYPE(0x6, 0, 0, 3) TYPE_8(0x7, 2, 4, 3, 0x8) TYPE_8(0x8, 2, 3, 3, 0x10)
    TYPE_8(0x9, 2, 4, 3, 0x10) TYPE_8(0xa, 1, 3, 3, 0x3) TYPE(0xb, 0, 0, 3)
    TYPE_8(0xc, 2, 4, 3, 0xf) TYPE_8(0xd, 1, 4, 1, 0x4) TYPE_8(0xe, 1, 3, 3, 0xb)
    TYPE_8(0xf, 1, 3, 3, 0xc) TYPE_8(0x10, 2, 3, 3, 0xd) TYPE_8(0x11, 2, 3, 3, 0xe)
    TYPE(0x12, 0, 1, 3) TYPE(0x13, 0, 1, 3) TYPE(0x14, 0, 1, 3) TYPE(0x15, 0, 1, 3)
    TYPE(0x16, 0, 1, 3) TYPE(0x17, 0, 1, 3) TYPE(0x18, 0, 1, 3) TYPE(0x19, 0, 2, 3)
    TYPE_8(0x1a, 1, 3, 3, 0x5) TYPE_8(0x1b, 1, 3, 3, 0x6) TYPE_8(0x1c, 1, 3, 3, 0x7)
    TYPE_8(0x1d, 1, 3, 3, 0x8) TYPE(0x1e, 0, 0, 3) TYPE(0x1f, 0, 0, 3) TYPE(0x20, 0, 5, 3)
    TYPE_8(0x21, 4, 6, 1, 0x16) TYPE_8(0x22, 4, 6, 1, 0x17) TYPE_8(0x23, 4, 6, 1, 0x18)
    TYPE_8(0x24, 5, 6, 1, 0x19) TYPE_8(0x25, 8, 6, 1, 0x1a) TYPE_8(0x26, 9, 6, 1, 0x1a)
    TYPE_8(0x27, 10, 6, 2, 0x1b) TYPE_8(0x28, 11, 6, 2, 0x1b) TYPE_8(0x29, 7, 6, 3, 0x1c)
    TYPE_8(0x2a, 7, 6, 3, 0x1c) TYPE_8(0x2b, 7, 6, 3, 0x1c) TYPE_8(0x2c, 4, 6, 3, 0x1c)
    TYPE_8(0x2d, 1, 3, 3, 0x2a) TYPE(0x2e, 0, 0, 3) TYPE_8(0x2f, 1, 3, 3, 0x12) TYPE(0x30, 0, 0, 3)
    TYPE_8(0x31, 1, 4, 3, 0x13) TYPE(0x32, 0, 0, 3) TYPE_8(0x33, 1, 4, 3, 0x14) TYPE(0x34, 0, 1, 3)
    TYPE_C(0x35, 3, 4, 3, 0x21, 31) TYPE_C(0x36, 3, 4, 3, 0x22, 10) TYPE_8(0x121, 6, 4, 1, 0x15)
    TYPE_8(0x122, 1, 3, 1, 0x1f) TYPE_C(0x123, 3, 4, 3, 0x20, 15) TYPE(0x124, 0, 1, 3)
    TYPE(0x125, 0, 1, 3) TYPE(0x126, 0, 1, 3) TYPE(0x127, 0, 1, 3) TYPE(0x128, 0, 1, 3)
    TYPE(0x129, 0, 0, 3) TYPE_8(0x12f, 1, 4, 1, 0x23) TYPE_8(0x130, 1, 4, 1, 0x24)
    TYPE_8(0x131, 1, 4, 1, 0x25) TYPE_8(0x132, 1, 4, 1, 0x26) TYPE_8(0x133, 1, 4, 1, 0x27)
    TYPE_8(0x134, 1, 4, 1, 0x28) TYPE_8(0x135, 1, 3, 1, 0x29) TYPE(0x136, 0, 0, 3)
    TYPE(0x137, 0, 0, 3) TYPE(0x138, 0, 2, 3) TYPE(0x139, 0, 0, 3) TYPE(0x13a, 0, 0, 3)
    TYPE(0x13b, 0, 0, 3) TYPE(0x13c, 0, 0, 3) TYPE(0x13d, 0, 0, 3) TYPE(0x13e, 0, 0, 3)
    TYPE(0x13f, 0, 0, 3) TYPE(0x140, 0, 0, 3) TYPE(0x141, 0, 0, 3) TYPE(0x142, 0, 0, 3)
    TYPE(0x143, 0, 0, 3) TYPE(0x144, 0, 0, 3) TYPE(0x145, 0, 0, 3) TYPE(0x146, 0, 0, 3)
    TYPE(0x147, 0, 0, 3) TYPE(0x148, 0, 0, 3) TYPE(0x149, 0, 0, 3) TYPE(0x37, 0, 0, 3)
    TYPE(0x38, 0, 1, 3) TYPE(0x39, 0, 1, 3) TYPE(0x3a, 0, 1, 3) TYPE(0x3b, 0, 0, 3)
    TYPE_8(0x3c, 2, 3, 3, 0x1d) TYPE_8(0x3d, 2, 3, 3, 0x1e) TYPE(0x3e, 0, 0, 3) TYPE(0x3f, 0, 0, 3)
    TYPE(0x12a, 0, 1, 3) TYPE_8(0x120, 1, 4, 1, 0x11) TYPE(0x12b, 0, 0, 3) TYPE(0x12c, 0, 0, 3)
    TYPE(0x12d, 0, 1, 3) TYPE(0x14a, 0, 0, 3) TYPE(0x14b, 0, 2, 3) TYPE(0x14c, 0, 2, 3)
    TYPE(0x14d, 0, 2, 3) TYPE(0x14e, 0, 2, 3) TYPE(0x14f, 0, 0, 3) TYPE(0x150, 0, 0, 3)
    TYPE(0x40, 0, 0, 3) TYPE(0x41, 0, 0, 3) TYPE(0x42, 0, 0, 3) TYPE(0x43, 0, 0, 3)
    TYPE(0x44, 0, 0, 3) TYPE(0x45, 0, 0, 3) TYPE(0x46, 0, 0, 3) TYPE(0x47, 0, 0, 3)
    TYPE(0x48, 0, 0, 3) TYPE(0x49, 0, 0, 3) TYPE(0x4a, 0, 1, 3) TYPE(0x4b, 0, 1, 3)
    TYPE(0x4c, 0, 1, 3) TYPE(0x4d, 0, 1, 3) TYPE(0x4e, 0, 1, 3) TYPE(0x4f, 0, 1, 3)
    TYPE(0x50, 0, 1, 3) TYPE(0x51, 0, 1, 3) TYPE(0x52, 0, 1, 3) TYPE(0x53, 0, 1, 3)
    TYPE_8(0x54, 1, 3, 3, 0x2b) TYPE_8(0x55, 1, 3, 3, 0x2b) TYPE_8(0x56, 1, 3, 3, 0x2b)
    TYPE_8(0x57, 1, 3, 3, 0x2b) TYPE_8(0x58, 1, 3, 3, 0x2b) TYPE_8(0x59, 1, 3, 3, 0x2b)
    TYPE_8(0x5a, 1, 3, 3, 0x2b) TYPE_8(0x5b, 1, 3, 3, 0x2b) TYPE_8(0x5c, 1, 3, 3, 0x2b)
    TYPE_8(0x5d, 1, 3, 3, 0x2b) TYPE_8(0x5e, 2, 4, 3, 0x2c) TYPE_8(0x5f, 2, 4, 3, 0x2c)
    TYPE_8(0x60, 2, 4, 3, 0x2c) TYPE_8(0x61, 2, 4, 3, 0x2c) TYPE_8(0x62, 2, 4, 3, 0x2c)
    TYPE_8(0x63, 2, 4, 3, 0x2c) TYPE_8(0x64, 2, 4, 3, 0x2c) TYPE_8(0x65, 2, 4, 3, 0x2c)
    TYPE_8(0x66, 2, 4, 3, 0x2c) TYPE_8(0x67, 2, 4, 3, 0x2c) TYPE_8(0x68, 4, 6, 3, 0x2d)
    TYPE_8(0x69, 4, 6, 3, 0x2d) TYPE_8(0x6a, 4, 6, 3, 0x2d) TYPE_8(0x6b, 4, 6, 3, 0x2d)
    TYPE_8(0x6c, 4, 6, 3, 0x2d) TYPE_8(0x6d, 4, 6, 3, 0x2d) TYPE_8(0x6e, 4, 6, 3, 0x2d)
    TYPE_8(0x6f, 4, 6, 3, 0x2d) TYPE_8(0x70, 4, 6, 3, 0x2d) TYPE_8(0x71, 4, 6, 3, 0x2d)
    TYPE_8(0x72, 5, 6, 3, 0x2e) TYPE_8(0x73, 5, 6, 3, 0x2e) TYPE_8(0x74, 5, 6, 3, 0x2e)
    TYPE_8(0x75, 5, 6, 3, 0x2e) TYPE_8(0x76, 5, 6, 3, 0x2e) TYPE_8(0x77, 5, 6, 3, 0x2e)
    TYPE_8(0x78, 5, 6, 3, 0x2e) TYPE_8(0x79, 5, 6, 3, 0x2e) TYPE_8(0x7a, 5, 6, 3, 0x2e)
    TYPE_8(0x7b, 5, 6, 3, 0x2e) TYPE_8(0x7c, 7, 6, 3, 0x2f) TYPE_8(0x7d, 7, 6, 3, 0x2f)
    TYPE_8(0x7e, 7, 6, 3, 0x2f) TYPE_8(0x7f, 7, 6, 3, 0x2f) TYPE_8(0x80, 7, 6, 3, 0x2f)
    TYPE_8(0x81, 7, 6, 3, 0x2f) TYPE_8(0x82, 7, 6, 3, 0x2f) TYPE_8(0x83, 7, 6, 3, 0x2f)
    TYPE_8(0x84, 7, 6, 3, 0x2f) TYPE_8(0x85, 7, 6, 3, 0x2f) TYPE(0x151, 0, 0, 3)
    TYPE(0x160, 0, 5, 1) TYPE(0x161, 0, 6, 1) TYPE(0x162, 0, 5, 1) TYPE(0x166, 0, 0, 3)
    TYPE(0x167, 0, 0, 3) TYPE(0x86, 0, 0, 3) TYPE(0x87, 0, 0, 3) TYPE(0x88, 0, 0, 3)
    TYPE(0x89, 0, 0, 3) TYPE(0x8a, 0, 0, 3) TYPE(0x95, 0, 0, 3) TYPE(0x96, 0, 0, 3)
    TYPE(0x97, 0, 0, 3) TYPE(0x98, 0, 0, 3) TYPE(0x99, 0, 0, 3) TYPE(0x9a, 0, 0, 3)
    TYPE(0x9b, 0, 0, 3) TYPE(0x9c, 0, 0, 3) TYPE(0x9d, 0, 0, 3) TYPE(0x9e, 0, 0, 3)
    TYPE(0x9f, 0, 0, 3) TYPE(0xa0, 0, 0, 3) TYPE(0xa1, 0, 0, 3) TYPE(0xa2, 0, 0, 3)
    TYPE(0xa3, 0, 0, 3) TYPE(0xa4, 0, 0, 3) TYPE(0xa5, 0, 0, 3) TYPE(0xa6, 0, 0, 3)
    TYPE(0xa7, 0, 0, 3) TYPE(0xa8, 0, 0, 3) TYPE(0xaf, 0, 0, 3) TYPE(0xb0, 0, 0, 3)
    TYPE(0xb1, 0, 0, 3) TYPE(0xb2, 0, 0, 3) TYPE(0xb3, 0, 0, 3) TYPE(0xb4, 0, 0, 3)
    TYPE(0xb5, 0, 0, 3) TYPE(0xb6, 0, 0, 3) TYPE(0xb7, 0, 0, 3) TYPE(0xb8, 0, 0, 3)
    TYPE(0xb9, 0, 0, 3) TYPE(0xba, 0, 0, 3) TYPE(0xbb, 0, 0, 3) TYPE(0xbc, 0, 0, 3)
    TYPE(0xbd, 0, 0, 3) TYPE(0xbe, 0, 0, 3) TYPE(0xbf, 0, 0, 3) TYPE(0xc0, 0, 0, 3)
    TYPE(0xc1, 0, 0, 3) TYPE(0xc2, 0, 0, 3) TYPE(0xc3, 0, 0, 3) TYPE(0xc4, 0, 0, 3)
    TYPE(0xc5, 0, 0, 3) TYPE(0xc6, 0, 0, 3) TYPE(0xc7, 0, 0, 3) TYPE(0xc8, 0, 0, 3)
    TYPE(0xc9, 0, 0, 3) TYPE(0xca, 0, 0, 3) TYPE(0xcb, 0, 0, 3) TYPE(0xcc, 0, 0, 3)
    TYPE(0xcd, 0, 0, 3) TYPE(0xce, 0, 0, 3) TYPE(0xcf, 0, 0, 3) TYPE(0xd0, 0, 0, 3)
    TYPE(0xd1, 0, 0, 3) TYPE(0xd2, 0, 0, 3) TYPE(0xd3, 0, 0, 3) TYPE(0xd4, 0, 0, 3)
    TYPE(0xd5, 0, 0, 3) TYPE(0xd6, 0, 0, 3) TYPE(0xd7, 0, 0, 3) TYPE(0xd8, 0, 0, 3)
    TYPE(0xd9, 0, 0, 3) TYPE(0xda, 0, 0, 3) TYPE(0xdb, 0, 0, 3) TYPE(0xdc, 0, 0, 3)
    TYPE(0xdd, 0, 0, 3) TYPE(0xde, 0, 0, 3) TYPE(0xdf, 0, 0, 3) TYPE(0xe0, 0, 0, 3)
    TYPE(0xe1, 0, 0, 3) TYPE(0xe2, 0, 0, 3) TYPE(0xe3, 0, 0, 3) TYPE(0xe4, 0, 0, 3)
    TYPE(0xe5, 0, 0, 3) TYPE(0xe6, 0, 0, 3) TYPE(0xe7, 0, 0, 3) TYPE(0xe8, 0, 0, 3)
    TYPE(0xe9, 0, 0, 3) TYPE(0xeb, 0, 0, 3) TYPE(0xec, 0, 0, 3) TYPE(0xed, 0, 0, 3)
    TYPE(0xee, 0, 0, 3) TYPE(0xef, 0, 0, 3) TYPE(0xf0, 0, 0, 3) TYPE(0xf1, 0, 0, 3)
    TYPE(0xf2, 0, 0, 3) TYPE(0xf3, 0, 0, 3) TYPE(0xf4, 0, 0, 3) TYPE(0xf5, 0, 0, 3)
    TYPE(0xf6, 0, 0, 3) TYPE(0xf7, 0, 0, 3) TYPE(0xf8, 0, 0, 3) TYPE(0xf9, 0, 0, 3)
    TYPE(0xfa, 0, 0, 3) TYPE(0xfb, 0, 0, 3) TYPE(0xfc, 0, 0, 3) TYPE(0xfd, 0, 0, 3)
    TYPE(0xfe, 0, 0, 3) TYPE(0xff, 0, 0, 3) TYPE(0x100, 0, 0, 3) TYPE(0x101, 0, 0, 3)
    TYPE(0x102, 0, 0, 3) TYPE(0x103, 0, 0, 3) TYPE(0x104, 0, 0, 3) TYPE(0x105, 0, 0, 3)
    TYPE(0x106, 0, 0, 3) TYPE(0x107, 0, 0, 3) TYPE(0x108, 0, 0, 3) TYPE(0x109, 0, 0, 3)
    TYPE(0x10a, 0, 0, 3) TYPE(0x10b, 0, 0, 3) TYPE(0x10c, 0, 0, 3) TYPE(0x10d, 0, 0, 3)
    TYPE(0x10e, 0, 0, 3) TYPE(0x10f, 0, 0, 3) TYPE(0x110, 0, 0, 3) TYPE(0x111, 0, 0, 3)
    TYPE(0x112, 0, 0, 3) TYPE(0x113, 0, 0, 3) TYPE(0x114, 0, 0, 3) TYPE(0x115, 0, 0, 3)
    TYPE(0x116, 0, 0, 3) TYPE(0x117, 0, 0, 3) TYPE(0x118, 0, 0, 3) TYPE(0x119, 0, 0, 3)
}
