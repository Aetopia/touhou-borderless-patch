#pragma once

#include <windef.h>
#include <wingdi.h>
#include <winuser.h>
#include <synchapi.h>
#include <memoryapi.h>
#include <processthreadsapi.h>

VOID WINAPI (*g_Sleep)(DWORD) = {};
BOOL WINAPI (*g_EnumDisplaySettingsA)(PVOID, DWORD, PVOID) = {};
BOOL WINAPI (*g_EnumDisplaySettingsW)(PVOID, DWORD, PVOID) = {};
HWND WINAPI (*g_CreateWindowExA)(DWORD, PVOID, PVOID, DWORD, INT, INT, INT, INT, HWND, HMENU, HMODULE, PVOID) = {};
HWND WINAPI (*g_CreateWindowExW)(DWORD, PVOID, PVOID, DWORD, INT, INT, INT, INT, HWND, HMENU, HMODULE, PVOID) = {};

INT WINAPI $ShowCursor(BOOL flag)
{
    return flag ? 0 : -1;
}

BOOL WINAPI $EnableWindow(HWND wnd, BOOL flag)
{
    return TRUE;
}

VOID WINAPI $Sleep(DWORD ms)
{
    g_Sleep(ms ? 1 : 0);
}

BOOL WINAPI $EnumDisplaySettingsA(PVOID name, DWORD idx, PDEVMODEA dm)
{
    if (!g_EnumDisplaySettingsA(name, idx, dm))
        return FALSE;

    dm->dmPelsWidth = 1280;
    dm->dmPelsHeight = 960;
    dm->dmDisplayFrequency = 0;

    return TRUE;
}

BOOL WINAPI $EnumDisplaySettingsW(PVOID name, DWORD idx, PDEVMODEW dm)
{
    if (!g_EnumDisplaySettingsW(name, idx, dm))
        return FALSE;

    dm->dmPelsWidth = 1280;
    dm->dmPelsHeight = 960;
    dm->dmDisplayFrequency = 0;

    return TRUE;
}

HWND WINAPI $CreateWindowExA(DWORD ews, PVOID atom, PVOID name, DWORD ws, INT x, INT y, INT w, INT h, HWND wnd,
                             HMENU menu, HMODULE mod, PVOID pv)
{
    if (!IS_INTRESOURCE(atom) && !strcmp("BASE", atom))
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return g_CreateWindowExA(ews, atom, name, ws, x, y, w, h, wnd, menu, mod, pv);
}

HWND WINAPI $CreateWindowExW(DWORD ews, PVOID atom, PVOID name, DWORD ws, INT x, INT y, INT w, INT h, HWND wnd,
                             HMENU menu, HMODULE mod, PVOID pv)
{
    if (!IS_INTRESOURCE(atom) && !wcscmp(L"BASE", atom))
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return g_CreateWindowExW(ews, atom, name, ws, x, y, w, h, wnd, menu, mod, pv);
}

PVOID CreateDetour(PVOID src, PVOID dst)
{
    struct __attribute((packed))
    {
        BYTE code;
        INT_PTR addr;
    } jmp = {0xE9};

    PVOID ptr = VirtualAlloc(NULL, sizeof jmp * 2, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    jmp.addr = (src + sizeof jmp) - (ptr + sizeof jmp * 2);

    memcpy(ptr, src, sizeof jmp);
    memcpy(ptr + sizeof jmp, &jmp, sizeof jmp);

    DWORD flags = {};
    VirtualProtect(src, sizeof jmp, PAGE_EXECUTE_READWRITE, &flags);

    jmp.addr = dst - (src + sizeof jmp);
    memcpy(src, &jmp, sizeof jmp);

    VirtualProtect(src, sizeof jmp, flags, &(DWORD){});
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);

    return ptr;
}