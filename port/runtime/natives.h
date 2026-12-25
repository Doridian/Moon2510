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

const char *cell_text(const ScriptCells &cells, int cell);
const WCHAR *cell_wide_text(const ScriptCells &cells, int cell);
void *cell_variable(const ScriptCells &cells, int cell);

// A cell as each type of argument: a number, a text, a variable's address,
// an object
template <class T>
struct CellAs {
    static T from(const ScriptCells &, int cell) { return (T)cell; }
};
template <class T>
struct CellAs<T *> {
    static T *from(const ScriptCells &, int cell) { return WORD_ADDRESS(T *, cell); }
};
template <class T>
struct CellAs<T **> {
    static T **from(const ScriptCells &cells, int cell) { return (T **)cell_variable(cells, cell); }
};
template <>
struct CellAs<int *> {
    static int *from(const ScriptCells &cells, int cell) { return (int *)cell_variable(cells, cell); }
};
template <>
struct CellAs<const char *> {
    static const char *from(const ScriptCells &cells, int cell) { return cell_text(cells, cell); }
};
template <>
struct CellAs<const WCHAR *> {
    static const WCHAR *from(const ScriptCells &cells, int cell) { return cell_wide_text(cells, cell); }
};
#ifdef ADDRESS_HANDLES
template <class T>
struct CellAs<AddressWord<T> *> {
    static AddressWord<T> *from(const ScriptCells &cells, int cell)
    {
        return (AddressWord<T> *)cell_variable(cells, cell);
    }
};
#endif

template <class T>
inline int cell_of(T value) { return (int)value; }
template <class T>
inline int cell_of(T *address) { return ADDRESS_WORD(address); }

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
void moon_native(int index, AnyFunction native, NativeCall call, int arguments);
// Two of them take each other's numbers
void moon_natives_exchanged(int one, int other);
template <class Result, class... Arguments>
inline void moon_native(int index, Result (*native)(Arguments...))
{
    moon_native(index, (AnyFunction)native, NativeBy<Result, Arguments...>::call,
                (int)sizeof...(Arguments));
}

#endif
