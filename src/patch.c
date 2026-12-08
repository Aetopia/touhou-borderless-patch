#pragma once

#include <memoryapi.h>
#include <libloaderapi.h>
#include <processthreadsapi.h>

#define LOCAL(fn) (l_##fn = Local(#fn, $##fn))
#define GLOBAL(fn) (g_##fn = Global(fn, $##fn))

#define STUB(fn) ((VOID)Local(#fn, $##fn))
#define VTBL(pv, fn) (v_##fn = Global((pv)->lpVtbl->fn, $##fn))

PVOID Swap(PVOID *src, PVOID *dst)
{
    PVOID ptr = *src;

    DWORD flags = {};
    VirtualProtect(src, sizeof ptr, PAGE_EXECUTE_READWRITE, &flags);

    *src = *dst, VirtualProtect(src, sizeof ptr, flags, &(DWORD){});
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);

    return ptr;
}

PVOID Local(PSTR src, PVOID dst)
{
    PVOID img = GetModuleHandleW(NULL);
    PIMAGE_NT_HEADERS nt = img + ((PIMAGE_DOS_HEADER)img)->e_lfanew;
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    for (PIMAGE_IMPORT_DESCRIPTOR desc = img + dir.VirtualAddress; desc->Name; desc++)
    {
        PIMAGE_THUNK_DATA iat = img + desc->FirstThunk;
        PIMAGE_THUNK_DATA ilt = img + desc->OriginalFirstThunk;

        for (; ilt->u1.AddressOfData; iat++, ilt++)
        {
            if (IMAGE_SNAP_BY_ORDINAL(ilt->u1.Ordinal))
                continue;

            PIMAGE_IMPORT_BY_NAME ptr = img + ilt->u1.AddressOfData;

            if (strcmp(src, ptr->Name))
                continue;

            return Swap((PVOID)&iat->u1.Function, &dst);
        }
    }
    return NULL;
}

PVOID Global(PVOID src, PVOID dst)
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