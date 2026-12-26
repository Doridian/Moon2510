// The scripts' natives as the port calls them: by the types C++ gives them,
// from the 32-bit cells of a script (port/runtime/scripts.cpp).
#ifndef MOON_NATIVES_H
#define MOON_NATIVES_H

#include <stddef.h>
#include "../../src/address.h"

// What a cell is read with: the script's texts and variables
struct ScriptCells {
    const char *strings;
    unsigned strings_size;
    int *variables;
    unsigned variables_size;            // in bytes
    unsigned variables_at;              // the cell that is their address
};

// What a native takes for an object: 0 is one that isn't there, which the natives look for
// themselves. Anything else has to be of the kind, and still there
enum CellKind { KIND_COUNTED, KIND_MAP_OBJECT, KIND_ACTIVE, KIND_UNIT_LIST, KIND_PLAYER_PART, KIND_MISSION };
bool cell_is(CellKind kind, int cell);
bool cell_is_text(const ScriptCells &cells, int cell);
bool cell_is_wide_text(const ScriptCells &cells, int cell);
bool cell_is_variable(const ScriptCells &cells, int cell);
void note_wide_text(int cell);          // given to a script by a native

class CountedObject;
class MapObject;
class CActive;
class UnitList;
class PlayerPart;
class Mission;
template <class T>
struct KindOf;                          // (a native with another class doesn't compile)
template <>
struct KindOf<CountedObject> { static const CellKind kind = KIND_COUNTED; static const char letter = 'c'; };
template <>
struct KindOf<MapObject> { static const CellKind kind = KIND_MAP_OBJECT; static const char letter = 'b'; };
template <>
struct KindOf<CActive> { static const CellKind kind = KIND_ACTIVE; static const char letter = 'a'; };
template <>
struct KindOf<UnitList> { static const CellKind kind = KIND_UNIT_LIST; static const char letter = 'u'; };
template <>
struct KindOf<PlayerPart> { static const CellKind kind = KIND_PLAYER_PART; static const char letter = 'p'; };
template <>
struct KindOf<Mission> { static const CellKind kind = KIND_MISSION; static const char letter = 'm'; };

const char *cell_text(const ScriptCells &cells, int cell);
const WCHAR *cell_wide_text(const ScriptCells &cells, int cell);
void *cell_variable(const ScriptCells &cells, int cell);

// A cell as each type of argument: a number, a text, a variable's address,
// an object. is_good: whether it can be one; the letter says which it is (NativeKinds)
template <class T>
struct CellAs {
    static const char letter = 'n';
    static bool is_good(const ScriptCells &, int) { return true; }
    static T from(const ScriptCells &, int cell) { return (T)cell; }
};
template <class T>
struct CellAs<T *> {
    static const char letter = KindOf<T>::letter;
    static bool is_good(const ScriptCells &, int cell) { return cell_is(KindOf<T>::kind, cell); }
    static T *from(const ScriptCells &, int cell) { return WORD_ADDRESS(T *, cell); }
};
template <class T>
struct CellAs<T **> {
    static const char letter = 'v';
    static bool is_good(const ScriptCells &cells, int cell) { return cell_is_variable(cells, cell); }
    static T **from(const ScriptCells &cells, int cell) { return (T **)cell_variable(cells, cell); }
};
template <>
struct CellAs<int *> {
    static const char letter = 'v';
    static bool is_good(const ScriptCells &cells, int cell) { return cell_is_variable(cells, cell); }
    static int *from(const ScriptCells &cells, int cell) { return (int *)cell_variable(cells, cell); }
};
template <>
struct CellAs<const char *> {
    static const char letter = 't';
    static bool is_good(const ScriptCells &cells, int cell) { return cell_is_text(cells, cell); }
    static const char *from(const ScriptCells &cells, int cell) { return cell_text(cells, cell); }
};
template <>
struct CellAs<const WCHAR *> {
    static const char letter = 'w';
    static bool is_good(const ScriptCells &cells, int cell) { return cell_is_wide_text(cells, cell); }
    static const WCHAR *from(const ScriptCells &cells, int cell) { return cell_wide_text(cells, cell); }
};
template <class T>
struct CellAs<AddressWord<T> *> {
    static const char letter = 'v';
    static bool is_good(const ScriptCells &cells, int cell) { return cell_is_variable(cells, cell); }
    static AddressWord<T> *from(const ScriptCells &cells, int cell)
    {
        return (AddressWord<T> *)cell_variable(cells, cell);
    }
};

template <class T>
inline int cell_of(T value) { return (int)value; }
template <class T>
inline int cell_of(T *address) { return ADDRESS_WORD(address); }
inline int cell_of(const WCHAR *text)
{
    int cell = ADDRESS_WORD(text);
    note_wide_text(cell);
    return cell;
}

template <size_t... Index>
struct CellPlaces {};
template <size_t Count, size_t... Index>
struct CellPlacesTo : CellPlacesTo<Count - 1, Count - 1, Index...> {};
template <size_t... Index>
struct CellPlacesTo<0, Index...> {
    typedef CellPlaces<Index...> Places;
};

typedef void (*AnyFunction)();
typedef int (*NativeCall)(AnyFunction native, const ScriptCells &cells, const int *arguments);

typedef int (*NativeCheck)(const ScriptCells &cells, const int *arguments);

// What a native takes, a letter for each argument: n a number, t a text, w one of 16-bit
// characters, v a variable, and an object's by its kind (KindOf)
template <class... Arguments>
struct NativeKinds {
    static const char letters[];
};
template <class... Arguments>
const char NativeKinds<Arguments...>::letters[] = {CellAs<Arguments>::letter..., 0};

// The place of the first argument that can't be one, from 0, or -1
template <class... Arguments>
struct ArgumentsBy {
    template <size_t... Index>
    static int with(const ScriptCells &cells, const int *arguments, CellPlaces<Index...>)
    {
        const bool good[] = {CellAs<Arguments>::is_good(cells, arguments[Index])..., true};
        for (size_t i = 0; i < sizeof...(Arguments); i++)
            if (!good[i])
                return (int)i;
        return -1;
    }
    static int check(const ScriptCells &cells, const int *arguments)
    {
        return with(cells, arguments, typename CellPlacesTo<sizeof...(Arguments)>::Places());
    }
};

template <class Result, class... Arguments>
struct NativeBy {
    template <size_t... Index>
    static int with(Result (*native)(Arguments...), const ScriptCells &cells, const int *arguments,
                    CellPlaces<Index...>)
    {
        return cell_of(native(CellAs<Arguments>::from(cells, arguments[Index])...));
    }
    static int call(AnyFunction native, const ScriptCells &cells, const int *arguments)
    {
        return with((Result (*)(Arguments...))native, cells, arguments,
                    typename CellPlacesTo<sizeof...(Arguments)>::Places());
    }
};
template <class... Arguments>
struct NativeBy<void, Arguments...> {
    template <size_t... Index>
    static void with(void (*native)(Arguments...), const ScriptCells &cells, const int *arguments,
                     CellPlaces<Index...>)
    {
        native(CellAs<Arguments>::from(cells, arguments[Index])...);
    }
    static int call(AnyFunction native, const ScriptCells &cells, const int *arguments)
    {
        with((void (*)(Arguments...))native, cells, arguments,
             typename CellPlacesTo<sizeof...(Arguments)>::Places());
        return 0;
    }
};

// A native registered, by its number
void moon_native(int index, AnyFunction native, NativeCall call, NativeCheck check, const char *kinds);
// Whether a native has room for the numbers it's given (nativenumbers.cpp): the place of
// the first argument that is wrong, from 0, or one of these. With a tile that isn't there,
// nothing is done, and the script goes on with a 0
enum { NUMBERS_GOOD = -1, NUMBERS_NOT_NOW = 100, NUMBERS_NOWHERE };
int moon_wrong_number(AnyFunction native, const int *arguments);
// Two of them take each other's numbers
void moon_natives_exchanged(int one, int other);
template <class Result, class... Arguments>
inline void moon_native(int index, Result (*native)(Arguments...))
{
    moon_native(index, (AnyFunction)native, NativeBy<Result, Arguments...>::call,
                ArgumentsBy<Arguments...>::check, NativeKinds<Arguments...>::letters);
}

// For the harness (port/harness/natives.cpp): what there is by number, the kinds 0 for a
// number that has none, false after the last; a call as a script's, false if it's refused; and a script's cells
struct NativeKnown {
    AnyFunction native;
    const char *kinds;
};
bool moon_native_known(int index, NativeKnown *native);
class RunningScript;
bool moon_try_native(RunningScript *copy, int index, const int *arguments);
int moon_text_cell(unsigned offset);
int moon_variable_cell(unsigned offset);

#endif
