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

// A record put into or taken out of the kept designs of an index (0x48e350's)
extern "C" void __stdcall FUN_005271d0(int index, const Class_00732cc0 *record);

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
static void answer_record(const Class_00732cc0 &r)
{
    answer(r.field_4);
    answer(r.field_8);
    answer((int)r.field_c);
    answer(r.field_10);
    answer(r.field_14);
    answer(r.field_18);
    orders_answer(&r.field_1c, sizeof r.field_1c);
    orders_answer(r.field_2c, sizeof r.field_2c);
    orders_answer(r.field_4c.field_0->field_c, r.field_4c.field_0->field_8);
}

// The word a design's field is changed to: -1 keeps it, -2 empties it
static void change(int &field, int to)
{
    if (to != -1)
        field = to == -2 ? -1 : to;
}

static void design(Class_00730a1c *player, bool added, const BYTE *params, GridObject *target)
{
    Class_00732cc0 record;
    int id = word(params, 0);
    if (id == -1) {
        Class_0072b6fc *unit = target && is_unit(target) ? static_cast<Class_0072b6fc *>(target)
                                                         : NULL;
        record.FUN_004b92c0(unit);
        // left as it was in memory for a unit; the empty record's is set
        static const GUID none = { 0 };
        if (unit)
            record.field_1c = none;
        answer_record(record);
    } else {
        record.FUN_004b9140();
        const Class_00732cc0 *from = player->field_54->FUN_0052d3a0(id);
        if (!from) {
            answer(-1);
            record.FUN_004b9460();
            return;
        }
        record.FUN_004d1fd0(from);
    }
    change(record.field_8, word(params, 1));
    change(record.field_18, word(params, 2));
    change(record.field_2c[0].field_0, word(params, 3));
    change(record.field_2c[0].field_4, word(params, 4));
    if (added) {
        record.field_4 = -1;
        record.field_4c.release();      // its name made from its entries (0x52b650)
        record.field_4c.init();
        player->FUN_0046f830(&record);
    } else
        player->FUN_0046f870(&record);
    answer_record(record);
    record.FUN_004b9460();
}

static void ask(Class_00730a1c *player, int id)
{
    Class_00735134 *research = player->field_54;
    const Class_00732cc0 *record = research->FUN_0052d3a0(id);
    int i, a = 0, b = 0, c = 0, d = 0;
    if (!record) {
        answer(-1);
        return;
    }
    // The player's own entry for each of the record's, and what they add up to
    answer(research->FUN_0052c1a0(record->field_8));
    for (i = 0; i < 4; i++)
        if (record->field_2c[i].field_0 != -1)
            answer(research->FUN_0052c0d0(record->field_2c[i].field_0));
#ifdef LOSTSOULS
    int e = 0;
    research->FUN_0052b390(record, &a, &b, &c, &d, &e);
    answer(e);
#else
    research->FUN_0052b390(record, &a, &b, &c, &d);
#endif
    answer(a);
    answer(b);
    answer(c);
    answer(d);
    // The record as each player could make it
    for (i = 0; i < 16; i++) {
        if (!DAT_00767a6c[i] || !DAT_00767a6c[i]->field_54)
            continue;
        Class_00732cc0 made;
        made.FUN_004b9140();
        answer(Class_00735134::FUN_005277b0(DAT_00767a6c[i]->field_54, record, &made));
        answer_record(made);
        made.FUN_004b9460();
    }
    // The equipment that fits each of its places
    Class_0072b6a0 fits;
    fits.FUN_00431550();
    const Type_00550230 *entry = DAT_00767ac0.values(record->field_8);
    for (i = 0; i < 4; i++) {
        research->FUN_0052d460(entry[27 + i].word, &fits);
        answer(fits.field_8);
        orders_answer(fits.field_4, fits.field_8 * sizeof *fits.field_4);
    }
    if (fits.field_4)
        FUN_0071e2bc(fits.field_4);
    // A design from it and back
    Type_004b9770 design;
    design.FUN_004b97c0(record);
    answer(const_cast<Class_00732cc0 *>(record)->FUN_004b9700(&design));
    const Class_00732cc0 *like = research->FUN_0052d280(&design);
    answer(like ? like->field_4 : -1);
    Class_00732cc0 back;
    back.FUN_004b9210(&design);
    answer_record(back);
    back.FUN_004b9460();
    design.field_68.release();
    // Among the kept designs, put there, and taken out again
    answer(FUN_005273f0(0, record));
    FUN_005271d0(0, record);
    answer(FUN_005273f0(0, record));
    FUN_005271d0(0, record);
    answer(FUN_005273f0(0, record));
}

// Memory being written, then read
class Memory {
public:
    Memory() : data(NULL), size(0) {}
    ~Memory()
    {
        if (data)
            FUN_0071e2bc(data);
    }
    void write()
    {
        stream.FUN_006f5250(&data, &size, MODE_WRITE, 0, 0x10000);
    }
    void read()
    {
        stream.FUN_006f5250(&data, &size, MODE_READ, -1, 0);
    }
    void close()
    {
        answer(stream.field_8);
        stream.FUN_006f52f0();
    }
    void written()
    {
        close();
        answer(size);
        orders_answer(data, size);
    }

    Class_0073d0a0 stream;
    unsigned char *data;
    int size;
};

// Each list of the records written, read into an empty one, and that written
static void stream_records(Class_00735134 *research)
{
    for (int i = 0; i < 4; i++) {
        Memory first, second;
        Class_00735110 *own = &research->field_260[i];
        first.write();
        answer(own->FUN_00527e90(&first.stream));
        first.written();
        Class_00735110 copy;
        Class_00735110 *read = &copy;
        copy.construct();
        first.read();
        answer(read->FUN_00527d10(&first.stream));
        first.close();
        for (int k = 0; k < copy.field_8; k++)
            answer_record(copy.field_4[k]);
        second.write();
        answer(read->FUN_00527e90(&second.stream));
        second.written();
        copy.FUN_0052e290();
    }
}

// The database written, read into an empty one, and into the same again: the
// entries and items read then are copied after the others (a second .par
// file's), and their names are there twice (0x4ba3d0's 0). That one is
// written and then destroyed.
static void stream_params()
{
    Memory first, second;
    Class_00732cd4 *own = &DAT_00767ac0;
    first.write();
    answer(own->FUN_004ba360(&first.stream));
    first.written();
    // room for one: an object of ours would need vtables for its members
    static DWORD room[sizeof(Class_00732cd4) / sizeof(DWORD)];
    Class_00732cd4 &copy = *(Class_00732cd4 *)room;
    Class_00732cd4 *read = &copy;
    copy.FUN_004b9930();
    for (int i = 0; i < 2; i++) {
        first.read();
        answer(read->FUN_004ba160(&first.stream));
        first.close();
        answer(copy.field_4.field_8);
        answer(copy.field_18.field_8);
    }
    second.write();
    answer(read->FUN_004ba360(&second.stream));
    second.written();
    answer(copy.FUN_004ba3d0());
    copy.FUN_004b9c00();
}

bool record_order(WORD type, const BYTE *params, WORD number, GridObject *target)
{
    if (type < ENABLED || type > RECORD_ADDED)
        return false;
    Class_00730a1c *player = number < 16 ? DAT_00767a6c[number] : NULL;
    if (!player || !player->field_54)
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
            stream_records(player->field_54);
        break;
    case ENABLED: {
        int id = word(params, 1);
        if (word(params, 0) == 0)
            player->FUN_00473380(DAT_00767ac0.field_18.field_4[id].field_1c, word(params, 2));
        else if (word(params, 0) == 2)
            player->FUN_0046e170(id);
        else
            for (int level = 0; level < 4; level++)
                if (player->field_8[level])
                    player->FUN_004733d0(level, DAT_00767ac0.field_4.field_4[id >> 16]
                                                    .field_10[id & 0xffff].field_4,
                                         word(params, 2));
        break;
    }
    }
    return true;
}
