// Which of its mesh's places (Mesh::mesh_slots) a building uses for what. One
// that a mesh hasn't got is at x 0x8000.
#pragma once

enum BuildingPoint {
    POINT_MOUNTS = 4,       // where what's mounted on it stands, up to four
    POINT_LOADING = 0x14,   // two where vehicles load or unload: a mine's, a refinery's, a
                            // supply centre's
    POINT_LOADING_2 = 0x15,
    POINT_TARGETS = 0x18,   // where it's aimed at, up to four
    POINT_EXITS = 0x1c,     // Building::own_exit_point's, by number
    POINT_PUFFS = 0x24,     // two that smoke rises from
    POINT_INSIDE_DOOR = 0x2e,
    POINT_BEFORE_DOOR = 0x2f,
    POINT_LANDING = 0x30,   // where a transport comes down; a supply centre has one too
};
