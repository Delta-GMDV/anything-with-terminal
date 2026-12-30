#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if (( EUID == 0 )); then echo 'Run as your desktop user, without sudo' >&2; exit 1; fi
hyprctl version >/dev/null || { echo 'Open a terminal inside Hyprland' >&2; exit 1; }
bin="$HOME/.local/bin"
lib="$HOME/.local/lib/awt"
mkdir -p "$bin" "$lib"
suffixes=('' - + +{0..99} +{a..z} +{A..Z} +F{1..24} +f{1..24} +Space +Return +Escape +Tab)
for suffix in "${suffixes[@]}"; do
    file="$bin/awt$suffix"
    if [[ -e "$file" || -L "$file" ]]; then
        if [[ -n "$suffix" && "$(readlink "$file" || true)" == awt ]]; then continue; fi
        if [[ -z "$suffix" ]] && { cmp -s awt "$file" || [[ "$(sha256sum "$file" | cut -d' ' -f1)"  =~ ^(d6c77f0c67f3d517164e9810745c24068f9d6e303f2ed82b6bfd7b431d84989e|c2e4918beab59b90344318b6e5c10441be35880ab74876809aa837066364d6f4|15ea084e5bb98be36be900b97f6ed543e51d8b5a3de70bb811bbd20ead4c35ac|11a71e5940501fa6e31606d965292bb6d1be0682a4d6fad8973f65cf953f91c3|31504b3661e6c10d3cb1ca1294c0973cfd107e98f34b7a28d71dfca5b59f0d5e|be0c4f0c133f90e1531b81644387333a495430404ec6c2e6987ddb6b28a6f0f9)$ ]]; }; then continue; fi
        echo "Will not overwrite $file" >&2
        exit 1
    fi
done
if [[ ${1:-} != --built ]]; then
    bash deps.sh
    bash build.sh
fi
plugin="$lib/awt-click.so"
if ! cmp -s "$plugin" awt-click.so || ! hyprctl plugin list | grep -q 'Plugin awt-click '; then
    install -m755 awt-click.so "$plugin.next"
    if [[ -f "$plugin" ]]; then cp "$plugin" "$plugin.previous"; fi
    if hyprctl plugin list | grep -q 'Plugin awt-click '; then
        hyprctl plugin unload "$plugin"
    fi
    mv "$plugin.next" "$plugin"
    if ! hyprctl plugin load "$plugin"; then
        if [[ -f "$plugin.previous" ]]; then
            mv "$plugin.previous" "$plugin"
            hyprctl plugin load "$plugin"
        fi
        exit 1
    fi
fi
hyprctl plugin list | grep -A2 'Plugin awt-click ' | grep -Eq 'Version: 1[[:space:]]*$'
install -m755 awt "$bin/awt"
for suffix in "${suffixes[@]:1}"; do
    if [[ ! -L "$bin/awt$suffix" ]]; then ln -s awt "$bin/awt$suffix"; fi
done
echo "Installed Anything With Terminal 1 in $bin"

if [[ ":$PATH:" != *":$bin:"* ]]; then
    case "${SHELL##*/}" in
        fish) fish -c 'fish_add_path ~/.local/bin' ;;
        bash|zsh)
            rc="$HOME/.${SHELL##*/}rc"
            line='export PATH="$HOME/.local/bin:$PATH"'
            grep -Fqx "$line" "$rc" 2>/dev/null || printf '\n%s\n' "$line" >> "$rc" ;;
        *) echo "Add $bin to PATH" ;;
    esac
    echo "Open a new terminal to use awt"
fi
