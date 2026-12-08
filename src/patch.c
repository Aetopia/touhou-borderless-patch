#pragma once

#include <memoryapi.h>
#include <processthreadsapi.h>

#define STUB(fn) ((VOID)Jump(fn, $##fn))
#define PROC(fn) (g_##fn = Jump(fn, $##fn))
#define VTBL(pv, fn) (g_##fn = Jump((pv)->lpVtbl->fn, $##fn))

PVOID Jump(PVOID src, PVOID dst)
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