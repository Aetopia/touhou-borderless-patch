#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>
#include <synchapi.h>

#include "memory.c"

$PROCESS(CreateWindowExA);
$PROCESS(CreateWindowExW);

$MODULE(Sleep);
$MODULE(EnumDisplaySettingsA);
$MODULE(EnumDisplaySettingsW);

PVOID WINAPI $SetCursor(PVOID pv)
{
    return NULL;
}

INT WINAPI $ShowCursor(BOOL flag)
{
    return flag ? 0 : -1;
}

VOID WINAPI $Sleep(DWORD ms)
{
    if (!IsGUIThread(FALSE))
        m_Sleep(ms ? 1 : 0);
}

BOOL WINAPI $EnumDisplaySettingsA(PVOID pv, DWORD idx, PDEVMODEA dm)
{
    BOOL flag = m_EnumDisplaySettingsA(pv, idx, dm);

    if (flag)
    {
        dm->dmPelsWidth = 1280 + 4;
        dm->dmPelsHeight = 960 + 3;
        dm->dmDisplayFrequency = 0;
    }

    return flag;
}

BOOL WINAPI $EnumDisplaySettingsW(PVOID pv, DWORD idx, PDEVMODEW dm)
{
    BOOL flag = m_EnumDisplaySettingsW(pv, idx, dm);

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
    return p_CreateWindowExA(ews, atom, name, ws, x, y, w, h, wnd, menu, mod, pv);
}

HWND WINAPI $CreateWindowExW(DWORD ews, PVOID atom, PVOID name, DWORD ws, INT x, INT y, INT w, INT h, HWND wnd,
                             HMENU menu, HMODULE mod, PVOID pv)
{
    if (!IS_INTRESOURCE(atom) && !wcscmp(L"BASE", atom))
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return p_CreateWindowExW(ews, atom, name, ws, x, y, w, h, wnd, menu, mod, pv);
}