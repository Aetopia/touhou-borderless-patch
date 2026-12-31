#pragma once

#include <shlwapi.h>
#include <memoryapi.h>
#include <sysinfoapi.h>
#include <libloaderapi.h>
#include <processthreadsapi.h>

#define LOAD(dll, ptr) ((typeof(&ptr))Load(L## #dll, #ptr))

#define STUB(...) Stub((PVOID[][2]){__VA_ARGS__, {}})
#define FN(ptr) {(volatile PVOID){(PVOID)ptr}, (PVOID)h_##ptr}

#define VT(obj, ptr) typeof(((obj){})->lpVtbl->ptr) o_##ptr = {}
#define JUMP(obj, ptr) (o_##ptr = (typeof((obj)->lpVtbl->ptr))Jump((PBYTE)(obj)->lpVtbl->ptr, (PBYTE)h_##ptr))

PVOID Load(PWSTR dll, PSTR ptr)
{
    WCHAR lib[MAX_PATH] = {};

    GetSystemDirectoryW(lib, MAX_PATH);
    PathCombineW(lib, lib, dll);

    auto mod = GetModuleHandleW(lib);
    mod ? 0 : (mod = LoadLibraryW(lib));

    return (PVOID)GetProcAddress(mod, ptr);
}

VOID Stub(PVOID ptr[][2])
{
    auto mod = (PBYTE)GetModuleHandleW(NULL);
    auto new = (PIMAGE_NT_HEADERS)(mod + ((PIMAGE_DOS_HEADER)mod)->e_lfanew);
    auto dir = new->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    for (auto imp = (PIMAGE_IMPORT_DESCRIPTOR)(mod + dir.VirtualAddress); imp->Name; imp++)
        for (auto iat = (PIMAGE_THUNK_DATA)(mod + imp->FirstThunk); iat->u1.Ordinal; iat++)
            for (PVOID(*pv)[2] = ptr; (*pv)[0]; pv++)
            {
                auto fn = (PVOID *)&iat->u1.Function;
                if (*fn != (*pv)[0])
                    continue;

                DWORD flags = {};
                VirtualProtect(fn, sizeof fn, PAGE_READWRITE, &flags);

                *fn = (*pv)[1];
                VirtualProtect(fn, sizeof fn, flags, &(DWORD){});
                break;
            }
}

PVOID Jump(PBYTE src, PBYTE dst)
{
    struct __attribute((packed))
    {
        BYTE jmp;
        INT_PTR ptr;
    } jmp = {0xE9};

    PBYTE ptr = VirtualAlloc(NULL, sizeof jmp * 2, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    jmp.ptr = (src + sizeof jmp) - (ptr + sizeof jmp * 2);

    __movsb(ptr, src, sizeof jmp);
    __movsb(ptr + sizeof jmp, (PBYTE)&jmp, sizeof jmp);

    DWORD flags = {};
    VirtualProtect(src, sizeof jmp, PAGE_EXECUTE_READWRITE, &flags);

    jmp.ptr = dst - (src + sizeof jmp);
    __movsb(src, (PBYTE)&jmp, sizeof jmp);

    VirtualProtect(src, sizeof jmp, flags, &(DWORD){});
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);

    return ptr;
}