// A player's research queue (Player +0x114, its entries
// ResearchQueueEntry; src/research.h): the items queued, held, begun and done.
// The player's commands 0x116 to 0x118 (0x4c96e0) and AddResearch reach it.
#include <windows.h>
#include <string.h>
#include "player.h"

// The rate research takes time at, by the player's number of labs from 0
// to 3; more than 3 take 3's
extern "C" const float DAT_007455a4[4];

// Console variables (0x4012d0 and 0x401340 register them through 0x6f0ec0;
// 0x4027d0 clears both): research done at once, for every player or for
// those whose +0x48 is 1
extern "C" int DAT_0076bf70;
extern "C" int DAT_0076bf74;

// An entry out of the queue: the next one ready begun if it was the one
// being researched, the ones after it renumbered (inline in 0x46e170 and
// 0x46ea90)
static __forceinline void remove_entry(Player *player, int i)
{
    player->research_queue.remove_at(i);
    int current = player->research_index;
    if (i == current) {
        player->research_index = -1;
        if (player->lab_count > 0) {
            player->research_index = player->first_ready();
            if (player->research_index != -1)
                player->FUN_0046f0f0();
        }
    } else if (current > i)
        player->research_index = current - 1;
    player->renumber();
}

// An item's entry in the queue, or -1 (inline where 0x46f0a0 isn't called)
static __forceinline int find_entry(Player *player, int item)
{
    for (int i = 0; i < player->research_queue.count; i++)
        if (player->research_queue.elements[i].field_0 == item)
            return i;
    return -1;
}

// The item researched: out of the queue, into the player's research, and
// each of its parts and its +0x58 told (AddResearch's)
void Player::FUN_0046e170(int item)
{
    int i = find_entry(this, item);
    if (i != -1)
        remove_entry(this, i);
    research->FUN_00529640(item);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->FUN_004cd800(item, 1);
    field_5c->FUN_00576eb0(item);
}

// The player's command 0x152
void Player::FUN_0046e880(int item)
{
    int refused = 0;
    LS_004700b0(item, &refused);
}

// The item queued, after each item it needs that the player hasn't got
// and isn't queued, unless it or one of those is held back (the part's
// field_54). If nothing is being researched and there are labs, the first
// entry ready is begun.
int Player::LS_004700b0(int item, int *refused)
{
    int queued = 0;
    if (FUN_0046f0a0(item) != -1)
        return 0;
    int needs_refused = 0;
    ResearchItem *it = &g_parameters.items.elements[item];
    for (int i = 0; i < it->field_30; i++) {
        int need = it->field_34[i];
        if (need != item && research->field_c.index_of(need) == -1)
            queued |= LS_004700b0(it->field_34[i], &needs_refused);
    }
    if (research->field_54.index_of(item) != -1 || needs_refused) {
        *refused = 1;
        return queued;
    }
    ResearchQueueEntry entry;
    entry.field_0 = item;
    for (int level = 0; level < 4; level++)
        entry.field_c[level] = 0;
    entry.field_1c = it->FUN_00531eb0();
    entry.field_20 = entry.field_24 = rate(it->FUN_00531f20());
    research_queue.add(entry);
    if (research_index == -1 && lab_count > 0) {
        research_index = first_ready();
        if (research_index != -1)
            FUN_0046f0f0();
    }
    renumber();
    return 1;
}

// The item out of the queue (the player's command 0x117): what each part
// paid for it given back, then the items queued that need it taken out too
void Player::FUN_0046ea90(int item)
{
    int i = find_entry(this, item);
    if (i == -1)
        return;
    for (int level = 0; level < 4; level++)
        if (research_queue.elements[i].field_c[level] > 0 && parts[level])
            parts[level]->FUN_004c90d0(research_queue.elements[i].field_c[level], 8);
    remove_entry(this, i);
    FUN_0046ee30(item);
}

// The item held, or let go on (the player's command 0x118). A held entry
// isn't numbered; one let go on ahead of the one being researched is
// begun in its place.
void Player::FUN_0046ec50(int item)
{
    int i = find_entry(this, item);
    if (i == -1)
        return;
    BYTE *state = &research_queue.elements[i].field_4;
    if (*state == 0)
        *state = 1;
    else if (*state == 1) {
        *state = 0;
        if (research_index == -1 && lab_count > 0) {
            research_index = first_ready();
            if (research_index != -1)
                FUN_0046f0f0();
        } else if (research_index > i && lab_count > 0) {
            research_queue.elements[research_index].field_4 = 0;
            research_index = first_ready();
            if (research_index != -1)
                FUN_0046f0f0();
        }
    } else if (*state == 2) {
        *state = 1;
        research_index = -1;
        if (lab_count > 0) {
            research_index = first_ready();
            if (research_index != -1)
                FUN_0046f0f0();
        }
    }
    renumber();
}

// Every queued item of the player's race (or of none) that needs the item,
// out of the queue (0x46ea90, which comes back here for what needs those)
void Player::FUN_0046ee30(int item)
{
    int count = g_parameters.items.count;
    for (int other = 0; other < count; other++) {
        ResearchItem *it = &g_parameters.items.elements[other];
        if ((it->field_8 == race || it->field_8 == 0) && other != item) {
            for (int k = 0; k < it->field_30; k++)
                if (it->field_34[k] == item && find_entry(this, other) != -1)
                    FUN_0046ea90(other);
        }
    }
}

// The number of labs changed: the rate by it, each entry's times scaled by
// the new rate over the old, the payment per step of the entry being
// researched worked out again; with no labs it stops, with some and none
// being researched the first ready begins
void Player::FUN_0046ef20()
{
    float old = field_15c;
    if (lab_count <= 3)
        field_15c = DAT_007455a4[lab_count];
    else
        field_15c = DAT_007455a4[3];
    int count = research_queue.count;
    // (Lost Souls multiplies by the reciprocal first: cut to whole numbers, the order could show)
    for (int i = 0; i < count; i++) {
        research_queue.elements[i].field_20 = (int)(research_queue.elements[i].field_20 * (1.0f / old) * field_15c);
        research_queue.elements[i].field_24 = (int)(research_queue.elements[i].field_24 * (1.0f / old) * field_15c);
    }
    if (research_index != -1) {
        field_160 = 0;
        ResearchQueueEntry *entry = &research_queue.elements[research_index];
        int left = entry->field_1c - entry->field_8;
        if (entry->field_20 > 20) {
            field_168 = left / (entry->field_20 / 20);
            if (left % (entry->field_20 / 20))
                field_168 = left / (entry->field_20 / 20) + 1;
        } else
            field_168 = left;
    }
    if (lab_count == 0) {
        if (research_index != -1) {
            research_queue.elements[research_index].field_4 = 0;
            research_index = -1;
        }
    } else if (research_index == -1) {
        research_index = first_ready();
        if (research_index != -1)
            FUN_0046f0f0();
    }
}

int Player::FUN_0046f0a0(int item)
{
    return find_entry(this, item);
}

int Player::FUN_0046f0d0(int time)
{
    return rate(time);
}

// The entry chosen (field_140) begun if there are labs and its item has
// what it needs: what's left to pay spread over the twentieths of its
// time, rounded up. If it can't begin and isn't held, it waits
// and nothing is chosen.
void Player::FUN_0046f0f0()
{
    if (research_index == -1 || research_index >= research_queue.count)
        return;
    if (lab_count > 0 && ready(research_index)) {
        research_queue.elements[research_index].field_4 = 2;
        field_160 = 0;
        int left = research_queue.elements[research_index].field_1c - research_queue.elements[research_index].field_8;
        int time = research_queue.elements[research_index].field_20;
        if (time > 20) {
            field_168 = left / (time / 20);
            if (left % (time / 20))
                field_168 = left / (time / 20) + 1;
        } else
            field_168 = left;
        return;
    }
    if (research_queue.elements[research_index].field_4 != 1) {
        research_queue.elements[research_index].field_4 = 0;
        research_index = -1;
    }
}

SortedNumberArray *Player::FUN_0046eef0()
{
    return &research->field_24;
}

ResearchQueue *Player::FUN_0046ef00()
{
    return &research_queue;
}

int Player::FUN_0046ef10()
{
    return research_queue.count;
}

// The entry being researched done: out of the queue, into the player's
// research, each of its parts and its +0x58 told, and the next one ready
// begun (inline twice in 0x46f200)
static __forceinline void finish(Player *player)
{
    int item = player->research_queue.elements[player->research_index].field_0;
    player->research_queue.remove_at(player->research_index);
    player->research->FUN_00529640(item);
    for (int level = 0; level < 4; level++)
        if (player->parts[level])
            player->parts[level]->FUN_004cd800(item, 0);
    player->field_5c->FUN_00576eb0(item);
    player->research_index = player->first_ready();
    if (player->research_index != -1)
        player->FUN_0046f0f0();
    player->renumber();
}

// The research of a tick, while an entry is being researched, there are labs
// and nothing holds it (field_294). Every 20 ticks a payment (field_168, no
// more than what's left; all that's left in the entry's last 20 ticks). The
// time goes down by one, but no further than what's paid and two payments
// more would buy; when it's out and the entry is paid for the entry is done.
void Player::FUN_0046f200()
{
    if (research_index == -1 || lab_count <= 0 || field_294)
        return;
    if (!DAT_0076bf70 && !(DAT_0076bf74 && field_4c == 1)) {
        if (field_160-- <= 0) {
            field_16c = !field_16c;
            field_160 = 20;
            ResearchQueueEntry *entry = &research_queue.elements[research_index];
            if (entry->field_8 < entry->field_1c) {
                int amount = field_168;
                if (entry->field_8 + amount > entry->field_1c)
                    amount = entry->field_1c - entry->field_8;
                if (!FUN_0046f5c0(amount, entry)) {
                    field_164 = 1;
                } else {
                    field_164 = 0;
                    entry = &research_queue.elements[research_index];
                    if (entry->field_20 < field_160 - 1) {
                        int left = entry->field_1c - entry->field_8;
                        if (left > 0)
                            field_164 = !FUN_0046f5c0(left, entry);
                    }
                }
            } else {
                field_164 = 0;
            }
        }
        ResearchQueueEntry *entry = &research_queue.elements[research_index];
        int time = entry->field_24;
        if (time - (entry->field_8 + field_168 * 2) * time / entry->field_1c > entry->field_20)
            return;
        entry->field_20--;
        ResearchQueueEntry *done = &research_queue.elements[research_index];
        if (done->field_20 <= 0) {
            if (done->field_8 >= done->field_1c)
                finish(this);
            else
                done->field_20 = 0;
        }
    } else
        finish(this);
}

// One part's share of a round of a payment, by its labs: all its money if
// that's less, with a message the first time (inline in 0x46f5c0)
static __forceinline void pay_share(Player *player, int level, int round,
                                    int &amount, ResearchQueueEntry *entry,
                                    int &short_of, int &paid_in_full)
{
    if (player->field_14c[level] > 0 && player->parts[level]) {
        int share = player->field_14c[level] * round / player->lab_count;
        if (share == 0)
            share = 1;
        int money = player->parts[level]->money;
        if (money >= share) {
            paid_in_full = 1;
            player->parts[level]->pay(share, 8);
            amount -= share;
            entry->field_8 += share;
            entry->field_c[level] += share;
        } else {
            player->parts[level]->pay(money, 8);
            amount -= money;
            entry->field_8 += money;
            entry->field_c[level] += money;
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
int Player::FUN_0046f5c0(int amount, ResearchQueueEntry *entry)
{
    int short_of = 0;
    int rounds = 10;
    for (;;) {
        rounds--;
        int paid_in_full = 0;
        int round = amount;
        int level;
        if (field_16c) {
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
