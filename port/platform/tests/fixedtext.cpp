#include "test.h"
#include "../../../src/fixedtext.h"
#include <string.h>

void test_fixedtext()
{
    FixedText<5> text;
    CHECK(text.is_whole() && !text.length() && !text.chars()[0]);
    text.add("ab").add("cde", 2).add("");
    CHECK(text.is_whole() && text.length() == 4 && !strcmp(text.chars(), "abcd"));
    text.add("e").add("fg");
    CHECK(!text.is_whole() && !strcmp(text.chars(), "abcd"));

    text.assign("abcde");
    CHECK(!text.is_whole() && !strcmp(text.chars(), "abcd"));
    text.cut(2);
    CHECK(!text.is_whole() && text.length() == 2 && !strcmp(text.chars(), "ab"));
    text.assign("abc");
    CHECK(text.is_whole() && !strcmp(text.chars(), "abc"));
    text.cut(1);
    text.add("xy");
    CHECK(text.is_whole() && !strcmp(text.chars(), "axy"));
    text.add("zz", 2);
    CHECK(!text.is_whole() && !strcmp(text.chars(), "axyz"));
    text.clear();
    CHECK(text.is_whole() && !text.length() && !text.chars()[0]);
}
