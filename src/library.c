#include <dinput.h>
#include "graphics.c"

PVOID WINAPI h_SetCursor(PVOID)
{
    return NULL;
}

INT WINAPI h_ShowCursor(BOOL flag)
{
    return flag ? 1 : -1;
}

BOOL WINAPI h_EnableWindow(HWND, BOOL)
{
    return TRUE;
}

BOOL WINAPI h_EnumDisplaySettingsA(PVOID, DWORD, PDEVMODEA dm)
{
    dm->dmPelsWidth = 1280;
    dm->dmPelsHeight = 960;
    return TRUE;
}

BOOL WINAPI h_EnumDisplaySettingsW(PVOID, DWORD, PDEVMODEW dm)
{
    dm->dmPelsWidth = 1280;
    dm->dmPelsHeight = 960;
    return TRUE;
}

VT(LPDIRECTINPUTDEVICE8W, SetCooperativeLevel);

HRESULT WINAPI h_SetCooperativeLevel(PVOID this, HWND wnd, DWORD flags)
{
    return o_SetCooperativeLevel(this, wnd, flags & ~DISCL_NOWINKEY);
}

typeof(&Direct3DCreate9) o_Direct3DCreate9 = {};

BOOL WINAPI i_Direct3DCreate9(PVOID, LPDIRECT3D9 obj, PVOID)
{
    return JUMP(obj, CreateDevice), TRUE;
}

PVOID WINAPI h_Direct3DCreate9(UINT ver)
{
    auto obj = o_Direct3DCreate9(ver);

    static INIT_ONCE s_once = {};
    obj ? INIT(obj, Direct3DCreate9) : 0;

    return obj;
}

typeof(&DirectInput8Create) o_DirectInput8Create = {};

BOOL WINAPI i_DirectInput8Create(PVOID, LPDIRECTINPUT8W obj, PVOID)
{
    LPDIRECTINPUTDEVICE8W ptr = {};

    obj->lpVtbl->CreateDevice(obj, &GUID_SysMouse, &ptr, NULL);
    JUMP(ptr, SetCooperativeLevel), ptr->lpVtbl->Release(ptr);

    return TRUE;
}

HRESULT WINAPI h_DirectInput8Create(PVOID mod, DWORD ver, REFIID iid, PVOID *obj, PVOID ptr)
{
    auto hr = o_DirectInput8Create(mod, ver, iid, obj, ptr);

    static INIT_ONCE s_once = {};
    SUCCEEDED(hr) ? INIT(*obj, DirectInput8Create) : 0;

    return hr;
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN ptr)
{
    return h_DirectInput8Create(mod, ver, iid, obj, ptr);
}

BOOL WINAPI DllMain(PVOID, DWORD rsn, PVOID)
{
    switch (rsn)
    {
    case DLL_THREAD_ATTACH:
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        break;

    case DLL_PROCESS_ATTACH:
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        STUB(FN(SetCursor), FN(ShowCursor), FN(EnableWindow), FN(EnumDisplaySettingsA), FN(EnumDisplaySettingsW));
        o_Direct3DCreate9 = LOAD(D3D9, Direct3DCreate9), o_DirectInput8Create = LOAD(DINPUT8, DirectInput8Create);
        break;
    }
    return TRUE;
}