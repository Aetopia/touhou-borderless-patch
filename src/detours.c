#pragma once

#include <memoryapi.h>
#include <libloaderapi.h>
#include <processthreadsapi.h>

#define FN(fn) {(volatile PVOID){fn}, $##fn}
#define IAT(...) Module((PVOID[][2])__VA_ARGS__)

#define VT(pv, fn) typeof(((pv){})->lpVtbl->fn) g_##fn = {}
#define JMP(pv, fn) ((VOID)(g_##fn = Process((pv)->lpVtbl->fn, $##fn)))

VOID Module(PVOID ptrs[][2])
{
    PVOID pv = GetModuleHandleW(NULL);
    PIMAGE_NT_HEADERS nt = pv + ((PIMAGE_DOS_HEADER)pv)->e_lfanew;
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    for (PIMAGE_IMPORT_DESCRIPTOR id = pv + dd.VirtualAddress; id->Name; id++)
        for (PIMAGE_THUNK_DATA td = pv + id->FirstThunk; td->u1.Ordinal; td++)
            for (PVOID(*ptr)[2] = ptrs; (*ptr)[0]; ptr++)
            {
                PVOID *fn = (PVOID)&td->u1.Function;

                if (*fn != (*ptr)[0])
                    continue;

                DWORD flags = {};
                VirtualProtect(fn, sizeof fn, PAGE_READWRITE, &flags);

                *fn = (*ptr)[1];
                VirtualProtect(fn, sizeof fn, flags, &(DWORD){});
                break;
            }
}

PVOID Process(PVOID src, PVOID dst)
{
    struct __attribute((packed))
    {
        BYTE jmp;
        INT_PTR ptr;
    } jmp = {0xE9};

    PVOID ptr = VirtualAlloc(NULL, sizeof jmp * 2, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    jmp.ptr = (src + sizeof jmp) - (ptr + sizeof jmp * 2);

    __movsb(ptr, src, sizeof jmp);
    __movsb(ptr + sizeof jmp, (PVOID)&jmp, sizeof jmp);

    DWORD flags = {};
    VirtualProtect(src, sizeof jmp, PAGE_EXECUTE_READWRITE, &flags);

    jmp.ptr = dst - (src + sizeof jmp);
    __movsb(src, (PVOID)&jmp, sizeof jmp);

    VirtualProtect(src, sizeof jmp, flags, &(DWORD){});
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);

    return ptr;
}