#pragma once

#include <shlwapi.h>
#include <memoryapi.h>
#include <sysinfoapi.h>
#include <libloaderapi.h>
#include <processthreadsapi.h>

#define LOAD(dll, ptr) ((typeof(&ptr))Load(L## #dll, #ptr))

#define FN(ptr) {(volatile PVOID){ptr}, $##ptr}
#define STUB(...) Stub((PVOID[][2]){__VA_ARGS__, {}})

#define VT(obj, ptr) typeof(((obj){})->lpVtbl->ptr) g_##ptr = {}
#define JUMP(obj, ptr) ((VOID)(g_##ptr ?: (g_##ptr = Jump((obj)->lpVtbl->ptr, $##ptr))))

PVOID Load(PWSTR dll, PSTR ptr)
{
    WCHAR lib[MAX_PATH] = {};

    GetSystemDirectoryW(lib, MAX_PATH);
    PathCombineW(lib, lib, dll);

    HMODULE mod = GetModuleHandleW(lib);
    mod ?: (mod = LoadLibraryW(lib));

    return GetProcAddress(mod, ptr);
}

VOID Stub(PVOID ptr[][2])
{
    PVOID mod = GetModuleHandleW(NULL);
    PIMAGE_NT_HEADERS new = mod + ((PIMAGE_DOS_HEADER)mod)->e_lfanew;
    IMAGE_DATA_DIRECTORY dir = new->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    for (PIMAGE_IMPORT_DESCRIPTOR imp = mod + dir.VirtualAddress; imp->Name; imp++)
        for (PIMAGE_THUNK_DATA iat = mod + imp->FirstThunk; iat->u1.Ordinal; iat++)
            for (PVOID(*pv)[2] = ptr; (*pv)[0]; pv++)
            {
                PVOID *fn = (PVOID)&iat->u1.Function;
                if (*fn != (*pv)[0])
                    continue;

                DWORD flags = {};
                VirtualProtect(fn, sizeof fn, PAGE_READWRITE, &flags);

                *fn = (*pv)[1];
                VirtualProtect(fn, sizeof fn, flags, &(DWORD){});
                break;
            }
}

PVOID Jump(PVOID src, PVOID dst)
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