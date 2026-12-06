#include "d3d9.c"

#include <dwmapi.h>
#include <dinput.h>
#include <dinputd.h>

HRESULT WINAPI (*g_SetCooperativeLevel)(PVOID, HWND, DWORD) = {};

HRESULT WINAPI $SetCooperativeLevel(PVOID this, HWND wnd, DWORD flags)
{
    return g_SetCooperativeLevel(this, wnd, flags & ~DISCL_NOWINKEY);
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN unk)
{
    static HRESULT WINAPI (*s_ptr)(PVOID, DWORD, REFIID, PVOID, PVOID) = {};

    if (!s_ptr)
    {
        WCHAR path[MAX_PATH] = {};
        GetSystemDirectoryW(path, MAX_PATH);

        HMODULE lib = LoadLibraryW(wcscat(path, L"/DINPUT8"));
        s_ptr = (PVOID)GetProcAddress(lib, "DirectInput8Create");
    }

    HRESULT hr = s_ptr(mod, ver, iid, obj, unk);

    if (SUCCEEDED(hr) && !g_SetCooperativeLevel)
    {
        LPDIRECTINPUTDEVICE8W dev = {};
        ((LPDIRECTINPUT8W)*obj)->lpVtbl->CreateDevice(*obj, &GUID_SysMouseEm, &dev, NULL);

        g_SetCooperativeLevel = $(dev->lpVtbl->SetCooperativeLevel, $SetCooperativeLevel);
        dev->lpVtbl->Release(dev);
    }

    return hr;
}

BOOL WINAPI DllMain(HMODULE mod, DWORD rsn, PVOID pv)
{
    if (rsn == DLL_PROCESS_ATTACH)
    {
        DwmEnableMMCSS(TRUE);

        DisableThreadLibraryCalls(mod);
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE);

        LPDIRECT3D9 dx9 = Direct3DCreate9(D3D_SDK_VERSION);
        g_CreateDevice = $(dx9->lpVtbl->CreateDevice, $CreateDevice);
        dx9->lpVtbl->Release(dx9);

        $(ShowCursor, $ShowCursor);
        $(EnableWindow, $EnableWindow);

        g_Sleep = $(Sleep, $Sleep);
        g_CreateWindowExA = $(CreateWindowExA, $CreateWindowExA);
        g_CreateWindowExW = $(CreateWindowExW, $CreateWindowExW);
        g_EnumDisplaySettingsA = $(EnumDisplaySettingsA, $EnumDisplaySettingsA);
        g_EnumDisplaySettingsW = $(EnumDisplaySettingsW, $EnumDisplaySettingsW);
    }
    return TRUE;
}