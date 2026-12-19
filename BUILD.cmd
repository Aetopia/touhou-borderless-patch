@echo off
cd "%~dp0" & cd "src"

rd /q /s "bin" & md "bin"
rd /q /s "obj" & md "obj"

i686-w64-mingw32-windres.exe -i "version.rc" -o "obj\version.o"
i686-w64-mingw32-gcc.exe -DINITGUID -DWINVER=NTDDI_WIN10 ^

-Wl,--kill-at,--gc-sections,--exclude-all-symbols ^
-Wall -Werror -Wno-dll-attribute-on-redeclaration ^

-ld3d9 -lkernel32 -lonecore -lmingw32 ^
-s -Oz -shared -nostdlib -municode -mstackrealign ^
-e "DllMain" "dllmain.c" "obj\version.o" -o "bin\dinput8.dll"