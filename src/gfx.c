#pragma once

#include <d3d9.h>
#include <synchapi.h>

#include "api.c"
#include "wnd.c"

VT(LPDIRECT3DDEVICE9, Reset);

HRESULT WINAPI $Reset(LPDIRECT3DDEVICE9 this, D3DPRESENT_PARAMETERS *pp)
{
    D3DDEVICE_CREATION_PARAMETERS cp = {};
    this->lpVtbl->GetCreationParameters(this, &cp);
    SetWindowSubclass(cp.hFocusWindow, $WndProc, 0, pp->Windowed);

    D3DPRESENT_PARAMETERS rp = *pp;
    rp.Windowed = TRUE, rp.SwapEffect = D3DSWAPEFFECT_COPY;
    rp.BackBufferCount = rp.FullScreen_RefreshRateInHz = 0;
    rp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    return g_Reset(this, &rp);
}

VT(LPDIRECT3DDEVICE9, Present);

HRESULT WINAPI $Present(LPDIRECT3DDEVICE9 this, PRECT src, PRECT dst, HWND wnd, PVOID rgn)
{
    D3DDEVICE_CREATION_PARAMETERS cp = {};
    this->lpVtbl->GetCreationParameters(this, &cp);

    RECT rc = {};
    GetClientRect(cp.hFocusWindow, &rc);

    INT w = rc.right;
    INT h = (w * 3) / 4;

    if (h > rc.bottom)
    {
        h = rc.bottom;
        w = (h * 4) / 3;
    }

    rc.left = (rc.right - w) / 2;
    rc.top = (rc.bottom - h) / 2;

    rc.right = rc.left + w;
    rc.bottom = rc.top + h;

    ULONG64 now = {};
    QueryInterruptTimePrecise(&now);

    static ULONG64 s_last = {};
    s_last = (s_last ?: now) + 166666;
    s_last = s_last < now ? now : s_last;

    while (now < s_last)
        QueryInterruptTimePrecise(&now);

    return g_Present(this, NULL, &rc, NULL, NULL);
}

VT(LPDIRECT3D9, CreateDevice);

HRESULT WINAPI $CreateDevice(PVOID this, UINT idx, D3DDEVTYPE type, HWND wnd, DWORD flags, D3DPRESENT_PARAMETERS *pp,
                             LPDIRECT3DDEVICE9 *dev)
{
    SetWindowSubclass(wnd, $WndProc, 0, pp->Windowed);

    SetWindowLongW(wnd, GWL_EXSTYLE, WS_EX_APPWINDOW);
    SetWindowLongW(wnd, GWL_STYLE, GetWindowLongW(wnd, GWL_STYLE));

    SetClassLongW(wnd, GCL_STYLE, CS_VREDRAW | CS_HREDRAW);
    SetClassLongW(wnd, GCL_HBRBACKGROUND, (LONG)GetStockObject(BLACK_BRUSH));

    UINT swp = SWP_DRAWFRAME | SWP_SHOWWINDOW;
    swp |= pp->Windowed * (SWP_NOSIZE | SWP_NOMOVE);
    SetWindowPos(wnd, NULL, 0, 0, 0, 0, swp);

    RedrawWindow(wnd, NULL, NULL, RDW_ERASE | RDW_ERASENOW | RDW_INVALIDATE);
    SendMessageW(wnd, WM_NCACTIVATE, 0, 0), SetCursor(LoadCursorW(NULL, IDC_WAIT));

    D3DPRESENT_PARAMETERS cp = *pp;
    cp.Windowed = TRUE, cp.SwapEffect = D3DSWAPEFFECT_COPY;
    cp.BackBufferCount = cp.FullScreen_RefreshRateInHz = 0;
    cp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    flags |= D3DCREATE_MULTITHREADED | D3DCREATE_NOWINDOWCHANGES;
    HRESULT hr = g_CreateDevice(this, idx, type, wnd, flags, &cp, dev);

    if (SUCCEEDED(hr))
    {
        static SRWLOCK s_lock = {};
        AcquireSRWLockExclusive(&s_lock);

        JUMP(*dev, Reset), JUMP(*dev, Present);
        ReleaseSRWLockExclusive(&s_lock);
    }
    return hr;
}