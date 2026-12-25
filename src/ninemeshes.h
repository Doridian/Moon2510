// The meshes of a vehicle's parts while a picture is given them.
#ifndef E2150_NINEMESHES_H
#define E2150_NINEMESHES_H

#include "mesh.h"

// Nine meshes, held while a picture is given them
static __forceinline void drop_meshes(Mesh **end)
{
    for (int i = 9; i; i--)
        if (*--end)
            (*end)->release_reference();
}

#endif
