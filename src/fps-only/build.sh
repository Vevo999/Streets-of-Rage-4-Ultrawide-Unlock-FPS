#!/bin/sh
cd "$(dirname "$0")" || exit 1
# FPS-only DLL (16:9). Needs mingw-w64.
B="x86_64-w64-mingw32-gcc -O2 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-unused-variable -Wno-type-limits -shared -s -static -DFPS_ONLY"
$B -o FNA3D.dll uw.c crash.c hooks.c fps.c swap.c fps.def -lm
true
