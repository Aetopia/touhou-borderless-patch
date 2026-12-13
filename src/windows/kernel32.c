#pragma once

#include <windef.h>
#include <winuser.h>
#include <winbase.h>
#include <synchapi.h>

VOID WINAPI $Sleep(DWORD value)
{
    static __thread HANDLE s_timer = {};
    s_timer ?: (s_timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS));

    BOOL flag = value && !IsGUIThread(FALSE);
    LARGE_INTEGER wait = {.QuadPart = flag ? -1E4 : -1E3};

    SetWaitableTimer(s_timer, &wait, 0, NULL, NULL, FALSE);
    WaitForSingleObject(s_timer, INFINITE);
}