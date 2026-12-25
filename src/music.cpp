// The music: which track is played. The parameters' music entries (the schema's
// CMusicPackData) have a race's tracks, by when they're for. In a level the
// game's LevelMusic (src/game.h) goes from one to the next; outside of one
// play_race_music and FUN_004b8f50 play one track again and again. src/sound.cpp
// plays them.
#include <windows.h>
#include "address.h"
#include "game.h"
#include "params.h"
#include "serial.h"
#include "names.h"
#include "console.h"
#include "gamestate.h"

// A music entry's values (0x4c bytes). The group's first is the menus', one
// for each race follows. Tracks are named by their file.
struct MusicValues {
    ADDRESS_FIELD(const char) menu_track;  // the menus'; the rest is for a race:
    ADDRESS_FIELD(const char) field_4;  // the one play_race_music plays
    ADDRESS_FIELD(const char) field_8;  // with the statistics of a game that's lost,
    ADDRESS_FIELD(const char) field_c;  // and of another
    ADDRESS_FIELD(const char) day_tracks[5];  // TRACKS_DAY
    ADDRESS_FIELD(const char) night_tracks[5];  // TRACKS_NIGHT
    ADDRESS_FIELD(const char) asked_tracks[5];  // TRACKS_ASKED
};

// The kinds of a level's tracks (LevelMusic::playing_kind; 0: none plays)
enum {
    TRACKS_DAY = 1,
    TRACKS_NIGHT = 2,
    TRACKS_ASKED = 3                    // once LevelMusic::ask_for_third_kind is called
};

extern "C" int g_game_state;            // src/gamestate.h: below GAME_EDITOR a game is shown
extern "C" unsigned g_world_tick;
extern "C" int g_ticks_a_second;

extern "C" int g_has_music;             // whether there's music (the console's
                                        // Sound.PlayMusic)
extern "C" int g_playing_race;          // the race whose track play_race_music plays, 0 the menus'
// The sound's (src/sound.cpp; volatile: its thread reads and sets them)
extern "C" volatile int g_track_repeats;  // the track is played again when it ends
extern "C" volatile int g_track_to_stop;  // it's to stop
extern "C" volatile int g_track_plays;  // one plays

extern "C" int __stdcall play_track_next(const char *file);  // once the one that plays has faded
extern "C" void __stdcall stop_track_at_once();
extern "C" void __stdcall play_race_music(int race);

// The music group's entry of a race (1 to 3); and of the menus
static __forceinline const MusicValues *tracks_of(const int &race)
{
    int id = (g_parameters.FUN_004ba710(0xf) & 0xffff0000) + race - 1;
    return (const MusicValues *)g_parameters.values(id);
}
static __forceinline const MusicValues *menu_tracks()
{
    int id = g_parameters.FUN_004ba710(0xf);
    return (const MusicValues *)g_parameters.values(id);
}

// --- the console's command -------------------------------------------------

extern "C" void __stdcall play_music_command(int on)
{
    g_has_music = on;
    if (g_game_state < GAME_EDITOR && g_interface) {
        LevelMusic *music = &g_interface->level_music;
        if (!on) {
            stop_track_at_once();
            music->playing_kind = 0;
        } else {
            music->ticks_to_look = 0;
            music->playing_kind = 0;
        }
        return;
    }
    if (g_game_state != GAME_EDITOR) {
        if (!on) {
            g_track_repeats = 0;
            stop_track_at_once();
        } else
            play_race_music(g_playing_race);
    }
}

extern "C" int DAT_0076cce0;            // whether the console has it
extern "C" void FUN_004b8560()
{
    DAT_0076cce0 = Command().set_int_function("Sound.PlayMusic", play_music_command)->add();
}

// --- a level's --------------------------------------------------------------

LevelMusic *LevelMusic::construct()
{
    SavedObject::construct();
    set_vftable(this, &vftable);
    race = 0;
    tracks = 0;
    return this;
}

LevelMusic *LevelMusic::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    stop_track_at_once();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void LevelMusic::destruct()
{
    set_vftable(this, &vftable);
    stop_track_at_once();
    set_vftable(this, &ArrayRoot::vftable);
}

int LevelMusic::own_read(Stream *stream)
{
    int result = SavedObject::read(stream);
    if (!result)
        return result;
    read_value(stream, race);
    read_value(stream, track);
    read_value(stream, last_kind);
    read_value(stream, last_of_first_kind);
    read_value(stream, last_of_second_kind);
    read_value(stream, last_of_third_kind);
    read_value(stream, times_in_row);
    read_value(stream, third_kind_asked);
    read_value(stream, asked_tick);
    read_value(stream, ticks_to_look);
    count_tracks();
    g_track_repeats = playing_kind = 0;
    return 1;
}

int LevelMusic::own_write(Stream *stream)
{
    int result = SavedObject::write(stream);
    if (!result)
        return result;
    write_value(stream, race);
    write_value(stream, track);
    write_value(stream, last_kind);
    write_value(stream, last_of_first_kind);
    write_value(stream, last_of_second_kind);
    write_value(stream, last_of_third_kind);
    write_value(stream, times_in_row);
    write_value(stream, third_kind_asked);
    write_value(stream, asked_tick);
    write_value(stream, ticks_to_look);
    return 1;
}

void LevelMusic::set_race(int race)
{
    g_track_repeats = 0;
    if (race == this->race)
        return;
    this->race = race;
    count_tracks();
    playing_kind = 0;
    third_kind_asked = 0;
    asked_tick = -1;
    last_kind = 0;
    track = -1;
    ticks_to_look = -1;
    last_of_first_kind = -1;
    last_of_second_kind = -1;
    last_of_third_kind = -1;
    times_in_row = 0;
}

void LevelMusic::count_tracks()
{
    tracks = tracks_of(race);
    int i;
    first_kind_count = 0;
    for (i = 0; i < 5 && tracks->day_tracks[i]; i++)
        first_kind_count++;
    second_kind_count = 0;
    for (i = 0; i < 5 && tracks->night_tracks[i]; i++)
        second_kind_count++;
    third_kind_count = 0;
    for (i = 0; i < 5 && tracks->asked_tracks[i]; i++)
        third_kind_count++;
}

void LevelMusic::ask_for_third_kind()
{
    third_kind_asked = 1;
    asked_tick = g_world_tick;
}

// A tick of the music, which looks every 60. A track that's asked for is played
// at once; when one ends another of those follows, if the last was asked for in
// the 19 seconds before, else one by the time of the day (of 0x4000 ticks)
void LevelMusic::tick_music()
{
    if (g_has_music) {
        if (ticks_to_look <= 0) {
            ticks_to_look = 60;
            if (!g_track_plays)
                playing_kind = 0;
            if (third_kind_asked && playing_kind != TRACKS_ASKED)
                play_next_of_kind(TRACKS_ASKED);
            third_kind_asked = 0;
            if (playing_kind == 0) {
                int seconds = (g_world_tick - asked_tick) / g_ticks_a_second;
                if (asked_tick != -1 && seconds > 0 && seconds < 20) {
                    play_next_of_kind(TRACKS_ASKED);
                    return;
                }
                int time = g_world_tick >> 6 & 0xff;
                if (time >= 0x40 && time <= 0xca)
                    play_next_of_kind(TRACKS_DAY);
                else
                    play_next_of_kind(TRACKS_NIGHT);
            }
        } else
            ticks_to_look--;
    }
}

// A track played, whose file's path the program's resource 0x1901 makes of its
// name. then is done before the path is let go of. (A macro, for the original
// does it in this order: the name is read after the empty text is made)
#define PLAY(name, then)                                                        \
    {                                                                           \
        ByteText file, made, empty;                                             \
        empty.init();                                                           \
        ByteText *named = resource_name(&made, 0x1901, g_empty_text,            \
                                        (const char *)(name));                  \
        empty.release();                                                        \
        file.copy(named);                                                       \
        made.release();                                                         \
        made.buffer = 0;                                                        \
        play_track_next(file.buffer->text);                                     \
        then;                                                                   \
        file.release();                                                         \
    }

// The next track of a kind (TRACKS_*). One that was asked for is played twice
// before the next of those
void LevelMusic::play_next_of_kind(int kind)
{
    ByteText name;
    name.init();
    int next;
    switch (kind) {
    case TRACKS_DAY:
        last_kind = TRACKS_DAY;
        times_in_row = 0;
        next = (last_of_first_kind + 1) % first_kind_count;
        track = next;
        last_of_first_kind = next;
        if (tracks->day_tracks[track])
            name.assign(tracks->day_tracks[track]);
        break;
    case TRACKS_NIGHT:
        last_kind = TRACKS_NIGHT;
        times_in_row = 0;
        next = (last_of_second_kind + 1) % second_kind_count;
        track = next;
        last_of_second_kind = next;
        if (tracks->night_tracks[track])
            name.assign(tracks->night_tracks[track]);
        break;
    case TRACKS_ASKED:
        if (last_kind == TRACKS_ASKED && times_in_row < 1 && track != -1 && track < third_kind_count) {
            times_in_row++;
            next = track;
        } else {
            times_in_row = 1;
            next = (last_of_third_kind + 1) % third_kind_count;
        }
        track = next;
        last_of_third_kind = next;
        last_kind = TRACKS_ASKED;
        if (tracks->asked_tracks[track])
            name.assign(tracks->asked_tracks[track]);
        break;
    default:
        name.release();
        return;
    }
    if (name.buffer->length > 0) {
        PLAY(name.buffer->text, playing_kind = kind)
    }
    name.release();
}

// --- outside one ------------------------------------------------------------

// A race's track, or the menus', again and again; not once more if it plays
extern "C" void __stdcall play_race_music(int race)
{
    if (!g_has_music)
        return;
    if (g_track_plays && !g_track_to_stop && g_track_repeats && race == g_playing_race)
        return;
    if (race >= 1 && race <= 3) {
        g_playing_race = race;
        const MusicValues *tracks = tracks_of(g_playing_race);
        g_track_repeats = 1;
        if (tracks->field_4)
            PLAY(tracks->field_4, (void)0)
    } else {
        g_playing_race = 0;
        const MusicValues *tracks = menu_tracks();
        g_track_repeats = 1;
        if (tracks->menu_track)
            PLAY(tracks->menu_track, (void)0)
    }
}

// The same with the track for a game that's lost, or for one that isn't
extern "C" void __stdcall FUN_004b8f50(int race, int lost)
{
    if (!g_has_music)
        return;
    if (race >= 1 && race <= 3) {
        g_playing_race = -1;
        const MusicValues *tracks = tracks_of(race);
        g_track_repeats = 1;
        if (lost ? tracks->field_8 : tracks->field_c)
            PLAY(lost ? tracks->field_8 : tracks->field_c, (void)0)
    } else {
        const MusicValues *tracks = menu_tracks();
        g_track_repeats = 1;
        if (tracks->menu_track)
            PLAY(tracks->menu_track, (void)0)
    }
}
