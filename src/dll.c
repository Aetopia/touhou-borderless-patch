#include <dinput.h>
#include <shlwapi.h>

#include "gfx.c"

typeof(&DirectInput8Create) g_DirectInput8Create = {};

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN ptr)
{
    return g_DirectInput8Create(mod, ver, iid, obj, ptr);
}

VT(LPDIRECTINPUTDEVICE8W, SetCooperativeLevel);

HRESULT WINAPI $SetCooperativeLevel(PVOID this, HWND wnd, DWORD flags)
{
    return g_SetCooperativeLevel(this, wnd, flags & ~DISCL_NOWINKEY);
}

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

BOOL WINAPI DllMain(HMODULE mod, DWORD rsn, PVOID pv)
{
    if (rsn == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(mod);
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        HOOK({
            HK(SetCursor),
            HK(ShowCursor),
            HK(EnableWindow),
            HK(EnumDisplaySettingsA),
            HK(EnumDisplaySettingsW),
            {},
        });

        struct
        {
            WCHAR dir[MAX_PATH];
            WCHAR dx9[MAX_PATH];
            WCHAR di8[MAX_PATH];
        } lib = {};

        GetSystemDirectoryW(lib.dir, MAX_PATH);
        PathCombineW(lib.dx9, lib.dir, L"D3D9");
        PathCombineW(lib.di8, lib.dir, L"DINPUT8");

        g_DirectInput8Create = LOAD(lib.di8, DirectInput8Create);
        LPDIRECT3D9 dx9 = LOAD(lib.dx9, Direct3DCreate9)(D3D_SDK_VERSION);

        LPDIRECTINPUT8W di8 = {};
        g_DirectInput8Create(mod, DIRECTINPUT_VERSION, &IID_IDirectInput8W, (PVOID)&di8, NULL);

        LPDIRECTINPUTDEVICE8W dev = {};
        di8->lpVtbl->CreateDevice(di8, &GUID_SysMouse, &dev, NULL);

        VTBL(dx9, CreateDevice);
        VTBL(dev, SetCooperativeLevel);

        dev->lpVtbl->Release(dev);
        di8->lpVtbl->Release(di8);
        dx9->lpVtbl->Release(dx9);
    }
    return TRUE;
}