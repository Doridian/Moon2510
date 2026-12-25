// The files sent from machine to machine: maps and archives that a player
// lacks. A part goes with the turns' messages (PART_FILE, docs/NETPLAY.md);
// the next follows once the connection says that the last has gone. One
// machine is sent one file at a time.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "scripttypes.h"
#include "turnlink.h"
#include "setsize.h"
#include "index.h"
#ifdef PORT
#include "../port/runtime/received.h"
#include "../port/runtime/samegame.h"
#endif

extern "C" SessionMachineArray g_session_players;  // the machines
extern "C" DWORD g_own_player;              // this one
extern "C" int g_file_part_size;            // a part's most bytes
extern "C" DWORD g_file_part_timeout;       // how long one may take, in milliseconds
extern "C" unsigned __int64 g_stalled_transfer_limit;  // and how long none may go, for the transfer to end
extern "C" HINSTANCE g_instance;            // the texts' module
extern "C" const char g_temporary_prefix[];  // the temporary files' names begin so

#include "turnparts.h"

#ifdef PORT
enum { PARTS_MOST = 0x4000 };       // that a file may have: 128 MB
#endif
// A part of a file as it's sent
struct FilePart {
    int size;                       // the size, this counted
    int message;                    // PART_FILE
    int transfer_number;            // the transfer's number
    int parts_before;               // the parts before it
    int parts_so_far;               // and with it, -1 with the last
};

__forceinline FileSending *FileSending::construct()
{
    Counted::construct();
    path.buffer = 0;
    path.init();
    temporary_path.buffer = 0;
    temporary_path.init();
    file = 0;
    set_vftable(this, &vftable);
    return this;
}

FileSending *FileSending::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (file)
        file->deleting_destructor(1);
    file = 0;
#ifdef PORT                                 // the original leaves what didn't come whole in the temporary directory
    if (temporary_path.buffer->length)
        DeleteFileA(temporary_path.buffer->text);
#endif
    temporary_path.destroy();
    path.destroy();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

__forceinline void destruct_elements(HeldObject<FileSending> *elements, int count)
{
    destroy_held(elements, count);
}
void TransferArray::set_size(int size, int grow, int release)
{
    array_set_size((HeldObjects<FileSending, FileSending> *)this, size, grow, release);
}

class TransferArrayBase { public: static const Vftable vftable; };
TransferArray *TransferArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &TransferArrayBase::vftable);
    if (elements) {
        FileSending **file = elements;
        for (int count = this->count; count; count--, file++)
            if (*file)
                (*file)->less();
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

static __forceinline FileSending *new_transfer()
{
    FileSending *file = (FileSending *)allocate_cleared(sizeof(FileSending));
    return file ? file->construct() : 0;
}

// MFC's Add
static __forceinline void add_transfer(FileSending *file)
{
    int index = g_transfers.count;
    if (index >= g_transfers.count)
        g_transfers.set_size(index + 1, -1, 1);
    FileSending **slot = &g_transfers.elements[index];
    FileSending *old = *slot;
    *slot = file;
    file->more();
    if (old)
        old->less();
}

extern "C" int __stdcall send_open_file(FileStream *file, int player);

// A file, by its id, sent to a player, by its index: the transfer's number
extern "C" int __stdcall send_file_to_player(const GUID *id, int player)
{
#ifdef PORT                                 // whoever asks
    if (!moon_sends_files)
        return -1;
#endif
    ByteText name;
    ByteText path;
    int made = 0;                   // which of the two there are
    FileStream *file = (FileStream *)allocate_cleared(sizeof(FileStream));
    if (file) {
        g_index.name_of_id(&name, id);
        made = 3;
        file = file->construct_opened(find_file_path(&path, name.buffer->text)->buffer->text,
                                      MODE_READ, 0, -1);
    }
    if (made & 2)
        path.destroy();
    if (made & 1)
        name.destroy();
    if (!file)
        return -1;
    return send_open_file(file, player);
}

// The same with the file open; player 0 is the host, less all
extern "C" int __stdcall send_open_file(FileStream *file, int player)
{
    FileSending *transfer = new_transfer();
    transfer->file = file;
    transfer->machine = player < 0 ? 0 : player == 0 ? 1 : g_session_players.elements[player].number;
    transfer->message_on_way = 0;
    transfer->parts_done = -1;
    transfer->number = 1;
    for (int i = g_transfers.count - 1; i >= 0; i--) {
        if (g_transfers.elements[i]->message_on_way != -1) {
            transfer->number = g_transfers.elements[i]->number + 1;
            break;
        }
    }
    add_transfer(transfer);
    int number = transfer->number;
    transfer->less();
    return number;
}

// One that was asked for begins: all that can go on do
extern "C" int __stdcall begin_transfer(int number)
{
    int i;
    for (i = 0; i < g_transfers.count; i++)
        if (g_transfers.elements[i]->number == number && g_transfers.elements[i]->message_on_way == 0)
            break;
#ifdef PORT                                 // a number that somebody made up: the original goes past the end
    if (i == g_transfers.count)
        return 0;
#endif
    g_transfers.elements[i]->parts_done = 0;
    while (FileSending *file = next_transfer_to_send()) {
        if (send_next_file_part(file) <= 0) {
            tell_transfer_progress(file->number, g_own_player, 0);
            for (i = 0; i < g_transfers.count; i++) {
                if (g_transfers.elements[i] == file) {
                    if (i < g_transfers.count)
                        remove_file(i);
                    break;
                }
            }
        }
    }
    return 1;
}

// A bit for a machine, by its index; all for none
static __forceinline WORD machine_bit(DWORD id)
{
    if (id == 0)
        return 0xffff;
    BYTE index = 0xff;
    for (int i = 0; i < g_session_players.count; i++) {
        if (g_session_players.elements[i].number == id) {
            index = (BYTE)i;
            break;
        }
    }
    return (WORD)(1 << (index & 0x1f));
}

extern "C" FileSending *__stdcall next_transfer_to_send()
{
    WORD busy = 0;
    int i;
    for (i = 0; i < g_transfers.count; i++) {
        FileSending *file = g_transfers.elements[i];
        if (file->message_on_way != 0 && file->message_on_way != -1)
            busy |= machine_bit(file->machine);
    }
    for (i = g_session_players.count; i < 16; i++)
        busy |= 1 << i;
    if (busy == 0xffff)
        return 0;
    for (i = 0; i < g_transfers.count; i++) {
        FileSending *file = g_transfers.elements[i];
        if (file->message_on_way == 0 && file->parts_done == 0 && !(machine_bit(file->machine) & busy))
            return file;
    }
    return 0;
}

// A file from another player awaited under a transfer's number, by a name or 0
extern "C" int __stdcall await_file(int number, int machine, const char *name)
{
#ifdef PORT
    if (!moon_sends_files)
        return 0;
#endif
    char directory[MAX_PATH];
    char path[MAX_PATH];
    GetTempPathA(MAX_PATH, directory);
    GetTempFileNameA(directory, g_temporary_prefix, 0, path);
    FileSending *transfer = new_transfer();
    if (!name)
        name = g_empty_text;
#ifdef PORT                                 // the name comes from the host: a new one of this machine's instead
    if (!moon_path_stays_inside(name))
        name = g_empty_text;
#endif
    transfer->path.assign(name);
    transfer->temporary_path.assign(path);
    FileStream *file = (FileStream *)allocate_cleared(sizeof(FileStream));
    transfer->file = file ? file->construct_opened(path, MODE_WRITE, 0, -1) : 0;
    transfer->machine = machine;
    transfer->message_on_way = -1;
    transfer->number = number;
    transfer->parts_done = 0;
    add_transfer(transfer);
    transfer->less();
    return 1;
}

extern "C" int __stdcall send_next_file_part(FileSending *file)
{
    if (file->parts_done == -1)
        return 0;
    int size = 0;
    BYTE *bytes = 0;
    BufferStream memory;
    memory.construct_opened(&bytes, &size, MODE_WRITE, -1, 0);
    char c;
    while (file->file && file->file->good() && memory.good() && size <= g_file_part_size
           && file->file->read_byte(&c)->good())
        memory.write_byte(c);
    if (file->file
        && (file->file->good() || file->file->status & STATUS_END)) {
        memory.own_finish();
        FilePart *part = (FilePart *)allocate_cleared(size + sizeof(FilePart));
        part->size = size + sizeof(FilePart);
        part->message = PART_FILE;
        part->transfer_number = file->number;
        part->parts_before = file->parts_done;
        part->parts_so_far = file->file->good() ? ++file->parts_done : (file->parts_done = -1);
        memcpy(part + 1, bytes, size);
        if (g_turn_transport->SendEx(g_own_player, file->machine, 0x201, (const BYTE *)part,
                                     size + sizeof(FilePart), 0, g_file_part_timeout, 0,
                                     &file->message_on_way)
            == (LONG)0x8000000a) {              // on its way
            if (part->parts_so_far == -1)
                file->file->finish();
            deallocate(part);
            file->last_progress_time = time_now();
            memory.destruct_called();
            return 1;
        }
        deallocate(part);
    }
    memory.destruct_called();
    return -1;
}

// A part put in the file; with the last, that is put where it belongs and
// given to the index. 0 if it isn't good
extern "C" int __stdcall take_file_part(FileSending *file, const BYTE *part, int size)
{
#ifdef PORT                                 // the original takes any part, and as much as there comes
    const int *counts = (const int *)part;      // the parts before this one, and with it, or -1
    // (a stream's buffer more than a part's most, as send_next_file_part makes them)
    if (size < 8 || size - 8 > g_file_part_size + 0x400 || counts[0] != file->parts_done || counts[0] < 0
        || counts[0] >= PARTS_MOST || counts[1] != -1 && counts[1] != counts[0] + 1)
        return 0;
#endif
    size -= 8;
    BYTE *bytes = (BYTE *)part + 8;
    BufferStream memory;
    memory.construct_opened(&bytes, &size, MODE_READ, -1, 0);
    char c;
    while (memory.good() && file->file->good() && memory.read_byte(&c)->good())
        file->file->write_byte(c);
    if (!file->file->good() || !(memory.status & STATUS_END)) {
        memory.destruct_called();
        return 0;
    }
    file->parts_done = ((const int *)part)[1];
    if (file->parts_done == -1) {
        file->file->finish();
        if (file->path.buffer->length == 0) {
            // A new name of its own
            char text[255];
            char other[255];
            unsigned length = LoadStringA(g_instance, 0x1e00, text, 255);
            ByteText directory;
            directory.make(text, length);
            length = LoadStringA(g_instance, 0x1e01, other, 255);
            ByteText pattern;
            pattern.make(other, length);
            ByteText path;
            join_path_called(&path, directory.buffer->text, pattern.buffer->text);
            pattern.destroy();
            directory.destroy();
            ByteText name;
            g_index.next_numbered_name(&name, path.buffer->text);
            file->path.ref(&name);
            name.destroy();
            path.destroy();
        }
        ByteText root;
        ByteText full;
        root.copy(&g_index.data_directory);
        make_directories_called(join_strings(&full, &root, &file->path)->buffer->text);
        full.destroy();
        root.destroy();
        root.copy(&g_index.data_directory);
        bool failed = !CopyFileA(file->temporary_path.buffer->text,
                                 join_strings(&full, &root, &file->path)->buffer->text, 0);
        full.destroy();
        root.destroy();
        if (failed) {
            file->parts_done = 0;
            memory.destruct_called();
            return 0;
        }
        DeleteFileA(file->temporary_path.buffer->text);
        root.copy(&g_index.data_directory);
        g_index.add_file(root.buffer->text, file->path.buffer->text);
        root.release();
    }
    memory.destruct_called();
    return 1;
}

extern "C" int __stdcall give_up_transfer(int number, int machine);

// Those that haven't gone on for too long given up; whether any was
extern "C" int __stdcall give_up_stalled_transfers()
{
    int any = 0;
    for (int i = g_transfers.count - 1; i >= 0; i--) {
        if (g_transfers.elements[i]->message_on_way != 0 && g_transfers.elements[i]->message_on_way != -1
            && time_now() - g_transfers.elements[i]->last_progress_time > g_stalled_transfer_limit) {
            tell_transfer_progress(g_transfers.elements[i]->number, g_own_player, 0);
            any |= give_up_transfer(g_transfers.elements[i]->number, g_own_player);
        }
    }
    return any;
}

// A transfer from this machine, or from another, given up; whether there was one
extern "C" int __stdcall give_up_transfer(int number, int machine)
{
    int i;
    for (i = g_transfers.count - 1; i >= 0; i--)
        if (g_transfers.elements[i]->number == number
            && (machine == (int)g_own_player ? g_transfers.elements[i]->message_on_way != -1
                                             : g_transfers.elements[i]->message_on_way == -1))
            break;
    if (i < 0)
        return 0;
    int sent = g_transfers.elements[i]->message_on_way;
    if (sent != 0 && sent != -1)
        g_turn_transport->CancelMessage(sent, 0);
    if (i < g_transfers.count)
        remove_file(i);
    return 1;
}
