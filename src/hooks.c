#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>
#include <synchapi.h>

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
        Sleep(ms ? 1 : 0);
}

BOOL WINAPI $EnumDisplaySettingsA(PVOID pv, DWORD idx, PDEVMODEA dm)
{
    BOOL flag = EnumDisplaySettingsA(pv, idx, dm);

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
    BOOL flag = EnumDisplaySettingsW(pv, idx, dm);

    if (flag)
    {
        dm->dmPelsWidth = 1280 + 4;
        dm->dmPelsHeight = 960 + 3;
        dm->dmDisplayFrequency = 0;
    }

    return flag;
}