@echo off
cd "%~dp0" & cd "src"

rd /q /s "bin" & md "bin"
rd /q /s "obj" & md "obj"

i686-w64-mingw32-windres.exe -i "ver.rc" -o "obj\ver.o"
i686-w64-mingw32-gcc.exe -DINITGUID -DWINVER=NTDDI_WIN10 ^

-Wl,--kill-at,--gc-sections,--exclude-all-symbols ^
-Wall -Werror -Wno-dll-attribute-on-redeclaration ^

-s -Oz -nostdlib -e "DllMain" ^
-mdll -municode -mstackrealign ^

-ld3d9 -lonecore "obj\ver.o" ^
"dll.c" -o "bin\dinput8.dll"