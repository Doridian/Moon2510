// The arrays' functions, each for its own class. The original's linker kept
// one of those whose code came out the same: a table of numbers and one of
// addresses are alike when both have 4 bytes an element. tools/port_link.py
// would give all of them the one body src/ has.
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../../src/address.h"
#include "../../src/ai.h"
#include "../../src/array.h"
#include "../../src/arrays.h"
#include "../../src/building.h"
#include "../../src/command.h"
#include "../../src/console.h"
#include "../../src/daystats.h"
#include "../../src/dialog.h"
#include "../../src/found.h"
#include "../../src/looks.h"
#include "../../src/mesh.h"
#include "../../src/meshtext.h"
#include "../../src/pages.h"
#include "../../src/part.h"
#include "../../src/region.h"
#include "../../src/renderer.h"
#include "../../src/scene.h"
#include "../../src/script.h"
#include "../../src/stream.h"
#include "../../src/terrain.h"
#include "../../src/textlayout.h"
#include "../../src/weapon.h"
#include "../../src/widgets.h"

namespace {

// MFC's SetSize for elements that only have bytes, as the one body has it
template <class A>
void resize_array(A *array, int size, int step, int free)
{
    const size_t one = sizeof(*array->elements);
    char *elements = (char *)array->elements;
    if (step != -1)
        array->grow_by = step;
    if (size == 0 && free) {
        deallocate(elements);
        elements = 0;
        array->count = array->room = 0;
    } else if (size > array->room || !elements) {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = elements && size < array->room + grow ? array->room + grow : size;
        char *larger = (char *)allocate_cleared((unsigned)(room * one));
        if (elements)
            memcpy(larger, elements, array->count * one);
        deallocate(elements);
        elements = larger;
        array->count = size;
        array->room = room;
    } else {
        if (size > array->count)
            memset(elements + array->count * one, 0, (size - array->count) * one);
        array->count = size;
    }
    memcpy((void *)&array->elements, &elements, sizeof(elements));
}

}

#define SET_SIZE(Class, name)                                                   \
    void Class::name(int size, int step, int free) { resize_array(this, size, step, free); }

SET_SIZE(OrderArray, set_size)
SET_SIZE(CommandArray, set_size)
SET_SIZE(BuildingArray, set_size)
SET_SIZE(UnitArray, set_size)
SET_SIZE(ShotArray, set_size)
SET_SIZE(TransportArray, set_size)
SET_SIZE(VehicleArray, set_size)
SET_SIZE(UnitListArray, set_size)
SET_SIZE(CellArray, set_size)
SET_SIZE(WaitingLineArray, set_size)
SET_SIZE(HeldPairArray, set_size)
SET_SIZE(PartStatisticsArrayBase, set_size)
SET_SIZE(FileValueArray, set_size)
SET_SIZE(WantedUnitArray, set_size)
SET_SIZE(MeshFaceArray, set_size_called)
SET_SIZE(ScriptNativeCallArray, set_size)
SET_SIZE(TextSizeArray, set_size)
SET_SIZE(TextTabArray, set_size)
SET_SIZE(IdArray, set_size)
SET_SIZE(TextVertexArray, set_size)
SET_SIZE(WaterColourArray, set_size_called)
SET_SIZE(ShownCornerArray, set_size_called)
SET_SIZE(TextLineArray, set_size)
SET_SIZE(SortedObjectArray, set_size)
SET_SIZE(SavedIntArray, set_size)
SET_SIZE(ResearchNodeArray, set_size)
SET_SIZE(DrawnObjectArray, set_size)
SET_SIZE(HeldImageArray, set_size_called)
SET_SIZE(TextureTable, set_size)
SET_SIZE(HeightArray, set_size_called)
SET_SIZE(Console, set_size)
SET_SIZE(LineCharacters, set_size)
SET_SIZE(StreamObjectArray, set_size)
SET_SIZE(NumberWordArray, set_size)
SET_SIZE(AmmunitionLoadArray, set_size)
SET_SIZE(PlainResearchArray, set_size)
SET_SIZE(MeshVectorArray, set_size_called)
SET_SIZE(CellLightArray, set_size_called)
SET_SIZE(MountResearchArray, set_size)
SET_SIZE(EquipmentResearchArray, set_size)
SET_SIZE(ScriptStateArray, set_size)

#define PAGE(T, Table)                                                          \
    template <>                                                                 \
    void PageArray<T, Table>::set_size_called(int size, int step, int free)     \
    {                                                                           \
        resize_array(this, size, step, free);                                       \
    }
PAGE(Button *, WordArray)
PAGE(TextControl *, WordArray)
PAGE(ProgressBar *, WordArray)
PAGE(Control *, WordArray)
PAGE(MeshButton *, WordArray)
PAGE(const MeshPose *, MeshPoseArray)

// An element's place
ScriptFunction *ScriptStateArray::at_called(int index)
{
    return &elements[index];
}

ScriptFunction *ScriptEventArray::at_called(int index)
{
    return &elements[index];
}
