#include <dwmapi.h>
#include <dinput.h>
#include <dinputd.h>

#include "d3d9.c"
#include "detours.c"

$VTABLE(LPDIRECTINPUTDEVICE8W, SetCooperativeLevel);

HRESULT WINAPI $SetCooperativeLevel(PVOID this, HWND wnd, DWORD flags)
{
    return v_SetCooperativeLevel(this, wnd, flags & ~DISCL_NOWINKEY);
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN unk)
{
    static typeof(&DirectInput8Create) s_ptr = {};

    if (!s_ptr)
    {
        WCHAR path[MAX_PATH] = {};
        GetSystemDirectoryW(path, MAX_PATH);

        HMODULE lib = LoadLibraryW(wcscat(path, L"/DINPUT8"));
        s_ptr = (PVOID)GetProcAddress(lib, "DirectInput8Create");
    }

    HRESULT hr = s_ptr(mod, ver, iid, obj, unk);

    if (SUCCEEDED(hr) && !v_SetCooperativeLevel)
    {
        LPDIRECTINPUT8 di8 = *obj;
        LPDIRECTINPUTDEVICE8W dev = {};

        di8->lpVtbl->CreateDevice(di8, &GUID_SysMouseEm, &dev, NULL);
        VTABLE(dev, SetCooperativeLevel), dev->lpVtbl->Release(dev);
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

        STUB(SetCursor);
        STUB(ShowCursor);

        PROCESS(CreateWindowExA);
        PROCESS(CreateWindowExW);

        MODULE(Sleep);
        MODULE(EnumDisplaySettingsA);
        MODULE(EnumDisplaySettingsW);

        LPDIRECT3D9 dx9 = Direct3DCreate9(D3D_SDK_VERSION);
        VTABLE(dx9, CreateDevice), dx9->lpVtbl->Release(dx9);
    }
    return TRUE;
}