// An address in a 32-bit word. The original keeps one in many: an object in
// a script's variable, a text in a parameter record, what a dialog's
// procedure is given. For VC6 the word is the address. In the port it's
// a handle (port/runtime/addresses.cpp): the same one for the same address
// until its block is given back, 0 for none; a wrong or an old one gives 0
// and says so. Addresses under 64 K, which are numbers, stand for themselves.
#ifndef E2150_ADDRESS_H
#define E2150_ADDRESS_H

#ifdef PORT
#include <stdint.h>

extern "C" int word_of_address(const void *address);
extern "C" void *address_of_word(int word);
// The same, 0 for a wrong or an old one, and nothing said
extern "C" const void *address_if_there(int word);
// The block is given back: from the memory's release (deallocate), for every one
extern "C" void forget_address(const void *address);

#define ADDRESS_WORD(address) word_of_address(address)
#define WORD_ADDRESS(type, word) ((type)address_of_word((int)(word)))

// A field that is such a word, used as the address
template <class T>
struct AddressWord {
    int word;

    operator T *() const { return (T *)address_of_word(word); }
    AddressWord &operator=(T *address)
    {
        word = word_of_address(address);
        return *this;
    }
};
template <class T>
struct AddressWord<const T> {
    int word;

    operator const T *() const { return (const T *)address_of_word(word); }
    explicit operator T *() const { return (T *)address_of_word(word); }
    AddressWord &operator=(const T *address)
    {
        word = word_of_address(address);
        return *this;
    }
};
#define ADDRESS_FIELD(type) AddressWord<type>

#else

#define ADDRESS_WORD(address) ((int)(address))
#define WORD_ADDRESS(type, word) ((type)(word))
#define ADDRESS_FIELD(type) type *

#endif

// A list's link written to a save, where only whether there's one is read
#ifdef PORT
#define SAVED_LINK(link) ((link) != 0 ? 1 : 0)
#else
#define SAVED_LINK(link) ((int)(link))
#endif

// The room of an object that's allocated by a number: the port's classes can
// be larger, by their addresses and their pointers to member functions
#ifdef PORT
template <class T, unsigned SIZE>
struct RoomOf {
    enum { size = sizeof(T) > SIZE ? sizeof(T) : SIZE };
};
#define ROOM_OF(T, size_) (RoomOf<T, size_>::size)
#else
#define ROOM_OF(T, size_) size_
#endif

#endif
