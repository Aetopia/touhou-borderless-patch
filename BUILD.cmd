@echo off
cd "%~dp0" & cd "src"

rd /q /s "bin" & md "bin"
rd /q /s "obj" & md "obj"

windres.exe -F pe-i386 -i "version.rc" -o "obj\version.o"
gcc.exe -m32 -std=c23 -DINITGUID -DWINVER=NTDDI_WIN10 ^

-Wl,--kill-at,--gc-sections,--exclude-all-symbols ^
-Wall -Werror -pedantic -Wno-dll-attribute-on-redeclaration ^

-s -Oz -nostdlib -mdll -municode -mstackrealign -e "DllMain" ^
"library.c" "obj\version.o" -lonecore -lmingw32 -o "bin\dinput8.dll"