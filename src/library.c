#include <windows.h>
#include <dinput.h>

#include "directx.c"

PVOID WINAPI h_SetCursor(PVOID pv)
{
    return NULL;
}

INT WINAPI h_ShowCursor(BOOL flag)
{
    return flag ? 1 : -1;
}

BOOL WINAPI h_EnableWindow(HWND wnd, BOOL flag)
{
    return TRUE;
}

BOOL WINAPI h_EnumDisplaySettingsA(PVOID pv, DWORD idx, PDEVMODEA dm)
{
    dm->dmPelsWidth = 1280;
    dm->dmPelsHeight = 960;
    return TRUE;
}

BOOL WINAPI h_EnumDisplaySettingsW(PVOID pv, DWORD idx, PDEVMODEW dm)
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

PVOID WINAPI h_Direct3DCreate9(UINT ver)
{
    static SRWLOCK s_lock = {};
    auto pv = o_Direct3DCreate9(ver);

    AcquireSRWLockExclusive(&s_lock);
    !pv || o_CreateDevice ? 0 : JUMP(pv, CreateDevice);
    ReleaseSRWLockExclusive(&s_lock);

    return pv;
}

typeof(&DirectInput8Create) o_DirectInput8Create = {};

HRESULT WINAPI h_DirectInput8Create(PVOID mod, DWORD ver, REFIID iid, PVOID *obj, PVOID ptr)
{
    static SRWLOCK s_lock = {};
    auto hr = o_DirectInput8Create(mod, ver, iid, obj, ptr);

    AcquireSRWLockExclusive(&s_lock);
    if (!o_SetCooperativeLevel && SUCCEEDED(hr))
    {
        LPDIRECTINPUT8W di8 = *obj;
        LPDIRECTINPUTDEVICE8W dev = {};

        di8->lpVtbl->CreateDevice(di8, &GUID_SysMouse, &dev, NULL);
        JUMP(dev, SetCooperativeLevel), dev->lpVtbl->Release(dev);
    }
    ReleaseSRWLockExclusive(&s_lock);

    return hr;
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HMODULE mod, DWORD ver, REFIID iid, PVOID *obj, LPUNKNOWN ptr)
{
    return h_DirectInput8Create(mod, ver, iid, obj, ptr);
}

BOOL WINAPI DllMain(PVOID mod, DWORD rsn, PVOID pv)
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