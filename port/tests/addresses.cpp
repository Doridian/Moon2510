// The handles of src/address.h, without the game. Exit code 0 if all's well.
#include "../../src/address.h"

#include <set>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <thread>
#include <vector>

static int failures = 0;
#define CHECK(condition) \
    ((condition) ? (void)0 : (void)(failures++, printf("%s:%d: %s\n", __FILE__, __LINE__, #condition)))

#ifdef ADDRESS_HANDLES

union Value {                           // as a parameter record's
    unsigned word;
    ADDRESS_FIELD(const char) text;
};
static_assert(sizeof(Value) == 4, "a value is a word");

static void one_address()
{
    int object = 0, other = 0;
    int word = ADDRESS_WORD(&object);
    CHECK(word > 0xffff);
    CHECK(ADDRESS_WORD(&object) == word);
    CHECK(ADDRESS_WORD(&other) != word);
    CHECK(WORD_ADDRESS(int *, word) == &object);
    CHECK(WORD_ADDRESS(int *, (unsigned)word) == &object);
    forget_address(&object);
    CHECK(WORD_ADDRESS(int *, word) == 0);      // old
    int again = ADDRESS_WORD(&object);          // the same address, another object
    CHECK(again != word);
    CHECK(WORD_ADDRESS(int *, word) == 0);
    CHECK(WORD_ADDRESS(int *, again) == &object);
    forget_address(&object);
    forget_address(&object);
    forget_address(&other);
    forget_address(&failures);                  // never had one
}

static void numbers()
{
    CHECK(ADDRESS_WORD((void *)0) == 0);
    CHECK(WORD_ADDRESS(void *, 0) == 0);
    forget_address(0);
    CHECK(ADDRESS_WORD((void *)1) == 1);
    CHECK(WORD_ADDRESS(char *, 1) == (char *)1);
    CHECK(ADDRESS_WORD((void *)0xffff) == 0xffff);
}

static void wrong_ones()
{
    CHECK(WORD_ADDRESS(void *, -1) == 0);
    CHECK(WORD_ADDRESS(void *, 0x10000) == 0);
    CHECK(WORD_ADDRESS(void *, 0x7fffffff) == 0);
    CHECK(WORD_ADDRESS(void *, (int)0x80000000) == 0);
}

static void a_field()
{
    Value value;
    value.word = 0;
    CHECK(!value.text);
    char text[] = "text";
    value.text = text;
    CHECK(value.text == text && !strcmp(value.text, "text") && (char *)value.text == text);
    CHECK(WORD_ADDRESS(const char *, value.word) == text);
    Value copy = value;
    CHECK(copy.text == text);
    forget_address(text);
    CHECK(!value.text);
}

// Places are taken again, and no handle comes back while it could be held
static void many()
{
    std::vector<char> blocks(5000);
    std::set<int> seen;
    for (int round = 0; round < 40; round++) {
        std::vector<int> words;
        for (char &block : blocks) {
            words.push_back(ADDRESS_WORD(&block));
            CHECK(seen.insert(words.back()).second);
        }
        for (size_t i = 0; i < blocks.size(); i++)
            CHECK(WORD_ADDRESS(char *, words[i]) == &blocks[i]);
        for (char &block : blocks)
            forget_address(&block);
    }
}

static void threads()
{
    std::vector<std::thread> running;
    for (int n = 0; n < 4; n++)
        running.emplace_back([] {
            for (int i = 0; i < 20000; i++) {
                void *block = malloc(32);
                int word = ADDRESS_WORD(block);
                if (WORD_ADDRESS(void *, word) != block || ADDRESS_WORD(block) != word)
                    abort();
                forget_address(block);
                free(block);
            }
        });
    for (std::thread &thread : running)
        thread.join();
}

int main()
{
    one_address();
    numbers();
    wrong_ones();
    a_field();
    many();
    threads();
    printf("addresses: %s\n", failures ? "FAILED" : "ok");
    return failures != 0;
}

#else

int main()
{
    int object = 0;
    CHECK(ADDRESS_WORD(&object) == (int)(uintptr_t)&object);
    CHECK(WORD_ADDRESS(int *, ADDRESS_WORD(&object)) == &object);
    printf("addresses: the words are the addresses, %s\n", failures ? "FAILED" : "ok");
    return failures != 0;
}

#endif
