#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>
#include <synchapi.h>

#include "memory.c"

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