#!/bin/sh
# Needs mingw-w64 (Debian/Ubuntu: apt install mingw-w64)
cd "$(dirname "$0")" || exit 1
x86_64-w64-mingw32-windres hudsize.rc -O coff -o hudsize.o && x86_64-w64-mingw32-gcc -O2 -Wall -Wno-misleading-indentation -s -static -mwindows \
  -o HUD-Size.exe hudsize.c hudsize.o -lcomctl32 -lgdi32
rm -f hudsize.o
