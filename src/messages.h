// The messages over the game's views: lines of text, the last the newest
// (src/messages.cpp)
#ifndef E2150_MESSAGES_H
#define E2150_MESSAGES_H

#include "widgets.h"

// A line held by an argument by value. The original's constructor, which runs
// where it's pushed, is construct
struct MessageTextArgument {
    MessageTextArgument(MessageText *line);
    MessageTextArgument *construct(MessageText *line);
    inline ~MessageTextArgument()
    {
        if (text)
            text->give_up();
    }

    MessageText *text;
};

// Their array
class MessageTextArray : public WindowArray<MessageText> {
public:
    virtual MessageTextArray *deleting_destructor(unsigned flags);  // the deleting destructor

    inline void insert(int index, const MessageTextArgument &line, int count);         // the same in line

    static const Vftable vftable;

private:
    static inline void destroy(MessageText **lines, int count);
    inline void size(int size);
};

extern "C" MessageTextArray g_message_texts;
extern "C" int g_most_messages;         // how many there can be

// A text cut into lines no wider than this in a font, by its words
extern "C" int cut_into_lines(const WCHAR *text, int width, int hangs, GameFont *font,
                              WideTextList *lines);
// A text shown, as many lines as it takes: 0 without the panel
extern "C" int show_message(const WCHAR *text);

#endif
