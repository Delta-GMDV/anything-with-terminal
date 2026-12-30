#!/usr/bin/env bash
set -euo pipefail

ready() {
    command -v g++ >/dev/null && command -v python3 >/dev/null &&
    python3 -c 'import ctypes; ctypes.CDLL("libevdev.so.2")' &&
    command -v pkg-config >/dev/null &&
    pkg-config --exists hyprland pixman-1 libdrm &&
    (pkg-config --exists lua5.5 || pkg-config --exists lua-5.5 ||
     pkg-config --exists lua || pkg-config --exists lua5.4)
}

if ! ready; then
    source /etc/os-release
    case " $ID ${ID_LIKE:-} " in
        *" arch "*|*" cachyos "*|*" endeavouros "*)
            sudo pacman -S --needed gcc python pkgconf lua pixman libdrm libevdev ;;
        *" fedora "*)
            sudo dnf install gcc-c++ python3 pkgconf-pkg-config hyprland-devel lua-devel pixman-devel libdrm-devel libevdev ;;
        *" debian "*|*" ubuntu "*)
            lua=liblua5.5-dev
            if ! apt-cache show "$lua" >/dev/null 2>&1; then lua=liblua5.4-dev; fi
            sudo apt-get install g++ python3 pkg-config hyprland-dev "$lua" libpixman-1-dev libdrm-dev libevdev2 ;;
        *) echo "Install GCC, Python 3, pkg-config and development files for Hyprland, Lua, pixman and libdrm" >&2; exit 1 ;;
    esac
fi
ready || { echo "Missing build files. Check your Hyprland headers and pkg-config path" >&2; exit 1; }
running=$(hyprctl version | awk 'NR==1 { print $2 }')
headers=$(pkg-config --modversion hyprland)
if [[ ${running#v} != "$headers" ]]; then
    echo "Running Hyprland $running, found headers $headers. Match the versions before installing" >&2
    exit 1
fi
