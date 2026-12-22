// The pages of items (src/pages.h, Class_00733da8): their items' texts, tips,
// meshes and bars filled again, and their arrows and room (0x4e5790 to
// 0x4ed490; Lost Souls' 0x4e4fa0 to 0x4ecc50)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "widgets.h"
#include "window.h"

extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" int DAT_0078143c;            // the console's: the pictures looked at as these say
extern "C" float DAT_00746554;
extern "C" float DAT_00746558;
extern "C" float DAT_0074655c;
extern "C" float DAT_00746560;
extern "C" float DAT_00781440;
extern "C" float DAT_00a3d2e0;          // the interface's scale
extern "C" int __stdcall FUN_004e16a0(LSType_00715ff0 *text, int width, Class_0073c898 *look,
                                      int most, int a);
extern "C" const char DAT_00759e7c[];   // an empty text
extern "C" const WCHAR LSDAT_0077ae2c[];    // and one of UTF-16

// Whether its tips are on: it's the page shown, and the statistics aren't
// open, or don't matter to it
#define TIPS_ON (tabs()->current() && tabs()->current() == this && (!DAT_00781454 || FUN_0071f1df_s57()))

#define A_LINE(texts, item, has, in_tip, line_of)                              \
    if (has() && in_tip() && texts.field_4[item].field_0->field_8) {           \
        if (tip.field_0->field_8)                                              \
            tip.append((WCHAR)'\n');                                          \
        line_of(&texts.field_4[item], &line);                                  \
        tip.append(line.field_0->field_c);                                     \
    }

// An item's tip's text: its name, broken into lines, and the lines its page
// has for its second and third texts
#define TIP_TEXT(item)                                                         \
    tip.assign(LSDAT_0077ae2c);                                                \
    if (FUN_0071f1df()) {                                                      \
        line.ref(&field_c0.field_4[item]);                                     \
        FUN_004e16a0(&line, field_240 * 2, DAT_00a3d2ec[19], -1, 0);           \
        tip.append(line.field_0->field_c);                                     \
    }                                                                          \
    A_LINE(field_e8, item, FUN_0071f1df_s42, FUN_0071f1df_s43, FUN_0071f1df_s44)    \
    A_LINE(field_fc, item, FUN_0071f1df_s45, FUN_0071f1df_s46, FUN_0071f1df_s47)

static __forceinline Class_0073c668 *new_tip(const WCHAR *text, Class_0073bd58 *button, int on)
{
    Class_0073c668 *tip = new_tip();
    tip->FUN_0063a7c0(text, button, 0, 0, 0);
    if (!on)
        tip->FUN_0063ac10(0);
    return tip;
}

// --- its arrows and its room ------------------------------------------------

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

// Its arrows made at the end of its room, as big as a whole number of the
// pieces of their looks; then how many items there's room for, and how big
int Class_00733da8::FUN_004e5790(const RECT *rect)
{
    RECT place = { 0, 0, 0, 0 };
    if (rect->right - rect->left > rect->bottom - rect->top)
        field_94 = 1;
    else
        field_94 = 0;
    int width, height;
    if (field_94) {
        Class_0073c898 *look = DAT_00a3d2ec[42];
        width = look->field_8;
        int edges = look->field_c;
        if (edges < 0)
            edges = -edges;
        const RECT &piece = look->held_piece(0, 0);
        int step = piece.bottom - piece.top;
        height = ((rect->bottom - rect->top) / 2 - edges) / step * step + edges;
    } else {
        Class_0073c898 *look = DAT_00a3d2ec[44];
        height = look->field_c;
        int edges = look->field_8;
        if (edges < 0)
            edges = -edges;
        const RECT &piece = look->held_piece(0, 0);
        int step = piece.right - piece.left;
        width = ((rect->right - rect->left) / 2 - edges) / step * step + edges;
    }
    Class_0073c898 *look;
    if (field_94) {
        look = DAT_00a3d2ec[42];
        place.right = rect->right;
        place.left = place.right - width;
        place.top = (rect->bottom - rect->top) / 2 + rect->top;
        place.bottom = place.top + height;
    } else {
        look = DAT_00a3d2ec[44];
        place.left = (rect->right - rect->left) / 2 + rect->left;
        place.right = place.left + width;
        place.bottom = rect->bottom;
        place.top = place.bottom - height;
    }
    field_a0 = new_button();
    field_a0->FUN_0062c660(DAT_00759e7c, 0x90000000, &place, this, 0x6010, look);
    if (field_94) {
        look = DAT_00a3d2ec[41];
        place.right = rect->right;
        place.left = place.right - width;
        place.bottom = (rect->bottom - rect->top) / 2 + rect->top;
        place.top = place.bottom - height;
    } else {
        look = DAT_00a3d2ec[43];
        place.right = (rect->right - rect->left) / 2 + rect->left;
        place.left = place.right - width;
        place.bottom = rect->bottom;
        place.top = place.bottom - height;
    }
    field_a4 = new_button();
    field_a4->FUN_0062c660(DAT_00759e7c, 0x90000000, &place, this, 0x6011, look);
    field_a8.left = rect->left;
    if (field_94) {
        field_a8.right = rect->right - width;
        field_a8.top = rect->top;
        field_a8.bottom = rect->bottom;
    } else {
        field_a8.right = rect->right;
        field_a8.top = rect->top;
        field_a8.bottom = rect->bottom - height;
    }
    if (field_94) {
        field_a8.left += (int)(DAT_00a3d2e0 * 4.0f) / 2;
        field_a8.right += (int)(DAT_00a3d2e0 * -4.0f);
    } else {
        field_a8.top += (int)(DAT_00a3d2e0 * 4.0f) / 2;
        field_a8.bottom += (int)(DAT_00a3d2e0 * -4.0f);
    }
    FUN_00547ac0(&field_a8);
    field_b8 = field_a8.left - rect->left;
    field_bc = field_a8.top - rect->top;
    if (field_94) {
        int each = field_a8.bottom - (int)(DAT_00a3d2e0 * -4.0f) - field_a8.top;
        field_228 = (field_a8.right - (int)(DAT_00a3d2e0 * 4.0f) - field_a8.left) / each;
        if (!field_228)
            field_228 = 1;
        field_22c = ((1 - field_228) * (int)(DAT_00a3d2e0 * 4.0f) + field_a8.right - field_a8.left)
            / field_228;
        field_230 = field_a8.bottom - field_a8.top;
        if (field_22c > field_230 * 5 / 4)
            field_22c = field_230 * 5 / 4;
    } else {
        int gap = (int)(DAT_00a3d2e0 * -4.0f);
        field_228 = (field_a8.bottom - field_a8.top + gap) / (field_a8.right - gap - field_a8.left);
        if (!field_228)
            field_228 = 1;
        field_22c = field_a8.right - field_a8.left;
        field_230 = ((1 - field_228) * (int)(DAT_00a3d2e0 * 4.0f) - field_a8.top + field_a8.bottom)
            / field_228;
        if (field_230 > field_22c * 5 / 4)
            field_230 = field_22c * 5 / 4;
    }
    field_240 = field_22c;
    field_234 = 0;
    field_238 = 0;
    return 1;
}

// --- its items --------------------------------------------------------------

// One item's button: pressed or not, its meshes, made the first time it's
// shown, and how they're looked at
#define SHOW_MESHES(i)                                                         \
    if (FUN_0071f1df_s49())                                                    \
        field_194.field_4[i]->FUN_0062d470(field_110.field_4[field_238 + i]);  \
    if (!field_180.field_4[field_238 + i]) {                                   \
        field_16c.field_4[field_238 + i] =                                     \
            FUN_0071f1df_s55(field_238 + i, &field_158.field_4[(field_238 + i) * 9]);   \
        field_180.field_4[field_238 + i] = 1;                                  \
    }                                                                          \
    if (DAT_0078143c)                                                          \
        field_194.field_4[i]->FUN_0062ec80(                                    \
            &field_158.field_4[(field_238 + i) * 9], FUN_0071f1df_s56(field_238 + i),   \
            DAT_0074655c, DAT_00746554, DAT_00746558, DAT_00781440, DAT_00746560);      \
    else {                                                                     \
        const Type_004e4970 *look = field_16c.field_4[field_238 + i];          \
        if (look)                                                              \
            field_194.field_4[i]->FUN_0062ec80(                                \
                &field_158.field_4[(field_238 + i) * 9], FUN_0071f1df_s56(field_238 + i),       \
                look->field_0[2], look->field_0[0], look->field_0[1], look->field_0[3],         \
                look->field_0[4]);                                             \
        else                                                                   \
            field_194.field_4[i]->FUN_0062ec80(                                \
                &field_158.field_4[(field_238 + i) * 9], FUN_0071f1df_s56(field_238 + i),       \
                2.0f, 0.0f, 0.0f, 0.0f, 1.0f);                                 \
    }

// Its second and third texts, where they aren't in its tip, and its bars:
// hidden below 0
#define SHOW_TEXTS_AND_BARS(i)                                                 \
    if (FUN_0071f1df_s42() && !(DAT_00781450 && FUN_0071f1df_s43()))           \
        field_1bc.field_4[i]->FUN_0062b8c0(&field_e8.field_4[field_238 + i]);  \
    if (FUN_0071f1df_s45() && !(DAT_00781450 && FUN_0071f1df_s46()))           \
        field_1d0.field_4[i]->FUN_0062b8c0(&field_fc.field_4[field_238 + i]);  \
    if (FUN_0071f1df_s58() && i < field_1f8.field_8) {                         \
        if (field_124.field_4[field_238 + i] < 0)                              \
            field_1f8.field_4[i]->FUN_0062b3e0(0);                             \
        else {                                                                 \
            field_1f8.field_4[i]->FUN_0062b3e0(5);                             \
            field_1f8.field_4[i]->FUN_00630d40(field_124.field_4[field_238 + i]);       \
        }                                                                      \
    }                                                                          \
    if (FUN_0071f1df_s59() && i < field_20c.field_8) {                         \
        if (field_138.field_4[field_238 + i] < 0)                              \
            field_20c.field_4[i]->FUN_0062b3e0(0);                             \
        else {                                                                 \
            field_20c.field_4[i]->FUN_0062b3e0(5);                             \
            field_20c.field_4[i]->FUN_00630d40(field_138.field_4[field_238 + i]);       \
        }                                                                      \
    }

STATIC_TEXT(DAT_00781130, FUN_004e77d0)
STATIC_TEXT(DAT_0078112c, FUN_004e77a0)
STATIC_TEXT(DAT_00781128, FUN_004e7770)
STATIC_TEXT(DAT_00781124, FUN_004e7740)
STATIC_TEXT(DAT_00781120, FUN_004e7710)
extern "C" BYTE DAT_00781134;

// Its items shown from the first again
void Class_00733da8::FUN_004e6bb0()
{
    int on = 0;
    if (DAT_00781450) {
        on = TIPS_ON;
        CLOSE_TIPS_CALLED(field_1e4)
    }
    for (int i = 0; i < field_228; i++) {
        SHOW_MESHES(i)
        if (DAT_00781450) {
            START_STATIC(DAT_00781130, DAT_00781134, 1, FUN_004e77d0)
            START_STATIC(DAT_0078112c, DAT_00781134, 2, FUN_004e77a0)
            LSType_00715ff0 &tip = DAT_00781130;
            LSType_00715ff0 &line = DAT_0078112c;
            TIP_TEXT(field_238 + i)
            field_1e4.add_window(new_tip(tip.field_0->field_c, field_194.field_4[i], on));
        }
        if (FUN_0071f1df_s65() && field_238 + i < field_d4.field_8
            && field_d4.field_4[field_238 + i].field_0->field_8) {
            START_STATIC(DAT_00781128, DAT_00781134, 4, FUN_004e7770)
            DAT_00781128.ref(&field_d4.field_4[field_238 + i]);
            FUN_004e16a0(&DAT_00781128, field_240, DAT_00a3d2ec[52], -1, 1);
            field_1a8.field_4[i]->FUN_0062b8c0(&DAT_00781128);
        } else if (!DAT_00781450 || !FUN_0071f1df()) {
            START_STATIC(DAT_00781124, DAT_00781134, 8, FUN_004e7740)
            DAT_00781124.ref(&field_c0.field_4[field_238 + i]);
            FUN_004e16a0(&DAT_00781124, field_240, DAT_00a3d2ec[52], -1, 0);
            field_1a8.field_4[i]->FUN_0062b8c0(&DAT_00781124);
        } else if (FUN_0071f1df_s65() && i < field_1a8.field_8 && field_1a8.field_4[i]) {
            START_STATIC(DAT_00781120, DAT_00781134, 0x10, FUN_004e7710)
            field_1a8.field_4[i]->FUN_0062b830(&DAT_00781120);
            if (DAT_00781120.field_0->field_8) {
                LSType_00715ff0 empty;
                empty.init();
                field_1a8.field_4[i]->FUN_0062b8c0(&empty);
                empty.release();
            }
        }
        SHOW_TEXTS_AND_BARS(i)
    }
    if (FUN_0071f1df_s48() && field_14c != -1)
        FUN_004eccd0(field_14c, field_150, field_154);
}

STATIC_TEXT(DAT_00781118, FUN_004e8530)
STATIC_TEXT(DAT_00781114, FUN_004e8500)
STATIC_TEXT(DAT_00781110, FUN_004e84d0)
STATIC_TEXT(DAT_0078110c, FUN_004e84a0)
extern "C" BYTE DAT_0078111c;

// Its items filled again: shown from where it was, as far as there are items
void Class_00733da8::FUN_004e7800()
{
    if (field_234 - field_23c < field_228) {
        field_23c = field_234 - field_228;
        if (field_23c < 0)
            field_23c = 0;
    }
    if (field_23c != field_238) {
        field_238 = field_23c;
        int on = 0;
        if (DAT_00781450) {
            on = TIPS_ON;
            CLOSE_TIPS_CALLED(field_1e4)
        }
        int count = field_228;
        if (field_238 + count >= field_234)
            count = field_234 - field_238;
        for (int i = 0; i < count; i++) {
            SHOW_MESHES(i)
            if (DAT_00781450) {
                START_STATIC(DAT_00781118, DAT_0078111c, 1, FUN_004e8530)
                START_STATIC(DAT_00781114, DAT_0078111c, 2, FUN_004e8500)
                LSType_00715ff0 &tip = DAT_00781118;
                LSType_00715ff0 &line = DAT_00781114;
                TIP_TEXT(field_238 + i)
                field_1e4.add_window(new_tip(tip.field_0->field_c, field_194.field_4[i], on));
            }
            if (FUN_0071f1df_s65() && field_238 + i < field_d4.field_8
                && field_d4.field_4[field_238 + i].field_0->field_8) {
                START_STATIC(DAT_00781110, DAT_0078111c, 4, FUN_004e84d0)
                DAT_00781110.ref(&field_d4.field_4[field_238 + i]);
                FUN_004e16a0(&DAT_00781110, field_240, DAT_00a3d2ec[52], -1, 1);
                field_1a8.field_4[i]->FUN_0062b8c0(&DAT_00781110);
            } else if (!DAT_00781450 || !FUN_0071f1df()) {
                LSType_00715ff0 name;
                name.init();
                name.ref(&field_c0.field_4[field_238 + i]);
                FUN_004e16a0(&name, field_240, DAT_00a3d2ec[52], -1, 0);
                field_1a8.field_4[i]->FUN_0062b8c0(&name);
                name.release();
            } else if (FUN_0071f1df_s65() && i < field_1a8.field_8 && field_1a8.field_4[i]) {
                START_STATIC(DAT_0078110c, DAT_0078111c, 8, FUN_004e84a0)
                field_1a8.field_4[i]->FUN_0062b830(&DAT_0078110c);
                if (DAT_0078110c.field_0->field_8) {
                    LSType_00715ff0 empty;
                    empty.init();
                    field_1a8.field_4[i]->FUN_0062b8c0(&empty);
                    empty.release();
                }
            }
            SHOW_TEXTS_AND_BARS(i)
        }
        if (FUN_0071f1df_s48() && field_14c != -1)
            FUN_004eccd0(field_14c, field_150, field_154);
    }
    enable_arrows();
}

STATIC_TEXT(DAT_007810dc, FUN_004ec250)
STATIC_TEXT(DAT_007810d8, FUN_004ec220)
STATIC_TEXT(DAT_007810d4, FUN_004ec1f0)
STATIC_TEXT(DAT_007810d0, FUN_004ec1c0)
STATIC_TEXT(DAT_007810cc, FUN_004ec190)
extern "C" BYTE DAT_007810e0;

// An item's name changed: under its button, or in its tip
void Class_00733da8::FUN_004eb8f0(int index, LSType_00715ff0 *text)
{
    if (index >= field_c0.field_8)
        return;
    int on = DAT_00781450 && TIPS_ON;
    field_c0.field_4[index].ref(text);
    if (index < field_238 || index >= field_228 + field_238
        || index - field_238 >= field_194.field_8)
        return;
    if (FUN_0071f1df_s42() && index >= field_e8.field_8)
        return;
    if (FUN_0071f1df_s45() && index >= field_fc.field_8)
        return;
    Class_0073bd58 *button = field_194.field_4[index - field_238];
    if (DAT_00781450) {
        if (index - field_238 < field_1e4.field_8 && field_1e4.field_4[index - field_238]
            && field_1e4.field_4[index - field_238]->FUN_00546c50_s3()) {
            field_1e4.field_4[index - field_238]->FUN_0063aa60();
            if (field_1e4.field_4[index - field_238])
                field_1e4.field_4[index - field_238]->FUN_00462c20();
            field_1e4.field_4[index - field_238] = 0;
        }
        START_STATIC(DAT_007810dc, DAT_007810e0, 1, FUN_004ec250)
        START_STATIC(DAT_007810d8, DAT_007810e0, 2, FUN_004ec220)
        LSType_00715ff0 &tip = DAT_007810dc;
        LSType_00715ff0 &line = DAT_007810d8;
        tip.assign(LSDAT_0077ae2c);
        if (FUN_0071f1df()) {
            line.ref(text);
            FUN_004e16a0(&line, field_240 * 2, DAT_00a3d2ec[19], -1, 0);
            tip.append(line.field_0->field_c);
        }
        A_LINE(field_e8, index, FUN_0071f1df_s42, FUN_0071f1df_s43, FUN_0071f1df_s44)
        A_LINE(field_fc, index, FUN_0071f1df_s45, FUN_0071f1df_s46, FUN_0071f1df_s47)
        Class_0073c668 *made = new_tip(tip.field_0->field_c, button, on);
        assign_window(field_1e4.field_4[index - field_238], made);
    }
    if (FUN_0071f1df_s65() && index < field_d4.field_8
        && field_d4.field_4[index].field_0->field_8) {
        START_STATIC(DAT_007810d4, DAT_007810e0, 4, FUN_004ec1f0)
        DAT_007810d4.ref(&field_d4.field_4[index]);
        FUN_004e16a0(&DAT_007810d4, field_240, DAT_00a3d2ec[52], -1, 1);
        if (index - field_238 < field_1a8.field_8 && field_1a8.field_4[index - field_238])
            field_1a8.field_4[index - field_238]->FUN_0062b8c0(&DAT_007810d4);
    } else if (!DAT_00781450 || !FUN_0071f1df()) {
        START_STATIC(DAT_007810d0, DAT_007810e0, 8, FUN_004ec1c0)
        DAT_007810d0.ref(text);
        FUN_004e16a0(&DAT_007810d0, field_240, DAT_00a3d2ec[52], -1, 0);
        if (index - field_238 < field_1a8.field_8 && field_1a8.field_4[index - field_238])
            field_1a8.field_4[index - field_238]->FUN_0062b8c0(&DAT_007810d0);
    } else if (FUN_0071f1df_s65() && index - field_238 < field_1a8.field_8
               && field_1a8.field_4[index - field_238]) {
        START_STATIC(DAT_007810cc, DAT_007810e0, 0x10, FUN_004ec190)
        field_1a8.field_4[index - field_238]->FUN_0062b830(&DAT_007810cc);
        if (DAT_007810cc.field_0->field_8) {
            LSType_00715ff0 empty;
            empty.init();
            field_1a8.field_4[index - field_238]->FUN_0062b8c0(&empty);
            empty.release();
        }
    }
}

STATIC_TEXT(DAT_007810a8, FUN_004ecca0)
STATIC_TEXT(DAT_007810a4, FUN_004ecc70)
extern "C" BYTE DAT_007810ac;

// Its third text changed: beside its button, or in its tip
void Class_00733da8::FUN_004ec680(int index, LSType_00715ff0 *text)
{
    field_fc.field_4[index].ref(text);
    if (index < field_238 || index >= field_228 + field_238)
        return;
    if (!DAT_00781450 || !FUN_0071f1df_s46()) {
        field_1d0.field_4[index - field_238]->FUN_0062b8c0(&field_fc.field_4[index]);
        return;
    }
    int on = TIPS_ON;
    close_tip_called(field_1e4.field_4[index - field_238]);
    START_STATIC(DAT_007810a8, DAT_007810ac, 1, FUN_004ecca0)
    START_STATIC(DAT_007810a4, DAT_007810ac, 2, FUN_004ecc70)
    LSType_00715ff0 &tip = DAT_007810a8;
    LSType_00715ff0 &line = DAT_007810a4;
    TIP_TEXT(index)
    Class_0073c668 *made = new_tip(tip.field_0->field_c, field_194.field_4[index - field_238], on);
    assign_window(field_1e4.field_4[index - field_238], made);
}

STATIC_TEXT(DAT_0078109c, FUN_004edc80)
STATIC_TEXT(DAT_00781098, FUN_004edc50)
extern "C" BYTE DAT_007810a0;

// Its tips made again
void Class_00733da8::FUN_004ed490()
{
    int on = DAT_00781450 && TIPS_ON;
    CLOSE_TIPS_CALLED(field_1e4)
    if (!DAT_00781450)
        return;
    int i = field_238;
    int end = field_228 + i;
    if (end >= field_234)
        end = field_234;
    for (; i < end; i++) {
        START_STATIC(DAT_0078109c, DAT_007810a0, 1, FUN_004edc80)
        START_STATIC(DAT_00781098, DAT_007810a0, 2, FUN_004edc50)
        LSType_00715ff0 &tip = DAT_0078109c;
        LSType_00715ff0 &line = DAT_00781098;
        TIP_TEXT(i)
        Class_0073c668 *made = new_tip(tip.field_0->field_c, field_194.field_4[i - field_238], on);
        ADD_TIP(field_1e4, made)
    }
}
