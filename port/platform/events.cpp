#include "events.h"
#include "error.h"
#include <deque>
#include <string.h>

namespace platform {

static std::deque<Event> window_events;
static std::deque<Event> input_events;
static bool keys[256];
static bool buttons[3];

void push_event(const Event &event)
{
    std::deque<Event> &queue = is_input(event) ? input_events : window_events;
    // motions are one as long as nothing else comes between
    if (event.kind == Event::Motion && !queue.empty() && queue.back().kind == Event::Motion) {
        queue.back().x += event.x;
        queue.back().y += event.y;
        queue.back().time = event.time;
        return;
    }
    queue.push_back(event);
    switch (event.kind) {
    case Event::Key:
        note("key %#x %s", event.key, event.down ? "down" : "up");
        break;
    case Event::Button:
        note("button %d %s", event.key, event.down ? "down" : "up");
        break;
    case Event::Focus:
        note("the keyboard is %s", event.down ? "the window's" : "another's");
        break;
    case Event::Close:
        note("the window is closed");
        break;
    case Event::Resized:
        note("the window is %d by %d", event.x, event.y);
        break;
    default:
        break;
    }
}

bool next_window_event(Event *event)
{
    pump_events();
    if (window_events.empty())
        return false;
    *event = window_events.front();
    window_events.pop_front();
    return true;
}

bool next_input_event(Event *event)
{
    pump_events();
    if (input_events.empty())
        return false;
    *event = input_events.front();
    input_events.pop_front();
    if (event->kind == Event::Key)
        keys[event->key & 0xff] = event->down;
    if (event->kind == Event::Button && event->key >= 0 && event->key < 3)
        buttons[event->key] = event->down;
    return true;
}

void unread_motion(int *x, int *y)
{
    pump_events();
    *x = *y = 0;
    for (const Event &event : input_events)
        if (event.kind == Event::Motion) {
            *x += event.x;
            *y += event.y;
        }
}

void drop_input()
{
    Event event;
    while (next_input_event(&event)) {
    }
}

bool key_down(int key) { return keys[key & 0xff]; }

bool button_down(int button) { return button >= 0 && button < 3 && buttons[button]; }

int american_key(int key)
{
    // From DIK_ESCAPE (1) on, as the numbers lie on the keyboard
    static const uint8_t plain[0x59] = {
        0, 0x1b, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0xbd, 0xbb, 0x08, 0x09,
        'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', 0xdb, 0xdd, 0x0d, 0x11, 'A', 'S',
        'D', 'F', 'G', 'H', 'J', 'K', 'L', 0xba, 0xde, 0xc0, 0x10, 0xdc, 'Z', 'X', 'C', 'V',
        'B', 'N', 'M', 0xbc, 0xbe, 0xbf, 0x10, 0x6a, 0x12, ' ', 0x14, 0x70, 0x71, 0x72, 0x73, 0x74,
        0x75, 0x76, 0x77, 0x78, 0x79, 0x90, 0x91, 0x24, 0x26, 0x21, 0x6d, 0x25, 0x0c, 0x27, 0x6b, 0x23,
        0x28, 0x22, 0x2d, 0x2e, 0, 0, 0xe2, 0x7a, 0x7b,
    };
    static const uint8_t extended[][2] = {
        {0x9c, 0x0d}, {0x9d, 0x11}, {0xb5, 0x6f}, {0xb7, 0x2c}, {0xb8, 0x12}, {0xc5, 0x13},
        {0xc7, 0x24}, {0xc8, 0x26}, {0xc9, 0x21}, {0xcb, 0x25}, {0xcd, 0x27}, {0xcf, 0x23},
        {0xd0, 0x28}, {0xd1, 0x22}, {0xd2, 0x2d}, {0xd3, 0x2e}, {0xdb, 0x5b}, {0xdc, 0x5c},
        {0xdd, 0x5d},
    };
    if (key >= 0 && key < (int)sizeof plain)
        return plain[key];
    for (const uint8_t *pair : extended)
        if (pair[0] == key)
            return pair[1];
    return 0;
}

}
