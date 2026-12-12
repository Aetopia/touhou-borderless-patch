#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>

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