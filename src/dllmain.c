#include <dinput.h>
#include <dinputd.h>

#include "hooks/user32.c"
#include "game/directx9.c"

$COM(LPDIRECTINPUTDEVICE8W, SetCooperativeLevel);

HRESULT WINAPI $SetCooperativeLevel(PVOID this, HWND wnd, DWORD flags)
{
    return g_SetCooperativeLevel(this, wnd, flags & ~DISCL_NOWINKEY);
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN unk)
{
    static typeof(&DirectInput8Create) s_fn = {};

    if (!s_fn)
    {
        WCHAR path[MAX_PATH] = {};
        GetSystemDirectoryW(path, MAX_PATH);

        HMODULE lib = LoadLibraryW(wcscat(path, L"/DINPUT8"));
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

BOOL WINAPI DllMain(HMODULE mod, DWORD rsn, PVOID pv)
{
    if (rsn == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(mod);

        $IAT(Sleep);
        $IAT(SetCursor);
        $IAT(ShowCursor);
        $IAT(EnableWindow);
        $IAT(EnumDisplaySettingsA);
        $IAT(EnumDisplaySettingsW);

        LPDIRECT3D9 dx9 = Direct3DCreate9(D3D_SDK_VERSION);
        $JMP(dx9, CreateDevice), dx9->lpVtbl->Release(dx9);

        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
    return TRUE;
}