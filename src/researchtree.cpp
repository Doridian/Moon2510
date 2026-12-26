// The research tree's insides (src/dialog.h's ResearchTree; its small
// functions are in src/gamedialogs.cpp): the places the research items have
// in it, shown as buttons, and what the queue has of them.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"

static CountedObject *const g_null_object_pages = 0;  // 0, in .rdata
extern "C" float g_screen_scale;        // the screen's width in 640ths
extern "C" int g_hide_unusable_arrows;  // 1: buttons that can't scroll are hidden
extern "C" int g_research_tree_tips_shown;  // whether the tree has tips
extern "C" BYTE g_make_node_tip_statics;

// A tip's text, made from a place (__stdcall)
extern "C" void __stdcall research_node_tip(ResearchNode *place, WideText *out);

// Whether an item needs another and all it needs are had, or are that one
extern "C" int __stdcall are_other_needs_placed(const ResearchItem *item, int given,
                                                SortedNumberArray *placed);

// Whether an item can be at the top of the tree: all it needs are items that
// are had and need nothing but themselves (src/laterorders.cpp)
extern "C" int __stdcall are_needs_placed(const ResearchItem *item, SortedNumberArray *items);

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
        if (item == queue->elements[i].item_index)
            return i;
    }
    return -1;
}

PlaceTip *PlaceTip::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &PlaceTip::vftable);
    let_go(tip_text);
    tip_text.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

ResearchTree *ResearchTree::construct()
{
    Dialog::construct();
    start_empty(root_nodes, &ResearchNodeArray::vftable);
    start_map(nodes_by_item);
    start_array(shown_queue, &ResearchQueue::vftable);
    tree_left = 0;
    tree_top = 0;
    tree_right = 0;
    tree_bottom = 0;
    start_empty(node_buttons, &WordArray::vftable);
    start_empty(shown_nodes, &ResearchNodeArray::vftable);
    start_empty(queue_numbers, &WordArray::vftable);
    start_empty(node_tips, &TipArray::vftable);
    start_empty(node_lines, &WordArray::vftable);
    set_vftable(this, &ResearchTree::vftable);
    paused_game = 0;
    hides_scroll_buttons = g_hide_unusable_arrows;
    right_button_down = 0;
    is_dragging = 0;
    first_item = 0;
    research_stopped = 0;
    return this;
}

void ResearchTree::destruct()
{
    int i;
    set_vftable(this, &ResearchTree::vftable);
    for (i = 0; i < root_nodes.count; i++) {
        ResearchNode *place = root_nodes.elements[i];
        if (place) {
            place->destruct();
            deallocate(place);
            root_nodes.elements[i] = 0;
        }
    }
    root_nodes.set_size(0, -1, 1);
    for (i = 0; i < node_tips.count; i++) {
        if (node_tips.elements[i]) {
            if (node_tips.elements[i]->is_window_open())
                node_tips.elements[i]->close_tip();
            ControlTip *none = 0;
            set_window(node_tips.elements[i], none);
        }
    }
    node_tips.set_window_count(0, -1, 1);
    destroy_array(node_lines, &WordArray::vftable);
    set_vftable(&node_tips, &TipArray::vftable);
    if (node_tips.elements) {
        HeldReference *tip = (HeldReference *)node_tips.elements;
        for (int count = node_tips.count; count; count--, tip++)
            tip->deleting_destructor(0);
        deallocate(node_tips.elements);
        node_tips.elements = 0;
    }
    set_vftable(&node_tips, &ArrayRoot::vftable);
    destroy_array(queue_numbers, &WordArray::vftable);
    destroy_array(shown_nodes, &ResearchNodeArray::vftable);
    destroy_array(node_buttons, &WordArray::vftable);
    shown_queue.destruct();
    set_vftable(&nodes_by_item, &ItemPlaceTable::vftable);
    map_empty(nodes_by_item);
    nodes_by_item.blocks = 0;
    set_vftable(&nodes_by_item, &ArrayRoot::vftable);
    destroy_array(root_nodes, &ResearchNodeArray::vftable);
    Dialog::destruct();
}

int ResearchTree::own_mouse_moved(int x, int y, unsigned keys)
{
    if (keys & 2) {
        if (!right_button_down) {
            right_button_down = 1;
            press_x = x;
            press_y = y;
        } else if (!is_dragging) {
            if (distance(size_of(press_x - x), size_of(press_y - y))
                >= (int)(g_screen_scale * 5.0f))
                is_dragging = 1;
        }
        if (is_dragging) {
            if (size_of(y - press_y) >= node_size * 4 / 3 / 2) {
                if (y < press_y)
                    scroll_down(0);
                else {
                    if (first_row > 0) {
                        first_row--;
                        scroll(first_column, first_row);
                    }
                    refresh_scroll_buttons();
                }
                press_y = y;
            }
            if (size_of(x - press_x) >= node_size * 5 / 4 / 2) {
                if (x < press_x)
                    scroll_right(0);
                else {
                    if (first_column > 0) {
                        first_column--;
                        scroll(first_column, first_row);
                    }
                    refresh_scroll_buttons();
                }
                press_x = x;
            }
        }
        return -1;
    }
    right_button_down = 0;
    is_dragging = 0;
    return -1;
}

void ResearchTree::refresh_scroll_buttons()
{
    if (first_column > 0) {
        if (hides_scroll_buttons)
            left_button->set_shown(5);
        else
            left_button->enable(1);
    } else {
        if (hides_scroll_buttons)
            left_button->set_shown(0);
        else
            left_button->enable(0);
    }
    if (first_column + columns_shown < columns) {
        if (hides_scroll_buttons)
            right_button->set_shown(5);
        else
            right_button->enable(1);
    } else {
        if (hides_scroll_buttons)
            right_button->set_shown(0);
        else
            right_button->enable(0);
    }
    if (first_row > 0) {
        if (hides_scroll_buttons)
            up_button->set_shown(5);
        else
            up_button->enable(1);
    } else {
        if (hides_scroll_buttons)
            up_button->set_shown(0);
        else
            up_button->enable(0);
    }
    if (first_row + rows_shown < rows) {
        if (hides_scroll_buttons)
            down_button->set_shown(5);
        else
            down_button->enable(1);
    } else {
        if (hides_scroll_buttons)
            down_button->set_shown(0);
        else
            down_button->enable(0);
    }
}

STATIC_TEXT(g_research_node_tip_text, destruct_research_node_tip_text)

void ResearchTree::make_node_tip(ResearchNode *place, int column, int row)
{
    Button *shown = button(column, row);
    if (!place || !shown || !g_research_tree_tips_shown)
        return;
    START_STATIC(g_research_node_tip_text, g_make_node_tip_statics, 1, destruct_research_node_tip_text)
    research_node_tip(place, &g_research_node_tip_text);
    PlaceTip *tip = (PlaceTip *)allocate_cleared(sizeof(PlaceTip));
    if (tip) {
        tip->construct();
        set_vftable(tip, &PlaceTip::vftable);
        tip->node = place;
    } else
        tip = 0;
    tip->make_for_control(g_research_node_tip_text.buffer->text, shown, 0, 0, 0);
    int index = row * columns_shown + column;
    if (index < node_tips.count) {
        ControlTip *was = node_tips.elements[index];
        node_tips.elements[index] = tip;
        if (tip)
            tip->references++;
        if (was)
            was->give_up();
    }
}

void ResearchTree::clear_tree()
{
    int i;
    for (i = 0; i < queue_numbers.count; i++) {
        if (queue_numbers.elements[i] && node_buttons.elements[i]) {
            queue_numbers.elements[i]->close();
            queue_numbers.elements[i] = 0;
        }
    }
    for (i = 0; i < node_buttons.count; i++) {
        if (node_buttons.elements[i]) {
            node_buttons.elements[i]->close();
            node_buttons.elements[i] = 0;
            shown_nodes.elements[i] = 0;
        }
    }
    for (int n = 0; n < node_tips.count; n++) {
        if (node_tips.elements[n]) {
            if (node_tips.elements[n]->is_window_open())
                node_tips.elements[n]->close_tip();
            ControlTip *none = 0;
            set_window(node_tips.elements[n], none);
        }
    }
    for (i = 0; i < node_lines.count; i++) {
        if (node_lines.elements[i])
            node_lines.elements[i]->close();
    }
    if (node_lines.count > 0)
        node_lines.count = 0;
}

// --- laid out ------------------------------------------------------------------

// What a place is known by while they're moved
static __forceinline unsigned where(ResearchNode *place)
{
    return (place->row << 16) + place->column;
}

// last_row_under, inline
__forceinline int ResearchTree::last_row(ResearchNode *place)
{
    if (!place)
        return 0;
    int last = place->row;
    for (int i = 0; i < place->children.count; i++) {
        int row = last_row_under(place->children.elements[i]);
        if (row > last)
            last = row;
    }
    return last;
}

void ResearchTree::mark_places(ResearchNode *place, PlaceTable *taken)
{
    if (!place)
        return;
    map_at(*taken, where(place), 0)->value = 1;
    for (int i = 0; i < place->children.count; i++)
        mark_places(place->children.elements[i], taken);
}

void ResearchTree::move_up_to(ResearchNode *place, int first, PlaceTable *taken)
{
    if (!place)
        return;
    ResearchNode *above = place->parent_node;
    if (!above || (above->children.count > 0 && place != above->children.elements[0])) {
        int by = 0;
        for (int row = place->row - 1; row >= first; row--) {
            if (map_find(*taken, (row << 16) + place->column))
                break;
            by++;
        }
        for (; by > 0; by--) {
            if (move_up(place, by, taken))
                break;
        }
    }
    for (int i = 0; i < place->children.count; i++)
        move_up_to(place->children.elements[i], first, taken);
}

int ResearchTree::move_up(ResearchNode *place, int by, PlaceTable *taken)
{
    if (!place)
        return 0;
    for (int n = by; n > 0; n--) {
        if (map_find(*taken, ((place->row - n) << 16) + place->column))
            return 0;
    }
    map_remove(*taken, where(place));
    place->row -= by;
    map_at(*taken, where(place), 1)->value = 1;
    int i;
    for (i = 0; i < place->children.count; i++) {
        if (!move_up(place->children.elements[i], by, taken))
            break;
    }
    if (i < place->children.count) {
        // One under it has no room: the ones already moved go back
        for (i--; i >= 0; i--) {
            ResearchNode *under = place->children.elements[i];
            if (under) {
                map_remove(*taken, where(under));
                under->row += by;
                map_at(*taken, where(under), 1)->value = 1;
                for (int k = under->children.count - 1; k >= 0; k--)
                    move_down(under->children.elements[k], by, taken);
            }
        }
        map_remove(*taken, where(place));
        place->row += by;
        map_at(*taken, where(place), 0)->value = 1;
        return 0;
    }
    return 1;
}

void ResearchTree::move_down(ResearchNode *place, int by, PlaceTable *taken)
{
    if (!place)
        return;
    map_remove(*taken, where(place));
    place->row += by;
    map_at(*taken, where(place), 0)->value = 1;
    for (int i = place->children.count - 1; i >= 0; i--)
        move_down(place->children.elements[i], by, taken);
}

ResearchNode *ResearchTree::make_node(ResearchNode *above, int item, PlayerPart *part,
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
    map_at(nodes_by_item, item, 1)->value = place;
    place->item = item;
    place->is_done = items->index_of(item) != -1;
    if (!place->is_done) {
        int index = in_queue(queue, item);
        if (index != -1) {
            place->queue_state = queue->elements[index].queue_state;
            place->queue_place = queue->elements[index].queue_number;
            place->money_left = queue->elements[index].cost - queue->elements[index].paid;
            place->time_left = queue->elements[index].time_left;
        } else {
            place->money_left = made->get_cost();
            place->time_left = part->time_at_research_rate(made->get_time());
        }
        if (above && !above->is_done) {
            place->money_left += above->money_left;
            place->time_left += above->time_left;
        }
    }
    place->parent_node = above;
    place->column = column;
    place->row = row;
    if (row > *rows)
        *rows = row;
    if (place->column > *columns)
        *columns = place->column;
    // Those that need it, by their kind
    int count = g_parameters.items.count;
    for (int kind = 0; kind < 4; kind++) {
        for (int n = 0; n < count; n++) {
            if (n == item)
                continue;
            ResearchItem *other = &g_parameters.items.elements[n];
            if ((other->race != race && other->race) || other->research_kind != kind
                || other->needed_item_count <= 0)
                continue;
            if (other->needed_item_count == 1 ? other->needed_items[0] != item
                                     : !are_other_needs_placed(other, item, items))
                continue;
            if (hidden->index_of(n) != -1)
                continue;
            ResearchNode *under = make_node(place, n, part, race, hidden, items, queue,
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

void ResearchTree::lay_out_tree()
{
    SortedNumberArray *hidden = &g_interface->get_part()->player->research->held_back_items;
    SortedNumberArray *items = &g_interface->get_part()->player->research->researched_items;
    ResearchQueue *queue = g_interface->get_part()->get_research_queue();
    int race = g_interface->get_part()->player->race;
    int count = g_parameters.items.count;
    int columns = 0, rows = 0, row = 0;
    for (int kind = 0; kind < 4; kind++) {
        for (int n = 0; n < count; n++) {
            ResearchItem *item = &g_parameters.items.elements[n];
            if ((item->race == race || !item->race) && item->research_kind == kind
                && are_needs_placed(item, items) && hidden->index_of(n) == -1) {
                rows = row;
                ResearchNode *place =
                    make_node(0, n, g_interface->get_part(), race, hidden, items, queue,
                              0, row, &columns, &rows);
                if (place) {
                    int size = root_nodes.count;
                    root_nodes.set_size(size + 1, -1, 1);
                    root_nodes.elements[size] = place;
                    row = rows + 1;
                }
            }
        }
    }
    this->columns = columns + 1;
    this->rows = rows + 1;
    PlaceTable taken;
    start_map(taken);
    int i;
    for (i = 0; i < root_nodes.count; i++) {
        ResearchNode *place = root_nodes.elements[i];
        if (place) {
            map_at(taken, where(place), 1)->value = 1;
            for (int k = 0; k < place->children.count; k++)
                mark_places(place->children.elements[k], &taken);
        }
    }
    int first = 0;
    for (i = 0; i < root_nodes.count; i++) {
        move_up_to(root_nodes.elements[i], first, &taken);
        first = last_row(root_nodes.elements[i]) + 1;
    }
    this->rows = first;
    shown_queue.copy(g_interface->get_part()->get_research_queue());
    set_vftable(&taken, &PlaceTable::vftable);
    if (taken.buckets) {
        for (unsigned n = 0; n < taken.bucket_count; n++) {
            for (PlaceTable::Entry *entry = taken.buckets[n]; entry; entry = entry->next)
                ;
        }
        deallocate(taken.buckets);
    }
    taken.buckets = 0;
    taken.count = 0;
    taken.free_entries = 0;
    taken.blocks->free_chain();
}

// --- the queue ------------------------------------------------------------------

void ResearchTree::refresh_queue_called()
{
    refresh_queue();
}

void ResearchTree::refresh_queue()
{
    ResearchQueue *queue = g_interface->get_part()->get_research_queue();
    if (queue->count != shown_queue.count) {
        SortedNumberArray *items = &g_interface->get_part()->player->research->researched_items;
        ResearchQueue *now = g_interface->get_part()->get_research_queue();
        for (int i = 0; i < root_nodes.count; i++) {
            ResearchNode *&place = root_nodes.elements[i];
            refresh_node(place, g_interface->get_part(), items, now);
        }
        shown_queue.copy(queue);
    } else if (queue->elements && shown_queue.elements
               && memcmp(queue->elements, shown_queue.elements,
                         shown_queue.count * sizeof(ResearchQueueEntry)))
        mark_queue_changes(queue);
}

void ResearchTree::mark_queue_changes(ResearchQueue *queue)
{
    int count = queue->count;
    for (int i = 0; i < count; i++) {
        ResearchQueueEntry *was = &shown_queue.elements[i];
        ResearchQueueEntry *now = &queue->elements[i];
        if (now->queue_state != was->queue_state || now->paid != was->paid
            || now->time_left != was->time_left || now->queue_number != was->queue_number) {
            *was = *now;
            ItemPlaceTable::Entry *entry = map_find(nodes_by_item, shown_queue.elements[i].item_index);
            if (entry) {
                ResearchNode *place = entry->value;
                if (place) {
                    SortedNumberArray *items =
                        &g_interface->get_part()->player->research->researched_items;
                    refresh_node(place, g_interface->get_part(), items, queue);
                }
            }
        }
    }
}

void ResearchTree::refresh_node(ResearchNode *place, PlayerPart *part,
                                SortedNumberArray *items, ResearchQueue *queue)
{
    if (!place)
        return;
    int done = items->index_of(place->item) != -1;
    if (done != place->is_done) {
        place->is_done = done;
        place->needs_drawing = 1;
    }
    int cost, time, state, number;
    if (!place->is_done) {
        int index = in_queue(queue, place->item);
        if (index != -1) {
            ResearchQueueEntry *entry = &queue->elements[index];
            state = entry->queue_state;
            cost = entry->cost - entry->paid;
            number = entry->queue_number;
            time = entry->time_left;
        } else {
            state = number = -1;
            ResearchItem *item = &g_parameters.items.elements[place->item];
            cost = item->get_cost();
            time = part->time_at_research_rate(item->get_time());
        }
        ResearchNode *above = place->parent_node;
        if (above && !above->is_done) {
            cost += above->money_left;
            time += above->time_left;
        }
    } else {
        cost = 0;
        time = 0;
        number = -1;
        state = -1;
    }
    if (time != place->time_left) {
        place->time_left = time;
        place->needs_drawing = 1;
    }
    if (cost != place->money_left) {
        place->money_left = cost;
        place->needs_drawing = 1;
    }
    if (state != place->queue_state) {
        place->queue_state = state;
        place->needs_drawing = 1;
    }
    if (number != place->queue_place) {
        place->queue_place = number;
        place->needs_drawing = 1;
        if (place->shown_column != -1) {
            int index = place->shown_row * columns_shown + place->shown_column;
            if (index < queue_numbers.count && queue_numbers.elements[index]) {
                WideText text;
                text.init();
                if (place->queue_place != -1)
                    format_wide(&text, L"%d", place->queue_place);
                queue_numbers.elements[place->shown_row * columns_shown + place->shown_column]
                    ->set_text(&text);
                drop_text(text);
            }
        }
    }
    for (int i = 0; i < place->children.count; i++)
        refresh_node(place->children.elements[i], part, items, queue);
}

// --- the times --------------------------------------------------------------------

extern "C" int g_ticks_a_second;        // ticks to a second of the times shown
extern "C" BYTE g_research_tree_time_text_statics;

STATIC_TEXT(g_research_tree_time_format_sec_text, destruct_research_tree_time_format_sec_text)
STATIC_TEXT(g_research_tree_time_format_min_sec_text, destruct_research_tree_time_format_min_sec_text)
STATIC_TEXT(g_research_tree_time_format_min_text, destruct_research_tree_time_format_min_text)

// A time, in minutes and seconds; it returns the seconds
extern "C" int __stdcall research_tree_time_text(int time, WideText *out)
{
    time /= g_ticks_a_second;
    if (time < 60) {
        START_STATIC(g_research_tree_time_format_sec_text, g_research_tree_time_text_statics, 1,
                     destruct_research_tree_time_format_sec_text)
        look_up(g_research_tree_time_format_sec_text, "translateResearchTreeTimeFormatSec");
        format_wide(out, g_research_tree_time_format_sec_text.buffer->text, time);
    } else if (time % 60) {
        START_STATIC(g_research_tree_time_format_min_sec_text, g_research_tree_time_text_statics, 2,
                     destruct_research_tree_time_format_min_sec_text)
        look_up(g_research_tree_time_format_min_sec_text, "translateResearchTreeTimeFormatMinSec");
        format_wide(out, g_research_tree_time_format_min_sec_text.buffer->text, time / 60, time % 60);
    } else {
        START_STATIC(g_research_tree_time_format_min_text, g_research_tree_time_text_statics, 4,
                     destruct_research_tree_time_format_min_text)
        look_up(g_research_tree_time_format_min_text, "translateResearchTreeTimeFormatMin");
        format_wide(out, g_research_tree_time_format_min_text.buffer->text, time / 60);
    }
    return time;
}
