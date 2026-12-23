#include "test.h"
#include "../window.h"

using namespace platform;

static Event input(Event::Kind kind, bool down, int key, int x = 0, int y = 0)
{
    Event event = {};
    event.kind = kind;
    event.down = down;
    event.key = key;
    event.x = x;
    event.y = y;
    return event;
}

void test_window()
{
    CHECK(open_window("test", 640, 480) && window_open());
    CHECK(window_size().width == 640 && window_size().height == 480);

    push_event(input(Event::Motion, false, 0, 1, 2));
    push_event(input(Event::Close, false, 0));
    push_event(input(Event::Motion, false, 0, 3, -4));
    push_event(input(Event::Key, true, 0xc8));
    push_event(input(Event::Motion, false, 0, 1, 0));
    push_event(input(Event::Button, true, 1));
    Event event;
    CHECK(next_window_event(&event) && event.kind == Event::Close);
    CHECK(!next_window_event(&event));
    CHECK(next_input_event(&event) && event.kind == Event::Motion && event.x == 4 && event.y == -2);
    CHECK(!key_down(0xc8));
    CHECK(next_input_event(&event) && event.kind == Event::Key && key_down(0xc8));
    CHECK(next_input_event(&event) && event.kind == Event::Motion && event.x == 1);
    CHECK(!button_down(1));
    drop_input();
    CHECK(button_down(1) && !button_down(0) && !next_input_event(&event));
    push_event(input(Event::Key, false, 0xc8));
    push_event(input(Event::Button, false, 1));
    drop_input();
    CHECK(!key_down(0xc8) && !button_down(1));

    CHECK(american_key(0x01) == 0x1b && american_key(0x1e) == 'A' && american_key(0x39) == ' ');
    CHECK(american_key(0x3b) == 0x70 && american_key(0x44) == 0x79 && american_key(0x58) == 0x7b);
    CHECK(american_key(0x47) == 0x24 && american_key(0x53) == 0x2e && american_key(0xc8) == 0x26);
    CHECK(american_key(0x0e) == 0x08 && american_key(0x1c) == 0x0d && american_key(0x36) == 0x10);
    CHECK(american_key(0x45) == 0x90 && american_key(0x2c) == 'Z' && american_key(0x5a) == 0);

    CHECK(set_clipboard_text("abc") && clipboard_text() == "abc");
    close_window();
    CHECK(!window_open());
}
