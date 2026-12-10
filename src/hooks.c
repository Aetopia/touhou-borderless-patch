#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>
#include <synchapi.h>

VOID WINAPI $Sleep(DWORD ms)
{
    if (!IsGUIThread(FALSE))
        Sleep(ms ? 1 : 0);
}

PVOID WINAPI $SetCursor(PVOID pv)
{
    return NULL;
}

INT WINAPI $ShowCursor(BOOL flag)
{
    return flag ? 0 : -1;
}

BOOL WINAPI $EnumDisplaySettingsA(PVOID pv, DWORD idx, PDEVMODEA dm)
{
    dm->dmPelsWidth = 1284;
    dm->dmPelsHeight = 963;
    return idx <= 0;
}

BOOL WINAPI $EnumDisplaySettingsW(PVOID pv, DWORD idx, PDEVMODEW dm)
{
    dm->dmPelsWidth = 1284;
    dm->dmPelsHeight = 963;
    return idx <= 0;
}