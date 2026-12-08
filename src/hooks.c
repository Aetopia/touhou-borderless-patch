#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>

BOOL WINAPI (*l_EnumDisplaySettingsA)(PVOID, DWORD, PVOID) = {};
BOOL WINAPI (*l_EnumDisplaySettingsW)(PVOID, DWORD, PVOID) = {};

HWND WINAPI (*g_CreateWindowExA)(DWORD, PVOID, PVOID, DWORD, INT, INT, INT, INT, HWND, HMENU, HMODULE, PVOID) = {};
HWND WINAPI (*g_CreateWindowExW)(DWORD, PVOID, PVOID, DWORD, INT, INT, INT, INT, HWND, HMENU, HMODULE, PVOID) = {};

INT WINAPI $ShowCursor(BOOL pv)
{
    return pv ? 0 : -1;
}

BOOL WINAPI $EnumDisplaySettingsA(PVOID name, DWORD idx, PDEVMODEA dm)
{
    BOOL flag = l_EnumDisplaySettingsA(name, idx, dm);

    if (flag)
    {
        dm->dmPelsWidth = 1280 + 4;
        dm->dmPelsHeight = 960 + 3;
        dm->dmDisplayFrequency = 0;
    }

    return flag;
}

BOOL WINAPI $EnumDisplaySettingsW(PVOID name, DWORD idx, PDEVMODEW dm)
{
    BOOL flag = l_EnumDisplaySettingsW(name, idx, dm);

    if (flag)
    {
        dm->dmPelsWidth = 1280 + 4;
        dm->dmPelsHeight = 960 + 3;
        dm->dmDisplayFrequency = 0;
    }

    return flag;
}

HWND WINAPI $CreateWindowExA(DWORD ews, PVOID atom, PVOID name, DWORD ws, INT x, INT y, INT w, INT h, HWND wnd,
                             HMENU menu, HMODULE mod, PVOID pv)
{
    if (!IS_INTRESOURCE(atom) && !strcmp("BASE", atom))
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return g_CreateWindowExA(ews, atom, name, ws, x, y, w, h, wnd, menu, mod, pv);
}

HWND WINAPI $CreateWindowExW(DWORD ews, PVOID atom, PVOID name, DWORD ws, INT x, INT y, INT w, INT h, HWND wnd,
                             HMENU menu, HMODULE mod, PVOID pv)
{
    if (!IS_INTRESOURCE(atom) && !wcscmp(L"BASE", atom))
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return g_CreateWindowExW(ews, atom, name, ws, x, y, w, h, wnd, menu, mod, pv);
}