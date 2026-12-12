#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>
#include <winbase.h>
#include <synchapi.h>

VOID WINAPI $Sleep(DWORD value)
{
    static __thread HANDLE s_timer = {};

    if (!s_timer)
    {
        DWORD access = TIMER_ALL_ACCESS;
        DWORD flags = CREATE_WAITABLE_TIMER_HIGH_RESOLUTION;
        s_timer = CreateWaitableTimerExW(NULL, NULL, flags, access);
    }

    BOOL flag = value && !IsGUIThread(FALSE);
    LARGE_INTEGER wait = {.QuadPart = flag ? -1E4 : -1E3};

    SetWaitableTimer(s_timer, &wait, 0, NULL, NULL, FALSE);
    WaitForSingleObject(s_timer, INFINITE);
}

PVOID WINAPI $SetCursor(PVOID pv)
{
    return NULL;
}

INT WINAPI $ShowCursor(BOOL flag)
{
    return flag ? 1 : -1;
}

BOOL WINAPI $EnumDisplaySettingsA(PVOID pv, DWORD idx, PDEVMODEA dm)
{
    dm->dmPelsWidth = 1284;
    dm->dmPelsHeight = 963;
    return TRUE;
}

BOOL WINAPI $EnumDisplaySettingsW(PVOID pv, DWORD idx, PDEVMODEW dm)
{
    dm->dmPelsWidth = 1284;
    dm->dmPelsHeight = 963;
    return TRUE;
}