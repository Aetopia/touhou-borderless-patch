#include <dinput.h>
#include "gfx.c"

PVOID WINAPI $SetCursor(PVOID pv)
{
    return NULL;
}

INT WINAPI $ShowCursor(BOOL flag)
{
    return flag ? 1 : -1;
}

BOOL WINAPI $EnableWindow(HWND wnd, BOOL flag)
{
    return TRUE;
}

BOOL WINAPI $EnumDisplaySettingsA(PVOID pv, DWORD idx, PDEVMODEA dm)
{
    dm->dmPelsWidth = 1280;
    dm->dmPelsHeight = 960;
    return TRUE;
}

BOOL WINAPI $EnumDisplaySettingsW(PVOID pv, DWORD idx, PDEVMODEW dm)
{
    dm->dmPelsWidth = 1280;
    dm->dmPelsHeight = 960;
    return TRUE;
}

VT(LPDIRECTINPUTDEVICE8W, SetCooperativeLevel);

HRESULT WINAPI $SetCooperativeLevel(PVOID this, HWND wnd, DWORD flags)
{
    return g_SetCooperativeLevel(this, wnd, flags & ~DISCL_NOWINKEY);
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN ptr)
{
    return LOAD(DINPUT8, DirectInput8Create)(mod, ver, iid, obj, ptr);
}

BOOL WINAPI DllMain(HMODULE mod, DWORD rsn, PVOID pv)
{
    switch (rsn)
    {
    case DLL_THREAD_ATTACH: {
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        break;
    }
    case DLL_PROCESS_ATTACH: {
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        STUB({
            FN(SetCursor),
            FN(ShowCursor),
            FN(EnableWindow),
            FN(EnumDisplaySettingsA),
            FN(EnumDisplaySettingsW),
            {},
        });

        LPDIRECT3D9 dx9 = LOAD(D3D9, Direct3DCreate9)(D3D_SDK_VERSION);
        JUMP(dx9, CreateDevice), dx9->lpVtbl->Release(dx9);

        LPDIRECTINPUT8W di8 = {};
        DirectInput8Create(mod, DIRECTINPUT_VERSION, &IID_IDirectInput8W, (PVOID)&di8, NULL);

        LPDIRECTINPUTDEVICE8W dev = {};
        di8->lpVtbl->CreateDevice(di8, &GUID_SysMouse, &dev, NULL);

        JUMP(dev, SetCooperativeLevel);
        dev->lpVtbl->Release(dev), di8->lpVtbl->Release(di8);
        break;
    }
    }
    return TRUE;
}