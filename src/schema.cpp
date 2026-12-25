// The schema's static objects (docs/FORMATS.md, "What the values are";
// src/params.h), made before WinMain by functions the C runtime calls first:
// each gives a struct's size, or where a name is and where its entry's id
// goes, to the two arrays below, and has the C runtime call the function
// that ends it, once by a bit of its own. check_schema (src/params.cpp) checks
// the loaded entries against them.
#include <windows.h>
#include <stdlib.h>
#include "params.h"
#include "resize.h"

// Those already ended, by bit
extern "C" BYTE
    g_schema_rules_gone_1, g_schema_rules_gone_2, g_schema_rules_gone_3, g_schema_rules_gone_4,
    g_schema_rules_gone_5, g_schema_rules_gone_6,
    g_schema_rules_gone_7, g_schema_rules_gone_8, g_schema_rules_gone_9, g_schema_rules_gone_10,
    g_schema_rules_gone_11, g_schema_rules_gone_12,
    g_schema_rules_gone_13;

// The objects: a vtable each
extern "C" ParameterRule
    g_size_rule_of_shield_generator_data, g_size_rule_of_sound_pack_data, g_size_rule_of_talk_pack_data,
    g_size_rule_of_player_talk_pack_data, g_size_rule_of_talk_pack_delays_data,
    g_size_rule_of_player_talk_pack_delays_data,
    g_size_rule_of_music_pack_data, g_size_rule_of_mesh_button_data,
    g_size_rule_of_player_interface_meshes_data, g_size_rule_of_special_mesh_data,
    g_size_rule_of_experience_level_data, g_size_rule_of_special_update_link_data,
    g_name_rule_of_special_update_link_data_0, g_size_rule_of_special_name_data, g_size_rule_of_kind_0,
    g_name_rule_of_kind_0_18, g_name_rule_of_kind_0_20, g_name_rule_of_kind_0_28,
    g_name_rule_of_kind_0_30, g_size_rule_of_kind_10101, g_name_rule_of_kind_10101_88,
    g_name_rule_of_kind_10101_90, g_name_rule_of_kind_10101_98, g_name_rule_of_kind_10101_a0,
    g_name_rule_of_kind_10101_a8, g_name_rule_of_kind_10101_b4, g_name_rule_of_kind_10101_bc,
    g_name_rule_of_kind_10101_c4, g_name_rule_of_kind_10101_cc, g_name_rule_of_kind_10101_d8,
    g_name_rule_of_kind_10101_fc, g_name_rule_of_kind_10101_10c, g_name_rule_of_kind_10101_114,
    g_name_rule_of_kind_10101_120, g_name_rule_of_kind_10101_12c, g_name_rule_of_kind_10101_13c,
    g_size_rule_of_kind_102, g_name_rule_of_kind_102_60, g_name_rule_of_kind_102_8c, g_size_rule_of_kind_402,
    g_size_rule_of_kind_20401, g_size_rule_of_kind_40401,
    g_name_rule_of_kind_40401_58, g_name_rule_of_kind_40401_64, g_name_rule_of_kind_40401_70,
    g_name_rule_of_kind_40401_7c, g_size_rule_of_kind_4c00101, g_name_rule_of_kind_4c00101_e8,
    g_size_rule_of_kind_201, g_name_rule_of_kind_201_58, g_size_rule_of_kind_202, g_size_rule_of_kind_2c00101,
    g_name_rule_of_kind_2c00101_c4, g_name_rule_of_kind_2c00101_cc,
    g_name_rule_of_kind_2c00101_13c, g_size_rule_of_kind_100401, g_size_rule_of_kind_2100401,
    g_size_rule_of_kind_1100401, g_size_rule_of_kind_101, g_name_rule_of_kind_101_58,
    g_name_rule_of_kind_101_60, g_size_rule_of_kind_401, g_size_rule_of_kind_2, g_size_rule_of_kind_10401,
    g_name_rule_of_kind_10401_60, g_name_rule_of_kind_10401_88,
    g_size_rule_of_kind_1, g_size_rule_of_kind_any, g_size_rule_of_kind_c00101, g_name_rule_of_kind_c00101_9c,
    g_name_rule_of_kind_c00101_a4, g_name_rule_of_kind_c00101_ac,
    g_name_rule_of_kind_c00101_b4, g_name_rule_of_kind_c00101_bc, g_size_rule_of_kind_8c00101,
    g_name_rule_of_kind_8c00101_c8, g_name_rule_of_kind_8c00101_e4, g_size_rule_of_kind_801,
    g_size_rule_of_kind_1020401, g_size_rule_of_kind_80401, g_size_rule_of_kind_1002, g_size_rule_of_kind_802,
    g_size_rule_of_kind_40101, g_size_rule_of_kind_20201,
    g_size_rule_of_kind_1c00101, g_size_rule_of_kind_80101, g_size_rule_of_kind_1040101,
    g_name_rule_of_kind_1040101_84, g_size_rule_of_kind_2040101, g_size_rule_of_kind_4040101,
    g_size_rule_of_kind_1020201, g_size_rule_of_kind_10004, g_name_rule_of_kind_10004_44,
    g_name_rule_of_kind_10004_58, g_name_rule_of_kind_10004_6c, g_name_rule_of_kind_10004_80,
    g_name_rule_of_kind_10004_94, g_name_rule_of_kind_10004_a8, g_name_rule_of_kind_10004_bc,
    g_name_rule_of_kind_10004_d0, g_size_rule_of_kind_10201;

static __forceinline void destruct_elements(void **, int) {}

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    set_vftable(array, table);
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
}

// The arrays, empty before the first object adds to one
#define ARRAY(array, type, made, ended, bit)                                    \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(g_schema_rules_gone_1 & bit)) {                                   \
            g_schema_rules_gone_1 |= bit;                                       \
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
            object.destruct();                                                  \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        object.call;                                                            \
        atexit(ended);                                                          \
    }
#define KIND_SIZE(object, made, ended, guard, bit, kind, size)                  \
    OBJECT(object, made, ended, guard, bit, construct_kind_size(kind, size))
#define TYPE_SIZE(object, made, ended, guard, bit, name, type, size)            \
    OBJECT(object, made, ended, guard, bit, construct_type_size(name, type, size))
#define KIND_NAME(object, made, ended, guard, bit, kind, name, id)              \
    OBJECT(object, made, ended, guard, bit, construct_kind_name(kind, name, id))
#define TYPE_NAME(object, made, ended, guard, bit, of, type, name, id)          \
    OBJECT(object, made, ended, guard, bit, construct_type_name(of, type, name, id))

ARRAY(g_size_rules, SizeRuleArray, make_size_rules, destruct_size_rules, 1)
ARRAY(g_name_rules, NameRuleArray, make_name_rules, destruct_name_rules, 2)

TYPE_SIZE(g_size_rule_of_shield_generator_data, make_size_rule_of_shield_generator_data,
          destruct_size_rule_of_shield_generator_data, g_schema_rules_gone_1, 0x04, "CShieldGeneratorData", 7,
          0x14)
TYPE_SIZE(g_size_rule_of_sound_pack_data, make_size_rule_of_sound_pack_data,
          destruct_size_rule_of_sound_pack_data, g_schema_rules_gone_1, 0x08, "CSoundPackData", 8, 0x20)
TYPE_SIZE(g_size_rule_of_talk_pack_data, make_size_rule_of_talk_pack_data,
          destruct_size_rule_of_talk_pack_data, g_schema_rules_gone_1, 0x10, "CTalkPackData", 8, 0x1c)
TYPE_SIZE(g_size_rule_of_player_talk_pack_data, make_size_rule_of_player_talk_pack_data,
          destruct_size_rule_of_player_talk_pack_data, g_schema_rules_gone_1, 0x20, "CPlayerTalkPackData", 8,
          0x5c)
TYPE_SIZE(g_size_rule_of_talk_pack_delays_data, make_size_rule_of_talk_pack_delays_data,
          destruct_size_rule_of_talk_pack_delays_data, g_schema_rules_gone_1, 0x40, "CTalkPackDelaysData", 10,
          0x1c)
TYPE_SIZE(g_size_rule_of_player_talk_pack_delays_data, make_size_rule_of_player_talk_pack_delays_data,
          destruct_size_rule_of_player_talk_pack_delays_data, g_schema_rules_gone_1, 0x80,
          "CPlayerTalkPackDelaysData", 10, 0x5c)
TYPE_SIZE(g_size_rule_of_music_pack_data, make_size_rule_of_music_pack_data,
          destruct_size_rule_of_music_pack_data, g_schema_rules_gone_2, 0x01, "CMusicPackData", 10, 0x4c)
TYPE_SIZE(g_size_rule_of_mesh_button_data, make_size_rule_of_mesh_button_data,
          destruct_size_rule_of_mesh_button_data, g_schema_rules_gone_2, 0x02, "CMeshButtonData", 10, 0x14)
TYPE_SIZE(g_size_rule_of_player_interface_meshes_data, make_size_rule_of_player_interface_meshes_data, destruct_size_rule_of_player_interface_meshes_data, g_schema_rules_gone_2, 0x04, "CPlayerInterfaceMeshesData", 10, 0x40)
TYPE_SIZE(g_size_rule_of_special_mesh_data, make_size_rule_of_special_mesh_data,
          destruct_size_rule_of_special_mesh_data, g_schema_rules_gone_2, 0x08, "CSpecialMeshData", 10, 0x8)
TYPE_SIZE(g_size_rule_of_experience_level_data, make_size_rule_of_experience_level_data,
          destruct_size_rule_of_experience_level_data, g_schema_rules_gone_2, 0x10, "CExperienceLevelData",
          10, 0x18)
TYPE_SIZE(g_size_rule_of_special_update_link_data, make_size_rule_of_special_update_link_data,
          destruct_size_rule_of_special_update_link_data, g_schema_rules_gone_2, 0x20,
          "CSpecialUpdateLinkData", 9, 0x8)
TYPE_NAME(g_name_rule_of_special_update_link_data_0, make_name_rule_of_special_update_link_data_0,
          destruct_name_rule_of_special_update_link_data_0, g_schema_rules_gone_2, 0x40,
          "CSpecialUpdateLinkData", 9, 0x0, 0x4)
TYPE_SIZE(g_size_rule_of_special_name_data, make_size_rule_of_special_name_data,
          destruct_size_rule_of_special_name_data, g_schema_rules_gone_2, 0x80, "CSpecialNameData", 10, 0x4)
KIND_SIZE(g_size_rule_of_kind_0, make_size_rule_of_kind_0, destruct_size_rule_of_kind_0,
          g_schema_rules_gone_3, 0x01, 0x0, 0x38)
KIND_NAME(g_name_rule_of_kind_0_18, make_name_rule_of_kind_0_18, destruct_name_rule_of_kind_0_18,
          g_schema_rules_gone_3, 0x02, 0x0, 0x18, 0x1c)
KIND_NAME(g_name_rule_of_kind_0_20, make_name_rule_of_kind_0_20, destruct_name_rule_of_kind_0_20,
          g_schema_rules_gone_3, 0x04, 0x0, 0x20, 0x24)
KIND_NAME(g_name_rule_of_kind_0_28, make_name_rule_of_kind_0_28, destruct_name_rule_of_kind_0_28,
          g_schema_rules_gone_3, 0x08, 0x0, 0x28, 0x2c)
KIND_NAME(g_name_rule_of_kind_0_30, make_name_rule_of_kind_0_30, destruct_name_rule_of_kind_0_30,
          g_schema_rules_gone_3, 0x10, 0x0, 0x30, 0x34)
KIND_SIZE(g_size_rule_of_kind_10101, make_size_rule_of_kind_10101, destruct_size_rule_of_kind_10101,
          g_schema_rules_gone_3, 0x20, 0x10101, 0x148)
KIND_NAME(g_name_rule_of_kind_10101_88, make_name_rule_of_kind_10101_88, destruct_name_rule_of_kind_10101_88,
          g_schema_rules_gone_3, 0x40, 0x10101, 0x88, 0x8c)
KIND_NAME(g_name_rule_of_kind_10101_90, make_name_rule_of_kind_10101_90, destruct_name_rule_of_kind_10101_90,
          g_schema_rules_gone_3, 0x80, 0x10101, 0x90, 0x94)
KIND_NAME(g_name_rule_of_kind_10101_98, make_name_rule_of_kind_10101_98, destruct_name_rule_of_kind_10101_98,
          g_schema_rules_gone_4, 0x01, 0x10101, 0x98, 0x9c)
KIND_NAME(g_name_rule_of_kind_10101_a0, make_name_rule_of_kind_10101_a0, destruct_name_rule_of_kind_10101_a0,
          g_schema_rules_gone_4, 0x02, 0x10101, 0xa0, 0xa4)
KIND_NAME(g_name_rule_of_kind_10101_a8, make_name_rule_of_kind_10101_a8, destruct_name_rule_of_kind_10101_a8,
          g_schema_rules_gone_4, 0x04, 0x10101, 0xa8, 0xac)
KIND_NAME(g_name_rule_of_kind_10101_b4, make_name_rule_of_kind_10101_b4, destruct_name_rule_of_kind_10101_b4,
          g_schema_rules_gone_4, 0x08, 0x10101, 0xb4, 0xb8)
KIND_NAME(g_name_rule_of_kind_10101_bc, make_name_rule_of_kind_10101_bc, destruct_name_rule_of_kind_10101_bc,
          g_schema_rules_gone_4, 0x10, 0x10101, 0xbc, 0xc0)
KIND_NAME(g_name_rule_of_kind_10101_c4, make_name_rule_of_kind_10101_c4, destruct_name_rule_of_kind_10101_c4,
          g_schema_rules_gone_4, 0x20, 0x10101, 0xc4, 0xc8)
KIND_NAME(g_name_rule_of_kind_10101_cc, make_name_rule_of_kind_10101_cc, destruct_name_rule_of_kind_10101_cc,
          g_schema_rules_gone_4, 0x40, 0x10101, 0xcc, 0xd0)
KIND_NAME(g_name_rule_of_kind_10101_d8, make_name_rule_of_kind_10101_d8, destruct_name_rule_of_kind_10101_d8,
          g_schema_rules_gone_4, 0x80, 0x10101, 0xd8, 0xdc)
KIND_NAME(g_name_rule_of_kind_10101_fc, make_name_rule_of_kind_10101_fc, destruct_name_rule_of_kind_10101_fc,
          g_schema_rules_gone_5, 0x01, 0x10101, 0xfc, 0x100)
KIND_NAME(g_name_rule_of_kind_10101_10c, make_name_rule_of_kind_10101_10c,
          destruct_name_rule_of_kind_10101_10c, g_schema_rules_gone_5, 0x02, 0x10101, 0x10c, 0x110)
KIND_NAME(g_name_rule_of_kind_10101_114, make_name_rule_of_kind_10101_114,
          destruct_name_rule_of_kind_10101_114, g_schema_rules_gone_5, 0x04, 0x10101, 0x114, 0x118)
KIND_NAME(g_name_rule_of_kind_10101_120, make_name_rule_of_kind_10101_120,
          destruct_name_rule_of_kind_10101_120, g_schema_rules_gone_5, 0x08, 0x10101, 0x120, 0x124)
KIND_NAME(g_name_rule_of_kind_10101_12c, make_name_rule_of_kind_10101_12c,
          destruct_name_rule_of_kind_10101_12c, g_schema_rules_gone_5, 0x10, 0x10101, 0x12c, 0x130)
KIND_NAME(g_name_rule_of_kind_10101_13c, make_name_rule_of_kind_10101_13c,
          destruct_name_rule_of_kind_10101_13c, g_schema_rules_gone_5, 0x20, 0x10101, 0x13c, 0x140)
KIND_SIZE(g_size_rule_of_kind_102, make_size_rule_of_kind_102, destruct_size_rule_of_kind_102,
          g_schema_rules_gone_5, 0x40, 0x102, 0x94)
KIND_NAME(g_name_rule_of_kind_102_60, make_name_rule_of_kind_102_60, destruct_name_rule_of_kind_102_60,
          g_schema_rules_gone_5, 0x80, 0x102, 0x60, 0x64)
KIND_NAME(g_name_rule_of_kind_102_8c, make_name_rule_of_kind_102_8c, destruct_name_rule_of_kind_102_8c,
          g_schema_rules_gone_6, 0x01, 0x102, 0x8c, 0x90)
KIND_SIZE(g_size_rule_of_kind_402, make_size_rule_of_kind_402, destruct_size_rule_of_kind_402,
          g_schema_rules_gone_6, 0x02, 0x402, 0x5c)
KIND_SIZE(g_size_rule_of_kind_20401, make_size_rule_of_kind_20401, destruct_size_rule_of_kind_20401,
          g_schema_rules_gone_6, 0x04, 0x20401, 0x5c)
KIND_SIZE(g_size_rule_of_kind_40401, make_size_rule_of_kind_40401, destruct_size_rule_of_kind_40401,
          g_schema_rules_gone_6, 0x08, 0x40401, 0x98)
KIND_NAME(g_name_rule_of_kind_40401_58, make_name_rule_of_kind_40401_58, destruct_name_rule_of_kind_40401_58,
          g_schema_rules_gone_6, 0x10, 0x40401, 0x58, 0x5c)
KIND_NAME(g_name_rule_of_kind_40401_64, make_name_rule_of_kind_40401_64, destruct_name_rule_of_kind_40401_64,
          g_schema_rules_gone_6, 0x20, 0x40401, 0x64, 0x68)
KIND_NAME(g_name_rule_of_kind_40401_70, make_name_rule_of_kind_40401_70, destruct_name_rule_of_kind_40401_70,
          g_schema_rules_gone_6, 0x40, 0x40401, 0x70, 0x74)
KIND_NAME(g_name_rule_of_kind_40401_7c, make_name_rule_of_kind_40401_7c, destruct_name_rule_of_kind_40401_7c,
          g_schema_rules_gone_6, 0x80, 0x40401, 0x7c, 0x80)
KIND_SIZE(g_size_rule_of_kind_4c00101, make_size_rule_of_kind_4c00101, destruct_size_rule_of_kind_4c00101,
          g_schema_rules_gone_7, 0x01, 0x4c00101, 0xf0)
KIND_NAME(g_name_rule_of_kind_4c00101_e8, make_name_rule_of_kind_4c00101_e8,
          destruct_name_rule_of_kind_4c00101_e8, g_schema_rules_gone_7, 0x02, 0x4c00101, 0xe8, 0xec)
KIND_SIZE(g_size_rule_of_kind_201, make_size_rule_of_kind_201, destruct_size_rule_of_kind_201,
          g_schema_rules_gone_7, 0x04, 0x201, 0x60)
KIND_NAME(g_name_rule_of_kind_201_58, make_name_rule_of_kind_201_58, destruct_name_rule_of_kind_201_58,
          g_schema_rules_gone_7, 0x08, 0x201, 0x58, 0x5c)
KIND_SIZE(g_size_rule_of_kind_202, make_size_rule_of_kind_202, destruct_size_rule_of_kind_202,
          g_schema_rules_gone_7, 0x10, 0x202, 0xc0)
KIND_SIZE(g_size_rule_of_kind_2c00101, make_size_rule_of_kind_2c00101, destruct_size_rule_of_kind_2c00101,
          g_schema_rules_gone_7, 0x20, 0x2c00101, 0x144)
KIND_NAME(g_name_rule_of_kind_2c00101_c4, make_name_rule_of_kind_2c00101_c4,
          destruct_name_rule_of_kind_2c00101_c4, g_schema_rules_gone_7, 0x40, 0x2c00101, 0xc4, 0xc8)
KIND_NAME(g_name_rule_of_kind_2c00101_cc, make_name_rule_of_kind_2c00101_cc,
          destruct_name_rule_of_kind_2c00101_cc, g_schema_rules_gone_7, 0x80, 0x2c00101, 0xcc, 0xd0)
KIND_NAME(g_name_rule_of_kind_2c00101_13c, make_name_rule_of_kind_2c00101_13c,
          destruct_name_rule_of_kind_2c00101_13c, g_schema_rules_gone_8, 0x01, 0x2c00101, 0x13c, 0x140)
KIND_SIZE(g_size_rule_of_kind_100401, make_size_rule_of_kind_100401, destruct_size_rule_of_kind_100401,
          g_schema_rules_gone_8, 0x02, 0x100401, 0x54)
KIND_SIZE(g_size_rule_of_kind_2100401, make_size_rule_of_kind_2100401, destruct_size_rule_of_kind_2100401,
          g_schema_rules_gone_8, 0x04, 0x2100401, 0x54)
KIND_SIZE(g_size_rule_of_kind_1100401, make_size_rule_of_kind_1100401, destruct_size_rule_of_kind_1100401,
          g_schema_rules_gone_8, 0x08, 0x1100401, 0x54)
KIND_SIZE(g_size_rule_of_kind_101, make_size_rule_of_kind_101, destruct_size_rule_of_kind_101,
          g_schema_rules_gone_8, 0x10, 0x101, 0x7c)
KIND_NAME(g_name_rule_of_kind_101_58, make_name_rule_of_kind_101_58, destruct_name_rule_of_kind_101_58,
          g_schema_rules_gone_8, 0x20, 0x101, 0x58, 0x5c)
KIND_NAME(g_name_rule_of_kind_101_60, make_name_rule_of_kind_101_60, destruct_name_rule_of_kind_101_60,
          g_schema_rules_gone_8, 0x40, 0x101, 0x60, 0x64)
KIND_SIZE(g_size_rule_of_kind_401, make_size_rule_of_kind_401, destruct_size_rule_of_kind_401,
          g_schema_rules_gone_8, 0x80, 0x401, 0x54)
KIND_SIZE(g_size_rule_of_kind_2, make_size_rule_of_kind_2, destruct_size_rule_of_kind_2,
          g_schema_rules_gone_9, 0x01, 0x2, 0x4c)
KIND_SIZE(g_size_rule_of_kind_10401, make_size_rule_of_kind_10401, destruct_size_rule_of_kind_10401,
          g_schema_rules_gone_9, 0x02, 0x10401, 0x90)
KIND_NAME(g_name_rule_of_kind_10401_60, make_name_rule_of_kind_10401_60, destruct_name_rule_of_kind_10401_60,
          g_schema_rules_gone_9, 0x04, 0x10401, 0x60, 0x64)
KIND_NAME(g_name_rule_of_kind_10401_88, make_name_rule_of_kind_10401_88, destruct_name_rule_of_kind_10401_88,
          g_schema_rules_gone_9, 0x08, 0x10401, 0x88, 0x8c)
KIND_SIZE(g_size_rule_of_kind_1, make_size_rule_of_kind_1, destruct_size_rule_of_kind_1,
          g_schema_rules_gone_9, 0x10, 0x1, 0x54)
KIND_SIZE(g_size_rule_of_kind_any, make_size_rule_of_kind_any, destruct_size_rule_of_kind_any,
          g_schema_rules_gone_9, 0x20, 0x80000000, 0x38)
KIND_SIZE(g_size_rule_of_kind_c00101, make_size_rule_of_kind_c00101, destruct_size_rule_of_kind_c00101,
          g_schema_rules_gone_9, 0x40, 0xc00101, 0xc4)
KIND_NAME(g_name_rule_of_kind_c00101_9c, make_name_rule_of_kind_c00101_9c,
          destruct_name_rule_of_kind_c00101_9c, g_schema_rules_gone_9, 0x80, 0xc00101, 0x9c, 0xa0)
KIND_NAME(g_name_rule_of_kind_c00101_a4, make_name_rule_of_kind_c00101_a4,
          destruct_name_rule_of_kind_c00101_a4, g_schema_rules_gone_10, 0x01, 0xc00101, 0xa4, 0xa8)
KIND_NAME(g_name_rule_of_kind_c00101_ac, make_name_rule_of_kind_c00101_ac,
          destruct_name_rule_of_kind_c00101_ac, g_schema_rules_gone_10, 0x02, 0xc00101, 0xac, 0xb0)
KIND_NAME(g_name_rule_of_kind_c00101_b4, make_name_rule_of_kind_c00101_b4,
          destruct_name_rule_of_kind_c00101_b4, g_schema_rules_gone_10, 0x04, 0xc00101, 0xb4, 0xb8)
KIND_NAME(g_name_rule_of_kind_c00101_bc, make_name_rule_of_kind_c00101_bc,
          destruct_name_rule_of_kind_c00101_bc, g_schema_rules_gone_10, 0x08, 0xc00101, 0xbc, 0xc0)
KIND_SIZE(g_size_rule_of_kind_8c00101, make_size_rule_of_kind_8c00101, destruct_size_rule_of_kind_8c00101,
          g_schema_rules_gone_10, 0x10, 0x8c00101, 0xec)
KIND_NAME(g_name_rule_of_kind_8c00101_c8, make_name_rule_of_kind_8c00101_c8,
          destruct_name_rule_of_kind_8c00101_c8, g_schema_rules_gone_10, 0x20, 0x8c00101, 0xc8, 0xcc)
KIND_NAME(g_name_rule_of_kind_8c00101_e4, make_name_rule_of_kind_8c00101_e4,
          destruct_name_rule_of_kind_8c00101_e4, g_schema_rules_gone_10, 0x40, 0x8c00101, 0xe4, 0xe8)
KIND_SIZE(g_size_rule_of_kind_801, make_size_rule_of_kind_801, destruct_size_rule_of_kind_801,
          g_schema_rules_gone_10, 0x80, 0x801, 0x60)
KIND_SIZE(g_size_rule_of_kind_1020401, make_size_rule_of_kind_1020401, destruct_size_rule_of_kind_1020401,
          g_schema_rules_gone_11, 0x01, 0x1020401, 0x5c)
KIND_SIZE(g_size_rule_of_kind_80401, make_size_rule_of_kind_80401, destruct_size_rule_of_kind_80401,
          g_schema_rules_gone_11, 0x02, 0x80401, 0x84)
KIND_SIZE(g_size_rule_of_kind_1002, make_size_rule_of_kind_1002, destruct_size_rule_of_kind_1002,
          g_schema_rules_gone_11, 0x04, 0x1002, 0x4c)
KIND_SIZE(g_size_rule_of_kind_802, make_size_rule_of_kind_802, destruct_size_rule_of_kind_802,
          g_schema_rules_gone_11, 0x08, 0x802, 0x64)
KIND_SIZE(g_size_rule_of_kind_40101, make_size_rule_of_kind_40101, destruct_size_rule_of_kind_40101,
          g_schema_rules_gone_11, 0x10, 0x40101, 0x84)
KIND_SIZE(g_size_rule_of_kind_20201, make_size_rule_of_kind_20201, destruct_size_rule_of_kind_20201,
          g_schema_rules_gone_11, 0x20, 0x20201, 0x60)
KIND_SIZE(g_size_rule_of_kind_1c00101, make_size_rule_of_kind_1c00101, destruct_size_rule_of_kind_1c00101,
          g_schema_rules_gone_11, 0x40, 0x1c00101, 0xd8)
KIND_SIZE(g_size_rule_of_kind_80101, make_size_rule_of_kind_80101, destruct_size_rule_of_kind_80101,
          g_schema_rules_gone_11, 0x80, 0x80101, 0x80)
KIND_SIZE(g_size_rule_of_kind_1040101, make_size_rule_of_kind_1040101, destruct_size_rule_of_kind_1040101,
          g_schema_rules_gone_12, 0x01, 0x1040101, 0x8c)
KIND_NAME(g_name_rule_of_kind_1040101_84, make_name_rule_of_kind_1040101_84,
          destruct_name_rule_of_kind_1040101_84, g_schema_rules_gone_12, 0x02, 0x1040101, 0x84, 0x88)
KIND_SIZE(g_size_rule_of_kind_2040101, make_size_rule_of_kind_2040101, destruct_size_rule_of_kind_2040101,
          g_schema_rules_gone_12, 0x04, 0x2040101, 0x94)
KIND_SIZE(g_size_rule_of_kind_4040101, make_size_rule_of_kind_4040101, destruct_size_rule_of_kind_4040101,
          g_schema_rules_gone_12, 0x08, 0x4040101, 0xac)
KIND_SIZE(g_size_rule_of_kind_1020201, make_size_rule_of_kind_1020201, destruct_size_rule_of_kind_1020201,
          g_schema_rules_gone_12, 0x10, 0x1020201, 0x6c)
KIND_SIZE(g_size_rule_of_kind_10004, make_size_rule_of_kind_10004, destruct_size_rule_of_kind_10004,
          g_schema_rules_gone_12, 0x20, 0x10004, 0xe4)
KIND_NAME(g_name_rule_of_kind_10004_44, make_name_rule_of_kind_10004_44, destruct_name_rule_of_kind_10004_44,
          g_schema_rules_gone_12, 0x40, 0x10004, 0x44, 0x48)
KIND_NAME(g_name_rule_of_kind_10004_58, make_name_rule_of_kind_10004_58, destruct_name_rule_of_kind_10004_58,
          g_schema_rules_gone_12, 0x80, 0x10004, 0x58, 0x5c)
KIND_NAME(g_name_rule_of_kind_10004_6c, make_name_rule_of_kind_10004_6c, destruct_name_rule_of_kind_10004_6c,
          g_schema_rules_gone_13, 0x01, 0x10004, 0x6c, 0x70)
KIND_NAME(g_name_rule_of_kind_10004_80, make_name_rule_of_kind_10004_80, destruct_name_rule_of_kind_10004_80,
          g_schema_rules_gone_13, 0x02, 0x10004, 0x80, 0x84)
KIND_NAME(g_name_rule_of_kind_10004_94, make_name_rule_of_kind_10004_94, destruct_name_rule_of_kind_10004_94,
          g_schema_rules_gone_13, 0x04, 0x10004, 0x94, 0x98)
KIND_NAME(g_name_rule_of_kind_10004_a8, make_name_rule_of_kind_10004_a8, destruct_name_rule_of_kind_10004_a8,
          g_schema_rules_gone_13, 0x08, 0x10004, 0xa8, 0xac)
KIND_NAME(g_name_rule_of_kind_10004_bc, make_name_rule_of_kind_10004_bc, destruct_name_rule_of_kind_10004_bc,
          g_schema_rules_gone_13, 0x10, 0x10004, 0xbc, 0xc0)
KIND_NAME(g_name_rule_of_kind_10004_d0, make_name_rule_of_kind_10004_d0, destruct_name_rule_of_kind_10004_d0,
          g_schema_rules_gone_13, 0x20, 0x10004, 0xd0, 0xd4)
KIND_SIZE(g_size_rule_of_kind_10201, make_size_rule_of_kind_10201, destruct_size_rule_of_kind_10201,
          g_schema_rules_gone_13, 0x40, 0x10201, 0x60)
