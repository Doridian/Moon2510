// How each kind of file is read, and what's then done with it (kinds.h)
#include "kinds.h"
#include <algorithm>
#include <string.h>
#include <unistd.h>
#include <vector>
#include "../../platform/files.h"
#include "../../platform/ownsounds.h"
#include "../../platform/png.h"
#include "../../render/larger.h"
#include "../../render/options.h"
#include "../../runtime/mods.h"
#include <windows.h>
#undef min
#undef max
#include "../../../src/fixedtext.h"
#include "../../../src/index.h"
#include "../../../src/landfile.h"
#include "../../../src/levels.h"
#include "../../../src/mesh.h"
#include "../../../src/meshpicture.h"
#include "../../../src/misheader.h"
#include "../../../src/names.h"
#include "../../../src/objects.h"
#include "../../../src/params.h"
#include "../../../src/renderer.h"
#include "../../../src/sound.h"
#include "../../../src/terrain.h"
#include "../../../src/stream.h"
#include "../../../src/window.h"

std::string user_directory, parameters;

class GameProgram {                     // src/winmain.cpp has it, too
public:
    GameProgram *construct();
};
bool has_game;

extern "C" CellLookArray *g_near_cell_looks;
extern "C" int load_language_table(Stream *stream);
extern "C" int load_language_files();
extern "C" int LoadTerrainDat(const GUID *id);
extern "C" int LoadLnd(const GUID *id, unsigned version);
extern "C" int LoadMisAndLnd(const GUID *id, class RunningScript *script, unsigned version, int index, int number);
extern "C" int read_map_header(const GUID *id, FullMissionHeader *header, unsigned version);
extern "C" void find_glide_devices();
extern "C" int start_glide_device(const GraphicsDevice *found, HWND window);
extern "C" const GUID *file_id_in_directory(unsigned id, const char *format, ...);
extern "C" int g_view_index, g_game_state;
extern "C" class Dialog *g_progress_window;
extern "C" GUID g_terrain_file_id;
extern "C" char g_default_texture_name[], g_default_mesh_name[], g_made_texture_name_format[];

// The names of the files are texts in the program, which there's none of without the game:
// the directory's is the one whose low byte is 0
static const struct { unsigned number; const char *text; } texts[] = {
    {0x1100, "Terrains"}, {0x1103, "%s.tex"}, {0x1104, "%s.dat"},
    {0x1200, "Meshes"}, {0x1201, "%s.msh"}, {0x1202, "%s.aod"},
    {0x1300, "Levels"}, {0x1301, "%s.lnd"}, {0x1302, "%s.mis"},
    {0x1400, "Parameters"}, {0x1401, "%s.par"}, {0x1403, "tried.par"},
};

extern "C" int __real_LoadStringA(HINSTANCE instance, UINT id, LPSTR text, int size);
extern "C" int __wrap_LoadStringA(HINSTANCE instance, UINT id, LPSTR text, int size)
{
    if (has_game)
        return __real_LoadStringA(instance, id, text, size);
    for (const auto &one : texts)
        if (one.number == id)
            return snprintf(text, (size_t)size, "%s", one.text);
    return 0;
}

// And of its data, which is empty here
void set_texts()
{
    strcpy(const_cast<char *>(g_zlib_version), "1.1.3");
    strcpy(g_made_texture_name_format, "%d");
}

// Before the game begins it looks whether its archives are there, and ends without them
extern "C" void __real_construct_install_check();
extern "C" void __wrap_construct_install_check()
{
    if (has_game)
        __real_construct_install_check();
}

// Nothing's shown while a map is loaded: there's no window
extern "C" void __wrap_set_progress_title(const WCHAR *) {}
extern "C" void __wrap_show_loading_step(int) {}
extern "C" void __wrap_show_only_interface(int, class Dialog *) {}

// --- a file of the player's ----------------------------------------------------------

static const GUID TRIED = {0x2510, 1, 2, {3, 4, 5, 6, 7, 8, 9, 10}};
static const GUID TRIED_LAND = {0x2510, 2, 2, {3, 4, 5, 6, 7, 8, 9, 10}};
static const GUID TRIED_TILES = {0x2510, 3, 2, {3, 4, 5, 6, 7, 8, 9, 10}};

static std::string native(const std::string &name)
{
    std::string path = user_directory + "/" + name;
    std::replace(path.begin(), path.end(), '\\', '/');
    return path;
}

static void write_file(const std::string &name, const std::string &data)
{
    size_t slash = name.rfind('\\');
    if (slash != std::string::npos)
        CreateDirectoryA(("U:\\" + name.substr(0, slash)).c_str(), nullptr);
    FILE *file = fopen(native(name).c_str(), "wb");
    if (!file) {
        fprintf(stderr, "readers: can't write %s\n", name.c_str());
        _exit(3);
    }
    fwrite(data.data(), 1, data.size(), file);
    fclose(file);
}

// The header a file of its own has (docs/FORMATS.md): its value and its id for the index
static std::string header(unsigned value, const GUID &id)
{
    std::string made("\xff\xa1\xd0\x30", 4);
    made.append((const char *)&value, 4);
    return made.append((const char *)&id, sizeof id);
}

static void add_file(const std::string &name, const std::string &data)
{
    write_file(name, data);
    g_index.add_file("U:\\", name.c_str());
}

// Read, whole, by its name in the index
static void read_through(const char *name)
{
    IndexedFile file;
    file.construct_called();
    if (file.open(name, MODE_READ)) {
        char part[300];
        for (int parts = 0; parts < 100000 && file.good(); parts++)
            file.read(part, sizeof part);
    }
    file.destruct_called();
}

// --- textures ------------------------------------------------------------------------

static const char TEXTURE[] = "Textures\\tried.tex";

static void start_drawing()
{
    if (g_graphics_devices.count)
        return;                         // the game has
    render::draw_nothing();
    find_glide_devices();
    GraphicsDevice *device = (GraphicsDevice *)g_graphics_devices.elements[0];
    GraphicsMode *mode = (GraphicsMode *)allocate_cleared(sizeof(GraphicsMode));
    mode->construct();
    mode->width = 1024;
    mode->height = 768;
    mode->pixel_bits = 32;
    device->mode = mode;
    start_glide_device(device, nullptr);
    array_set_size_step(&g_drawn_vertices, MOST_VERTICES, -1, 1);
    array_set_size_step(&g_kept_vertices, 3 * MOST_KEPT_FACES, -1, 1);
    array_set_size_step(&g_kept_looks, MOST_KEPT_FACES, -1, 1);
    array_set_size_step(&g_cell_looks, 1, -1, 1);
    g_cell_looks.elements[0].alike_sides = 3;       // as the last corner of a map has it
    g_near_cell_looks = &g_cell_looks;
    array_set_size_step(&g_cell_lights, 1, -1, 1);
    array_set_size_step(&g_water_colours, 1, -1, 1);
    g_view_index = -1;
}

// The texture for those that aren't there, white, one pixel
static void add_default_texture()
{
    if (has_game)
        return;
    strcpy(g_default_texture_name, "d.tex");
    static const DWORD white[] = {0x584554, 1, 0x3000002, 0x8888, 1, 1, 0xffffffff};
    add_file(g_default_texture_name, std::string((const char *)white, sizeof white));
}

static void prepare_texture()
{
    start_drawing();
    add_default_texture();
    add_file(TEXTURE, "nothing yet");
}

static void use_texture(Texture *texture)
{
    static const float black[4] = {0, 0, 0, 0};
    g_begin_frame((const Colour *)black, 1);
    for (unsigned number = 0; number < 20; number++)
        texture->use((int)(number | number << 12 | number << 24), 0x1000 - number % 4);
    for (int i = 0; i < texture->texture_images.count && i < 100; i++)
        texture->texture_images.elements[i].upload(0x1000 - (unsigned)i % 5);
    g_end_frame(0);
}

static bool read_texture(const std::string &file)
{
    write_file(TEXTURE, file);
    Texture *texture = find_texture(TEXTURE);
    if (!texture)
        return false;
    use_texture(texture);
    texture->release_reference();
    return true;
}

// --- meshes --------------------------------------------------------------------------

static void prepare_mesh(unsigned kind)
{
    prepare_texture();
    if (!has_game)
        strcpy(g_default_mesh_name, "d");
    ByteText name;
    static const DWORD plain[] = {0x584554, 1, 0x3000002, 0x8888, 1, 1, 0xff808080};
    write_file(TEXTURE, std::string((const char *)plain, sizeof plain));
    add_file(resource_name(&name, 0x1201, "", "tried")->chars(), header(kind, TRIED));
    name.release();
}
static void prepare_geometry() { prepare_mesh(0); }
static TimedEffect *tree_effect;        // the one that a tree is drawn for
static void prepare_tree()
{
    prepare_mesh(1);
    tree_effect = (TimedEffect *)allocate_cleared(sizeof(TimedEffect));
    tree_effect->construct();
    tree_effect->all_ticks = 20;
}

// A tree can name itself as what it shows, and would never be let go of
static void forget_itself(TreeMesh *tree, Mesh *whole)
{
    if (tree->mesh == whole) {
        tree->mesh = 0;
        whole->release_reference();
    }
    for (int i = 0; i < tree->children.count; i++)
        forget_itself(tree->children.elements[i], whole);
}

extern "C" void free_level_meshes();

static bool read_mesh(const std::string &file, unsigned kind)
{
    ByteText name;
    write_file(resource_name(&name, 0x1201, "", "tried")->chars(), header(kind, TRIED) + file);
    name.release();
    Mesh *mesh = load_mesh("tried");
    if (!mesh)
        return false;
    static const float black[4] = {0, 0, 0, 0};
    static const RECT place = {0, 0, 200, 200};
    g_drawn_left = g_drawn_top = g_drawn_right = g_drawn_bottom = 0;    // a map of one tile's in view
    g_begin_frame((const Colour *)black, 1);
    light_button_scene(0x404040, 0xffffff, 0.5f, 0.5f, -0.7f);
    Mesh *meshes[9] = {mesh, mesh, 0, 0, 0, mesh, 0, 0, 0};
    draw_button_design(meshes, &place, 5, 0.7f, 0.5f, 0.3f, 0, 0, 0, 0, 0);
    draw_added_button_mesh(mesh, 0.2f, 0.1f, 0, 0.5f, 0, 0);
    if (kind == 1)
        for (int left = 20; left >= 0; left -= 5) {
            tree_effect->ticks_left = left;
            mesh->draw(tree_effect);
        }
    if (mesh->mesh_kind)
        forget_itself((TreeMesh *)mesh, mesh);
    end_button_scene(&place);
    if (kind == 0) {
        GeometryMesh *geometry = (GeometryMesh *)mesh;
        float edges[4];
        for (int facing = 0; facing < 4; facing++)
            if (Texture *shadow = geometry->sun_shadow(facing, facing * 40, &edges[0], &edges[1], &edges[2], &edges[3]))
                shadow->release_reference();
        geometry->make_shadow_from_above();
        geometry->find_top_extent();
        for (int spot = 0; spot < 4; spot++) {
            ShortPlace at;
            geometry->spot_light_place(&at, spot, 0x40);
        }
    }
    g_end_frame(0);
    mesh->release_reference();
    free_level_meshes();                // (the game keeps those of a level: the next file has this one's name)
    return true;
}
static bool read_geometry(const std::string &file) { return read_mesh(file, 0); }
static bool read_tree(const std::string &file) { return read_mesh(file, 1); }

// --- parameters ------------------------------------------------------------------------

static std::vector<SizeRule> size_rules;
static std::vector<NameRule> name_rules;
static std::string parameters_name;

static void prepare_parameters()
{
    ByteText name;
    parameters_name = resource_name(&name, 0x1403, "")->chars();
    name.release();
    // (the first check of them lets go of its rules)
    size_rules.assign(g_size_rules.elements, g_size_rules.elements + g_size_rules.count);
    name_rules.assign(g_name_rules.elements, g_name_rules.elements + g_name_rules.count);
    add_file(parameters_name, "nothing yet");
}

template<class Array, class Rule>
static void put_back(Array *array, const std::vector<Rule> &rules)
{
    if (rules.empty())
        return;
    if (array->elements)
        deallocate(array->elements);
    array->elements = (Rule *)allocate_cleared((unsigned)(rules.size() * sizeof(Rule)));
    std::copy(rules.begin(), rules.end(), array->elements);
    array->count = array->room = (int)rules.size();
}

static bool read_parameters(const std::string &file)
{
    write_file(parameters_name, file);
    g_schema_checked = 0;
    put_back(&g_size_rules, size_rules);
    put_back(&g_name_rules, name_rules);
    ParameterDatabase *database = (ParameterDatabase *)allocate_cleared(sizeof(ParameterDatabase));
    database->construct();
    bool taken = database->load_file();
    if (taken)
        for (int i = 0; i < database->groups.count; i++) {
            ParameterGroup *group = &database->groups.elements[i];
            for (int j = 0; j < group->entry_count; j++) {
                // (every name is found, whatever came before it: the first of its entries)
                int id = database->find_entry(group->entries[j].name);
                if (id < 0 || id > (i << 16) + j) {
                    fprintf(stderr, "readers: an entry isn't found by its name\n");
                    abort();
                }
                group->record_kind(j);
                group->chassis_kind((unsigned)j);
                for (int k = 0; k < group->entries[j].value_count; k++)
                    if (group->entries[j].value_kinds[k])
                        if (const char *text = group->entries[j].values[k].text)
                            database->find_entry(text);
            }
        }
    database->deleting_destructor(1);
    return taken;
}

// --- texts and sounds -------------------------------------------------------------------

static const char LANGUAGE[] = "Language\\tried.lan";

static void prepare_language() { add_file(LANGUAGE, "nothing yet"); }

static bool read_language(const std::string &file)
{
    write_file(LANGUAGE, file);
    IndexedFile *open = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    open->construct_opened(LANGUAGE, MODE_READ);
    ObjectStream stream;
    stream.construct_on(open);
    bool taken = load_language_table(&stream);
    stream.destruct_called();
    return taken;
}

static const char SOUND[] = "Wave22KH\\tried.wav", PACK[] = "sounds\\tried.wpk";

static void prepare_sound()
{
    g_sample_rate = 22050;
    add_file(SOUND, "nothing yet");
}

unsigned g_heard;                       // (so that the samples are looked at)

static void use_sound(Sound *sound)
{
    int from = 0;
    if (sound->loop_position(&from) && sound->samples && from >= 0 && from < sound->sample_count)
        sound->samples_from(from);
    unsigned total = 0;
    for (int i = 0; sound->samples && i < sound->sample_count; i++)
        total += (unsigned)sound->samples[i];
    g_heard += total;
}

static bool read_sound(const std::string &file)
{
    write_file(SOUND, file);
    Sound *sound = load_sound("tried.wav");
    bool taken = sound != nullptr;
    // One that can't be read stays among those known, for whoever asks for it again
    if (!taken && (sound = load_sound("tried.wav")))
        sound->references--;
    if (sound) {
        use_sound(sound);
        sound->release_reference();
    }
    return taken;
}

static void prepare_pack()
{
    prepare_sound();
    static const DWORD quiet[] = {0x46464952, 44, 0x45564157, 0x20746d66, 16, 0x10001, 22050, 44100, 0x100002, 0x61746164, 8, 0, 0};
    write_file(SOUND, std::string((const char *)quiet, sizeof quiet));
    add_file(PACK, "nothing yet");
}

static bool read_pack(const std::string &file)
{
    write_file(PACK, file);
    SoundPack *pack = load_sound_pack("tried");
    if (!pack)
        return false;
    for (int lot = 0; lot < 4; lot++) {
        unsigned volume;
        if (lot < 3)
            if (Sound *sound = pack->choose_sound(&volume, lot))
                use_sound(sound);
    }
    pack->release_reference();
    return true;
}

// --- maps ---------------------------------------------------------------------------------

static std::string land_name, mission_name, tiles_name;

// A tile set's texture, of so many images as tiles can ask for, is large: all have one
static void prepare_tiles()
{
    start_drawing();
    add_default_texture();
    ByteText name;
    tiles_name = resource_name(&name, 0x1104, "", "tried")->chars();
    name.release();
    if (!has_game) {
        static const DWORD plain[] = {0x584554, 1, 0x3000002, 0x8888, 1, 1, 0xff808080};
        add_file(resource_name(&name, 0x1103, "", "tried", 0)->chars(), std::string((const char *)plain, sizeof plain));
        name.release();
    }
}

// (these files are given with their headers, whose value and id the index takes from them)
static GUID added(const std::string &name, const std::string &file)
{
    write_file(name, file);
    g_index.remove_file(name.c_str());  // the last one, which may have said that another file holds it
    g_index.add_file("U:\\", name.c_str());
    return *id_in_index(name.c_str());
}

static bool read_tiles(const std::string &file)
{
    const GUID id = added(tiles_name, file);
    memset(&g_terrain_file_id, 0xff, sizeof g_terrain_file_id);
    return LoadTerrainDat(&id);
}

// The tile set there is for a land
static void add_tiles()
{
    std::string tiles = header(0x5004454, TRIED_TILES);
    tiles += std::string("\1\0\0\xff\xff\5\0\0\0tried", 14) + std::string(32, 'c');
    added(tiles_name, tiles);
}

// And the land there is for a mission
static void add_land()
{
    const int SIDE = 32;
    const DWORD sizes[] = {SIDE, SIDE, 2, 0};
    std::string land = header(MAGIC_LND_4, TRIED_LAND);
    land.append((const char *)sizes, sizeof sizes).append((const char *)&TRIED_TILES, sizeof TRIED_TILES);
    land.append((size_t)7 * SIDE * SIDE + 4, '\0');
    added(land_name, land);
}

static void prepare_land()
{
    prepare_tiles();
    ByteText name;
    g_game_state = 4;                   // none: it isn't to be left when a map isn't taken
    load_language_files();              // (without the game there's none, but texts are looked up from now on)
    if (has_game) {
        static GameProgram program;
        program.construct();
    } else {
        add_file(resource_name(&name, 0x1403, "")->chars(), parameters);
        name.release();
        if (!g_parameters.load_file()) {
            fprintf(stderr, "readers: the parameters can't be read\n");
            _exit(3);
        }
    }
    land_name = resource_name(&name, 0x1301, "", "tried")->chars();
    name.release();
    add_tiles();
}

static bool read_land(const std::string &file)
{
    const GUID id = added(land_name, file);
    bool taken = LoadLnd(&id, 0);
    destroy_level(0, 0);
    if (id == TRIED_TILES) {            // it took the tile set's id, which isn't found by it any more
        g_index.remove_file(land_name.c_str());
        add_tiles();
    }
    return taken;
}

static void prepare_mission()
{
    prepare_land();
    ByteText name;
    mission_name = resource_name(&name, 0x1302, "", "tried")->chars();
    name.release();
    add_land();
}

static bool read_mission(const std::string &file)
{
    const GUID id = added(mission_name, file);
    FullMissionHeader *said = (FullMissionHeader *)allocate_cleared(sizeof(FullMissionHeader));
    said->construct();
    bool taken = read_map_header(&id, said, 0);
    said->header.count_starts();
    if (!g_progress_window) {
        g_progress_window = (Dialog *)allocate_cleared(sizeof(Dialog));
        g_progress_window->construct();
    }
    taken &= LoadMisAndLnd(&id, 0, 0, 0, -1) != 0;
    destroy_level(0, 0);
    if (id == TRIED_TILES || id == TRIED_LAND) {
        g_index.remove_file(mission_name.c_str());
        add_tiles();
        add_land();
    }
    return taken;
}

// --- archives -----------------------------------------------------------------------------

static const char ARCHIVE[] = "Archives\\tried.wd";

static void prepare_archive() { CreateDirectoryA("U:\\Archives", nullptr); }

// The names that the archive has brought are asked for, each file read, and all of them taken out again
static bool read_archive(const std::string &file)
{
    write_file(ARCHIVE, file);
    const char *why = moon_file_fault("U:\\Archives\\tried.wd", true);
    if (why)
        fprintf(stderr, "%s\n", why);
    g_index.add_file("U:\\", ARCHIVE);
    std::vector<std::string> names;
    NameEntry *position = g_index.names.count ? (NameEntry *)-1 : 0;
    while (position)
        names.push_back(g_index.names.next(&position)->name.chars());
    for (size_t i = 0; i < names.size() && i < 50; i++)
        read_through(names[i].c_str());
    // Again, newer: what it has by now goes first
    g_index.add_file("U:\\", ARCHIVE);
    IndexRecord entry;
    entry.init();
    bool taken = g_index.find_file(ARCHIVE, &entry) != nullptr;
    entry.destruct();
    if (!has_game) {
        g_index.names.remove_all();
        g_index.ids.remove_all();
        while (g_index.files.count)
            g_index.files.remove_last();
    }
    return taken;
}

// What an archive is made of, the header, the directory and its files, whose first two are deflated here:
// a changed byte of what's deflated would mostly end the reading at once
static bool read_packed_archive(const std::string &file)
{
    WORD sizes[2] = {0, 0};
    memcpy(sizes, file.data(), std::min(file.size(), sizeof sizes));
    std::string rest = file.substr(std::min(file.size(), sizeof sizes));
    std::string head = rest.substr(0, sizes[0]);
    rest.erase(0, head.size());
    std::string directory = rest.substr(0, sizes[1]);
    rest.erase(0, directory.size());
    std::string packed = deflated(directory);
    DWORD back = (DWORD)packed.size() + 4;
    return read_archive(deflated(head) + rest + packed + std::string((const char *)&back, sizeof back));
}

// --- the player's own ------------------------------------------------------------------------

static void prepare_nothing() {}

static std::string big_endian(uint32_t number)
{
    const char bytes[4] = {(char)(number >> 24), (char)(number >> 16), (char)(number >> 8), (char)number};
    return std::string(bytes, sizeof bytes);
}

// The rows of a PNG are deflated here, unless they are, and the sums over its parts made right:
// nearly every changed file would be refused by those alone
static std::string with_sums(const std::string &file)
{
    const size_t START = 8;
    std::string made = file.substr(0, START);
    for (size_t at = START; at + 12 <= file.size();) {
        size_t size = 0;
        for (size_t i = 0; i < 4; i++)
            size = size << 8 | (unsigned char)file[at + i];
        if (size > file.size() - at - 12)
            return made + file.substr(at);
        std::string part = file.substr(at + 4, 4 + size);
        if (part.compare(0, 4, "IDAT") == 0 && size && part[4] != 0x78)
            part = "IDAT" + deflated(part.substr(4));
        made += big_endian((uint32_t)part.size() - 4) + part + big_endian(sum_of(part));
        at += 12 + size;
    }
    return made;
}

static bool read_picture(const std::string &changed)
{
    const std::string file = with_sums(changed);
    platform::Pixels picture;
    std::string why;
    if (!platform::read_png((const uint8_t *)file.data(), file.size(), &picture, &why)) {
        fprintf(stderr, "%s\n", why.c_str());
        return false;
    }
    render::Larger larger = {picture.width, picture.height, 1, picture.pixels};
    render::make_levels(&larger, 64, 1);
    return true;
}

static bool read_own_sound(const std::string &file)
{
    platform::Wave wave;
    std::string why;
    return platform::read_wave(std::vector<uint8_t>(file.begin(), file.end()), &wave, &why);
}

const Kind kinds[] = {
    {"wd", prepare_archive, read_archive},
    {"wd-packed", prepare_archive, read_packed_archive},
    {"msh", prepare_geometry, read_geometry},
    {"tree", prepare_tree, read_tree},
    {"tex", prepare_texture, read_texture},
    {"par", prepare_parameters, read_parameters},
    {"lan", prepare_language, read_language},
    {"wpk", prepare_pack, read_pack},
    {"wav", prepare_sound, read_sound},
    {"dat", prepare_tiles, read_tiles},
    {"lnd", prepare_land, read_land},
    {"mis", prepare_mission, read_mission},
    {"png", prepare_nothing, read_picture},
    {"own-wav", prepare_nothing, read_own_sound},
    {nullptr, nullptr, nullptr}
};
