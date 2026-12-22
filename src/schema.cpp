// The schema's static objects (docs/FORMATS.md, "What the values are";
// src/params.h), made before WinMain by functions the C runtime calls first:
// each gives a struct's size, or where a name is and where its entry's id
// goes, to the two arrays below, and has the C runtime call the function
// that ends it, once by a bit of its own. 0x4bd4e0 checks the loaded entries
// against them (src/paramfile.cpp).
#include <windows.h>
#include <stdlib.h>
#include "params.h"
#include "resize.h"

// Those already ended, by bit
extern "C" BYTE
    DAT_0076cec4, DAT_0076ce8c, DAT_0076ce68, DAT_0076ce44, DAT_0076ce20, DAT_0076cdfc,
    DAT_0076cdd8, DAT_0076cdb4, DAT_0076cd90, DAT_0076cd6c, DAT_0076cd48, DAT_0076cd24,
    DAT_0076cd00;

// The objects: a vtable each
extern "C" Class_00732d58
    DAT_0076cea8, DAT_0076cea4, DAT_0076cea0, DAT_0076ce9c, DAT_0076ce98, DAT_0076ce94,
    DAT_0076ce90, DAT_0076ce88, DAT_0076ce84, DAT_0076ce80, DAT_0076ce7c, DAT_0076ce78,
    DAT_0076ce74, DAT_0076ce70, DAT_0076ce6c, DAT_0076ce64, DAT_0076ce60, DAT_0076ce5c,
    DAT_0076ce58, DAT_0076ce54, DAT_0076ce50, DAT_0076ce4c, DAT_0076ce48, DAT_0076ce40,
    DAT_0076ce3c, DAT_0076ce38, DAT_0076ce34, DAT_0076ce30, DAT_0076ce2c, DAT_0076ce28,
    DAT_0076ce24, DAT_0076ce1c, DAT_0076ce18, DAT_0076ce14, DAT_0076ce10, DAT_0076ce0c,
    DAT_0076ce08, DAT_0076ce04, DAT_0076ce00, DAT_0076cdf8, DAT_0076cdf4, DAT_0076cdf0,
    DAT_0076cdec, DAT_0076cde8, DAT_0076cde4, DAT_0076cde0, DAT_0076cddc, DAT_0076cdd4,
    DAT_0076cdd0, DAT_0076cdcc, DAT_0076cdc8, DAT_0076cdc4, DAT_0076cdc0, DAT_0076cdbc,
    DAT_0076cdb8, DAT_0076cdb0, DAT_0076cdac, DAT_0076cda8, DAT_0076cda4, DAT_0076cda0,
    DAT_0076cd9c, DAT_0076cd98, DAT_0076cd94, DAT_0076cd8c, DAT_0076cd88, DAT_0076cd84,
    DAT_0076cd80, DAT_0076cd7c, DAT_0076cd78, DAT_0076cd74, DAT_0076cd70, DAT_0076cd68,
    DAT_0076cd64, DAT_0076cd60, DAT_0076cd5c, DAT_0076cd58, DAT_0076cd54, DAT_0076cd50,
    DAT_0076cd4c, DAT_0076cd44, DAT_0076cd40, DAT_0076cd3c, DAT_0076cd38, DAT_0076cd34,
    DAT_0076cd30, DAT_0076cd2c, DAT_0076cd28, DAT_0076cd20, DAT_0076cd1c, DAT_0076cd18,
    DAT_0076cd14, DAT_0076cd10, DAT_0076cd0c, DAT_0076cd08, DAT_0076cd04, DAT_0076ccfc,
    DAT_0076ccf8, DAT_0076ccf4, DAT_0076ccf0, DAT_0076ccec, DAT_0076cce8;

static __forceinline void destruct_elements(void **, int) {}

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    set_vftable(array, table);
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
}

// The arrays, empty before the first object adds to one
#define ARRAY(array, type, made, ended, bit)                                    \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(DAT_0076cec4 & bit)) {                                            \
            DAT_0076cec4 |= bit;                                                \
            destruct_array(&array, &type::vftable, (void **)0);                 \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        make_empty(&array, &type::vftable);                                     \
        atexit(ended);                                                          \
    }

// One object: its constructor called, and its destructor at exit, which is
// the class's out of line
#define OBJECT(object, made, ended, guard, bit, call)                           \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(guard & bit)) {                                                   \
            guard |= bit;                                                       \
            object.FUN_004bd4d0();                                              \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        object.call;                                                            \
        atexit(ended);                                                          \
    }
#define KIND_SIZE(object, made, ended, guard, bit, kind, size)                  \
    OBJECT(object, made, ended, guard, bit, FUN_004bcda0(kind, size))
#define TYPE_SIZE(object, made, ended, guard, bit, name, type, size)            \
    OBJECT(object, made, ended, guard, bit, FUN_004bcf90(name, type, size))
#define KIND_NAME(object, made, ended, guard, bit, kind, name, id)              \
    OBJECT(object, made, ended, guard, bit, FUN_004bd150(kind, name, id))
#define TYPE_NAME(object, made, ended, guard, bit, of, type, name, id)          \
    OBJECT(object, made, ended, guard, bit, FUN_004bd310(of, type, name, id))

ARRAY(DAT_0076cec8, Class_00732d38, FUN_004bb090, FUN_004bb0c0, 1)
ARRAY(DAT_0076ceb0, Class_00732d48, FUN_004bb110, FUN_004bb140, 2)

TYPE_SIZE(DAT_0076cea8, FUN_004bb190, FUN_004bb1b0, DAT_0076cec4, 0x04, "CShieldGeneratorData", 7, 0x14)
TYPE_SIZE(DAT_0076cea4, FUN_004bb1d0, FUN_004bb1f0, DAT_0076cec4, 0x08, "CSoundPackData", 8, 0x20)
TYPE_SIZE(DAT_0076cea0, FUN_004bb210, FUN_004bb230, DAT_0076cec4, 0x10, "CTalkPackData", 8, 0x1c)
TYPE_SIZE(DAT_0076ce9c, FUN_004bb250, FUN_004bb270, DAT_0076cec4, 0x20, "CPlayerTalkPackData", 8, 0x5c)
TYPE_SIZE(DAT_0076ce98, FUN_004bb290, FUN_004bb2b0, DAT_0076cec4, 0x40, "CTalkPackDelaysData", 10, 0x1c)
TYPE_SIZE(DAT_0076ce94, FUN_004bb2d0, FUN_004bb2f0, DAT_0076cec4, 0x80, "CPlayerTalkPackDelaysData", 10, 0x5c)
TYPE_SIZE(DAT_0076ce90, FUN_004bb310, FUN_004bb330, DAT_0076ce8c, 0x01, "CMusicPackData", 10, 0x4c)
TYPE_SIZE(DAT_0076ce88, FUN_004bb350, FUN_004bb370, DAT_0076ce8c, 0x02, "CMeshButtonData", 10, 0x14)
TYPE_SIZE(DAT_0076ce84, FUN_004bb390, FUN_004bb3b0, DAT_0076ce8c, 0x04, "CPlayerInterfaceMeshesData", 10, 0x40)
TYPE_SIZE(DAT_0076ce80, FUN_004bb3d0, FUN_004bb3f0, DAT_0076ce8c, 0x08, "CSpecialMeshData", 10, 0x8)
TYPE_SIZE(DAT_0076ce7c, FUN_004bb410, FUN_004bb430, DAT_0076ce8c, 0x10, "CExperienceLevelData", 10, 0x18)
TYPE_SIZE(DAT_0076ce78, FUN_004bb450, FUN_004bb470, DAT_0076ce8c, 0x20, "CSpecialUpdateLinkData", 9, 0x8)
TYPE_NAME(DAT_0076ce74, FUN_004bb490, FUN_004bb4c0, DAT_0076ce8c, 0x40, "CSpecialUpdateLinkData", 9, 0x0, 0x4)
TYPE_SIZE(DAT_0076ce70, FUN_004bb4e0, FUN_004bb500, DAT_0076ce8c, 0x80, "CSpecialNameData", 10, 0x4)
KIND_SIZE(DAT_0076ce6c, FUN_004bb520, FUN_004bb540, DAT_0076ce68, 0x01, 0x0, 0x38)
KIND_NAME(DAT_0076ce64, FUN_004bb560, FUN_004bb580, DAT_0076ce68, 0x02, 0x0, 0x18, 0x1c)
KIND_NAME(DAT_0076ce60, FUN_004bb5a0, FUN_004bb5c0, DAT_0076ce68, 0x04, 0x0, 0x20, 0x24)
KIND_NAME(DAT_0076ce5c, FUN_004bb5e0, FUN_004bb600, DAT_0076ce68, 0x08, 0x0, 0x28, 0x2c)
KIND_NAME(DAT_0076ce58, FUN_004bb620, FUN_004bb640, DAT_0076ce68, 0x10, 0x0, 0x30, 0x34)
KIND_SIZE(DAT_0076ce54, FUN_004bb660, FUN_004bb680, DAT_0076ce68, 0x20, 0x10101, 0x148)
KIND_NAME(DAT_0076ce50, FUN_004bb6a0, FUN_004bb6d0, DAT_0076ce68, 0x40, 0x10101, 0x88, 0x8c)
KIND_NAME(DAT_0076ce4c, FUN_004bb6f0, FUN_004bb720, DAT_0076ce68, 0x80, 0x10101, 0x90, 0x94)
KIND_NAME(DAT_0076ce48, FUN_004bb740, FUN_004bb770, DAT_0076ce44, 0x01, 0x10101, 0x98, 0x9c)
KIND_NAME(DAT_0076ce40, FUN_004bb790, FUN_004bb7c0, DAT_0076ce44, 0x02, 0x10101, 0xa0, 0xa4)
KIND_NAME(DAT_0076ce3c, FUN_004bb7e0, FUN_004bb810, DAT_0076ce44, 0x04, 0x10101, 0xa8, 0xac)
KIND_NAME(DAT_0076ce38, FUN_004bb830, FUN_004bb860, DAT_0076ce44, 0x08, 0x10101, 0xb4, 0xb8)
KIND_NAME(DAT_0076ce34, FUN_004bb880, FUN_004bb8b0, DAT_0076ce44, 0x10, 0x10101, 0xbc, 0xc0)
KIND_NAME(DAT_0076ce30, FUN_004bb8d0, FUN_004bb900, DAT_0076ce44, 0x20, 0x10101, 0xc4, 0xc8)
KIND_NAME(DAT_0076ce2c, FUN_004bb920, FUN_004bb950, DAT_0076ce44, 0x40, 0x10101, 0xcc, 0xd0)
KIND_NAME(DAT_0076ce28, FUN_004bb970, FUN_004bb9a0, DAT_0076ce44, 0x80, 0x10101, 0xd8, 0xdc)
KIND_NAME(DAT_0076ce24, FUN_004bb9c0, FUN_004bb9f0, DAT_0076ce20, 0x01, 0x10101, 0xfc, 0x100)
KIND_NAME(DAT_0076ce1c, FUN_004bba10, FUN_004bba40, DAT_0076ce20, 0x02, 0x10101, 0x10c, 0x110)
KIND_NAME(DAT_0076ce18, FUN_004bba60, FUN_004bba90, DAT_0076ce20, 0x04, 0x10101, 0x114, 0x118)
KIND_NAME(DAT_0076ce14, FUN_004bbab0, FUN_004bbae0, DAT_0076ce20, 0x08, 0x10101, 0x120, 0x124)
KIND_NAME(DAT_0076ce10, FUN_004bbb00, FUN_004bbb30, DAT_0076ce20, 0x10, 0x10101, 0x12c, 0x130)
KIND_NAME(DAT_0076ce0c, FUN_004bbb50, FUN_004bbb80, DAT_0076ce20, 0x20, 0x10101, 0x13c, 0x140)
KIND_SIZE(DAT_0076ce08, FUN_004bbba0, FUN_004bbbc0, DAT_0076ce20, 0x40, 0x102, 0x94)
KIND_NAME(DAT_0076ce04, FUN_004bbbe0, FUN_004bbc00, DAT_0076ce20, 0x80, 0x102, 0x60, 0x64)
KIND_NAME(DAT_0076ce00, FUN_004bbc20, FUN_004bbc50, DAT_0076cdfc, 0x01, 0x102, 0x8c, 0x90)
KIND_SIZE(DAT_0076cdf8, FUN_004bbc70, FUN_004bbc90, DAT_0076cdfc, 0x02, 0x402, 0x5c)
KIND_SIZE(DAT_0076cdf4, FUN_004bbcb0, FUN_004bbcd0, DAT_0076cdfc, 0x04, 0x20401, 0x5c)
KIND_SIZE(DAT_0076cdf0, FUN_004bbcf0, FUN_004bbd10, DAT_0076cdfc, 0x08, 0x40401, 0x98)
KIND_NAME(DAT_0076cdec, FUN_004bbd30, FUN_004bbd50, DAT_0076cdfc, 0x10, 0x40401, 0x58, 0x5c)
KIND_NAME(DAT_0076cde8, FUN_004bbd70, FUN_004bbd90, DAT_0076cdfc, 0x20, 0x40401, 0x64, 0x68)
KIND_NAME(DAT_0076cde4, FUN_004bbdb0, FUN_004bbdd0, DAT_0076cdfc, 0x40, 0x40401, 0x70, 0x74)
KIND_NAME(DAT_0076cde0, FUN_004bbdf0, FUN_004bbe20, DAT_0076cdfc, 0x80, 0x40401, 0x7c, 0x80)
KIND_SIZE(DAT_0076cddc, FUN_004bbe40, FUN_004bbe60, DAT_0076cdd8, 0x01, 0x4c00101, 0xf0)
KIND_NAME(DAT_0076cdd4, FUN_004bbe80, FUN_004bbeb0, DAT_0076cdd8, 0x02, 0x4c00101, 0xe8, 0xec)
KIND_SIZE(DAT_0076cdd0, FUN_004bbed0, FUN_004bbef0, DAT_0076cdd8, 0x04, 0x201, 0x60)
KIND_NAME(DAT_0076cdcc, FUN_004bbf10, FUN_004bbf30, DAT_0076cdd8, 0x08, 0x201, 0x58, 0x5c)
KIND_SIZE(DAT_0076cdc8, FUN_004bbf50, FUN_004bbf70, DAT_0076cdd8, 0x10, 0x202, 0xc0)
KIND_SIZE(DAT_0076cdc4, FUN_004bbf90, FUN_004bbfb0, DAT_0076cdd8, 0x20, 0x2c00101, 0x144)
KIND_NAME(DAT_0076cdc0, FUN_004bbfd0, FUN_004bc000, DAT_0076cdd8, 0x40, 0x2c00101, 0xc4, 0xc8)
KIND_NAME(DAT_0076cdbc, FUN_004bc020, FUN_004bc050, DAT_0076cdd8, 0x80, 0x2c00101, 0xcc, 0xd0)
KIND_NAME(DAT_0076cdb8, FUN_004bc070, FUN_004bc0a0, DAT_0076cdb4, 0x01, 0x2c00101, 0x13c, 0x140)
KIND_SIZE(DAT_0076cdb0, FUN_004bc0c0, FUN_004bc0e0, DAT_0076cdb4, 0x02, 0x100401, 0x54)
KIND_SIZE(DAT_0076cdac, FUN_004bc100, FUN_004bc120, DAT_0076cdb4, 0x04, 0x2100401, 0x54)
KIND_SIZE(DAT_0076cda8, FUN_004bc140, FUN_004bc160, DAT_0076cdb4, 0x08, 0x1100401, 0x54)
KIND_SIZE(DAT_0076cda4, FUN_004bc180, FUN_004bc1a0, DAT_0076cdb4, 0x10, 0x101, 0x7c)
KIND_NAME(DAT_0076cda0, FUN_004bc1c0, FUN_004bc1e0, DAT_0076cdb4, 0x20, 0x101, 0x58, 0x5c)
KIND_NAME(DAT_0076cd9c, FUN_004bc200, FUN_004bc220, DAT_0076cdb4, 0x40, 0x101, 0x60, 0x64)
KIND_SIZE(DAT_0076cd98, FUN_004bc240, FUN_004bc260, DAT_0076cdb4, 0x80, 0x401, 0x54)
KIND_SIZE(DAT_0076cd94, FUN_004bc280, FUN_004bc2a0, DAT_0076cd90, 0x01, 0x2, 0x4c)
KIND_SIZE(DAT_0076cd8c, FUN_004bc2c0, FUN_004bc2e0, DAT_0076cd90, 0x02, 0x10401, 0x90)
KIND_NAME(DAT_0076cd88, FUN_004bc300, FUN_004bc320, DAT_0076cd90, 0x04, 0x10401, 0x60, 0x64)
KIND_NAME(DAT_0076cd84, FUN_004bc340, FUN_004bc370, DAT_0076cd90, 0x08, 0x10401, 0x88, 0x8c)
KIND_SIZE(DAT_0076cd80, FUN_004bc390, FUN_004bc3b0, DAT_0076cd90, 0x10, 0x1, 0x54)
KIND_SIZE(DAT_0076cd7c, FUN_004bc3d0, FUN_004bc3f0, DAT_0076cd90, 0x20, 0x80000000, 0x38)
KIND_SIZE(DAT_0076cd78, FUN_004bc410, FUN_004bc430, DAT_0076cd90, 0x40, 0xc00101, 0xc4)
KIND_NAME(DAT_0076cd74, FUN_004bc450, FUN_004bc480, DAT_0076cd90, 0x80, 0xc00101, 0x9c, 0xa0)
KIND_NAME(DAT_0076cd70, FUN_004bc4a0, FUN_004bc4d0, DAT_0076cd6c, 0x01, 0xc00101, 0xa4, 0xa8)
KIND_NAME(DAT_0076cd68, FUN_004bc4f0, FUN_004bc520, DAT_0076cd6c, 0x02, 0xc00101, 0xac, 0xb0)
KIND_NAME(DAT_0076cd64, FUN_004bc540, FUN_004bc570, DAT_0076cd6c, 0x04, 0xc00101, 0xb4, 0xb8)
KIND_NAME(DAT_0076cd60, FUN_004bc590, FUN_004bc5c0, DAT_0076cd6c, 0x08, 0xc00101, 0xbc, 0xc0)
KIND_SIZE(DAT_0076cd5c, FUN_004bc5e0, FUN_004bc600, DAT_0076cd6c, 0x10, 0x8c00101, 0xec)
KIND_NAME(DAT_0076cd58, FUN_004bc620, FUN_004bc650, DAT_0076cd6c, 0x20, 0x8c00101, 0xc8, 0xcc)
KIND_NAME(DAT_0076cd54, FUN_004bc670, FUN_004bc6a0, DAT_0076cd6c, 0x40, 0x8c00101, 0xe4, 0xe8)
KIND_SIZE(DAT_0076cd50, FUN_004bc6c0, FUN_004bc6e0, DAT_0076cd6c, 0x80, 0x801, 0x60)
KIND_SIZE(DAT_0076cd4c, FUN_004bc700, FUN_004bc720, DAT_0076cd48, 0x01, 0x1020401, 0x5c)
KIND_SIZE(DAT_0076cd44, FUN_004bc740, FUN_004bc760, DAT_0076cd48, 0x02, 0x80401, 0x84)
KIND_SIZE(DAT_0076cd40, FUN_004bc780, FUN_004bc7a0, DAT_0076cd48, 0x04, 0x1002, 0x4c)
KIND_SIZE(DAT_0076cd3c, FUN_004bc7c0, FUN_004bc7e0, DAT_0076cd48, 0x08, 0x802, 0x64)
KIND_SIZE(DAT_0076cd38, FUN_004bc800, FUN_004bc820, DAT_0076cd48, 0x10, 0x40101, 0x84)
KIND_SIZE(DAT_0076cd34, FUN_004bc840, FUN_004bc860, DAT_0076cd48, 0x20, 0x20201, 0x60)
KIND_SIZE(DAT_0076cd30, FUN_004bc880, FUN_004bc8a0, DAT_0076cd48, 0x40, 0x1c00101, 0xd8)
KIND_SIZE(DAT_0076cd2c, FUN_004bc8c0, FUN_004bc8e0, DAT_0076cd48, 0x80, 0x80101, 0x80)
KIND_SIZE(DAT_0076cd28, FUN_004bc900, FUN_004bc920, DAT_0076cd24, 0x01, 0x1040101, 0x8c)
KIND_NAME(DAT_0076cd20, FUN_004bc940, FUN_004bc970, DAT_0076cd24, 0x02, 0x1040101, 0x84, 0x88)
KIND_SIZE(DAT_0076cd1c, FUN_004bc990, FUN_004bc9b0, DAT_0076cd24, 0x04, 0x2040101, 0x94)
KIND_SIZE(DAT_0076cd18, FUN_004bc9d0, FUN_004bc9f0, DAT_0076cd24, 0x08, 0x4040101, 0xac)
KIND_SIZE(DAT_0076cd14, FUN_004bca10, FUN_004bca30, DAT_0076cd24, 0x10, 0x1020201, 0x6c)
KIND_SIZE(DAT_0076cd10, FUN_004bca50, FUN_004bca70, DAT_0076cd24, 0x20, 0x10004, 0xe4)
KIND_NAME(DAT_0076cd0c, FUN_004bca90, FUN_004bcab0, DAT_0076cd24, 0x40, 0x10004, 0x44, 0x48)
KIND_NAME(DAT_0076cd08, FUN_004bcad0, FUN_004bcaf0, DAT_0076cd24, 0x80, 0x10004, 0x58, 0x5c)
KIND_NAME(DAT_0076cd04, FUN_004bcb10, FUN_004bcb30, DAT_0076cd00, 0x01, 0x10004, 0x6c, 0x70)
KIND_NAME(DAT_0076ccfc, FUN_004bcb50, FUN_004bcb80, DAT_0076cd00, 0x02, 0x10004, 0x80, 0x84)
KIND_NAME(DAT_0076ccf8, FUN_004bcba0, FUN_004bcbd0, DAT_0076cd00, 0x04, 0x10004, 0x94, 0x98)
KIND_NAME(DAT_0076ccf4, FUN_004bcbf0, FUN_004bcc20, DAT_0076cd00, 0x08, 0x10004, 0xa8, 0xac)
KIND_NAME(DAT_0076ccf0, FUN_004bcc40, FUN_004bcc70, DAT_0076cd00, 0x10, 0x10004, 0xbc, 0xc0)
KIND_NAME(DAT_0076ccec, FUN_004bcc90, FUN_004bccc0, DAT_0076cd00, 0x20, 0x10004, 0xd0, 0xd4)
KIND_SIZE(DAT_0076cce8, FUN_004bcce0, FUN_004bcd00, DAT_0076cd00, 0x40, 0x10201, 0x60)
