#pragma once

#include <d3d9.h>
#include <realtimeapiset.h>

#include "window.c"
#include "../detours.c"
#include "../hooks/kernel32.c"

$COM(LPDIRECT3DDEVICE9, Reset);
$COM(LPDIRECT3D9, CreateDevice);
$COM(LPDIRECT3DDEVICE9, Present);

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

HRESULT WINAPI $Present(LPDIRECT3DDEVICE9 this, PRECT src, PRECT dst, HWND wnd, PVOID rgn)
{
    static ULONG64 s_last = {};

    D3DDEVICE_CREATION_PARAMETERS cp = {};
    this->lpVtbl->GetCreationParameters(this, &cp);

    RECT rc = {};
    GetClientRect(cp.hFocusWindow, &rc);

    D3DVIEWPORT9 vp = {};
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

    ULONG64 now = {};
    QueryInterruptTimePrecise(&now);

    s_last = (s_last ?: now) + 1E7 / 60;
    s_last = s_last < now ? now : s_last;

    while (now < s_last)
    {
        $Sleep(0);
        QueryInterruptTimePrecise(&now);
    }
    return g_Present(this, (PRECT)&vp, &rc, NULL, NULL);
}

HRESULT WINAPI $CreateDevice(PVOID this, UINT idx, D3DDEVTYPE type, HWND wnd, DWORD flags, D3DPRESENT_PARAMETERS *pp,
                             LPDIRECT3DDEVICE9 *dev)
{
    SetWindowSubclass(wnd, $WndProc, 0, pp->Windowed);

    SendMessageW(wnd, WM_NCACTIVATE, 0, 0);
    SetCursor(LoadCursorW(NULL, IDC_WAIT));

    LONG gcl = GetWindowLongW(wnd, GWL_STYLE);
    LONG hbr = (LONG)GetStockObject(BLACK_BRUSH);
    UINT swp = pp->Windowed * (SWP_NOMOVE | SWP_NOSIZE);

    SetWindowLongW(wnd, GWL_STYLE, gcl);
    SetWindowLongW(wnd, GWL_EXSTYLE, 0);

    SetClassLongW(wnd, GCL_HBRBACKGROUND, hbr);
    SetClassLongW(wnd, GCL_STYLE, CS_VREDRAW | CS_HREDRAW);

    RedrawWindow(wnd, NULL, NULL, RDW_ERASE | RDW_ERASENOW | RDW_INVALIDATE);
    SetWindowPos(wnd, HWND_TOP, 0, 0, 0, 0, swp | SWP_DRAWFRAME | SWP_SHOWWINDOW);

    D3DPRESENT_PARAMETERS cp = *pp;
    cp.Windowed = TRUE, cp.SwapEffect = D3DSWAPEFFECT_COPY;
    cp.BackBufferCount = cp.FullScreen_RefreshRateInHz = 0;
    cp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    flags |= D3DCREATE_MULTITHREADED | D3DCREATE_NOWINDOWCHANGES;
    HRESULT hr = g_CreateDevice(this, idx, type, wnd, flags, &cp, dev);

    if (SUCCEEDED(hr))
    {
        g_Reset ?: $JMP(*dev, Reset);
        g_Present ?: $JMP(*dev, Present);
    }
    return hr;
}