#pragma once

#include <memoryapi.h>
#include <libloaderapi.h>
#include <processthreadsapi.h>

#define $IAT(fn) IAT(#fn, (typeof(&fn))$##fn)
#define $COM(pv, fn) typeof(((pv)0)->lpVtbl->fn) g_##fn = {}
#define $JMP(pv, fn) ((VOID)(g_##fn = JMP((pv)->lpVtbl->fn, $##fn)))

PVOID JMP(PVOID src, PVOID dst)
{
    struct __attribute((packed))
    {
        BYTE jmp;
        INT_PTR ptr;
    } jmp = {0xE9};

    PVOID ptr = VirtualAlloc(NULL, sizeof jmp * 2, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    jmp.ptr = (src + sizeof jmp) - (ptr + sizeof jmp * 2);

    memcpy(ptr, src, sizeof jmp);
    memcpy(ptr + sizeof jmp, &jmp, sizeof jmp);

    DWORD flags = {};
    VirtualProtect(src, sizeof jmp, PAGE_EXECUTE_READWRITE, &flags);

    jmp.ptr = dst - (src + sizeof jmp);
    memcpy(src, &jmp, sizeof jmp);

    VirtualProtect(src, sizeof jmp, flags, &(DWORD){});
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);

    return ptr;
}

VOID IAT(PSTR src, PVOID dst)
{
    PVOID pv = GetModuleHandleW(NULL);
    PIMAGE_NT_HEADERS pe = pv + ((PIMAGE_DOS_HEADER)pv)->e_lfanew;
    IMAGE_DATA_DIRECTORY dd = pe->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    for (PIMAGE_IMPORT_DESCRIPTOR id = pv + dd.VirtualAddress; id->Name; id++)
    {
        PIMAGE_THUNK_DATA at = pv + id->FirstThunk;
        PIMAGE_THUNK_DATA lt = pv + id->OriginalFirstThunk;

        for (; lt->u1.AddressOfData; lt++, at++)
        {
            PIMAGE_IMPORT_BY_NAME fn = pv + lt->u1.AddressOfData;

            if (IMAGE_SNAP_BY_ORDINAL(lt->u1.Ordinal) || strcmp(src, fn->Name))
                continue;

            DWORD flags = {};
            VirtualProtect(&at->u1.Function, sizeof dst, PAGE_EXECUTE_READWRITE, &flags);

            at->u1.Function = (typeof(at->u1.Function))dst;
            VirtualProtect(&at->u1.Function, sizeof dst, flags, &(DWORD){});

            FlushInstructionCache(GetCurrentProcess(), NULL, 0);
        }
    }
}