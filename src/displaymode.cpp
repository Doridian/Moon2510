// The screen's mode set, by DirectDraw: Direct3D's object if it has been
// started, or one of its own.
#include <windows.h>
#include <ddraw.h>

extern "C" IDirectDraw2 *DAT_009dab60;  // Direct3D's (a later interface with the same start),
extern "C" IDirectDraw2 *DAT_009dab64;  // this one,
extern "C" IDirectDraw *DAT_009dab6c;   // and what it's from
extern "C" HRESULT DAT_009dab74;        // what the last call gave
extern "C" HWND DAT_00759f34;           // the game's window
extern "C" const GUID DAT_0072b588;     // IID_IDirectDraw2

// DirectDrawCreate, by the executable's own thunk
extern "C" HRESULT __stdcall FUN_0071d204(GUID *device, IDirectDraw **object, IUnknown *outer);

extern "C" int __stdcall FUN_005c21a0(int width, int height, int bits, int cooperation)
{
    if (!DAT_009dab60) {
        if (!DAT_009dab64) {
            if (DAT_009dab6c)
                DAT_009dab6c->Release();
            DAT_009dab6c = 0;
            DAT_009dab74 = FUN_0071d204(0, &DAT_009dab6c, 0);
            if (DAT_009dab74 < 0)
                return 1;
            IDirectDraw2 *found = 0;
            DAT_009dab6c->QueryInterface(DAT_0072b588, (void **)&found);
            if (DAT_009dab64)
                DAT_009dab64->Release();
            DAT_009dab64 = found;
            if (!found)
                return 0;
        }
        DAT_009dab74 = DAT_009dab64->SetCooperativeLevel(DAT_00759f34, cooperation);
        if (DAT_009dab74 != 0)
            return 0;
        DAT_009dab74 = DAT_009dab64->SetDisplayMode(width, height, bits, 0, 0);
        if (DAT_009dab74 != 0)
            return 0;
    } else {
        DAT_009dab74 = DAT_009dab60->SetCooperativeLevel(DAT_00759f34, cooperation);
        if (DAT_009dab74 != 0)
            return 0;
        DAT_009dab74 = DAT_009dab60->SetDisplayMode(width, height, bits, 0, 0);
    }
    return DAT_009dab74 == 0;
}
