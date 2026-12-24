// The research tree's insides (src/dialog.h's ResearchTree; its small
// functions are in src/gamedialogs.cpp): the places the research items have
// in it, shown as buttons, and what the queue has of them.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"

static CountedObject *const DAT_00733cb0 = 0;   // 0, in .rdata
extern "C" float g_screen_scale;        // the screen's width in 640ths
extern "C" int DAT_0078144c;            // 1: buttons that can't scroll are hidden
extern "C" int DAT_007466bc;            // whether the tree has tips
extern "C" BYTE DAT_00780af8;

// A tip's text, made from a place (__stdcall)
extern "C" void __stdcall FUN_00514cb0(ResearchNode *place, WideText *out);

// Whether an item needs another and all it needs are had, or are that one
extern "C" int __stdcall LS_00517300(const ResearchItem *item, int given, SortedNumberArray *placed);

// Whether an item can be at the top of the tree: all it needs are items that
// are had and need nothing but themselves (src/laterorders.cpp)
extern "C" int __stdcall LS_00516cf0(const ResearchItem *item, SortedNumberArray *items);

// A string let go of, its count written once
static __forceinline void let_go(WideText &text)
{
    WideText::Buffer *buffer = text.buffer;
    if (buffer && --buffer->references == 0)
        deallocate(buffer);
}

// A distance, near enough: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// The queue's entry of an item, or -1
static __forceinline int in_queue(const ResearchQueue *queue, int item)
{
    for (int i = 0; i < queue->count; i++) {
        if (item == queue->elements[i].field_0)
            return i;
    }
    return -1;
}

Class_00734978 *Class_00734978::FUN_005110a0(unsigned flags)
{
    set_vftable(this, &Class_00734978::vftable);
    let_go(field_5c);
    field_5c.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

ResearchTree *ResearchTree::construct()
{
    FUN_00626d60();
    start_empty(field_90, &ResearchNodeArray::vftable);
    start_map(field_a4);
    start_array(field_c0, &ResearchQueue::vftable);
    field_e8 = 0;
    field_ec = 0;
    field_f0 = 0;
    field_f4 = 0;
    start_empty(field_124, &WordArray::vftable);
    start_empty(field_138, &ResearchNodeArray::vftable);
    start_empty(field_14c, &WordArray::vftable);
    start_empty(field_160, &Class_00733d90::vftable);
    start_empty(field_174, &WordArray::vftable);
    set_vftable(this, &ResearchTree::vftable);
    field_e0 = 0;
    field_10c = DAT_0078144c;
    field_188 = 0;
    field_18c = 0;
    field_dc = 0;
    field_198 = 0;
    return this;
}

void ResearchTree::destruct()
{
    int i;
    set_vftable(this, &ResearchTree::vftable);
    for (i = 0; i < field_90.count; i++) {
        ResearchNode *place = field_90.elements[i];
        if (place) {
            place->destruct();
            deallocate(place);
            field_90.elements[i] = 0;
        }
    }
    field_90.FUN_006c5cd0(0, -1, 1);
    for (i = 0; i < field_160.count; i++) {
        if (field_160.elements[i]) {
            if (field_160.elements[i]->FUN_00546c50_s3())
                field_160.elements[i]->FUN_0063aa60();
            ControlTip *none = 0;
            set_window(field_160.elements[i], none);
        }
    }
    field_160.FUN_0063b4f0(0, -1, 1);
    destroy_array(field_174, &WordArray::vftable);
    set_vftable(&field_160, &Class_00733d90::vftable);
    if (field_160.elements) {
        HeldReference *tip = (HeldReference *)field_160.elements;
        for (int count = field_160.count; count; count--, tip++)
            tip->deleting_destructor(0);
        deallocate(field_160.elements);
        field_160.elements = 0;
    }
    set_vftable(&field_160, &ArrayRoot::vftable);
    destroy_array(field_14c, &WordArray::vftable);
    destroy_array(field_138, &ResearchNodeArray::vftable);
    destroy_array(field_124, &WordArray::vftable);
    field_c0.destruct();
    set_vftable(&field_a4, &Class_00734a9c::vftable);
    map_empty(field_a4);
    field_a4.field_14 = 0;
    set_vftable(&field_a4, &ArrayRoot::vftable);
    destroy_array(field_90, &ResearchNodeArray::vftable);
    Dialog::destruct();
}

int ResearchTree::FUN_005136c0(int x, int y, unsigned keys)
{
    if (keys & 2) {
        if (!field_188) {
            field_188 = 1;
            field_190 = x;
            field_194 = y;
        } else if (!field_18c) {
            if (distance(size_of(field_190 - x), size_of(field_194 - y))
                >= (int)(g_screen_scale * 5.0f))
                field_18c = 1;
        }
        if (field_18c) {
            if (size_of(y - field_194) >= field_100 * 4 / 3 / 2) {
                if (y < field_194)
                    FUN_00513b00(0);
                else {
                    if (first_row > 0) {
                        first_row--;
                        scroll(first_column, first_row);
                    }
                    FUN_005138f0();
                }
                field_194 = y;
            }
            if (size_of(x - field_190) >= field_100 * 5 / 4 / 2) {
                if (x < field_190)
                    FUN_00513a50(0);
                else {
                    if (first_column > 0) {
                        first_column--;
                        scroll(first_column, first_row);
                    }
                    FUN_005138f0();
                }
                field_190 = x;
            }
        }
        return -1;
    }
    field_188 = 0;
    field_18c = 0;
    return -1;
}

void ResearchTree::FUN_005138f0()
{
    if (first_column > 0) {
        if (field_10c)
            field_118->set_shown(5);
        else
            field_118->enable(1);
    } else {
        if (field_10c)
            field_118->set_shown(0);
        else
            field_118->enable(0);
    }
    if (first_column + field_f8 < field_d4) {
        if (field_10c)
            field_114->set_shown(5);
        else
            field_114->enable(1);
    } else {
        if (field_10c)
            field_114->set_shown(0);
        else
            field_114->enable(0);
    }
    if (first_row > 0) {
        if (field_10c)
            field_120->set_shown(5);
        else
            field_120->enable(1);
    } else {
        if (field_10c)
            field_120->set_shown(0);
        else
            field_120->enable(0);
    }
    if (first_row + field_fc < field_d8) {
        if (field_10c)
            field_11c->set_shown(5);
        else
            field_11c->enable(1);
    } else {
        if (field_10c)
            field_11c->set_shown(0);
        else
            field_11c->enable(0);
    }
}

STATIC_TEXT(DAT_00780af4, FUN_005144b0)

void ResearchTree::FUN_00514390(ResearchNode *place, int column, int row)
{
    Button *shown = button(column, row);
    if (!place || !shown || !DAT_007466bc)
        return;
    START_STATIC(DAT_00780af4, DAT_00780af8, 1, FUN_005144b0)
    FUN_00514cb0(place, &DAT_00780af4);
    Class_00734978 *tip = (Class_00734978 *)allocate_cleared(sizeof(Class_00734978));
    if (tip) {
        tip->construct();
        set_vftable(tip, &Class_00734978::vftable);
        tip->field_80 = place;
    } else
        tip = 0;
    tip->FUN_0063a7c0(DAT_00780af4.buffer->text, shown, 0, 0, 0);
    int index = row * field_f8 + column;
    if (index < field_160.count) {
        ControlTip *was = field_160.elements[index];
        field_160.elements[index] = tip;
        if (tip)
            tip->references++;
        if (was)
            was->give_up();
    }
}

void ResearchTree::FUN_00515380()
{
    int i;
    for (i = 0; i < field_14c.count; i++) {
        if (field_14c.elements[i] && field_124.elements[i]) {
            field_14c.elements[i]->close();
            field_14c.elements[i] = 0;
        }
    }
    for (i = 0; i < field_124.count; i++) {
        if (field_124.elements[i]) {
            field_124.elements[i]->close();
            field_124.elements[i] = 0;
            field_138.elements[i] = 0;
        }
    }
    for (int n = 0; n < field_160.count; n++) {
        if (field_160.elements[n]) {
            if (field_160.elements[n]->FUN_00546c50_s3())
                field_160.elements[n]->FUN_0063aa60();
            ControlTip *none = 0;
            set_window(field_160.elements[n], none);
        }
    }
    for (i = 0; i < field_174.count; i++) {
        if (field_174.elements[i])
            field_174.elements[i]->close();
    }
    if (field_174.count > 0)
        field_174.count = 0;
}

// --- laid out ------------------------------------------------------------------

// What a place is known by while they're moved
static __forceinline unsigned where(ResearchNode *place)
{
    return (place->field_34 << 16) + place->field_30;
}

// 0x5167c0, inline
__forceinline int ResearchTree::last_row(ResearchNode *place)
{
    if (!place)
        return 0;
    int last = place->field_34;
    for (int i = 0; i < place->children.count; i++) {
        int row = FUN_005167c0(place->children.elements[i]);
        if (row > last)
            last = row;
    }
    return last;
}

void ResearchTree::FUN_00515ea0(ResearchNode *place, Class_00734aac *taken)
{
    if (!place)
        return;
    map_at(*taken, where(place), 0)->field_c = 1;
    for (int i = 0; i < place->children.count; i++)
        FUN_00515ea0(place->children.elements[i], taken);
}

void ResearchTree::FUN_00515fe0(ResearchNode *place, int first, Class_00734aac *taken)
{
    if (!place)
        return;
    ResearchNode *above = place->field_18;
    if (!above || (above->children.count > 0 && place != above->children.elements[0])) {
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
    for (int i = 0; i < place->children.count; i++)
        FUN_00515fe0(place->children.elements[i], first, taken);
}

int ResearchTree::FUN_005160d0(ResearchNode *place, int by, Class_00734aac *taken)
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
    int i;
    for (i = 0; i < place->children.count; i++) {
        if (!FUN_005160d0(place->children.elements[i], by, taken))
            break;
    }
    if (i < place->children.count) {
        // One under it has no room: the ones already moved go back
        for (i--; i >= 0; i--) {
            ResearchNode *under = place->children.elements[i];
            if (under) {
                map_remove(*taken, where(under));
                under->field_34 += by;
                map_at(*taken, where(under), 1)->field_c = 1;
                for (int k = under->children.count - 1; k >= 0; k--)
                    FUN_005165f0(under->children.elements[k], by, taken);
            }
        }
        map_remove(*taken, where(place));
        place->field_34 += by;
        map_at(*taken, where(place), 0)->field_c = 1;
        return 0;
    }
    return 1;
}

void ResearchTree::FUN_005165f0(ResearchNode *place, int by, Class_00734aac *taken)
{
    if (!place)
        return;
    map_remove(*taken, where(place));
    place->field_34 += by;
    map_at(*taken, where(place), 0)->field_c = 1;
    for (int i = place->children.count - 1; i >= 0; i--)
        FUN_005165f0(place->children.elements[i], by, taken);
}

ResearchNode *ResearchTree::FUN_005158e0(ResearchNode *above, int item, PlayerPart *part,
                                         int race, SortedNumberArray *hidden,
                                         SortedNumberArray *items, ResearchQueue *queue,
                                         int column, int row, int *columns, int *rows)
{
    if (column >= 50)
        return 0;
    ResearchItem *made = &g_parameters.items.elements[item];
    ResearchNode *place = (ResearchNode *)allocate_cleared(sizeof *place);
    if (place)
        place->start();
    else
        place = 0;
    map_at(field_a4, item, 1)->field_c = place;
    place->field_0 = item;
    place->field_4 = items->index_of(item) != -1;
    if (!place->field_4) {
        int index = in_queue(queue, item);
        if (index != -1) {
            place->field_10 = queue->elements[index].field_4;
            place->field_14 = queue->elements[index].field_28;
            place->field_8 = queue->elements[index].field_1c - queue->elements[index].field_8;
            place->field_c = queue->elements[index].field_20;
        } else {
            place->field_8 = made->FUN_00531eb0();
            place->field_c = part->FUN_004c96c0(made->FUN_00531f20());
        }
        if (above && !above->field_4) {
            place->field_8 += above->field_8;
            place->field_c += above->field_c;
        }
    }
    place->field_18 = above;
    place->field_30 = column;
    place->field_34 = row;
    if (row > *rows)
        *rows = row;
    if (place->field_30 > *columns)
        *columns = place->field_30;
    // Those that need it, by their kind
    int count = g_parameters.items.count;
    for (int kind = 0; kind < 4; kind++) {
        for (int n = 0; n < count; n++) {
            if (n == item)
                continue;
            ResearchItem *other = &g_parameters.items.elements[n];
            if ((other->field_8 != race && other->field_8) || other->field_24 != kind
                || other->field_30 <= 0)
                continue;
            if (other->field_30 == 1 ? other->field_34[0] != item
                                     : !LS_00517300(other, item, items))
                continue;
            if (hidden->index_of(n) != -1)
                continue;
            ResearchNode *under = FUN_005158e0(place, n, part, race, hidden, items, queue,
                                               column + 1, row, columns, rows);
            if (under) {
                int size = place->children.count;
                array_set_size(&place->children, size + 1);
                place->children.elements[size] = under;
                row = *rows + 1;
            }
        }
    }
    return place;
}

void ResearchTree::FUN_005154e0()
{
    SortedNumberArray *hidden = &g_interface->get_part()->player->research->field_54;
    SortedNumberArray *items = &g_interface->get_part()->player->research->field_c;
    ResearchQueue *queue = g_interface->get_part()->FUN_004c96b0();
    int race = g_interface->get_part()->player->race;
    int count = g_parameters.items.count;
    int columns = 0, rows = 0, row = 0;
    for (int kind = 0; kind < 4; kind++) {
        for (int n = 0; n < count; n++) {
            ResearchItem *item = &g_parameters.items.elements[n];
            if ((item->field_8 == race || !item->field_8) && item->field_24 == kind
                && LS_00516cf0(item, items) && hidden->index_of(n) == -1) {
                rows = row;
                ResearchNode *place =
                    FUN_005158e0(0, n, g_interface->get_part(), race, hidden, items, queue,
                                 0, row, &columns, &rows);
                if (place) {
                    int size = field_90.count;
                    field_90.FUN_006c5cd0(size + 1, -1, 1);
                    field_90.elements[size] = place;
                    row = rows + 1;
                }
            }
        }
    }
    field_d4 = columns + 1;
    field_d8 = rows + 1;
    Class_00734aac taken;
    start_map(taken);
    int i;
    for (i = 0; i < field_90.count; i++) {
        ResearchNode *place = field_90.elements[i];
        if (place) {
            map_at(taken, where(place), 1)->field_c = 1;
            for (int k = 0; k < place->children.count; k++)
                FUN_00515ea0(place->children.elements[k], &taken);
        }
    }
    int first = 0;
    for (i = 0; i < field_90.count; i++) {
        FUN_00515fe0(field_90.elements[i], first, &taken);
        first = last_row(field_90.elements[i]) + 1;
    }
    field_d8 = first;
    field_c0.copy(g_interface->get_part()->FUN_004c96b0());
    set_vftable(&taken, &Class_00734aac::vftable);
    if (taken.field_4) {
        for (unsigned n = 0; n < taken.field_8; n++) {
            for (Class_00734aac::Entry *entry = taken.field_4[n]; entry; entry = entry->next)
                ;
        }
        deallocate(taken.field_4);
    }
    taken.field_4 = 0;
    taken.field_c = 0;
    taken.field_10 = 0;
    taken.field_14->free_chain();
}

// --- the queue ------------------------------------------------------------------

void ResearchTree::FUN_005168a0()
{
    FUN_005168b0();
}

void ResearchTree::FUN_005168b0()
{
    ResearchQueue *queue = g_interface->get_part()->FUN_004c96b0();
    if (queue->count != field_c0.count) {
        SortedNumberArray *items = &g_interface->get_part()->player->research->field_c;
        ResearchQueue *now = g_interface->get_part()->FUN_004c96b0();
        for (int i = 0; i < field_90.count; i++) {
            ResearchNode *&place = field_90.elements[i];
            FUN_00516ab0(place, g_interface->get_part(), items, now);
        }
        field_c0.copy(queue);
    } else if (queue->elements && field_c0.elements
               && memcmp(queue->elements, field_c0.elements,
                         field_c0.count * sizeof(ResearchQueueEntry)))
        FUN_005169c0(queue);
}

void ResearchTree::FUN_005169c0(ResearchQueue *queue)
{
    int count = queue->count;
    for (int i = 0; i < count; i++) {
        ResearchQueueEntry *was = &field_c0.elements[i];
        ResearchQueueEntry *now = &queue->elements[i];
        if (now->field_4 != was->field_4 || now->field_8 != was->field_8
            || now->field_20 != was->field_20 || now->field_28 != was->field_28) {
            *was = *now;
            Class_00734a9c::Entry *entry = map_find(field_a4, field_c0.elements[i].field_0);
            if (entry) {
                ResearchNode *place = entry->field_c;
                if (place) {
                    SortedNumberArray *items =
                        &g_interface->get_part()->player->research->field_c;
                    FUN_00516ab0(place, g_interface->get_part(), items, queue);
                }
            }
        }
    }
}

void ResearchTree::FUN_00516ab0(ResearchNode *place, PlayerPart *part,
                                SortedNumberArray *items, ResearchQueue *queue)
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
            ResearchQueueEntry *entry = &queue->elements[index];
            state = entry->field_4;
            cost = entry->field_1c - entry->field_8;
            number = entry->field_28;
            time = entry->field_20;
        } else {
            state = number = -1;
            ResearchItem *item = &g_parameters.items.elements[place->field_0];
            cost = item->FUN_00531eb0();
            time = part->FUN_004c96c0(item->FUN_00531f20());
        }
        ResearchNode *above = place->field_18;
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
            int index = place->field_3c * field_f8 + place->field_38;
            if (index < field_14c.count && field_14c.elements[index]) {
                WideText text;
                text.init();
                if (place->field_14 != -1)
                    format_wide(&text, L"%d", place->field_14);
                field_14c.elements[place->field_3c * field_f8 + place->field_38]
                    ->set_text(&text);
                drop_text(text);
            }
        }
    }
    for (int i = 0; i < place->children.count; i++)
        FUN_00516ab0(place->children.elements[i], part, items, queue);
}

// --- the times --------------------------------------------------------------------

extern "C" int g_ticks_a_second;        // ticks to a second of the times shown
extern "C" BYTE DAT_00780adc;

STATIC_TEXT(DAT_00780ad8, FUN_00515350)
STATIC_TEXT(DAT_00780ad4, FUN_00515320)
STATIC_TEXT(DAT_00780ad0, FUN_005152f0)

// A time, in minutes and seconds; it returns the seconds
extern "C" int __stdcall FUN_00515150(int time, WideText *out)
{
    time /= g_ticks_a_second;
    if (time < 60) {
        START_STATIC(DAT_00780ad8, DAT_00780adc, 1, FUN_00515350)
        look_up(DAT_00780ad8, "translateResearchTreeTimeFormatSec");
        format_wide(out, DAT_00780ad8.buffer->text, time);
    } else if (time % 60) {
        START_STATIC(DAT_00780ad4, DAT_00780adc, 2, FUN_00515320)
        look_up(DAT_00780ad4, "translateResearchTreeTimeFormatMinSec");
        format_wide(out, DAT_00780ad4.buffer->text, time / 60, time % 60);
    } else {
        START_STATIC(DAT_00780ad0, DAT_00780adc, 4, FUN_005152f0)
        look_up(DAT_00780ad0, "translateResearchTreeTimeFormatMin");
        format_wide(out, DAT_00780ad0.buffer->text, time / 60);
    }
    return time;
}
