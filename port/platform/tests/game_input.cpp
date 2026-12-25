// The game's input over the platform's events. The file itself is included:
// what makes it start reads the game's resources, which aren't here. What
// the tests don't reach of it is left out by the linker (--gc-sections).
#include "test.h"
#include "../game_input.cpp"

BYTE g_keyboard[256];
MousePosition g_clicked_positions[3], g_pressed_positions[3], g_mouse_position;
DWORD g_clicked_times[3], g_pressed_times[3];
BYTE g_mouse_buttons;
int g_mouse_reversed, g_wheel_counts = 1;
extern "C" const float g_mouse_scale = 8, g_wheel_zoom_speed = 1;
extern "C" const KeyNumber g_number_pad_keys[] = {{0x47, 0x67}, {0, 0}};
extern "C" const KeyNumber g_arrow_keys[] = {{0xc8, 0x26}, {0, 0}};

void moon_tell_pace(int, int) {}             // port/runtime/pace.cpp's

namespace {

struct Told {
    unsigned message;
    InputMessage event;
    BYTE keys;
};
std::vector<Told> all_told;

void send(Event::Kind kind, bool down, int key, int x = 0, int y = 0, char16_t text = 0)
{
    Event event = {};
    event.kind = kind;
    event.time = platform::clock_milliseconds();
    event.down = down;
    event.key = key;
    event.windows_key = platform::american_key(key);
    event.x = x;
    event.y = y;
    event.text[0] = text;
    platform::push_event(event);
}

// The messages told since the last time
std::vector<unsigned> messages()
{
    all_told.clear();
    tick_input(0);
    std::vector<unsigned> found;
    for (const Told &told : all_told)
        found.push_back(told.message);
    return found;
}

void later(int milliseconds) { platform::clock_step(milliseconds * (platform::CLOCK_RATE / 1000)); }

typedef std::vector<unsigned> List;

}

extern "C" int __stdcall mouse_message(unsigned message, const InputMessage *event, BYTE keys)
{
    all_told.push_back({message, *event, keys});
    return 1;
}

void test_game_input()
{
    platform::clock_mode(platform::ClockMode::Stepped);
    later(10000);
    made = true;
    pad_numbers = true;
    send(Event::Button, true, 1);       // from before: it's down, not told
    take_input(1);
    CHECK(g_mouse_buttons == MK_RBUTTON && g_keyboard[DIK_NUMLOCK] == 1);
    send(Event::Button, false, 1);
    CHECK(messages() == List{0x205} && !g_mouse_buttons);

    // The place in eighths of a pixel, a click, and another at once
    send(Event::Motion, false, 0, 10, -3);
    send(Event::Button, true, 0);
    CHECK(messages() == List{0x201});
    CHECK(g_mouse_position.x == 80 && g_mouse_position.y == -24 && g_mouse_buttons == MK_LBUTTON);
    CHECK(all_told[0].event.key_or_x == 10 && all_told[0].event.characters_or_y == -3);
    later(100);
    send(Event::Button, false, 0);
    CHECK((messages() == List{0x202, 0x210}));
    later(100);
    send(Event::Button, true, 0);
    send(Event::Button, false, 0);
    CHECK((messages() == List{0x201, 0x202, 0x210, 0x203}));
    // held too long, or moved: none
    send(Event::Button, true, 0);
    messages();
    int x = -1, y = -1;
    CHECK(!mouse_dragged(MK_LBUTTON, &x, &y));
    send(Event::Motion, false, 0, 5, 0);
    messages();
    CHECK(mouse_dragged(MK_LBUTTON, &x, &y) && x == 10 && y == -3);
    send(Event::Button, false, 0);
    CHECK(messages() == List{0x202});
    g_mouse_reversed = 1;
    send(Event::Button, true, 0);
    CHECK(messages() == List{0x204} && g_mouse_buttons == MK_RBUTTON);
    send(Event::Button, false, 0);
    messages();
    g_mouse_reversed = 0;
    send(Event::Wheel, false, 0, -120);
    CHECK(messages() == List{0x20a} && all_told[0].event.repeat_time_or_wheel == -120);

    // A key: its character, and told again after 250 ms, each 150
    send(Event::Key, true, 0x2a);
    send(Event::Key, true, 0x1e, 0, 0, 'A');
    CHECK((messages() == List{0x100, 0x100}));
    CHECK(all_told[1].event.key_or_x == 0x1e && all_told[1].event.characters_or_y == ('A' << 8 | 'A'));
    CHECK(g_mouse_buttons == (MK_SHIFT | 0x40) && g_keyboard[0x1e] == 0x80);
    send(Event::Key, false, 0x2a);
    later(399);
    CHECK(messages() == List{0x101} && g_mouse_buttons == 0x40);
    later(301);
    CHECK((messages() == List{0x100, 0x100, 0x100}) && all_told[0].keys == 0xc0);
    send(Event::Key, false, 0x1e);
    later(1000);
    CHECK(messages() == List{0x101} && !g_mouse_buttons && !g_keyboard[0x1e]);

    // What only Windows makes characters of; the pad's numbers by the lock
    const struct { int first, key, number; } keys[] = {
        {0, 0x1c, 0x0d0d}, {0x1d, 0x2e, 0x0343}, {0x38, 0x1e, 0x3006141}, {0, 0x47, 0x67},
        {0x45, 0x47, 0x24}, {0, 0xc8, 0x26},
    };
    for (const auto &one : keys) {
        if (one.first)
            send(Event::Key, true, one.first);
        send(Event::Key, true, one.key);
        messages();
        CHECK(!all_told.empty() && all_told.back().event.characters_or_y == one.number);
        send(Event::Key, false, one.key);
        send(Event::Key, false, one.first ? one.first : one.key);
        messages();
    }
    CHECK(g_keyboard[DIK_NUMLOCK] == 0);

    send(Event::Text, false, 0, 0, 0, 0xe9);
    CHECK(messages() == List{0x100} && all_told[0].event.characters_or_y == 0xe900);
    // Not ours: nothing is told
    take_input(0);
    send(Event::Key, true, 0x1e);
    CHECK(messages().empty());
    take_input(1);
    CHECK(messages().empty() && g_keyboard[0x1e] == 0x80);
    send(Event::Key, false, 0x1e);
    messages();
}
