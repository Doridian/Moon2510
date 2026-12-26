// A player's research queue (Player::research_queue, src/research.h): the items
// queued, held, begun, paid for and done. The player's commands for them and the
// script native AddResearch end here.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "researchlists.h"

// The rate research takes time at, by the player's number of labs from 0
// to 3; more than 3 take 3's
extern "C" const float g_research_rates[4];

// Console variables: research done at once, for every player, or for people's
// only (Player::control is 1)
extern "C" int g_research_is_instant;
extern "C" int g_human_research_is_instant;

// An entry out of the queue: the next one ready begun if it was the one
// being researched, the ones after it renumbered
static __forceinline void remove_entry(Player *player, int i)
{
    player->research_queue.remove_at(i);
    int current = player->research_index;
    if (i == current) {
        player->research_index = -1;
        if (player->lab_count > 0) {
            player->research_index = player->first_ready();
            if (player->research_index != -1)
                player->begin_research_entry();
        }
    } else if (current > i)
        player->research_index = current - 1;
    player->renumber();
}

// An item's entry in the queue, or -1
static __forceinline int find_entry(Player *player, int item)
{
    for (int i = 0; i < player->research_queue.count; i++)
        if (player->research_queue.elements[i].item_index == item)
            return i;
    return -1;
}

// The item researched: out of the queue, into the player's research, and
// each of its parts and its ResearchAi told
void Player::finish_researching(int item)
{
    int i = find_entry(this, item);
    if (i != -1)
        remove_entry(this, i);
    research->research_item(item);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->research_item_done(item, 1);
    research_ai->item_researched(item);
}

// The player's command 0x152
void Player::research_item(int item)
{
    int refused = 0;
    queue_with_needed_items(item, &refused);
}

// The item queued, after each item it needs that the player hasn't got
// and isn't queued, unless it or one of those is held back (its
// PlayerResearch::held_back_items). If nothing is being researched and there are labs, the first
// entry ready is begun.
int Player::queue_with_needed_items(int item, int *refused)
{
    int queued = 0;
    if (index_in_queue(item) != -1)
        return 0;
    int needs_refused = 0;
    ResearchItem *it = &g_parameters.items.elements[item];
    for (int i = 0; i < it->needed_item_count; i++) {
        int need = it->needed_items[i];
        if (need != item && research->researched_items.index_of(need) == -1)
            queued |= queue_with_needed_items(it->needed_items[i], &needs_refused);
    }
    if (research->held_back_items.index_of(item) != -1 || needs_refused) {
        *refused = 1;
        return queued;
    }
    ResearchQueueEntry entry;
    entry.item_index = item;
    for (int level = 0; level < 4; level++)
        entry.paid_by_part[level] = 0;
    entry.cost = it->get_cost();
    entry.time_left = entry.whole_time = rate(it->get_time());
    research_queue.add(entry);
    if (research_index == -1 && lab_count > 0) {
        research_index = first_ready();
        if (research_index != -1)
            begin_research_entry();
    }
    renumber();
    return 1;
}

// The item out of the queue: what each part
// paid for it given back, then the items queued that need it taken out too
void Player::take_out_of_queue(int item)
{
    int i = find_entry(this, item);
    if (i == -1)
        return;
    for (int level = 0; level < 4; level++)
        if (research_queue.elements[i].paid_by_part[level] > 0 && parts[level])
            parts[level]->refund(research_queue.elements[i].paid_by_part[level], 8);
    remove_entry(this, i);
    take_out_dependent_items(item);
}

// The item held, or let go on. A held entry
// isn't numbered; one let go on ahead of the one being researched is
// begun in its place.
void Player::hold_or_go_on(int item)
{
    int i = find_entry(this, item);
    if (i == -1)
        return;
    BYTE *state = &research_queue.elements[i].queue_state;
    if (*state == 0)
        *state = 1;
    else if (*state == 1) {
        *state = 0;
        if (research_index == -1 && lab_count > 0) {
            research_index = first_ready();
            if (research_index != -1)
                begin_research_entry();
        } else if (research_index > i && lab_count > 0) {
            research_queue.elements[research_index].queue_state = RESEARCH_WAITS;
            research_index = first_ready();
            if (research_index != -1)
                begin_research_entry();
        }
    } else if (*state == 2) {
        *state = 1;
        research_index = -1;
        if (lab_count > 0) {
            research_index = first_ready();
            if (research_index != -1)
                begin_research_entry();
        }
    }
    renumber();
}

// Every queued item of the player's race (or of none) that needs the item,
// out of the queue (Player::take_out_of_queue, which comes back here for what needs those)
void Player::take_out_dependent_items(int item)
{
    int count = g_parameters.items.count;
    for (int other = 0; other < count; other++) {
        ResearchItem *it = &g_parameters.items.elements[other];
        if ((it->race == race || it->race == 0) && other != item) {
            for (int k = 0; k < it->needed_item_count; k++)
                if (it->needed_items[k] == item && find_entry(this, other) != -1)
                    take_out_of_queue(other);
        }
    }
}

// The number of labs changed: the rate by it, each entry's times scaled by
// the new rate over the old, the payment per step of the entry being
// researched worked out again; with no labs it stops, with some and none
// being researched the first ready begins
void Player::labs_changed()
{
    float old = research_rate;
    if (lab_count <= 3)
        research_rate = g_research_rates[lab_count];
    else
        research_rate = g_research_rates[3];
    int count = research_queue.count;
    // (the original multiplies by the reciprocal first: cut to whole numbers, the order could show)
    for (int i = 0; i < count; i++) {
        research_queue.elements[i].time_left = (int)(research_queue.elements[i].time_left * (1.0f / old) * research_rate);
        research_queue.elements[i].whole_time = (int)(research_queue.elements[i].whole_time * (1.0f / old) * research_rate);
    }
    if (research_index != -1) {
        ticks_to_research_payment = 0;
        ResearchQueueEntry *entry = &research_queue.elements[research_index];
        int left = entry->cost - entry->paid;
        if (entry->time_left > 20) {
            research_payment = left / (entry->time_left / 20);
            if (left % (entry->time_left / 20))
                research_payment = left / (entry->time_left / 20) + 1;
        } else
            research_payment = left;
    }
    if (lab_count == 0) {
        if (research_index != -1) {
            research_queue.elements[research_index].queue_state = RESEARCH_WAITS;
            research_index = -1;
        }
    } else if (research_index == -1) {
        research_index = first_ready();
        if (research_index != -1)
            begin_research_entry();
    }
}

int Player::index_in_queue(int item)
{
    return find_entry(this, item);
}

int Player::time_at_research_rate(int time)
{
    return rate(time);
}

// The entry chosen (research_index) begun if there are labs and its item has
// what it needs: what's left to pay spread over the twentieths of its
// time, rounded up. If it can't begin and isn't held, it waits
// and nothing is chosen.
void Player::begin_research_entry()
{
    if (research_index == -1 || research_index >= research_queue.count)
        return;
    if (lab_count > 0 && ready(research_index)) {
        research_queue.elements[research_index].queue_state = RESEARCH_GOES_ON;
        ticks_to_research_payment = 0;
        int left = research_queue.elements[research_index].cost - research_queue.elements[research_index].paid;
        int time = research_queue.elements[research_index].time_left;
        if (time > 20) {
            research_payment = left / (time / 20);
            if (left % (time / 20))
                research_payment = left / (time / 20) + 1;
        } else
            research_payment = left;
        return;
    }
    if (research_queue.elements[research_index].queue_state != RESEARCH_IS_HELD) {
        research_queue.elements[research_index].queue_state = RESEARCH_WAITS;
        research_index = -1;
    }
}

SortedNumberArray *Player::get_open_items()
{
    return &research->open_items;
}

ResearchQueue *Player::get_research_queue()
{
    return &research_queue;
}

int Player::queued_item_count()
{
    return research_queue.count;
}

// The entry being researched done: out of the queue, into the player's
// research, each of its parts and its ResearchAi told, and the next one ready
// begun
static __forceinline void finish(Player *player)
{
    int item = player->research_queue.elements[player->research_index].item_index;
    player->research_queue.remove_at(player->research_index);
    player->research->research_item(item);
    for (int level = 0; level < 4; level++)
        if (player->parts[level])
            player->parts[level]->research_item_done(item, 0);
    player->research_ai->item_researched(item);
    player->research_index = player->first_ready();
    if (player->research_index != -1)
        player->begin_research_entry();
    player->renumber();
}

// The research of a tick, while an entry is being researched, there are labs
// and nothing holds it (is_research_paused). Every 20 ticks a payment (research_payment, no
// more than what's left; all that's left in the entry's last 20 ticks). The
// time goes down by one, but no further than what's paid and two payments
// more would buy; when it's out and the entry is paid for the entry is done.
void Player::tick_research()
{
    if (research_index == -1 || lab_count <= 0 || is_research_paused)
        return;
    if (!g_research_is_instant && !(g_human_research_is_instant && control == 1)) {
        if (ticks_to_research_payment-- <= 0) {
            pays_from_first_level = !pays_from_first_level;
            ticks_to_research_payment = 20;
            ResearchQueueEntry *entry = &research_queue.elements[research_index];
            if (entry->paid < entry->cost) {
                int amount = research_payment;
                if (entry->paid + amount > entry->cost)
                    amount = entry->cost - entry->paid;
                if (!pay_for_research(amount, entry)) {
                    research_payment_short = 1;
                } else {
                    research_payment_short = 0;
                    entry = &research_queue.elements[research_index];
                    if (entry->time_left < ticks_to_research_payment - 1) {
                        int left = entry->cost - entry->paid;
                        if (left > 0)
                            research_payment_short = !pay_for_research(left, entry);
                    }
                }
            } else {
                research_payment_short = 0;
            }
        }
        ResearchQueueEntry *entry = &research_queue.elements[research_index];
        int time = entry->whole_time;
        if (time - (entry->paid + research_payment * 2) * time / entry->cost > entry->time_left)
            return;
        entry->time_left--;
        ResearchQueueEntry *done = &research_queue.elements[research_index];
        if (done->time_left <= 0) {
            if (done->paid >= done->cost)
                finish(this);
            else
                done->time_left = 0;
        }
    } else
        finish(this);
}

// One part's share of a round of a payment, by its labs: all its money if
// that's less, with a message the first time (inline in Player::pay_for_research)
static __forceinline void pay_share(Player *player, int level, int round,
                                    int &amount, ResearchQueueEntry *entry,
                                    int &short_of, int &paid_in_full)
{
    if (player->labs_by_level[level] > 0 && player->parts[level]) {
        int share = player->labs_by_level[level] * round / player->lab_count;
        if (share == 0)
            share = 1;
        int money = player->parts[level]->money;
        if (money >= share) {
            paid_in_full = 1;
            player->parts[level]->pay(share, 8);
            amount -= share;
            entry->paid += share;
            entry->paid_by_part[level] += share;
        } else {
            player->parts[level]->pay(money, 8);
            amount -= money;
            entry->paid += money;
            entry->paid_by_part[level] += money;
            if (!short_of) {
                short_of = 1;
                if (player->parts[level]) {
                    if (player->parts[level]->is_base == 1)
                        player->parts[level]->say(5, 0);
                    else
                        player->parts[level]->say(4, 0);
                }
            }
        }
    }
}

// The amount paid for the entry by the player's parts, in shares by their
// labs, in rounds while some part pays its share in full (10 at most);
// whether it was all paid
int Player::pay_for_research(int amount, ResearchQueueEntry *entry)
{
    int short_of = 0;
    int rounds = 10;
    for (;;) {
        rounds--;
        int paid_in_full = 0;
        int round = amount;
        int level;
        if (pays_from_first_level) {
            for (level = 0; level < 4 && amount > 0 && round > 0; level++)
                pay_share(this, level, round, amount, entry, short_of, paid_in_full);
        } else {
            for (level = 3; level >= 0 && amount > 0 && round > 0; level--)
                pay_share(this, level, round, amount, entry, short_of, paid_in_full);
        }
        if (amount <= 0 || !paid_in_full || rounds <= 0)
            return amount == 0;
    }
}
