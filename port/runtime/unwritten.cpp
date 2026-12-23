// Functions of the game that src/ hasn't got yet, as far as the start needs
// them. Each goes when src/ has its own: tools/port_link.py takes whichever
// has the address in its name.
#include <windows.h>
#include "../../src/counted.h"

// An array of counted objects set to a size (MFC's SetSize): the same body
// for every such array
struct CountedArray {
    void LS_006b7aa0(int size, int grow, int release);

    const void *table;
    Class_0073d168 **elements;
    int count;
    int room;
    int step;
};

void CountedArray::LS_006b7aa0(int size, int grow, int release)
{
    if (grow != -1)
        step = grow;
    if (size == 0 && release) {
        if (elements) {
            for (int i = 0; i < count; i++)
                if (elements[i])
                    elements[i]->less();
            free(elements);
            elements = 0;
        }
        room = 0;
        count = 0;
        return;
    }
    if (size > room || !elements) {
        int more = step ? step : count / 8 < 4 ? 4 : count / 8 > 1024 ? 1024 : count / 8;
        int wanted = !elements || size > room + more ? size : room + more;
        elements = (Class_0073d168 **)realloc(elements, wanted * sizeof *elements);
        room = wanted;
    }
    for (int i = size; i < count; i++)
        if (elements[i])
            elements[i]->less();
    if (size > count)
        memset(elements + count, 0, (size - count) * sizeof *elements);
    count = size;
}

// The window's messages also given to the text being typed (0x66ce70):
// till that's written, nothing is typed
extern "C" void LS_0066be60(HWND) {}
