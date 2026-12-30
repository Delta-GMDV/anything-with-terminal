#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
bin="$HOME/.local/bin"
lib="$HOME/.local/lib/awt"
mkdir -p "$bin" "$lib"
suffixes=('' - + +{0..99} +{a..z} +{A..Z} +F{1..24} +f{1..24} +Space +Return +Escape +Tab)
for suffix in "${suffixes[@]}"; do
    file="$bin/awt$suffix"
    if [[ -e "$file" || -L "$file" ]]; then
        if [[ -n "$suffix" && "$(readlink "$file" || true)" == awt ]]; then continue; fi
        if [[ -z "$suffix" ]] && { cmp -s awt "$file" || [[ "$(sha256sum "$file" | cut -d' ' -f1)"  =~ ^(31504b3661e6c10d3cb1ca1294c0973cfd107e98f34b7a28d71dfca5b59f0d5e|be0c4f0c133f90e1531b81644387333a495430404ec6c2e6987ddb6b28a6f0f9)$ ]]; }; then continue; fi
        echo "Will not overwrite $file" >&2
        exit 1
    fi
done
if [[ ${1:-} != --built ]]; then bash build.sh; fi
plugin="$lib/awt-click.so"
install -m755 awt-click.so "$plugin.next"
if ! cmp -s "$plugin" "$plugin.next" || ! hyprctl plugin list | grep -q 'Plugin awt-click '; then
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
