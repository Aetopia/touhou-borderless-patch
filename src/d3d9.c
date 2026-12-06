#pragma once

#include <d3d9.h>
#include <realtimeapiset.h>

#include "detour.c"
#include "window.c"

HRESULT WINAPI (*g_Reset)(PVOID, PVOID) = {};
HRESULT WINAPI (*g_Present)(PVOID, PVOID, PVOID, HWND, PVOID) = {};
HRESULT WINAPI (*g_CreateDevice)(PVOID, UINT, D3DDEVTYPE, HWND, DWORD, PVOID, PVOID) = {};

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

HRESULT WINAPI $Present(LPDIRECT3DDEVICE9 this, PVOID src, PVOID dst, HWND wnd, PVOID rgn)
{
    static ULONG64 s_last = {};

    ULONG64 now = {};
    QueryInterruptTimePrecise(&now);

    s_last = (s_last ?: now) + 1E7 / 60;
    s_last = s_last < now ? now : s_last;

    while (now < s_last)
        QueryInterruptTimePrecise(&now);

    D3DDEVICE_CREATION_PARAMETERS cp = {};
    this->lpVtbl->GetCreationParameters(this, &cp);

    RECT rc = {};
    D3DVIEWPORT9 vp = {};

    GetClientRect(cp.hFocusWindow, &rc);
    this->lpVtbl->GetViewport(this, &vp);

    INT w = rc.right;
    INT h = MulDiv(w, vp.Height, vp.Width);

    if (h > rc.bottom)
    {
        h = rc.bottom;
        w = MulDiv(h, vp.Width, vp.Height);
    }

    INT x = (rc.right - w) / 2;
    INT y = (rc.bottom - h) / 2;

    rc = (RECT){x, y, w + x, h + y};
    vp.Width += vp.X, vp.Height += vp.Y;

    return g_Present(this, &vp, &rc, NULL, NULL);
}

HRESULT WINAPI $CreateDevice(PVOID this, UINT idx, D3DDEVTYPE type, HWND wnd, DWORD flags, D3DPRESENT_PARAMETERS *pp,
                             LPDIRECT3DDEVICE9 *dev)
{
    SetWindowSubclass(wnd, $WndProc, 0, pp->Windowed);

    SetWindowLongW(wnd, GWL_EXSTYLE, WS_EX_APPWINDOW);
    SetWindowLongW(wnd, GWL_STYLE, WS_VISIBLE * IsWindowVisible(wnd));

    SetClassLongW(wnd, GCL_STYLE, CS_VREDRAW | CS_HREDRAW);
    SetClassLongW(wnd, GCL_HBRBACKGROUND, (LONG)GetStockObject(BLACK_BRUSH));

    UINT wp = SWP_DRAWFRAME | SWP_SHOWWINDOW;
    wp |= pp->Windowed * (SWP_NOMOVE | SWP_NOSIZE);

    SetWindowPos(wnd, HWND_TOP, 0, 0, 0, 0, wp);
    SendMessageW(wnd, WM_NCACTIVATE, FALSE, -1);

    RedrawWindow(wnd, NULL, NULL, RDW_ERASE | RDW_ERASENOW | RDW_INVALIDATE);

    D3DPRESENT_PARAMETERS cp = *pp;
    cp.Windowed = TRUE, cp.SwapEffect = D3DSWAPEFFECT_COPY;
    cp.BackBufferCount = cp.FullScreen_RefreshRateInHz = 0;
    cp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    flags |= D3DCREATE_NOWINDOWCHANGES;
    HRESULT hr = g_CreateDevice(this, idx, type, wnd, flags, &cp, dev);

    if (SUCCEEDED(hr) && !g_Present && !g_Reset)
    {
        g_Reset = $((*dev)->lpVtbl->Reset, $Reset);
        g_Present = $((*dev)->lpVtbl->Present, $Present);
    }

    return hr;
}