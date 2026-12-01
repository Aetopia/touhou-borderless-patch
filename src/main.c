#include "d3d9.c"

#include <dwmapi.h>
#include <dinput.h>
#include <dinputd.h>

HRESULT WINAPI (*g_SetCooperativeLevel)(PVOID, HWND, DWORD) = {};

HRESULT WINAPI SetCooperativeLevel(PVOID this, HWND hwnd, DWORD flags)
{
    flags &= ~DISCL_NOWINKEY;
    return g_SetCooperativeLevel(this, hwnd, flags);
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN unk)
{
    static HRESULT WINAPI (*s_ptr)(PVOID, DWORD, REFIID, PVOID, PVOID) = {};

    if (!s_ptr)
    {
        WCHAR path[MAX_PATH] = {};
        GetSystemDirectoryW(path, MAX_PATH);

        HMODULE lib = LoadLibraryW(lstrcatW(path, L"/DINPUT8"));
        s_ptr = (PVOID)GetProcAddress(lib, "DirectInput8Create");

        LPDIRECTINPUT8W di8 = {};
        s_ptr(lib, DIRECTINPUT_VERSION, &IID_IDirectInput8W, (PVOID)&di8, NULL);

        LPDIRECTINPUTDEVICE8W dev = {};
        di8->lpVtbl->CreateDevice(di8, &GUID_SysMouseEm, &dev, NULL);

        g_SetCooperativeLevel = CreateDetour(dev->lpVtbl->SetCooperativeLevel, SetCooperativeLevel);
        dev->lpVtbl->Release(dev), di8->lpVtbl->Release(di8);
    }

    return s_ptr(mod, ver, iid, obj, unk);
}

BOOL WINAPI DllMain(HMODULE lib, DWORD rsn, PVOID pv)
{
    if (rsn == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(lib);
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        WNDCLASSW wc = {
            .lpszClassName = L" ",
            .lpfnWndProc = DefWindowProcW,
            .hCursor = LoadCursorW(NULL, IDC_ARROW),
            .hbrBackground = GetStockObject(BLACK_BRUSH),
        };

        RegisterClassW(&wc);
        DwmEnableMMCSS(TRUE);

        LPDIRECT3D9 dx9 = Direct3DCreate9(D3D_SDK_VERSION);

        CreateDetour(ShowCursor, $ShowCursor);
        CreateDetour(EnableWindow, $EnableWindow);

        g_Sleep = CreateDetour(Sleep, $Sleep);
        g_CreateDevice = CreateDetour(dx9->lpVtbl->CreateDevice, CreateDevice);

        g_EnumDisplaySettingsA = CreateDetour(EnumDisplaySettingsA, $EnumDisplaySettingsA);
        g_EnumDisplaySettingsW = CreateDetour(EnumDisplaySettingsW, $EnumDisplaySettingsW);

        dx9->lpVtbl->Release(dx9);
    }
    return TRUE;
}