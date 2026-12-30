#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
lua_pc=
for pkg in lua5.5 lua-5.5 lua lua5.4; do
    if pkg-config --exists "$pkg"; then lua_pc=$pkg; break; fi
done
if [[ -z "$lua_pc" ]]; then echo "Missing Lua development files" >&2; exit 1; fi
flags=$(pkg-config --cflags hyprland pixman-1 libdrm "$lua_pc")
g++ -std=c++23 -O1 -fPIC -fno-gnu-unique -shared $flags click.cpp -o awt-click.so
