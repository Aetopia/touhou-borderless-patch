#pragma once

#include <memoryapi.h>
#include <libloaderapi.h>
#include <processthreadsapi.h>

#define IAT(fn) Module(#fn, (typeof(&fn))$##fn)
#define COM(type, fn) typeof(((type)0)->lpVtbl->fn) g_##fn = {}
#define JMP(obj, fn) ((VOID)(g_##fn = Process((obj)->lpVtbl->fn, $##fn)))

PVOID Process(PVOID src, PVOID dst)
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

VOID Module(PSTR src, PVOID dst)
{
    PVOID base = GetModuleHandleW(NULL);
    PIMAGE_NT_HEADERS headers = base + ((PIMAGE_DOS_HEADER)base)->e_lfanew;
    IMAGE_DATA_DIRECTORY directory = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    for (PIMAGE_IMPORT_DESCRIPTOR import = base + directory.VirtualAddress; import->Name; import++)
    {
        PIMAGE_THUNK_DATA address = base + import->FirstThunk;
        PIMAGE_THUNK_DATA lookup = base + import->OriginalFirstThunk;

        for (; lookup->u1.AddressOfData; lookup++, address++)
        {
            PIMAGE_IMPORT_BY_NAME function = base + lookup->u1.AddressOfData;
            if (IMAGE_SNAP_BY_ORDINAL(lookup->u1.Ordinal) || strcmp(src, function->Name))
                continue;

            DWORD flags = {};
            VirtualProtect(&address->u1.Function, sizeof dst, PAGE_EXECUTE_READWRITE, &flags);

            address->u1.Function = (typeof(address->u1.Function))dst;
            VirtualProtect(&address->u1.Function, sizeof dst, flags, &(DWORD){});

            FlushInstructionCache(GetCurrentProcess(), NULL, 0);
            break;
        }
    }
}