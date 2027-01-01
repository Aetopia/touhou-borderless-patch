#pragma once

#include <windows.h>
#include <d3d9.h>

#include "detour.c"
#include "window.c"

VT(LPDIRECT3DDEVICE9, Reset);

HRESULT WINAPI h_Reset(LPDIRECT3DDEVICE9 this, PVOID pp)
{
    D3DDEVICE_CREATION_PARAMETERS cp = {};
    D3DPRESENT_PARAMETERS rp = *(typeof(&rp))pp;

    this->lpVtbl->GetCreationParameters(this, &cp);
    SetWindowSubclass(cp.hFocusWindow, WndProc, 0, rp.Windowed);

    rp.Windowed = TRUE, rp.SwapEffect = D3DSWAPEFFECT_COPY;
    rp.BackBufferCount = rp.FullScreen_RefreshRateInHz = 0;
    rp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    return o_Reset(this, &rp);
}

VT(LPDIRECT3DDEVICE9, Present);

HRESULT WINAPI h_Present(LPDIRECT3DDEVICE9 this, PRECT src, PRECT dst, HWND wnd, PVOID rgn)
{
    static ULONG64 s_last = {};

    D3DDEVICE_CREATION_PARAMETERS cp = {};
    this->lpVtbl->GetCreationParameters(this, &cp);

    RECT rc = {};
    GetClientRect(cp.hFocusWindow, &rc);

    auto w = rc.right;
    auto h = (w * 3) / 4;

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

    constexpr auto time = (INT)1E7 / 60;
    s_last = (s_last ? s_last : now) + time;
    s_last = s_last < now ? now : s_last;

    while (now < s_last)
        QueryInterruptTimePrecise(&now);

    return o_Present(this, NULL, &rc, NULL, NULL);
}

VT(LPDIRECT3D9, CreateDevice);

HRESULT WINAPI h_CreateDevice(PVOID this, UINT idx, D3DDEVTYPE type, HWND wnd, DWORD flags, PVOID pp, PVOID dev)
{
    static SRWLOCK s_lock = {};

    D3DPRESENT_PARAMETERS cp = *(typeof(&cp))pp;
    SetWindowSubclass(wnd, WndProc, 0, cp.Windowed);

    SetWindowLongW(wnd, GWL_EXSTYLE, WS_EX_APPWINDOW);
    SetWindowLongW(wnd, GWL_STYLE, GetWindowLongW(wnd, GWL_STYLE));

    SetClassLongW(wnd, GCL_STYLE, CS_VREDRAW | CS_HREDRAW);
    SetClassLongW(wnd, GCL_HBRBACKGROUND, (LONG)GetStockObject(BLACK_BRUSH));

    auto swp = SWP_DRAWFRAME | SWP_SHOWWINDOW;
    swp |= cp.Windowed * (SWP_NOSIZE | SWP_NOMOVE);
    SetWindowPos(wnd, NULL, 0, 0, 0, 0, swp);

    SendMessageW(wnd, WM_NCACTIVATE, 0, 0);
    SetCursor(LoadCursorW(NULL, IDC_WAIT));

    RedrawWindow(wnd, NULL, NULL, RDW_ERASE | RDW_ERASENOW | RDW_INVALIDATE);

    cp.Windowed = TRUE, cp.SwapEffect = D3DSWAPEFFECT_COPY;
    cp.BackBufferCount = cp.FullScreen_RefreshRateInHz = 0;
    cp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    flags |= D3DCREATE_MULTITHREADED | D3DCREATE_NOWINDOWCHANGES;
    auto hr = o_CreateDevice(this, idx, type, wnd, flags, &cp, dev);

    AcquireSRWLockExclusive(&s_lock);
    if (!o_Reset && !o_Present && SUCCEEDED(hr))
    {
        JUMP(*(LPDIRECT3DDEVICE9 *)dev, Reset);
        JUMP(*(LPDIRECT3DDEVICE9 *)dev, Present);
    }
    ReleaseSRWLockExclusive(&s_lock);

    return hr;
}