// The research tree in a window as small as it can be. The original's is as large as the
// screen and has four rows of pictures without names, however large the screen is. Here each
// research is a card: a small picture, its name, and how far it is. The trees of each kind
// are put beside one another under the kind's name, and the window takes the room they need.
//
// What's in the tree and what a click orders is the original's: its places (ResearchNode),
// their tips and what the queue has of them are ResearchTree's own (src/researchtree.cpp).
#include <algorithm>
#include <bitset>
#include <climits>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include <windows.h>
#undef min
#undef max
#include "../../src/controls.h"
#include "../../src/dialog.h"
#include "../../src/dialogtext.h"
#include "../../src/game.h"
#include "../../src/looks.h"
#include "../../src/mesh.h"
#include "../../src/meshpicture.h"
#include "../../src/pagetools.h"
#include "../../src/params.h"
#include "../../src/player.h"
#include "../../src/port.h"
#include "../../src/renderer.h"
#include "../../src/researchlists.h"
#include "../../src/turnflags.h"
#include "../../src/unitbase.h"
#include "../../src/windowmessages.h"
#include "researchcards.h"

extern "C" int g_screen_width;
extern "C" int g_screen_height;
extern "C" float g_dialog_unit_scale;   // the screen's height in 480ths
extern "C" int g_mouse_position;        // where the mouse is, in eighths
extern "C" int g_mouse_position_y;
extern "C" DWORD g_frame_count;
extern "C" int g_nearer_is_smaller;
extern "C" unsigned g_turn_flags;
extern "C" int g_old_research_next_button, g_show_pause_research_button, g_old_pause_button;
extern "C" int g_research_tree_tips_shown;
extern "C" BYTE g_left_shift_key, g_right_shift_key, g_window_key;
extern "C" int g_scroll_items_back_key, g_scroll_items_forward_key, g_scroll_up_key, g_scroll_down_key;
extern "C" int is_paused();
extern "C" int commands_are_blocked();
extern "C" int get_pauses_in_research();
extern "C" int key_gives_command(int place, int key);
extern "C" void pause_game(int paused);
extern "C" void show_panel_tips(int shown);
extern "C" void research_node_tip(ResearchNode *place, WideText *out);
extern "C" int default_dialog_procedure(Dialog *window, unsigned message, int id, int param);

namespace {

// (std::wstring in the library has the system's characters, of 4 bytes)
typedef std::u16string Wide;

// The controls' numbers, which are the original's: ResearchTree::refresh and say_paused find
// them by these
enum {
    TITLE = 0x6045, CLOSE, OTHER_WINDOW, MONEY, PAUSED, LEFT, RIGHT, UP, DOWN, STOP
};
// The looks they have
enum {
    LABEL_LOOK = 2, BUTTON_LOOK = 3, CHECK_LOOK = 4, CARD_LOOK = 20, STOP_LOOK = 37, RESUME_LOOK = 39,
    RIGHT_LOOK = 41, LEFT_LOOK, DOWN_LOOK, UP_LOOK, CLOSE_LOOK, TITLE_LOOK = 61
};
// And the states of a card's: as it is, pressed, which has the sound, and lit
enum { PLAIN = 0, PRESSED = 4, LIT = 8, TICKED = 9 };

const DWORD SHOWN_CONTROL = 0x90000000;
enum { KINDS = 4 };
enum { WHEEL_TURNED = 0x20a };          // the message (WM_MOUSEWHEEL), with how far as the number

// How far a research is
enum State { DONE, POSSIBLE, RUNNING, WAITING, HELD, LOCKED, STATES };
const char *const STATE_NAMES[STATES] = {"Done", "Available", "Researching", "Waiting", "Paused", "Locked"};

bool shift() { return ((g_left_shift_key | g_right_shift_key) & 0x80) != 0; }
Wide wide(const char *text) { return Wide(text, text + strlen(text)); }
const WCHAR *characters(const Wide &text) { return (const WCHAR *)text.c_str(); }

Wide looked_up(const char *key)
{
    WideText text;
    text.init();
    look_up_text(&text, key);
    Wide found = (const char16_t *)text.buffer->text;
    drop_text(text);
    return found;
}

int all_money()
{
    Player *player = g_interface->get_part()->player;
    int money = 0;
    for (int i = 0; i < 4; i++)
        if (player->labs_by_level[i] > 0 && player->part_in(i))
            money += player->part_in(i)->money;
    return money;
}

// --- colours --------------------------------------------------------------------------------------

// Red is in the low byte, alpha in the high one
DWORD between(DWORD from, DWORD to, int percent)
{
    DWORD made = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        const int a = (int)(from >> shift & 0xff), b = (int)(to >> shift & 0xff);
        made |= (DWORD)(a + (b - a) * percent / 100) << shift;
    }
    return made;
}
enum : DWORD { WHITE = 0xffffffff, BLACK = 0xff000000 };

// The colour that the theme's texts have
DWORD theme_colour()
{
    const int *own = g_looks[LABEL_LOOK]->values(0, 0);
    return (own ? (DWORD)*own : g_looks[LABEL_LOOK]->state_font(0)->text_colour) | BLACK;
}

// --- drawn ----------------------------------------------------------------------------------------

struct LetGoOfLook {
    void operator()(WindowLook *look) const { look->give_up(); }
};
// Pictures of the screen that are kept: a frame's pieces, a text's characters
typedef std::unique_ptr<WindowLook, LetGoOfLook> Pictures;

Pictures no_pictures() { return Pictures(((WindowLook *)allocate_cleared(sizeof(WindowLook)))->construct()); }

void add_picture(ScreenPictureArray &array, ScreenPicture *picture)
{
    if (!picture)
        return;
    int last = array.count;
    array.set_size(last + 1, -1, 1);
    array.elements[last] = picture;
}

void draw(const ScreenPictureArray &array, DWORD colour)
{
    for (int i = 0; i < array.count; i++) {
        array.elements[i]->colour = colour;
        array.elements[i]->draw(0);
    }
}

void fill(const RECT &place, DWORD colour)
{
    if (place.left >= place.right || place.top >= place.bottom)
        return;
    g_set_textured(0);
    g_blend_alpha();
    g_draw_rectangle((float)place.left, (float)place.right, (float)place.top, (float)place.bottom, 0, 1, 0, 1,
                     colour, g_nearer_is_smaller ? 0.001f : 0.5f);
}

// The depth in a place set to the furthest, for a mesh that's drawn there next
void clear_depth(const RECT &place)
{
    g_set_textured(0);
    g_blend_alpha();
    g_test_depth(0);
    g_draw_rectangle((float)place.left, (float)place.right, (float)place.top, (float)place.bottom, 0, 1, 0, 1, 0,
                     g_depth_far - 0.001f);
    g_test_depth(1);
}

// The font of the cards, of any size: the theme's own is as large on a large screen as on a small
// one, so that a large one would show no more
GameFont *card_font(int size)
{
    static std::map<int, GameFont *> fonts;
    GameFont *&font = fonts[size];
    if (!font)
        font = make_font_of_size("Arial", size, 400, WHITE, 0xd0000000);
    return font;
}

int width_of(const GameFont *font, const Wide &text)
{
    int width = 0;
    for (char16_t c : text)
        width += font->glyphs[c].glyph_width;
    return width;
}

// A text in lines no wider than this. A word that's wider is broken
std::vector<Wide> wrapped(const GameFont *font, const Wide &text, int width)
{
    std::vector<Wide> lines(1);
    size_t at = 0;
    while (at < text.size()) {
        size_t end = text.find(u' ', at);
        if (end == Wide::npos)
            end = text.size();
        Wide word = text.substr(at, end - at);
        at = end + 1;
        if (word.empty())
            continue;
        Wide longer = lines.back().empty() ? word : lines.back() + u' ' + word;
        if (width_of(font, longer) <= width) {
            lines.back() = longer;
            continue;
        }
        if (!lines.back().empty())
            lines.emplace_back();
        for (char16_t c : word) {
            if (!lines.back().empty() && width_of(font, lines.back() + c) > width)
                lines.emplace_back();
            lines.back() += c;
        }
    }
    return lines;
}

void add_text(WindowLook *pictures, GameFont *font, const Wide &text, int x, int y)
{
    RECT whole = {0, 0, g_screen_width, g_screen_height};
    for (char16_t c : text) {
        if (c != ' ')
            add_picture(pictures->characters, font->draw_character(c, x, y, &whole, WHITE, 0, 0, 0, 1));
        x += font->glyphs[c].glyph_width;
    }
}

// --- the cards ------------------------------------------------------------------------------------

struct Card {
    ResearchNode *node;
    std::vector<int> under;             // the cards of the ones that need it
    int above;                          // that of the one it needs, or -1
    int left, row;                      // how far from the left, and its row among its kind's
    int kind;
    Wide name;
    Mesh *mesh;
    const MeshPose *pose;

    RECT place;                         // on the screen, while it's shown
    bool is_shown;
    Pictures plain, lit, text, number;  // its frame, the same lit, its name, and its number
    int drawn_number;                   // in the queue
};

// How large the cards are, and where
struct Measures {
    int lines, text_width;              // a name's
    int picture_width;
    int width, height;                  // a card's,
    int across, down;                   // and with the room to the next
    int first_rows[KINDS + 1];          // each kind's first row, and the end of the last's
    int content_width, content_height;
    std::vector<std::pair<int, int>> places;        // how far each card is from the
                                        // left, and its row among its kind's
};

typedef std::set<std::pair<int, int>> Cells;    // rows and columns

// A tree, from its own first row: the places of its cards, and of the lines to the right of them.
// No two lines go through the same place, so that each is followed without a doubt
struct Shape {
    std::vector<std::pair<int, std::pair<int, int>>> cards;
    Cells taken, lines;
};

// What a state looks like, and its name
struct Sample {
    RECT place;
    Pictures plain, lit, text, mark;
};

struct Tree {
    ResearchTree *window;
    GameFont *font;
    std::vector<Card> cards;
    std::vector<int> roots;
    std::vector<Shape> shapes;          // the trees, the largest first
    Wide kind_names[KINDS];
    Measures sizes;
    RECT view;                          // where the cards are
    int shown_bottom;                   // and how far down there are any that are shown
    std::vector<int> row_tops;          // where each row begins, from the first's
    int first_row, first_column;
    int last_first_row, last_first_column;      // the furthest it can be scrolled
    RECT made_for;                      // the window's place when the pictures were made
    std::vector<std::pair<Pictures, int>> headings;     // and the end of each one's text
    RECT heading_lines[KINDS];
    Button *frame;                      // what the frames are made with; not in the window
    Sample samples[STATES];             // under the cards
    int pressed;                        // the card that the left button went down on, or -1
    bool is_right_down, is_dragged;
    int press_x, press_y;
    Control *scroll[4];                 // the buttons that scroll: LEFT to DOWN, or 0

    int gap() const { return std::max(3, font->line_height / 4); }
    int heading_height() const { return font->line() + gap(); }
    int frame_width() const { return magnitude(g_looks[CARD_LOOK]->width) / 2; }
    int bar_height() const { return std::max(3, font->line_height / 5); }

    ~Tree();
    void add_cards(ResearchNode *node, int above, int kind);
    int lines_at(int width) const;
    struct Arrangement {
        std::vector<std::pair<int, int>> places;    // each card's part and its row in its kind
        int first_rows[KINDS + 1];
    };
    std::map<int, Arrangement> arrangements;        // by the parts there's room for
    const Arrangement &arrangement(int parts);
    void arrange(Measures *made, int parts);
    bool measure(int width, int height);
    void scroll_to(int column, int row);
    void make_frame(const RECT &place, Pictures *plain, Pictures *lit);
    void make_pictures();
    int card_at(int x, int y) const;
    State state_of(const Card &card, int *number, int *percent) const;
    void draw_lines(const Card &card, DWORD colour, const std::set<int> *only) const;
    void draw_card(Card &card, bool is_lit, bool is_under_mouse);
    void draw_legend();
    void draw_all();
    RECT picture_place(const RECT &card) const;
};

std::map<const ResearchTree *, std::unique_ptr<Tree>> g_trees;

Tree *tree_of(const Dialog *window)
{
    auto found = g_trees.find((const ResearchTree *)window);
    return found == g_trees.end() ? nullptr : found->second.get();
}

Tree::~Tree()
{
    for (Card &card : cards)
        if (card.mesh)
            card.mesh->release_reference();
    if (frame)
        frame->deleting_destructor(1);
}

void Tree::add_cards(ResearchNode *node, int above, int kind)
{
    const ResearchItem &item = g_parameters.items.elements[node->item];
    int index = (int)cards.size();
    cards.emplace_back();
    Card &card = cards.back();
    card.node = node;
    card.above = above;
    card.kind = kind;
    card.name = looked_up((std::string("translate") + item.name).c_str());
    if (item.mesh_name) {
        card.mesh = load_mesh(item.mesh_name);
        card.pose = (const MeshPose *)values_of((int)((g_page_poses & 0xffff0000) + item.mesh_pose));
    }
    if (above >= 0)
        cards[above].under.push_back(index);
    else
        roots.push_back(index);
    for (int i = 0; i < node->children.count; i++)
        if (node->children.elements[i])
            add_cards(node->children.elements[i], index, kind);
}

// --- arranged -------------------------------------------------------------------------------------

bool is_free(const Cells &taken, const Cells &wanted, int down, int right)
{
    for (const auto &cell : wanted)
        if (taken.count({cell.first + down, cell.second + right}))
            return false;
    return true;
}

void take(Cells *taken, const Cells &more, int down, int right)
{
    for (const auto &cell : more)
        taken->insert({cell.first + down, cell.second + right});
}

Shape shape_of(const std::vector<Card> &cards, int index, int column)
{
    Shape made;
    made.cards.push_back({index, {0, column}});
    made.taken.insert({0, column});
    int row = 0;
    for (size_t i = 0; i < cards[index].under.size(); i++) {
        Shape under = shape_of(cards, cards[index].under[i], column + 1);
        if (i)
            row++;
        while (!is_free(made.taken, under.taken, row, 0) || !is_free(made.lines, under.lines, row, 0))
            row++;
        for (const auto &one : under.cards)
            made.cards.push_back({one.first, {one.second.first + row, one.second.second}});
        take(&made.taken, under.taken, row, 0);
        take(&made.lines, under.lines, row, 0);
    }
    for (int i = 0; i <= row && !cards[index].under.empty(); i++)
        made.lines.insert({i, column});
    return made;
}

int columns_of(const Shape &shape)
{
    int last = 0;
    for (const auto &cell : shape.taken)
        last = std::max(last, cell.second);
    return last + 1;
}

// Trees aren't put in columns but in parts of them, so that there's more room between two trees
// than between a card and the ones that need it
enum { PARTS = 6, MOST_PARTS = 512 };
typedef std::bitset<MOST_PARTS> Row;

// The rows of a tree, as others keep out of them: its cards, what its lines go past, and one part more
std::vector<Row> rows_of(const Shape &shape)
{
    std::vector<Row> rows;
    for (const Cells *cells : {&shape.taken, &shape.lines})
        for (const auto &cell : *cells) {
            if ((int)rows.size() <= cell.first)
                rows.resize(cell.first + 1);
            for (int i = 0; i <= PARTS; i++)
                rows[cell.first].set(std::min(cell.second * PARTS + i, MOST_PARTS - 1));
        }
    return rows;
}

bool is_free(const std::vector<Row> &taken, const std::vector<Row> &wanted, int down, int right)
{
    for (size_t i = 0; i < wanted.size() && i + down < taken.size(); i++)
        if ((taken[i + down] & wanted[i] << right).any())
            return false;
    return true;
}

// Trees put beside one another in this order, each as far up as there's room, then as far left
struct Packed {
    std::vector<std::pair<int, int>> places;    // each tree's row and part
    int rows;
};

Packed pack(const std::vector<const Shape *> &trees, int parts)
{
    Packed made;
    std::vector<Row> taken;
    for (const Shape *tree : trees) {
        const std::vector<Row> rows = rows_of(*tree);
        const int room = std::max(0, parts - columns_of(*tree) * PARTS);
        int down = 0, right = 0;
        while (!is_free(taken, rows, down, right))
            if (++right > room) {
                right = 0;
                down++;
            }
        if (taken.size() < down + rows.size())
            taken.resize(down + rows.size());
        for (size_t i = 0; i < rows.size(); i++)
            taken[down + i] |= rows[i] << right;
        made.places.push_back({down, right});
    }
    made.rows = (int)taken.size();
    return made;
}

// Where every card is in this width: the trees by their kinds, the largest first, or with another
// one before it if that takes fewer rows
const Tree::Arrangement &Tree::arrangement(int parts)
{
    auto found = arrangements.find(parts);
    if (found != arrangements.end())
        return found->second;
    Arrangement &made = arrangements[parts];
    made.places.assign(cards.size(), {0, 0});
    int row = 0;
    for (int kind = 0; kind < KINDS; kind++) {
        made.first_rows[kind] = row;
        std::vector<const Shape *> trees, best_order;
        for (const Shape &shape : shapes)
            if (cards[shape.cards[0].first].kind == kind)
                trees.push_back(&shape);
        if (trees.empty())
            continue;
        Packed best;
        for (size_t first = 0; first < trees.size(); first++) {
            std::vector<const Shape *> order = trees;
            const auto moved = order.begin() + (std::ptrdiff_t)first;
            std::rotate(order.begin(), moved, moved + 1);
            Packed one = pack(order, parts);
            if (!first || one.rows < best.rows) {
                best = one;
                best_order = order;
            }
        }
        for (size_t i = 0; i < best_order.size(); i++)
            for (const auto &one : best_order[i]->cards)
                made.places[one.first] = {one.second.second * PARTS + best.places[i].second,
                                          one.second.first + best.places[i].first};
        row += best.rows;
    }
    made.first_rows[KINDS] = row;
    return made;
}

void Tree::arrange(Measures *made, int parts)
{
    const Arrangement &from = arrangement(parts);
    int kinds_shown = 0;
    for (int kind = 0; kind <= KINDS; kind++) {
        made->first_rows[kind] = from.first_rows[kind];
        kinds_shown += kind && from.first_rows[kind] > from.first_rows[kind - 1] ? 1 : 0;
    }
    made->places.clear();
    made->content_width = 0;
    for (const auto &place : from.places) {
        const int x = place.first * made->across / PARTS;
        made->places.push_back({x, place.second});
        made->content_width = std::max(made->content_width, x + made->width);
    }
    made->content_height = from.first_rows[KINDS] * made->down + kinds_shown * heading_height();
}

// How many lines the longest name takes in this width
int Tree::lines_at(int width) const
{
    size_t lines = 1;
    for (const Card &card : cards)
        lines = std::max(lines, wrapped(font, card.name, width).size());
    return (int)lines;
}

// The arrangement for this much room: the one that covers the least of what fits, or else that
// needs the least scrolling. Whether all of it fits
bool Tree::measure(int width, int height)
{
    int depth = 1, widest_word = 1, widest_name = 1;
    for (const Shape &shape : shapes)
        depth = std::max(depth, columns_of(shape));
    for (const Card &card : cards) {
        widest_name = std::max(widest_name, width_of(font, card.name));
        size_t at = 0;
        while (at < card.name.size()) {
            size_t end = std::min(card.name.find(u' ', at), card.name.size());
            widest_word = std::max(widest_word, width_of(font, card.name.substr(at, end - at)));
            at = end + 1;
        }
    }
    // (a mod's name can be one very long word: that one is broken, and the cards stay cards)
    const int most_text = 12 * font->line_height;
    widest_word = std::min(widest_word, most_text);
    widest_name = std::min(widest_name, most_text);
    enum { SIDE_COST = 4 };
    bool found = false, found_fits = false;
    int64_t best = 0;
    for (int lines = 2; lines <= 3; lines++) {
        Measures one;
        // The narrowest text that takes no more lines than that, but no word broken for it
        int narrow = widest_word;
        one.text_width = widest_name;
        while (narrow < one.text_width) {
            const int middle = (narrow + one.text_width) / 2;
            if (lines_at(middle) <= lines)
                one.text_width = middle;
            else
                narrow = middle + 1;
        }
        one.lines = lines_at(one.text_width);
        one.height = one.lines * font->line_height + bar_height() + 2 * frame_width() + gap();
        one.picture_width = one.height - 2 * frame_width();
        const int others = one.text_width + 2 * frame_width() + gap() * 3 / 2;
        // The pictures a little narrower if every column is in sight then
        const int most_wide = (width - (depth - 1) * font->line_height) / depth - others;
        if (most_wide < one.picture_width && most_wide >= one.picture_width * 2 / 3)
            one.picture_width = most_wide;
        one.width = one.picture_width + others;
        one.across = one.width + font->line_height;
        one.down = one.height + gap();
        const int most = std::min((width + one.across - one.width) * PARTS / one.across, (int)MOST_PARTS);
        for (int parts = depth * PARTS; parts <= std::max(most, depth * PARTS); parts += PARTS / 2) {
            arrange(&one, parts);
            const bool fits = one.content_width <= width && one.content_height <= height;
            int64_t cost = (int64_t)one.content_width * one.content_height;
            if (!fits)          // how much is out of sight; to the side is worse
                cost = SIDE_COST * (int64_t)std::max(0, one.content_width - width) * one.content_height
                    + (int64_t)std::max(0, one.content_height - height) * width;
            if (!found || (fits && !found_fits) || (fits == found_fits && cost < best)) {
                found = true;
                found_fits = fits;
                best = cost;
                sizes = one;
            }
        }
    }
    row_tops.clear();
    int y = 0;
    for (int kind = 0; kind < KINDS; kind++)
        for (int row = sizes.first_rows[kind]; row < sizes.first_rows[kind + 1]; row++) {
            row_tops.push_back(y);
            y += sizes.down + (row == sizes.first_rows[kind] ? heading_height() : 0);
        }
    for (size_t i = 0; i < cards.size(); i++) {
        cards[i].left = sizes.places[i].first;
        cards[i].row = sizes.places[i].second;
    }
    return found_fits;
}

// --- shown ----------------------------------------------------------------------------------------

RECT Tree::picture_place(const RECT &card) const
{
    int edge = frame_width();
    RECT place = {card.left + edge, card.top + edge, 0, card.bottom - edge};
    place.right = place.left + sizes.picture_width;
    return place;
}

void Tree::make_frame(const RECT &place, Pictures *plain, Pictures *lit)
{
    frame->screen_place = place;
    frame->control_flags = PLAIN;
    *plain = no_pictures();
    frame->make_frame_images(plain->get(), 0);
    frame->control_flags = LIT;
    *lit = no_pictures();
    frame->make_frame_images(lit->get(), 0);
}

// The pictures of what's in sight made, where it is now
void Tree::make_pictures()
{
    window->clear_tree();               // the tips
    made_for = window->screen_place;
    headings.clear();
    const int top = row_tops.empty() ? 0 : row_tops[first_row];
    // Scrolled to the side by columns, but not past the end
    const int hidden = std::max(0, sizes.content_width - (int)(view.right - view.left));
    const int from_left = std::min(first_column * sizes.across, hidden);
    shown_bottom = view.top;
    for (int kind = 0; kind < KINDS; kind++) {
        headings.emplace_back(no_pictures(), 0);
        heading_lines[kind] = {0, 0, 0, 0};
        if (sizes.first_rows[kind] == sizes.first_rows[kind + 1])
            continue;
        int y = view.top + row_tops[sizes.first_rows[kind]] - top;
        if (y < view.top || y + heading_height() + sizes.height > view.bottom)
            continue;
        add_text(headings[kind].first.get(), font, kind_names[kind], view.left, y);
        int middle = y + font->line_height / 2;
        heading_lines[kind] = {view.left + width_of(font, kind_names[kind]) + gap() * 2, middle, view.right,
                               middle + std::max(1, font->line_height / 14)};
    }
    for (Card &card : cards) {
        int row = sizes.first_rows[card.kind] + card.row;
        int y = view.top + row_tops[row] - top + (card.row ? 0 : heading_height());
        int x = view.left + card.left - from_left;
        card.place = {x, y, x + sizes.width, y + sizes.height};
        card.is_shown = x >= view.left && card.place.right <= view.right && y >= view.top
            && card.place.bottom <= view.bottom;
        for (Pictures *kept : {&card.plain, &card.lit, &card.text, &card.number})
            kept->reset();
        card.drawn_number = -1;
        if (!card.is_shown)
            continue;
        shown_bottom = std::max<int>(shown_bottom, card.place.bottom);
        make_frame(card.place, &card.plain, &card.lit);
        card.text = no_pictures();
        std::vector<Wide> lines = wrapped(font, card.name, sizes.text_width);
        x = picture_place(card.place).right + gap() / 2;
        y += frame_width() + gap() / 2 + (sizes.lines - (int)lines.size()) * font->line_height / 2;
        for (const Wide &line : lines) {
            add_text(card.text.get(), font, line, x, y);
            y += font->line_height;
        }
        if (!g_research_tree_tips_shown)
            continue;
        WideText said;
        said.init();
        research_node_tip(card.node, &said);
        PlaceTip *tip = (PlaceTip *)allocate_cleared(sizeof(PlaceTip));
        tip->construct();
        set_vftable(tip, &PlaceTip::vftable);
        tip->node = card.node;
        int last = window->node_tips.count;
        array_set_size(&window->node_tips, last + 1);
        window->node_tips.elements[last] = tip;
        tip->references++;
        tip->make_tip(said.buffer->text, &card.place, 0, 0, 0, 0);
        drop_text(said);
    }
}

void Tree::scroll_to(int column, int row)
{
    first_column = std::max(0, std::min(column, last_first_column));
    first_row = std::max(0, std::min(row, last_first_row));
    const bool can[4] = {first_column > 0, first_column < last_first_column, first_row > 0,
                         first_row < last_first_row};
    for (int i = 0; i < 4; i++)
        if (scroll[i])
            scroll[i]->enable(can[i]);
    make_pictures();
}

int Tree::card_at(int x, int y) const
{
    const POINT point = {x, y};
    for (size_t i = 0; i < cards.size(); i++)
        if (cards[i].is_shown && PtInRect(&cards[i].place, point))
            return (int)i;
    return -1;
}

State Tree::state_of(const Card &card, int *number, int *percent) const
{
    *number = -1;
    *percent = 0;
    if (card.node->is_done)
        return DONE;
    const ResearchQueue *queue = g_interface->get_part()->get_research_queue();
    for (int i = 0; i < queue->count; i++) {
        const ResearchQueueEntry &entry = queue->elements[i];
        if (entry.item_index != card.node->item)
            continue;
        *number = entry.queue_number;
        if (entry.whole_time > 0)
            *percent = std::max(0, std::min(100, (int)((int64_t)(entry.whole_time - entry.time_left) * 100
                                                         / entry.whole_time)));
        return entry.queue_state == RESEARCH_IS_HELD ? HELD : entry.queue_state == RESEARCH_GOES_ON ? RUNNING : WAITING;
    }
    return card.above < 0 || cards[card.above].node->is_done ? POSSIBLE : LOCKED;
}

// The lines from a card to the ones that need it, or to some of them only. They end with the last
// row that's shown: one that goes on there leads further down
void Tree::draw_lines(const Card &card, DWORD colour, const std::set<int> *only) const
{
    const int thick = std::max(2, font->line_height / 9);
    const int middle = card.place.right + (sizes.across - sizes.width - thick) / 2;
    auto line = [&](int left, int top, int right, int bottom) {
        RECT place = {std::max<int>(left, view.left), std::max<int>(top, view.top), std::min<int>(right, view.right),
                      std::min<int>(bottom, shown_bottom)};
        fill(place, colour);
    };
    auto is_row_shown = [&](const Card &one) { return one.place.top >= view.top && one.place.bottom <= view.bottom; };
    const int from = (card.place.top + card.place.bottom - thick) / 2;
    int last = INT_MIN;
    for (int index : card.under) {
        if (only && !only->count(index))
            continue;
        const Card &under = cards[index];
        const int to = (under.place.top + under.place.bottom - thick) / 2;
        if (is_row_shown(under))
            line(middle + thick, to, under.place.left, to + thick);
        last = std::max(last, to);
    }
    if (last == INT_MIN)
        return;
    if (is_row_shown(card))
        line(card.place.right, from, middle, from + thick);
    line(middle, from, middle + thick, last + thick);
}

// What each state is drawn with: how much light its frame has, its name, from the theme's colour
// to white and then less of that, and its picture, all in percent
// (the pictures are small, so the camera is nearer than the original's)
const float NEARER = 0.85f;

struct Light {
    int frame, whiteness, text, mesh;
};
const Light LIGHTS[STATES] = {
    {70, 80, 100, 110},                 // done
    {100, 100, 100, 125},               // possible
    {100, 100, 100, 125},               // running
    {100, 100, 100, 125},               // waiting
    {100, 100, 100, 125},               // held
    {55, 60, 82, 70},                   // locked
};

DWORD lit_colour(DWORD theme, int percent)
{
    return percent <= 100 ? between(BLACK, theme, percent) : between(theme, WHITE, percent - 100);
}

DWORD text_colour(State state)
{
    return between(BLACK, between(theme_colour(), WHITE, LIGHTS[state].whiteness), LIGHTS[state].text);
}

// A frame and what's in it, by its state
void draw_tile(const Pictures &plain, const Pictures &lit, const RECT &inside, State state, bool is_lit)
{
    const DWORD theme = theme_colour();
    draw((is_lit || state == RUNNING ? lit : plain)->pieces, between(BLACK, WHITE, is_lit ? 100 : LIGHTS[state].frame));
    // (one theme has no frame for these: an outline of its own colour)
    if (!plain->pieces.count) {
        const DWORD outline = is_lit ? (DWORD)WHITE : lit_colour(theme, LIGHTS[state].frame * 7 / 10);
        const int thick = std::max(1, g_screen_height / 1000);
        fill({inside.left, inside.top, inside.right, inside.top + thick}, outline);
        fill({inside.left, inside.bottom - thick, inside.right, inside.bottom}, outline);
        fill({inside.left, inside.top + thick, inside.left + thick, inside.bottom - thick}, outline);
        fill({inside.right - thick, inside.top + thick, inside.right, inside.bottom - thick}, outline);
    }
    if (state == DONE)
        fill(inside, between(theme & 0xffffff, theme, 22));
    else if (state == LOCKED)
        fill(inside, 0x40000000);
}

// The mark of a research that's held, two bars, in a place's lower left corner
void draw_held_mark(int left, int bottom, int height)
{
    const int thick = std::max(2, height / 5);
    fill({left, bottom - height, left + thick * 5, bottom}, 0xd0000000);
    for (int i = 1; i < 5; i += 2)
        fill({left + i * thick, bottom - height + thick, left + (i + 1) * thick, bottom - thick}, WHITE);
}

void draw_bar(RECT place, int percent, DWORD colour)
{
    fill(place, 0xc0000000);
    place.right = place.left + (place.right - place.left) * percent / 100;
    fill(place, colour);
}

void Tree::draw_card(Card &card, bool is_lit, bool is_under_mouse)
{
    int number, percent;
    const State state = state_of(card, &number, &percent);
    const DWORD theme = theme_colour();
    const Light &light = LIGHTS[state];
    const int edge = frame_width();
    const RECT &at = card.place;
    const RECT inside = {at.left + edge, at.top + edge, at.right - edge, at.bottom - edge};
    const RECT picture = picture_place(at);

    draw_tile(card.plain, card.lit, inside, state, is_lit);
    if (card.mesh) {
        clear_depth(picture);
        const int *scene = g_looks[CARD_LOOK]->values(LIT, 4);
        const int bright = is_under_mouse ? 150 : light.mesh;
        light_button_scene(lit_colour(scene[0], bright), lit_colour(scene[1], bright), (float)scene[2],
                           (float)scene[3], (float)scene[4]);
        static const MeshPose usual = {{0.0f, 0.0f, 2.0f, 0.0f, 1.0f}};
        const float *numbers = (card.pose ? card.pose : &usual)->numbers;
        Mesh *meshes[9] = {card.mesh};
        draw_button_design(meshes, &picture, numbers[2] * NEARER, numbers[3], numbers[4], g_frame_count * 0.125f, 0, 0,
                           numbers[0], numbers[1], g_interface->get_part()->player->colour);
        end_button_scene(&picture);
        if (state == LOCKED)            // (some meshes shine by themselves)
            fill(picture, 0x40000000);
    }
    draw(card.text->characters, is_lit ? (DWORD)WHITE : text_colour(state));

    if (state == RUNNING || (percent && state != DONE))
        draw_bar({picture.right + gap() / 2, inside.bottom - bar_height(), inside.right - gap() / 2, inside.bottom - 1},
                 percent, lit_colour(theme, state == RUNNING ? 130 : 70));
    // In the picture's lower corner: its number in the queue, or that it's held
    const int line = font->line_height;
    if (state == HELD) {
        draw_held_mark(picture.left, picture.bottom, line);
    } else if (number > 0) {
        if (number != card.drawn_number) {
            card.number = no_pictures();
            Wide digits = wide(std::to_string(number).c_str());
            add_text(card.number.get(), font, digits, picture.left + 2, picture.bottom - line);
            card.drawn_number = number;
        }
        int across = width_of(font, wide(std::to_string(number).c_str())) + 4;
        fill({picture.left, picture.bottom - line, picture.left + across, picture.bottom}, lit_colour(theme, 55));
        draw(card.number->characters, WHITE);
    }
}

void Tree::draw_all()
{
    if (memcmp(&made_for, &window->screen_place, sizeof made_for) != 0) {
        OffsetRect(&view, window->screen_place.left - made_for.left, window->screen_place.top - made_for.top);
        make_pictures();
    }
    const DWORD theme = theme_colour();
    for (int kind = 0; kind < KINDS; kind++) {
        fill(heading_lines[kind], between(theme & 0xffffff, theme, 50));
        draw(headings[kind].first->characters, theme);
    }
    // What the one under the mouse needs, and what needs it
    const int chosen = card_at(g_mouse_position / 8, g_mouse_position_y / 8);
    std::set<int> lit;
    if (chosen >= 0) {
        lit.insert(chosen);
        for (int above = cards[chosen].above; above >= 0; above = cards[above].above)
            lit.insert(above);
        lit.insert(cards[chosen].under.begin(), cards[chosen].under.end());
    }
    for (const Card &card : cards)
        draw_lines(card, lit_colour(theme, card.node->is_done ? 150 : 90), nullptr);
    for (int index : lit)
        draw_lines(cards[index], WHITE, &lit);
    for (size_t i = 0; i < cards.size(); i++)
        if (cards[i].is_shown)
            draw_card(cards[i], lit.count((int)i) != 0, (int)i == chosen);
}

// What each state looks like, under the cards
void Tree::draw_legend()
{
    const DWORD theme = theme_colour();
    const int edge = frame_width();
    for (int i = 0; i < STATES; i++) {
        const Sample &sample = samples[i];
        const RECT &at = sample.place;
        const RECT inside = {at.left + edge, at.top + edge, at.right - edge, at.bottom - edge};
        draw_tile(sample.plain, sample.lit, inside, (State)i, false);
        if (i == RUNNING)
            draw_bar({inside.left + 1, inside.bottom - bar_height(), inside.right - 1, inside.bottom - 1}, 60,
                     lit_colour(theme, 130));
        else if (i == HELD)
            draw_held_mark(inside.left, inside.bottom, inside.bottom - inside.top);
        else if (i == WAITING)
            fill({inside.left, inside.top, (inside.left + inside.right) / 2, inside.bottom}, lit_colour(theme, 55));
        draw(sample.mark->characters, WHITE);
        draw(sample.text->characters, text_colour((State)i));
    }
}

// --- the window -----------------------------------------------------------------------------------

int research_message(Dialog *dialog, unsigned message, int id, int param);

void draw_window(ResearchTree *window, int how)
{
    if (window->window_flags >> 7 & 1 || !window->images.count)
        return;
    window->draw_images(how);
    if (Tree *tree = tree_of(window)) {
        tree->draw_all();
        tree->draw_legend();
    }
    window->draw_children(how);
}

ResearchTree *deleted(ResearchTree *window, unsigned flags)
{
    g_trees.erase(window);
    return window->own_deleting_destructor(flags);
}

// Dragged with the right button
int mouse_moved(ResearchTree *window, int x, int y, int keys)
{
    Tree *tree = tree_of(window);
    if (!tree || !(keys & 2)) {
        if (tree)
            tree->is_right_down = tree->is_dragged = false;
        return -1;
    }
    if (!tree->is_right_down) {
        tree->is_right_down = true;
        tree->press_x = x;
        tree->press_y = y;
    }
    int right = tree->press_x - x, down = tree->press_y - y;
    if (std::max(abs(right), abs(down)) >= scaled(5.0f))
        tree->is_dragged = true;
    if (!tree->is_dragged)
        return -1;
    int columns = right / (tree->sizes.across / 2), rows = down / (tree->sizes.down / 2);
    if (columns)
        tree->press_x = x;
    if (rows)
        tree->press_y = y;
    if (columns || rows)
        tree->scroll_to(tree->first_column + columns, tree->first_row + rows);
    return -1;
}

// The original's functions for the window, but for these three
const Vftable *own_functions()
{
    typedef void (*Function)();
    enum { DELETED = 0, DRAWN = 5, MOUSE_MOVED = 20, COUNT = 50 };
    static Function functions[COUNT];
    if (!functions[DELETED]) {
        memcpy(functions, &ResearchTree::vftable, sizeof functions);
        functions[DELETED] = (Function)deleted;
        functions[DRAWN] = (Function)draw_window;
        functions[MOUSE_MOVED] = (Function)mouse_moved;
    }
    return (const Vftable *)functions;
}

Button *add_button(ResearchTree *window, int id, int look, const WCHAR *text, const RECT &at)
{
    Button *button = ((Button *)allocate_cleared(sizeof(Button)))->construct();
    button->make_by_text(text, SHOWN_CONTROL, &at, window, id, g_looks[look]);
    return button;
}

TextControl *add_label(ResearchTree *window, int id, int look, const Wide &text, const RECT &at)
{
    TextControl *label = new_label();
    label->make_text(characters(text), SHOWN_CONTROL, &at, window, id, g_looks[look]);
    return label;
}

SIZE size_of(const Wide &text, int look)
{
    return measure_text(characters(text), 0, g_looks[look]->state_font(0), -1, 0);
}

// What's above the cards, from the right: the buttons that close the window, open the other one
// and stop the researches, and the money. And the title at the left
struct Head {
    Wide title, money, other, stop, resume;
    int button_height, height, title_height;
    int close_width, other_width, stop_width, money_width, digits_width, title_width;
    int space;

    Head();
    int width() const
    {
        return title_width + money_width + digits_width + stop_width + other_width + close_width + 7 * space;
    }
    void add_to(ResearchTree *window, RECT area) const;
};

Head::Head()
{
    title = looked_up("translateResearchTreeDialogTitle");
    money = looked_up("translateResearchCenterMoney");
    other = looked_up("translateResearchesDialogTitle");
    stop = looked_up("translatePauseResearching");
    resume = looked_up("translateResumeResearching");
    space = scaled(2.0f);
    const int frame = magnitude(g_looks[BUTTON_LOOK]->width);
    close_width = g_looks[CLOSE_LOOK]->width;
    button_height = g_looks[CLOSE_LOOK]->height;
    other_width = g_old_research_next_button ? g_looks[LEFT_LOOK]->width : size_of(other, BUTTON_LOOK).cx + frame;
    stop_width = !g_show_pause_research_button ? 0
        : g_old_pause_button ? g_looks[STOP_LOOK]->width
        : std::max(size_of(stop, BUTTON_LOOK).cx, size_of(resume, BUTTON_LOOK).cx) + frame;
    money_width = size_of(money, LABEL_LOOK).cx;
    digits_width = size_of(wide("7654321"), LABEL_LOOK).cx;
    title_width = size_of(title, TITLE_LOOK).cx;
    title_height = g_looks[TITLE_LOOK]->state_font(0)->line();
    height = std::max(button_height, title_height + space) + space;
}

void Head::add_to(ResearchTree *window, RECT area) const
{
    const bool is_stopped = g_interface->get_part()->player->is_research_paused != 0;
    const WCHAR none[1] = {0};
    RECT at = {area.right - close_width, area.top, area.right, area.top + button_height};
    add_button(window, CLOSE, CLOSE_LOOK, none, at);
    at.right = at.left - space;
    at.left = at.right - other_width;
    if (g_old_research_next_button)
        add_button(window, OTHER_WINDOW, LEFT_LOOK, none, at);
    else
        add_button(window, OTHER_WINDOW, BUTTON_LOOK, characters(other), at);
    if (stop_width) {
        at.right = at.left - space;
        at.left = at.right - stop_width;
        if (g_old_pause_button)
            add_button(window, STOP, is_stopped ? RESUME_LOOK : STOP_LOOK, none, at);
        else
            add_button(window, STOP, BUTTON_LOOK, characters(is_stopped ? resume : stop), at);
    }
    const int line = g_looks[LABEL_LOOK]->state_font(0)->line();
    at.right = at.left - 2 * space;
    at.left = at.right - digits_width;
    at.top += (button_height - line) / 2;
    at.bottom = at.top + line;
    window->shown_money = all_money();
    window->money_text = add_label(window, MONEY, LABEL_LOOK, wide(std::to_string(window->shown_money).c_str()), at);
    at.right = at.left;
    at.left -= money_width;
    add_label(window, TITLE, LABEL_LOOK, money, at);
    at = {area.left + space, area.top + space, area.left + space + title_width, area.top + space + title_height};
    add_label(window, TITLE, TITLE_LOOK, title, at);
    window->research_stopped = g_interface->get_part()->player->is_research_paused;
}

// A key let go, as the original's window takes it
void take_key(Tree *tree, int id, int param)
{
    ResearchTree *window = tree->window;
    const int page = std::max(1, (int)(tree->view.bottom - tree->view.top) / tree->sizes.down - 1);
    int paused = 0;
    if ((BYTE)param == VK_ESCAPE) {
        window->close(-1);
        return;
    }
    if (commands_are_blocked())
        return;
    if (g_interface->dialog_key_pressed(g_window_key, &paused)) {
        if (paused)
            window->say_paused();
        return;
    }
    auto is = [](int command) { return command != -1 && key_gives_command(command, g_window_key); };
    int column = tree->first_column, row = tree->first_row;
    if (is(g_scroll_up_key))
        row--;
    else if (is(g_scroll_down_key))
        row++;
    else if (is(g_scroll_items_back_key))
        column--;
    else if (is(g_scroll_items_forward_key))
        column++;
    else if ((BYTE)param == VK_PRIOR)
        row -= page;
    else if ((BYTE)param == VK_NEXT)
        row += page;
    else if ((BYTE)param == VK_HOME)
        row = 0;
    else if ((BYTE)param == VK_END)
        row = INT_MAX;
    else {
        default_dialog_procedure(window, WM_KEYUP, id, param);
        return;
    }
    tree->scroll_to(column, row);
}

bool is_in_queue(int item)
{
    const ResearchQueue *queue = g_interface->get_part()->get_research_queue();
    for (int i = 0; i < queue->count; i++)
        if (queue->elements[i].item_index == item)
            return true;
    return false;
}

int research_message(Dialog *dialog, unsigned message, int id, int param)
{
    ResearchTree *window = (ResearchTree *)dialog;
    Tree *tree = tree_of(dialog);
    const int x = LOWORD(param), y = HIWORD(param);
    if (message == TOLD_OPENED)
        return 1;
    if (message == TOLD_CLOSED) {
        if (window->paused_game)
            pause_game(0);
        g_statistics_open = 0;
        show_panel_tips(1);
        return 1;
    }
    if (!tree)
        return default_dialog_procedure(dialog, message, id, param);
    if (message == WM_KEYUP) {
        take_key(tree, id, param);
        return 1;
    }
    if (commands_are_blocked() && !(message == TOLD_USED && id == CLOSE))
        return 1;
    const int page = shift() ? std::max(1, (int)(tree->view.bottom - tree->view.top) / tree->sizes.down - 1) : 1;
    const int columns = shift() ? std::max(1, (int)(tree->view.right - tree->view.left) / tree->sizes.across) : 1;
    switch (message) {
    case TOLD_USED:
        switch (id) {
        case CLOSE:
            window->close(-1);
            return 1;
        case OTHER_WINDOW:
            g_interface->switch_research_dialog(0);
            return 1;
        case STOP:
            g_interface->pause_research(!g_interface->get_part()->player->is_research_paused);
            return 1;
        case LEFT:
        case RIGHT:
            tree->scroll_to(tree->first_column + (id == LEFT ? -columns : columns), tree->first_row);
            return 1;
        case UP:
        case DOWN:
            tree->scroll_to(tree->first_column, tree->first_row + (id == UP ? -page : page));
            return 1;
        }
        break;
    case WHEEL_TURNED:
        tree->scroll_to(tree->first_column, tree->first_row + (id > 0 ? -1 : 1));
        return 1;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        tree->pressed = tree->card_at(x, y);
        if (tree->pressed >= 0)
            g_looks[CARD_LOOK]->play(PRESSED);
        return 1;
    case WM_LBUTTONUP: {
        const int pressed = tree->pressed;
        tree->pressed = -1;
        if (pressed < 0 || tree->card_at(x, y) != pressed || tree->cards[pressed].node->is_done)
            return 1;
        const int item = tree->cards[pressed].node->item;
        if (is_in_queue(item))
            g_interface->give_research_hold_command(item);
        else
            g_interface->give_research_command(item);
        return 1;
    }
    case WM_RBUTTONUP: {                // out of the queue
        const bool was_dragged = tree->is_dragged;
        tree->is_dragged = tree->is_right_down = false;
        const int chosen = was_dragged ? -1 : tree->card_at(x, y);
        if (chosen >= 0 && !tree->cards[chosen].node->is_done && is_in_queue(tree->cards[chosen].node->item))
            g_interface->give_research_out_command(tree->cards[chosen].node->item);
        return 1;
    }
    }
    return default_dialog_procedure(dialog, message, id, param);
}

}

bool moon_shows_original_research()
{
    static const bool original = getenv("MOON_ORIGINAL_RESEARCH") != nullptr;
    return original || original_pixels();
}

int moon_open_research(ResearchTree *window, int paused, int page, int item)
{
    window->first_item = item;
    window->paused_game = paused ? page : 0;
    if (!paused && !(g_turn_flags & TURNS_NETWORK) && !is_paused() && get_pauses_in_research()) {
        pause_game(1);
        window->paused_game = 1;
    }

    Tree *tree = new Tree();
    g_trees[window].reset(tree);
    tree->window = window;
    tree->pressed = -1;
    tree->frame = ((Button *)allocate_cleared(sizeof(Button)))->construct();
    tree->frame->look = g_looks[CARD_LOOK];
    const char *const kinds[KINDS] = {"translateTabChassis", "translateTabWeapon", "translateTabAmmo",
                                      "translateTabSpecial"};
    for (int i = 0; i < KINDS; i++)
        tree->kind_names[i] = looked_up(kinds[i]);
    window->lay_out_tree();
    for (int i = 0; i < window->root_nodes.count; i++)
        if (ResearchNode *root = window->root_nodes.elements[i])
            tree->add_cards(root, -1, g_parameters.items.elements[root->item].research_kind);
    for (int root : tree->roots)
        tree->shapes.push_back(shape_of(tree->cards, root, 0));
    std::stable_sort(tree->shapes.begin(), tree->shapes.end(), [](const Shape &a, const Shape &b) {
        return a.cards.size() > b.cards.size();
    });

    // How large it is: in what the panels leave of the screen, or over them if it takes more
    const Head head;
    const int space = scaled(4.0f);
    const RECT &arrow = g_looks[UP_LOOK]->piece(0, 0);
    const int up_width = magnitude(g_looks[UP_LOOK]->width) + (arrow.right - arrow.left) * 3;
    const int scroll_height = g_looks[UP_LOOK]->height;
    const RECT &side = g_looks[LEFT_LOOK]->piece(0, 0);
    const int side_width = g_looks[LEFT_LOOK]->width;
    const int side_height = magnitude(g_looks[LEFT_LOOK]->height) + (side.bottom - side.top) * 3;
    const Wide paused_text = looked_up("translateFullDialogInfoGamePaused");
    const SIZE paused_size = size_of(paused_text, LABEL_LOOK);
    RECT screen = {0, 0, g_screen_width, g_screen_height}, room;
    free_screen(&room);
    const int frame_across = magnitude(g_looks[0]->width), frame_down = magnitude(g_looks[0]->height);
    int width = 0, height = 0, foot = 0;
    auto fits = [&](int size, bool is_scrolled) {
        tree->font = card_font(size);
        foot = std::max<int>(tree->font->line(), paused_size.cy);
        if (is_scrolled)
            foot = std::max(foot, std::max(scroll_height, side_height));
        width = room.right - room.left - frame_across - 2 * space;
        height = room.bottom - room.top - frame_down - head.height - foot - 2 * space;
        return tree->measure(width, height);
    };
    // As large as there's room for, up to the theme's own texts
    const int smallest = std::max(12, g_screen_height / 84);
    int size = smallest, too_large = std::max(smallest, (int)(10 * g_dialog_unit_scale)) + 1;
    bool is_scrolled = false;
    if (!fits(size, false)) {
        room = screen;
        is_scrolled = !fits(size, false);
    }
    while (!is_scrolled && size + 1 < too_large) {
        const int middle = (size + too_large) / 2;
        (fits(middle, false) ? size : too_large) = middle;
    }
    fits(size, is_scrolled);
    const GameFont *font = tree->font;
    const int sample_width = font->line_height * 3 / 2;
    int legend = 0, legend_widths[STATES];
    for (int i = 0; i < STATES; i++) {
        legend_widths[i] = sample_width + width_of(font, wide(STATE_NAMES[i])) + font->line_height * 3 / 2;
        legend += legend_widths[i];
    }
    const Measures &sizes = tree->sizes;
    const int needed = std::max(head.width(), legend + (int)paused_size.cx + space) - 2 * space;
    width = std::min(width, std::max(sizes.content_width, needed));
    height = std::min(height, sizes.content_height);
    // No room for a part of a card at the side
    tree->last_first_row = 0;
    while (tree->last_first_row + 1 < (int)tree->row_tops.size()
           && sizes.content_height - tree->row_tops[tree->last_first_row] > height)
        tree->last_first_row++;
    tree->last_first_column = (std::max(0, sizes.content_width - width) + sizes.across - 1) / sizes.across;

    const SIZE inner = {width + 2 * space, height + head.height + foot + 2 * space};
    RECT area;
    area.left = std::max<int>(room.left + frame_across / 2, (room.left + room.right - inner.cx) / 2);
    area.top = std::max<int>(room.top + frame_down / 2, (room.top + room.bottom - inner.cy) / 2);
    area.right = area.left + inner.cx;
    area.bottom = area.top + inner.cy;
    g_statistics_open = 1;
    show_panel_tips(0);
    window->make_dialog(0x10000001, &area, 0);
    set_vftable(window, own_functions());
    window->set_procedure(research_message, 0, 1, 0);
    area = window->inner_place();
    head.add_to(window, area);
    tree->view = {area.left + space, area.top + head.height, area.right - space, area.top + head.height + height};

    // Under the cards: what they mean, whether the game is paused, and the buttons that scroll
    RECT at = {area.right, area.bottom - foot, area.right, area.bottom};
    auto add_scroll = [&](int id, int look, int wide, int high) {
        at.left = at.right - wide;
        const RECT place = {at.left, at.bottom - (foot + high) / 2, at.right, at.bottom - (foot + high) / 2 + high};
        const WCHAR none[1] = {0};
        tree->scroll[id - LEFT] = add_button(window, id, look, none, place);
        at.right = at.left;
    };
    if (tree->last_first_row) {
        add_scroll(DOWN, DOWN_LOOK, up_width, scroll_height);
        add_scroll(UP, UP_LOOK, up_width, scroll_height);
    }
    if (tree->last_first_column) {
        add_scroll(RIGHT, RIGHT_LOOK, side_width, side_height);
        add_scroll(LEFT, LEFT_LOOK, side_width, side_height);
    }
    at.right -= space;
    at.left = at.right - paused_size.cx;
    at.top = area.bottom - (foot + paused_size.cy) / 2;
    at.bottom = at.top + paused_size.cy;
    add_label(window, PAUSED, LABEL_LOOK, is_paused() ? paused_text : Wide(), at);
    // (closer together where the buttons need the room)
    const int left_over = at.right - area.left - space - legend;
    const int closer = left_over < 0 ? std::min(font->line_height, (STATES - 1 - left_over) / STATES) : 0;
    at.left = area.left + space;
    at.top = area.bottom - (foot + font->line_height) / 2;
    for (int i = 0; i < STATES; i++) {
        Sample &sample = tree->samples[i];
        sample.place = {at.left, at.top, at.left + sample_width, at.top + font->line_height};
        tree->make_frame(sample.place, &sample.plain, &sample.lit);
        sample.text = no_pictures();
        sample.mark = no_pictures();
        if (i == WAITING)
            add_text(sample.mark.get(), tree->font, wide("2"), at.left + tree->frame_width() + 1, at.top);
        add_text(sample.text.get(), tree->font, wide(STATE_NAMES[i]), at.left + sample_width + font->line_height / 3,
                 at.top);
        at.left += legend_widths[i] - closer;
    }
    tree->scroll_to(0, 0);
    return 1;
}
