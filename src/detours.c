#pragma once
#include <shlwapi.h>

#define FN(ptr) {(volatile PVOID){(PVOID)ptr}, (PVOID)h_##ptr}
#define VT(obj, ptr) typeof(((obj){})->lpVtbl->ptr) o_##ptr = {}

#define STUB(...) Stub((PVOID[][2]){__VA_ARGS__, {}})
#define JUMP(obj, ptr) (o_##ptr = (typeof((obj)->lpVtbl->ptr))Jump((PBYTE)(obj)->lpVtbl->ptr, (PBYTE)h_##ptr))

#define LOAD(obj, ptr) ((typeof(&ptr))Jump(Load(L## #obj, #ptr), (PBYTE)h_##ptr))
#define INIT(obj, ptr) InitOnceExecuteOnce(&s_once, (PINIT_ONCE_FN)i_##ptr, obj, NULL)

PVOID Load(PWSTR obj, PSTR ptr)
{
    WCHAR lib[MAX_PATH] = {};

    GetSystemDirectoryW(lib, MAX_PATH);
    PathCombineW(lib, lib, obj);

    auto mod = GetModuleHandleW(lib);
    mod ? 0 : (mod = LoadLibraryW(lib));

    return (PVOID)GetProcAddress(mod, ptr);
}

VOID Stub(PVOID ptr[][2])
{
    auto mod = (PBYTE)GetModuleHandleW(NULL);
    auto hdr = (PIMAGE_NT_HEADERS)(mod + ((PIMAGE_DOS_HEADER)mod)->e_lfanew);
    auto dir = hdr->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    for (auto imp = (PIMAGE_IMPORT_DESCRIPTOR)(mod + dir.VirtualAddress); imp->Name; imp++)
        for (auto iat = (PIMAGE_THUNK_DATA)(mod + imp->FirstThunk); iat->u1.Ordinal; iat++)
            for (auto pv = ptr; (*pv)[0]; pv++)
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
#pragma pack(push, 1)
    struct
    {
        BYTE jmp;
        INT_PTR ptr;
    } jmp = {0xE9};
#pragma pack(pop)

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