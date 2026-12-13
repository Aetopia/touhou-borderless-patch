#pragma once

#include <windef.h>
#include <winuser.h>
#include <commctrl.h>

LRESULT WINAPI $WndProc(HWND wnd, UINT msg, WPARAM wpm, LPARAM lpm, UINT_PTR id, DWORD_PTR data)
{
    switch (msg)
    {
    case WM_SIZE:
    case WM_ACTIVATEAPP: {
        return 0;
    }
    case WM_SYSCOMMAND: {
        switch (GET_SC_WPARAM(wpm))
        {
        case SC_KEYMENU:
        case SC_MOUSEMENU:
            return 0;
        }
        break;
    }
    case WM_PAINT:
    case WM_ERASEBKGND: {
        return DefWindowProcW(wnd, msg, wpm, lpm);
    }
    case WM_NCACTIVATE: {
        wpm = wnd == GetForegroundWindow(), lpm = 0;
        DefSubclassProc(wnd, WM_ACTIVATEAPP, wpm, lpm);
        break;
    }
    case WM_SETCURSOR: {
        if (data || wnd != GetForegroundWindow())
            return DefWindowProcW(wnd, msg, wpm, lpm);
        return SetCursor(NULL), TRUE;
    }
    case WM_DISPLAYCHANGE: {
        data ?: SetWindowPos(wnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOZORDER);
        return 0;
    }
    case WM_WINDOWPOSCHANGED: {
        if (WS_EX_TOPMOST & GetWindowLongW(wnd, GWL_EXSTYLE))
            SetWindowPos(wnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        return 0;
    }
    case WM_STYLECHANGING: {
        LPSTYLESTRUCT ws = (LPSTYLESTRUCT)lpm;
        switch (wpm)
        {
        case GWL_EXSTYLE: {
            ws->styleNew = WS_EX_APPWINDOW;
            break;
        }
        case GWL_STYLE: {
            ws->styleNew = WS_VISIBLE & ws->styleNew;
            ws->styleNew |= data ? WS_TILEDWINDOW : WS_POPUP;
            break;
        }
        }
        return 0;
    }
    case WM_WINDOWPOSCHANGING: {
        MONITORINFO mi = {sizeof mi};
        PWINDOWPOS wp = (PWINDOWPOS)lpm;

        if (data || !(~wp->flags & (SWP_NOMOVE | SWP_NOSIZE)))
            return 0;

        RECT rc = {wp->x, wp->y, wp->x + wp->cx, wp->y + wp->cy};
        GetMonitorInfoW(MonitorFromRect(&rc, MONITOR_DEFAULTTONEAREST), &mi);

        wp->flags &= ~SWP_NOMOVE;
        wp->flags &= ~SWP_NOSIZE;

        wp->x = mi.rcMonitor.left;
        wp->y = mi.rcMonitor.top;

        wp->cx = mi.rcMonitor.right - wp->x;
        wp->cy = mi.rcMonitor.bottom - wp->y;
        return 0;
    }
    }
    return DefSubclassProc(wnd, msg, wpm, lpm);
}