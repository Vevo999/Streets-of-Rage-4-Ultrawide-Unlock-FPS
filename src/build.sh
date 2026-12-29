#!/bin/sh
# Needs mingw-w64 (Debian/Ubuntu: apt install mingw-w64)
cd "$(dirname "$0")" || exit 1
x86_64-w64-mingw32-gcc -O2 -Wall -Wno-misleading-indentation -shared -s -static \
  -o FNA3D.dll uw.c crash.c hooks.c fps.c fill.c proxy.def -lm
