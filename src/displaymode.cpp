// The screen's mode set, by DirectDraw: Direct3D's object if it has been
// started, or one of its own.
#include <windows.h>
#include <ddraw.h>

extern "C" IDirectDraw2 *g_direct3d_draw;  // Direct3D's (a later interface with the same start),
extern "C" IDirectDraw2 *g_direct_draw_2;  // this one,
extern "C" IDirectDraw *g_direct_draw;  // and what it's from
extern "C" HRESULT g_direct_draw_result;  // what the last call gave
extern "C" HWND g_game_window;          // the game's window
extern "C" const GUID g_direct_draw_2_id;  // IID_IDirectDraw2

// DirectDrawCreate, by the executable's own thunk
extern "C" HRESULT __stdcall direct_draw_create(GUID *device, IDirectDraw **object, IUnknown *outer);

extern "C" int __stdcall set_display_mode(int width, int height, int bits, int cooperation)
{
    if (!g_direct3d_draw) {
        if (!g_direct_draw_2) {
            if (g_direct_draw)
                g_direct_draw->Release();
            g_direct_draw = 0;
            g_direct_draw_result = direct_draw_create(0, &g_direct_draw, 0);
            if (g_direct_draw_result < 0)
                return 1;
            IDirectDraw2 *found = 0;
            g_direct_draw->QueryInterface(g_direct_draw_2_id, (void **)&found);
            if (g_direct_draw_2)
                g_direct_draw_2->Release();
            g_direct_draw_2 = found;
            if (!found)
                return 0;
        }
        g_direct_draw_result = g_direct_draw_2->SetCooperativeLevel(g_game_window, cooperation);
        if (g_direct_draw_result != 0)
            return 0;
        g_direct_draw_result = g_direct_draw_2->SetDisplayMode(width, height, bits, 0, 0);
        if (g_direct_draw_result != 0)
            return 0;
    } else {
        g_direct_draw_result = g_direct3d_draw->SetCooperativeLevel(g_game_window, cooperation);
        if (g_direct_draw_result != 0)
            return 0;
        g_direct_draw_result = g_direct3d_draw->SetDisplayMode(width, height, bits, 0, 0);
    }
    return g_direct_draw_result == 0;
}
