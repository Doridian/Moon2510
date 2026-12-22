// The research tree's insides (src/dialog.h's Class_00734a04; its small
// functions are in src/gamedialogs.cpp): the places the research items have
// in it, shown as buttons, and what the queue has of them.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"

extern "C" Class_0073d150 *const DAT_00733cb0;  // 0, in .rdata
extern "C" float DAT_00a3d2e0;          // the screen's width in 640ths
extern "C" int DAT_0078144c;            // 1: buttons that can't scroll are hidden
extern "C" int DAT_007466bc;            // whether the tree has tips
extern "C" BYTE DAT_00780af8;

// A tip's text, made from a place (__stdcall)
extern "C" void __stdcall FUN_00514cb0(Type_00511020 *place, Type_006fe590 *out);

// A string let go of, its count written once
static __forceinline void let_go(Type_006fe590 &text)
{
    Type_006fe590::Buffer *buffer = text.field_0;
    if (buffer && --buffer->field_0 == 0)
        FUN_0071e2bc(buffer);
}

static __forceinline int size_of(int x)
{
    return x < 0 ? -x : x;
}

// A distance, near enough: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// The queue's entry of an item, or -1
static __forceinline int in_queue(const Class_00730a48 *queue, int item)
{
    for (int i = 0; i < queue->field_8; i++) {
        if (item == queue->field_4[i].field_0)
            return i;
    }
    return -1;
}

Class_00734978 *Class_00734978::FUN_005110a0(unsigned flags)
{
    set_vftable(this, &Class_00734978::vftable);
    let_go(field_38);
    field_38.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00734a04 *Class_00734a04::FUN_00511500()
{
    FUN_00626d60();
    start_empty(field_68, &Class_00734968::vftable);
    start_map(field_7c);
    start_array(field_98, &Class_00730a48::vftable);
    field_c0 = 0;
    field_c4 = 0;
    field_c8 = 0;
    field_cc = 0;
    start_empty(field_fc, &Class_00731084::vftable);
    start_empty(field_110, &Class_00734968::vftable);
    start_empty(field_124, &Class_00731084::vftable);
    start_empty(field_138, &Class_00733d90::vftable);
    start_empty(field_14c, &Class_00731084::vftable);
    set_vftable(this, &Class_00734a04::vftable);
    field_b8 = 0;
    field_e4 = DAT_0078144c;
    field_160 = 0;
    field_164 = 0;
    field_b4 = 0;
    return this;
}

int Class_00734a04::FUN_005136c0(int x, int y, unsigned keys)
{
    if (keys & 2) {
        if (!field_160) {
            field_160 = 1;
            field_168 = x;
            field_16c = y;
        } else if (!field_164) {
            if (distance(size_of(field_168 - x), size_of(field_16c - y))
                >= (int)(DAT_00a3d2e0 * 5.0f))
                field_164 = 1;
        }
        if (field_164) {
            if (size_of(y - field_16c) >= field_d8 * 4 / 3 / 2) {
                if (y < field_16c)
                    FUN_00513b00(0);
                else {
                    if (field_e0 > 0) {
                        field_e0--;
                        scroll(field_dc, field_e0);
                    }
                    FUN_005138f0();
                }
                field_16c = y;
            }
            if (size_of(x - field_168) >= field_d8 * 5 / 4 / 2) {
                if (x < field_168)
                    FUN_00513a50(0);
                else {
                    if (field_dc > 0) {
                        field_dc--;
                        scroll(field_dc, field_e0);
                    }
                    FUN_005138f0();
                }
                field_168 = x;
            }
        }
        return 1;
    }
    field_160 = 0;
    field_164 = 0;
    return 0;
}

void Class_00734a04::FUN_005138f0()
{
    if (field_dc > 0) {
        if (field_e4)
            field_f0->FUN_0062b3e0(5);
        else
            field_f0->FUN_0062b220(1);
    } else {
        if (field_e4)
            field_f0->FUN_0062b3e0(0);
        else
            field_f0->FUN_0062b220(0);
    }
    if (field_dc + field_d0 < field_ac) {
        if (field_e4)
            field_ec->FUN_0062b3e0(5);
        else
            field_ec->FUN_0062b220(1);
    } else {
        if (field_e4)
            field_ec->FUN_0062b3e0(0);
        else
            field_ec->FUN_0062b220(0);
    }
    if (field_e0 > 0) {
        if (field_e4)
            field_f8->FUN_0062b3e0(5);
        else
            field_f8->FUN_0062b220(1);
    } else {
        if (field_e4)
            field_f8->FUN_0062b3e0(0);
        else
            field_f8->FUN_0062b220(0);
    }
    if (field_e0 + field_d4 < field_b0) {
        if (field_e4)
            field_f4->FUN_0062b3e0(5);
        else
            field_f4->FUN_0062b220(1);
    } else {
        if (field_e4)
            field_f4->FUN_0062b3e0(0);
        else
            field_f4->FUN_0062b220(0);
    }
}

STATIC_STRING(DAT_00780af4, FUN_005144b0)

void Class_00734a04::FUN_00514390(Type_00511020 *place, int column, int row)
{
    Class_0073b264 *shown = button(column, row);
    if (!place || !shown || !DAT_007466bc)
        return;
    START_STATIC(DAT_00780af4, DAT_00780af8, 1, FUN_005144b0)
    FUN_00514cb0(place, &DAT_00780af4);
    Class_00734978 *tip = (Class_00734978 *)FUN_006f32e0(sizeof(Class_00734978));
    if (tip) {
        tip->FUN_0063a730();
        set_vftable(tip, &Class_00734978::vftable);
        tip->field_5c = place;
    } else
        tip = 0;
    tip->FUN_0063a7c0(DAT_00780af4.field_0->field_c, shown, 0, 0, 0);
    int index = row * field_d0 + column;
    if (index < field_138.field_8) {
        Class_0073c668 *was = field_138.field_4[index];
        field_138.field_4[index] = tip;
        if (tip)
            tip->field_4++;
        if (was)
            was->give_up();
    }
}

void Class_00734a04::FUN_00515380()
{
    int i;
    for (i = 0; i < field_124.field_8; i++) {
        if (field_124.field_4[i] && field_fc.field_4[i]) {
            field_124.field_4[i]->FUN_0062b190();
            field_124.field_4[i] = 0;
        }
    }
    for (i = 0; i < field_fc.field_8; i++) {
        if (field_fc.field_4[i]) {
            field_fc.field_4[i]->FUN_0062b190();
            field_fc.field_4[i] = 0;
            field_110.field_4[i] = 0;
        }
    }
    for (int n = 0; n < field_138.field_8; n++) {
        if (field_138.field_4[n] && field_138.field_4[n]->FUN_00546c50_s3()) {
            field_138.field_4[n]->FUN_0063aa60();
            Class_0073c668 *none = *(Class_0073c668 *const *)&DAT_00733cb0;
            set_window(field_138.field_4[n], none);
        }
    }
    for (i = 0; i < field_14c.field_8; i++) {
        if (field_14c.field_4[i])
            field_14c.field_4[i]->FUN_0062b190();
    }
    if (field_14c.field_8 > 0)
        field_14c.field_8 = 0;
}

// --- laid out ------------------------------------------------------------------

// What a place is known by while they're moved
static __forceinline unsigned where(Type_00511020 *place)
{
    return (place->field_34 << 16) + place->field_30;
}

// 0x5167c0, inline
__forceinline int Class_00734a04::last_row(Type_00511020 *place)
{
    if (!place)
        return 0;
    int last = place->field_34;
    for (int i = 0; i < place->field_1c.field_8; i++) {
        int row = FUN_005167c0(place->field_1c.field_4[i]);
        if (row > last)
            last = row;
    }
    return last;
}

void Class_00734a04::FUN_00515ea0(Type_00511020 *place, Class_00734aac *taken)
{
    if (!place)
        return;
    map_at(*taken, where(place), 0)->field_c = 1;
    for (int i = 0; i < place->field_1c.field_8; i++)
        FUN_00515ea0(place->field_1c.field_4[i], taken);
}

void Class_00734a04::FUN_00515fe0(Type_00511020 *place, int first, Class_00734aac *taken)
{
    if (!place)
        return;
    Type_00511020 *above = place->field_18;
    if (!above || (above->field_1c.field_8 > 0 && place != above->field_1c.field_4[0])) {
        int by = 0;
        for (int row = place->field_34 - 1; row >= first; row--) {
            if (map_find(*taken, (row << 16) + place->field_30))
                break;
            by++;
        }
        for (; by > 0; by--) {
            if (FUN_005160d0(place, by, taken))
                break;
        }
    }
    for (int i = 0; i < place->field_1c.field_8; i++)
        FUN_00515fe0(place->field_1c.field_4[i], first, taken);
}

int Class_00734a04::FUN_005160d0(Type_00511020 *place, int by, Class_00734aac *taken)
{
    if (!place)
        return 0;
    for (int n = by; n > 0; n--) {
        if (map_find(*taken, ((place->field_34 - n) << 16) + place->field_30))
            return 0;
    }
    map_remove(*taken, where(place));
    place->field_34 -= by;
    map_at(*taken, where(place), 1)->field_c = 1;
    for (int i = 0; i < place->field_1c.field_8; i++) {
        if (!FUN_005160d0(place->field_1c.field_4[i], by, taken))
            break;
    }
    if (i < place->field_1c.field_8) {
        // One under it has no room: the ones already moved go back
        for (i--; i >= 0; i--) {
            Type_00511020 *under = place->field_1c.field_4[i];
            if (under) {
                map_remove(*taken, where(under));
                under->field_34 += by;
                map_at(*taken, where(under), 1)->field_c = 1;
                for (int k = under->field_1c.field_8 - 1; k >= 0; k--)
                    FUN_005165f0(under->field_1c.field_4[k], by, taken);
            }
        }
        map_remove(*taken, where(place));
        place->field_34 += by;
        map_at(*taken, where(place), 0)->field_c = 1;
        return 0;
    }
    return 1;
}

void Class_00734a04::FUN_005165f0(Type_00511020 *place, int by, Class_00734aac *taken)
{
    if (!place)
        return;
    map_remove(*taken, where(place));
    place->field_34 += by;
    map_at(*taken, where(place), 0)->field_c = 1;
    for (int i = place->field_1c.field_8 - 1; i >= 0; i--)
        FUN_005165f0(place->field_1c.field_4[i], by, taken);
}

void Class_00734a04::FUN_005154e0()
{
    Class_0072cd70 *hidden = &DAT_00767a68->FUN_0047e0a0()->field_8->field_54->field_54;
    Class_0072cd70 *items = &DAT_00767a68->FUN_0047e0a0()->field_8->field_54->field_c;
    Class_00730a48 *queue = DAT_00767a68->FUN_0047e0a0()->FUN_004c96b0();
    int race = DAT_00767a68->FUN_0047e0a0()->field_8->field_2c;
    int count = DAT_00767ac0.field_18.field_8;
    int columns = 0, rows = 0, row = 0;
    for (int kind = 0; kind < 4; kind++) {
        for (int n = 0; n < count; n++) {
            Class_00735bb0 *item = &DAT_00767ac0.field_18.field_4[n];
            if ((item->field_8 == race || !item->field_8) && item->field_24 == kind
                && !item->field_30 && hidden->index_of(n) == -1) {
                rows = row;
                Type_00511020 *place =
                    FUN_005158e0(0, n, DAT_00767a68->FUN_0047e0a0(), race, hidden, items, queue,
                                 0, row, &columns, &rows);
                if (place) {
                    int size = field_68.field_8;
                    field_68.FUN_006c5cd0(size + 1, -1, 1);
                    field_68.field_4[size] = place;
                    row = rows + 1;
                }
            }
        }
    }
    field_ac = columns + 1;
    field_b0 = rows + 1;
    Class_00734aac taken;
    start_map(taken);
    int i;
    for (i = 0; i < field_68.field_8; i++) {
        Type_00511020 *place = field_68.field_4[i];
        if (place) {
            map_at(taken, where(place), 1)->field_c = 1;
            for (int k = 0; k < place->field_1c.field_8; k++)
                FUN_00515ea0(place->field_1c.field_4[k], &taken);
        }
    }
    int first = 0;
    for (i = 0; i < field_68.field_8; i++) {
        FUN_00515fe0(field_68.field_4[i], first, &taken);
        first = last_row(field_68.field_4[i]) + 1;
    }
    field_b0 = first;
    field_98.copy(DAT_00767a68->FUN_0047e0a0()->FUN_004c96b0());
    set_vftable(&taken, &Class_00734aac::vftable);
    if (taken.field_4) {
        for (unsigned n = 0; n < taken.field_8; n++) {
            for (Class_00734aac::Entry *entry = taken.field_4[n]; entry; entry = entry->field_0)
                ;
        }
        FUN_0071e2bc(taken.field_4);
    }
    taken.field_4 = 0;
    taken.field_c = 0;
    taken.field_10 = 0;
    taken.field_14->FUN_006ffe50();
}

// --- the queue ------------------------------------------------------------------

void Class_00734a04::FUN_005168a0()
{
    FUN_005168b0();
}

void Class_00734a04::FUN_005168b0()
{
    Class_00730a48 *queue = DAT_00767a68->FUN_0047e0a0()->FUN_004c96b0();
    if (queue->field_8 != field_98.field_8) {
        Class_0072cd70 *items = &DAT_00767a68->FUN_0047e0a0()->field_8->field_54->field_c;
        Class_00730a48 *now = DAT_00767a68->FUN_0047e0a0()->FUN_004c96b0();
        for (int i = 0; i < field_68.field_8; i++) {
            Type_00511020 *&place = field_68.field_4[i];
            FUN_00516ab0(place, DAT_00767a68->FUN_0047e0a0(), items, now);
        }
        field_98.copy(queue);
    } else if (queue->field_4 && field_98.field_4
               && memcmp(queue->field_4, field_98.field_4,
                         field_98.field_8 * sizeof(Type_0046e880)))
        FUN_005169c0(queue);
}

void Class_00734a04::FUN_005169c0(Class_00730a48 *queue)
{
    int count = queue->field_8;
    for (int i = 0; i < count; i++) {
        Type_0046e880 *was = &field_98.field_4[i];
        Type_0046e880 *now = &queue->field_4[i];
        if (now->field_4 != was->field_4 || now->field_8 != was->field_8
            || now->field_20 != was->field_20 || now->field_28 != was->field_28) {
            *was = *now;
            Class_00734a9c::Entry *entry = map_find(field_7c, field_98.field_4[i].field_0);
            if (entry) {
                Type_00511020 *place = entry->field_c;
                if (place) {
                    Class_0072cd70 *items =
                        &DAT_00767a68->FUN_0047e0a0()->field_8->field_54->field_c;
                    FUN_00516ab0(place, DAT_00767a68->FUN_0047e0a0(), items, queue);
                }
            }
        }
    }
}

void Class_00734a04::FUN_00516ab0(Type_00511020 *place, Class_00733b90 *part,
                                  Class_0072cd70 *items, Class_00730a48 *queue)
{
    if (!place)
        return;
    int done = items->index_of(place->field_0) != -1;
    if (done != place->field_4) {
        place->field_4 = done;
        place->field_40 = 1;
    }
    int cost, time, state, number;
    if (!place->field_4) {
        int index = in_queue(queue, place->field_0);
        if (index != -1) {
            Type_0046e880 *entry = &queue->field_4[index];
            state = entry->field_4;
            cost = entry->field_1c - entry->field_8;
            number = entry->field_28;
            time = entry->field_20;
        } else {
            state = number = -1;
            Class_00735bb0 *item = &DAT_00767ac0.field_18.field_4[place->field_0];
            cost = item->FUN_00531eb0();
            time = part->FUN_004c96c0(item->FUN_00531f20());
        }
        Type_00511020 *above = place->field_18;
        if (above && !above->field_4) {
            cost += above->field_8;
            time += above->field_c;
        }
    } else {
        cost = 0;
        time = 0;
        number = -1;
        state = -1;
    }
    if (time != place->field_c) {
        place->field_c = time;
        place->field_40 = 1;
    }
    if (cost != place->field_8) {
        place->field_8 = cost;
        place->field_40 = 1;
    }
    if (state != place->field_10) {
        place->field_10 = state;
        place->field_40 = 1;
    }
    if (number != place->field_14) {
        place->field_14 = number;
        place->field_40 = 1;
        if (place->field_38 != -1) {
            int index = place->field_3c * field_d0 + place->field_38;
            if (index < field_124.field_8 && field_124.field_4[index]) {
                Type_006fe590 text;
                text.init();
                if (place->field_14 != -1)
                    FUN_00408c50(&text, "%d", place->field_14);
                field_124.field_4[place->field_3c * field_d0 + place->field_38]
                    ->FUN_0062b8c0(&text);
                drop_text(text);
            }
        }
    }
    for (int i = 0; i < place->field_1c.field_8; i++)
        FUN_00516ab0(place->field_1c.field_4[i], part, items, queue);
}

// --- the times --------------------------------------------------------------------

extern "C" int DAT_00740f20;            // ticks to a second of the times shown
extern "C" BYTE DAT_00780adc;

STATIC_STRING(DAT_00780ad8, FUN_00515350)
STATIC_STRING(DAT_00780ad4, FUN_00515320)
STATIC_STRING(DAT_00780ad0, FUN_005152f0)

// A time, in minutes and seconds; it returns the seconds
extern "C" int __stdcall FUN_00515150(int time, Type_006fe590 *out)
{
    time /= DAT_00740f20;
    if (time < 60) {
        START_STATIC(DAT_00780ad8, DAT_00780adc, 1, FUN_00515350)
        look_up(DAT_00780ad8, "translateResearchTreeTimeFormatSec");
        FUN_00408c50(out, DAT_00780ad8.field_0->field_c, time);
    } else if (time % 60) {
        START_STATIC(DAT_00780ad4, DAT_00780adc, 2, FUN_00515320)
        look_up(DAT_00780ad4, "translateResearchTreeTimeFormatMinSec");
        FUN_00408c50(out, DAT_00780ad4.field_0->field_c, time / 60, time % 60);
    } else {
        START_STATIC(DAT_00780ad0, DAT_00780adc, 4, FUN_005152f0)
        look_up(DAT_00780ad0, "translateResearchTreeTimeFormatMin");
        FUN_00408c50(out, DAT_00780ad0.field_0->field_c, time / 60);
    }
    return time;
}
