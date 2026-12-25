// The harness's orders for the production records (hook/records.h). All of
// the game's functions are called through their own addresses
// (tools/hook.py, through_original), so a run of the original runs only it.
#include <windows.h>
#include "records.h"
#include "orders.h"
#include "../src/production.h"
#include "../src/research.h"
#include "../src/params.h"
#include "../src/stream.h"

// A record put into or taken out of the kept designs of an index
// (GameInterface::switch_later_record_of_race's)
extern "C" void __stdcall switch_later_record(int index, const ProductionRecord *record);

static int word(const BYTE *params, int i)
{
    const BYTE *b = params + 4 * i;
    return (int)(b[0] | (DWORD)b[1] << 8 | (DWORD)b[2] << 16 | (DWORD)b[3] << 24);
}

static void answer(int value)
{
    orders_answer(&value, sizeof value);
}

// The record without its addresses
static void answer_record(const ProductionRecord &r)
{
    answer(r.record_id);
    answer(r.product);
    answer((int)r.kind_flags);
    answer(r.build_ticks);
    answer(r.cost);
    answer(r.shield);
    orders_answer(&r.script_id, sizeof r.script_id);
    orders_answer(r.places, sizeof r.places);
    orders_answer(r.record_name.buffer->text, r.record_name.buffer->length * sizeof(WCHAR));
}

// The word a design's field is changed to: -1 keeps it, -2 empties it
static void change(int &field, int to)
{
    if (to != -1)
        field = to == -2 ? -1 : to;
}

static void design(Player *player, bool added, const BYTE *params, GridObject *target)
{
    ProductionRecord record;
    int id = word(params, 0);
    if (id == -1) {
        CActive *unit = target && is_unit(target) ? static_cast<CActive *>(target)
                                                         : NULL;
        record.construct_from_unit(unit);
        // left as it was in memory for a unit; the empty record's is set
        static const GUID none = { 0 };
        if (unit)
            record.script_id = none;
        answer_record(record);
    } else {
        record.construct();
        const ProductionRecord *from = player->research->record_by_id(id);
        if (!from) {
            answer(-1);
            record.destruct_called();
            return;
        }
        record.assign_called(from);
    }
    change(record.product, word(params, 1));
    change(record.shield, word(params, 2));
    change(record.places[0].equipment, word(params, 3));
    change(record.places[0].entry_in_equipment, word(params, 4));
    if (added) {
        record.record_id = -1;
        record.record_name.release();   // its name made from its entries (name_of_record)
        record.record_name.init();
        player->add_design(&record);
    } else
        player->change_design(&record);
    answer_record(record);
    record.destruct_called();
}

static void ask(Player *player, int id)
{
    PlayerResearch *research = player->research;
    const ProductionRecord *record = research->record_by_id(id);
    int i, a = 0, b = 0, c = 0, d = 0;
    if (!record) {
        answer(-1);
        return;
    }
    // The player's own entry for each of the record's, and what they add up to
    answer(research->best_chassis(record->product));
    for (i = 0; i < 4; i++)
        if (record->places[i].equipment != -1)
            answer(research->best_part(record->places[i].equipment));
    int e = 0;
    research->get_record_weapon_values(record, &a, &b, &c, &d, &e);
    answer(e);
    answer(a);
    answer(b);
    answer(c);
    answer(d);
    // The record as each player could make it
    for (i = 0; i < 16; i++) {
        if (!g_players[i] || !g_players[i]->research)
            continue;
        ProductionRecord made;
        made.construct();
        answer(PlayerResearch::improve_record(g_players[i]->research, record, &made));
        answer_record(made);
        made.destruct_called();
    }
    // The equipment that fits each of its places
    NumberArray fits;
    fits.construct();
    const ParameterValue *entry = g_parameters.values(record->product);
    for (i = 0; i < 4; i++) {
        research->list_fitting_equipment(entry[27 + i].word, &fits);
        answer(fits.count);
        orders_answer(fits.elements, fits.count * sizeof *fits.elements);
    }
    if (fits.elements)
        deallocate(fits.elements);
    // A design from it and back
    VehicleDesign design;
    design.construct_from_record(record);
    answer(const_cast<ProductionRecord *>(record)->makes_design(&design));
    const ProductionRecord *like = research->record_like_design(&design);
    answer(like ? like->record_id : -1);
    ProductionRecord back;
    back.construct_from_design(&design);
    answer_record(back);
    back.destruct_called();
    design.design_name.release();
    // Among the kept designs, put there, and taken out again
    answer(is_record_kept(0, record));
    switch_later_record(0, record);
    answer(is_record_kept(0, record));
    switch_later_record(0, record);
    answer(is_record_kept(0, record));
}

// Memory being written, then read
class Memory {
public:
    Memory() : data(NULL), size(0) {}
    ~Memory()
    {
        if (data)
            deallocate(data);
    }
    void write()
    {
        stream.construct_opened(&data, &size, MODE_WRITE, 0, 0x10000);
    }
    void read()
    {
        stream.construct_opened(&data, &size, MODE_READ, -1, 0);
    }
    void close()
    {
        answer(stream.status);
        stream.destruct_called();
    }
    void written()
    {
        close();
        answer(size);
        orders_answer(data, size);
    }

    BufferStream stream;
    unsigned char *data;
    int size;
};

// Each list of the records written, read into an empty one, and that written
static void stream_records(PlayerResearch *research)
{
    for (int i = 0; i < 4; i++) {
        Memory first, second;
        ProductionRecordArray *own = &research->records[i];
        first.write();
        answer(own->write(&first.stream));
        first.written();
        ProductionRecordArray copy;
        ProductionRecordArray *read = &copy;
        copy.construct();
        first.read();
        answer(read->read(&first.stream));
        first.close();
        for (int k = 0; k < copy.count; k++)
            answer_record(copy.elements[k]);
        second.write();
        answer(read->write(&second.stream));
        second.written();
        copy.destruct_called();
    }
}

// The database written, read into an empty one, and into the same again: the
// entries and items read then are copied after the others (a second .par
// file's), and their names are there twice (ParameterDatabase::index_entry_names's 0). That one is
// written and then destroyed.
static void stream_params()
{
    Memory first, second;
    ParameterDatabase *own = &g_parameters;
    first.write();
    answer(own->write(&first.stream));
    first.written();
    // room for one: an object of ours would need vtables for its members
    static DWORD room[sizeof(ParameterDatabase) / sizeof(DWORD)];
    ParameterDatabase &copy = *(ParameterDatabase *)room;
    ParameterDatabase *read = &copy;
    copy.construct();
    for (int i = 0; i < 2; i++) {
        first.read();
        answer(read->read(&first.stream));
        first.close();
        answer(copy.groups.count);
        answer(copy.items.count);
    }
    second.write();
    answer(read->write(&second.stream));
    second.written();
    answer(copy.index_entry_names());
    copy.destruct_called();
}

bool record_order(WORD type, const BYTE *params, WORD number, GridObject *target)
{
    if (type < ENABLED || type > RECORD_ADDED)
        return false;
    Player *player = number < 16 ? g_players[number] : NULL;
    if (!player || !player->research)
        return true;
    switch (type) {
    case RECORD_ADDED:
    case RECORD_CHANGED:
        design(player, type == RECORD_ADDED, params, target);
        break;
    case RECORD_ASKED:
        ask(player, word(params, 0));
        break;
    case STREAMED:
        if (word(params, 0))
            stream_params();
        else
            stream_records(player->research);
        break;
    case ENABLED: {
        int id = word(params, 1);
        if (word(params, 0) == 0)
            player->enable_research(g_parameters.items.elements[id].name, word(params, 2));
        else if (word(params, 0) == 2)
            player->finish_researching(id);
        else
            for (int level = 0; level < 4; level++)
                if (player->parts[level])
                    player->enable_building(level, g_parameters.groups.elements[id >> 16]
                                                    .entries[id & 0xffff].name,
                                            word(params, 2));
        break;
    }
    }
    return true;
}
