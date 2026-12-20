#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winbase.h>
#include <synchapi.h>

VOID WINAPI $Sleep(DWORD ms)
{
    static __thread HANDLE s_timer = {};
    s_timer ?: (s_timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS));

    ULONG64 now = {};
    QueryInterruptTimePrecise(&now);

    ULONG64 last = now + (ms ? ms * 1E4 : 1E3);

    while (now < last)
    {
        SetWaitableTimer(s_timer, (PVOID)(&(LONG64){-1E3}), 0, NULL, NULL, FALSE);
        WaitForSingleObject(s_timer, INFINITE), QueryInterruptTimePrecise(&now);
    }
}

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