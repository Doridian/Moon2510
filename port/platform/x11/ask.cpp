// A small window of its own for what there is to say or to ask before the game
// has one: who starts the port from a file manager sees no log.
#include "../error.h"
#include "../font.h"
#include "../window.h"
#include <algorithm>
#include <memory>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

namespace platform {

namespace {

const unsigned long PAPER = 0xf4f4f4, INK = 0x202020, BUTTON = 0xdcdcdc, FIELD = 0xffffff, EDGE = 0x909090;

std::u16string characters_of(const std::string &text)
{
    std::u16string made;
    for (size_t i = 0; i < text.size();) {
        unsigned char first = text[i++];
        int more = first >= 0xf0 ? 3 : first >= 0xe0 ? 2 : first >= 0xc0 ? 1 : 0;
        unsigned code = more ? first & 0x3f >> more : first;
        for (; more && i < text.size(); more--)
            code = code << 6 | (text[i++] & 0x3f);
        made += (char16_t)(code < 0x10000 ? code : 0xfffd);
    }
    return made;
}

int width_of(Font *font, const std::u16string &text)
{
    int width = 0;
    for (char16_t character : text)
        width += font->advance(character);
    return width;
}

// The text in lines that fit, broken at blanks, or anywhere in a word that's
// longer than a line (a path)
std::vector<std::u16string> lines_of(Font *font, const std::u16string &text, int most)
{
    std::vector<std::u16string> lines(1);
    size_t blank = std::u16string::npos;        // the line's last one
    for (char16_t character : text) {
        std::u16string &line = lines.back();
        if (character == '\n') {
            lines.push_back({});
            blank = std::u16string::npos;
            continue;
        }
        line += character;
        if (character == ' ')
            blank = line.size() - 1;
        else if (width_of(font, line) > most) {
            size_t end = blank == std::u16string::npos ? line.size() - 1 : blank;
            std::u16string rest = line.substr(end + (blank != std::u16string::npos));
            line.resize(end);
            lines.push_back(rest);
            blank = std::u16string::npos;
        }
    }
    return lines;
}

struct Button {
    const char16_t *name;
    int x, y, width, height;

    bool has(int at_x, int at_y) const { return at_x >= x && at_y >= y && at_x < x + width && at_y < y + height; }
};

const char16_t OK[] = u"OK", QUIT[] = u"Quit", BROWSE[] = u"Browse...";
const int FIELD_LINES = 3;              // a long path is shown whole

class Box {
public:
    explicit Box(Display *display) : display(display) {}
    // The buttons from the left, the last at the right edge. field: what can be
    // written into, or null. False: it can't be shown
    bool open(const char *title, const std::vector<const char16_t *> &names, std::string *field);
    void say(const char *text);         // and as large as it takes
    const char16_t *answer();           // the button, or null: closed, or Escape
    std::string choose(const std::string &command);     // what another program's window gives

private:
    void draw_text(const std::u16string &text, int x, int y, unsigned long behind);
    void fill(int x, int y, int width, int height, unsigned long color);
    void draw();
    void write(XKeyEvent *event);
    void paste();

    Display *display;
    Window window = None;
    GC pen = nullptr;
    Atom close = None;
    std::unique_ptr<Font> font;
    WindowSize whole = {};
    std::vector<std::u16string> lines;
    std::vector<Button> buttons;
    std::string *field = nullptr;
    int high = 0, most = 0, margin = 0;         // a line, the text's width, the edge
    int width = 0, height = 0, field_y = 0;
};

void Box::fill(int x, int y, int wide, int tall, unsigned long color)
{
    XSetForeground(display, pen, EDGE);
    XFillRectangle(display, window, pen, x, y, wide, tall);
    XSetForeground(display, pen, color);
    XFillRectangle(display, window, pen, x + 1, y + 1, wide - 2, tall - 2);
}

void Box::draw_text(const std::u16string &text, int x, int y, unsigned long behind)
{
    int wide = width_of(font.get(), text);
    if (!wide)
        return;
    Picture picture(wide, high);
    int at = 0;
    for (char16_t character : text) {
        font->draw(character, &picture, at, 0);
        at += font->advance(character);
    }
    XImage image = {};
    image.width = wide;
    image.height = high;
    image.format = XYBitmap;
    image.data = (char *)picture.bits.data();
    image.byte_order = image.bitmap_bit_order = MSBFirst;
    image.bitmap_unit = image.bitmap_pad = 8;
    image.depth = 1;
    image.bytes_per_line = picture.across;
    if (!XInitImage(&image))
        return;
    XSetForeground(display, pen, INK);
    XSetBackground(display, pen, behind);
    XPutImage(display, window, pen, &image, 0, 0, x, y, wide, high);
}

void Box::draw()
{
    XClearWindow(display, window);
    for (size_t i = 0; i < lines.size(); i++)
        draw_text(lines[i], margin, margin + (int)i * high, PAPER);
    if (field) {
        int inside = high / 3;
        fill(margin, field_y, most, FIELD_LINES * high + 2 * inside, FIELD);
        std::vector<std::u16string> written = lines_of(font.get(), characters_of(*field + "_"), most - 2 * inside);
        size_t first = written.size() > (size_t)FIELD_LINES ? written.size() - FIELD_LINES : 0;
        for (size_t i = first; i < written.size(); i++)
            draw_text(written[i], margin + inside, field_y + inside + (int)(i - first) * high, FIELD);
    }
    for (const Button &button : buttons) {
        fill(button.x, button.y, button.width, button.height, BUTTON);
        draw_text(button.name, button.x + (button.width - width_of(font.get(), button.name)) / 2,
                  button.y + (button.height - high) / 2, BUTTON);
    }
}

bool Box::open(const char *title, const std::vector<const char16_t *> &names, std::string *written)
{
    whole = screen_size();
    int size = std::max(15, std::min(whole.width, whole.height) / 60);
    font.reset(make_font({"Arial", -size, 0, false, false}));
    XVisualInfo kind;                   // colours are given as 0xRRGGBB
    if (!font || !XMatchVisualInfo(display, DefaultScreen(display), 24, TrueColor, &kind))
        return false;
    field = written;
    high = font->metrics().height;
    margin = size * 3 / 2;
    most = std::min(size * 34, whole.width - 2 * margin);
    width = most + 2 * margin;
    for (const char16_t *name : names)
        buttons.push_back({name, 0, 0, size * 6, high * 8 / 5});
    Window root = DefaultRootWindow(display);
    XSetWindowAttributes about = {};
    about.background_pixel = PAPER;
    about.colormap = XCreateColormap(display, root, kind.visual, AllocNone);
    about.event_mask = ExposureMask | KeyPressMask | ButtonPressMask | ButtonReleaseMask;
    window = XCreateWindow(display, root, 0, 0, width, 1, 0, 24, InputOutput, kind.visual,
                           CWBackPixel | CWBorderPixel | CWColormap | CWEventMask, &about);
    XStoreName(display, window, title);
    char name[] = "moon2510";
    XClassHint hint = {name, name};
    XSetClassHint(display, window, &hint);
    close = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &close, 1);
    pen = XCreateGC(display, window, 0, nullptr);
    return true;
}

void Box::say(const char *text)
{
    lines = lines_of(font.get(), characters_of(text), most);
    int y = margin + (int)lines.size() * high + margin;
    if (field) {
        field_y = y - margin / 2;
        y = field_y + FIELD_LINES * high + 2 * (high / 3) + margin;
    }
    int x = width - margin;
    for (size_t i = buttons.size(); i--;) {
        x -= buttons[i].width;
        buttons[i].x = x;
        buttons[i].y = y;
        x -= margin / 2;
    }
    height = y + buttons[0].height + margin;
    XSizeHints hints = {};
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.max_width = width;
    hints.min_height = hints.max_height = height;
    XSetWMNormalHints(display, window, &hints);
    XMoveResizeWindow(display, window, (whole.width - width) / 2, (whole.height - height) / 2, width, height);
    XMapRaised(display, window);
    draw();
}

void Box::paste()
{
    std::string text = clipboard_text();
    text = text.substr(0, text.find_first_of("\r\n"));
    if (!text.empty())                  // a path takes the place of what's there
        *field = text;
}

void Box::write(XKeyEvent *event)
{
    KeySym key;
    char text[8];
    int count = XLookupString(event, text, sizeof text, &key, nullptr);
    if (event->state & ControlMask) {
        if (key == XK_v || key == XK_V)
            paste();
    } else if (key == XK_Insert && event->state & ShiftMask) {
        paste();
    } else if (key == XK_BackSpace) {
        while (!field->empty() && (field->back() & 0xc0) == 0x80)
            field->pop_back();
        if (!field->empty())
            field->pop_back();
    } else if (count == 1 && ((unsigned char)text[0] >= 0xa0 || (text[0] >= ' ' && text[0] < 0x7f))) {
        unsigned char character = text[0];      // Latin-1; others can be pasted
        if (character < 0x80)
            *field += (char)character;
        else
            *field += {(char)(0xc0 | character >> 6), (char)(0x80 | (character & 0x3f))};
    }
}

const char16_t *Box::answer()
{
    for (;;) {
        XEvent event;
        XNextEvent(display, &event);
        switch (event.type) {
        case Expose:
            if (!event.xexpose.count)
                draw();
            break;
        case KeyPress: {
            KeySym key = XLookupKeysym(&event.xkey, 0);
            if (key == XK_Return || key == XK_KP_Enter)
                return OK;
            if (key == XK_Escape)
                return nullptr;
            if (field) {
                write(&event.xkey);
                draw();
            }
            break;
        }
        case ButtonPress:
            // (without a window manager nobody else gives it the keyboard)
            XSetInputFocus(display, window, RevertToParent, CurrentTime);
            break;
        case ButtonRelease:
            for (const Button &button : buttons)
                if (event.xbutton.button == Button1 && button.has(event.xbutton.x, event.xbutton.y))
                    return button.name;
            break;
        case ClientMessage:
            if ((Atom)event.xclient.data.l[0] == close)
                return nullptr;
            break;
        }
    }
}

std::string Box::choose(const std::string &command)
{
    std::string chosen;
    FILE *program = popen(command.c_str(), "r");
    if (!program)
        return chosen;
    pollfd both[] = {{ConnectionNumber(display), POLLIN, 0}, {fileno(program), POLLIN, 0}};
    char block[4096];
    for (;;) {
        while (XPending(display)) {     // it's still to be seen, though nothing in it can be pressed
            XEvent event;
            XNextEvent(display, &event);
            if (event.type == Expose)
                draw();
        }
        if (poll(both, 2, -1) < 0 || !both[1].revents)
            continue;
        ssize_t got = read(both[1].fd, block, sizeof block);
        if (got <= 0)
            break;
        chosen.append(block, got);
    }
    pclose(program);
    return chosen.substr(0, chosen.find('\n'));
}

bool in_path(const std::string &program)
{
    std::string path = getenv("PATH") ? getenv("PATH") : "";
    for (size_t at = 0; at <= path.size();) {
        size_t end = std::min(path.find(':', at), path.size());
        if (end > at && !access((path.substr(at, end - at) + "/" + program).c_str(), X_OK))
            return true;
        at = end + 1;
    }
    return false;
}

// The desktop's own window to choose a folder with, where there's one
std::string chooser()
{
    static const struct { const char *program, *command; } known[] = {
        {"kdialog", "kdialog --title Moon2510 --getexistingdirectory \"$HOME\" 2>/dev/null"},
        {"zenity", "zenity --file-selection --directory --title=Moon2510 2>/dev/null"},
    };
    const char *desktop = getenv("XDG_CURRENT_DESKTOP");
    int first = desktop && strstr(desktop, "KDE") ? 0 : 1;
    for (int i : {first, 1 - first})
        if (in_path(known[i].program))
            return known[i].command;
    return std::string();
}

}

// Once the game has its window, which may cover the box and hold the mouse, the
// text is only in the log
Answer ask(const char *title, const char *text, Choices choices)
{
    log_line("%s: %s", title, text);
    Display *display = window_open() || choices != Choices::Ok ? nullptr : XOpenDisplay(nullptr);
    if (display) {
        Box box(display);
        if (box.open(title, {OK}, nullptr)) {
            box.say(text);
            box.answer();
        }
        XCloseDisplay(display);
    }
    switch (choices) {
    case Choices::Ok:
        return Answer::Ok;
    case Choices::YesNo:
        return Answer::No;
    case Choices::AbortRetryIgnore:
        return Answer::Abort;
    default:
        return Answer::Cancel;
    }
}

bool ask_folder(const char *title, const char *text, std::string *folder)
{
    log_line("%s: %s", title, text);
    Display *display = XOpenDisplay(nullptr);
    if (!display)
        return false;
    std::string other = chooser();
    std::vector<const char16_t *> names = {QUIT, OK};
    if (!other.empty())
        names.insert(names.begin(), BROWSE);
    Box box(display);
    const char16_t *answer = nullptr;
    if (box.open(title, names, folder)) {
        box.say(text);
        while ((answer = box.answer()) == BROWSE) {
            std::string chosen = box.choose(other);
            if (!chosen.empty()) {
                *folder = chosen;
                answer = OK;
                break;
            }
        }
    }
    XCloseDisplay(display);
    return answer == OK;
}

}
