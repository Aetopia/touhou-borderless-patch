#include <dinput.h>
#include "gfx.c"

$VT(LPDIRECTINPUTDEVICE8W, SetCooperativeLevel);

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

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN unk)
{
    static typeof(&DirectInput8Create) s_fn = {};

    if (!s_fn)
    {
        WCHAR path[MAX_PATH] = {};
        GetSystemDirectoryW(path, MAX_PATH);

        HMODULE lib = LoadLibraryW(lstrcatW(path, L"/DINPUT8"));
        s_fn = (PVOID)GetProcAddress(lib, "DirectInput8Create");
    }

    HRESULT hr = s_fn(mod, ver, iid, obj, unk);

    if (SUCCEEDED(hr) && !g_SetCooperativeLevel)
    {
        LPDIRECTINPUT8 di8 = *obj;
        LPDIRECTINPUTDEVICE8W dev = {};

        di8->lpVtbl->CreateDevice(di8, &GUID_SysMouseEm, &dev, NULL);
        $JMP(dev, SetCooperativeLevel), dev->lpVtbl->Release(dev);
    }
    return hr;
}

BOOL WINAPI DllMain(HMODULE lib, DWORD rsn, PVOID pv)
{
    if (rsn == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(lib);
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        $IAT({
            $FN(SetCursor),
            $FN(ShowCursor),
            $FN(EnableWindow),
            $FN(EnumDisplaySettingsA),
            $FN(EnumDisplaySettingsW),
            {},
        });

        LPDIRECT3D9 dx9 = Direct3DCreate9(D3D_SDK_VERSION);
        $JMP(dx9, CreateDevice), dx9->lpVtbl->Release(dx9);
    }
    return TRUE;
}