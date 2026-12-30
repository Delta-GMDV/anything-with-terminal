# Anything With Terminal (AWT) v1

## Desktop support

| DE / WM | Status |
| --- | --- |
| Hyprland on Wayland, Lua configuration | Tested on CachyOS with Hyprland 0.57.2 |
| Hyprland with Infinite Space | Tested with zoom, background windows and multiple workspaces |
| GNOME, KDE Plasma, Xfce, Cinnamon | Unsupported |
| Sway, Niri, i3, bspwm and other compositors or X11 window managers | Unsupported |

AWT uses Hyprland's native plugin API and Lua bindings. Run it inside a Hyprland session. Other Hyprland versions may need code changes. Infinite Space is optional.

## Installation

Download the source from GitHub and open a terminal in the project directory. Choose the commands for your distribution. Only CachyOS has been tested. Check that your distribution provides matching Hyprland headers and a Lua-enabled build before installing.

### CachyOS, Arch Linux and EndeavourOS

```sh
sudo pacman -S --needed base-devel python hyprland lua pixman libdrm
```

### Fedora

```sh
sudo dnf install gcc-c++ python3 pkgconf-pkg-config hyprland hyprland-devel lua-devel pixman-devel libdrm-devel
```

[Fedora's hyprland-devel](https://packages.fedoraproject.org/pkgs/hyprland/hyprland-devel/) supplies build dependencies. If the headers or hyprland.pc are missing, install them from the matching Hyprland build before continuing.

### Debian and Ubuntu

Check your release for [hyprland-dev](https://packages.debian.org/sid/hyprland-dev) first. If there is no compatible candidate, skip the install command. Avoid mixing repositories from different releases.

```sh
apt-cache policy hyprland hyprland-dev liblua5.5-dev
sudo apt install build-essential python3 pkg-config hyprland hyprland-dev liblua5.5-dev libpixman-1-dev libdrm-dev
```

### Build and load

Save your work first. Native plugins run inside Hyprland and a crash can end the desktop session. If you upgraded Hyprland, log back in before building. Compare the running version with the header version.

```sh
hyprctl version
pkg-config --modversion hyprland
./install.sh
awt --help
```

Run the installer as your regular user. It builds the plugin and loads it into the current session. Add `~/.local/bin` to PATH if needed. In Fish run `fish_add_path ~/.local/bin`. In Bash or Zsh add `export PATH="$HOME/.local/bin:$PATH"` to your shell configuration.

After a new login load the plugin again with `hyprctl plugin load "$HOME/.local/lib/awt/awt-click.so"`. Rebuild after Hyprland updates. Recordings stay in `$XDG_DATA_HOME/awt/commands.db` or `~/.local/share/awt/commands.db` by default.

## Usage

Use a key to start or stop recording to include keyboard input, shortcuts, wheel scrolling and mouse clicks. For example, run `awt+ w w command`, press W, perform the actions, then press W again. Run `awt command` to replay them. Use `awt+ w w t command` to preserve timing. In `awt+ q 3 command`, Q starts recording and the third click ends it. Numeric-only recordings still capture clicks only.

**Do not enter passwords or other sensitive information during recording.** Key codes are stored locally without encryption. Use the same keyboard layout when playing back. Choose a control key you won't need to type, such as F8. Keyboard shortcuts target applications. Desktop shortcuts and input method composition may behave differently during playback.

| Command | Result |
| --- | --- |
| `awt+ discord mute` | Record one click |
| `awt+ 2 3 demo` | Skip two clicks and record the next three |
| `awt+ q 3 demo` | Wait for Q and record three clicks |
| `awt+ 1 e demo` | Skip one click and record until E |
| `awt+ q e T demo` | Start on Q, stop on E and preserve timing |
| `awt+ F8 F8 demo T` | Use F8 to start and stop a timed recording |
| `awt demo` | Play the sequence |
| `awt` | List saved commands |
| `awt- demo` | Delete a command |

Choose a unique name per recording. Use `awt+ -- a name` to keep a literal first word that looks like an option. Start keys include letters, F1–F24, Space, Tab, Escape and Return. Use unmodified keys. For skip counts above 99 use `awt+ --skip 120 3 demo`. Stop keys are active while the recorder runs. Ctrl+C cancels without saving.

Both `t` and `T` preserve press durations and gaps between clicks. Playback starts with the first press and ends with the final release. There is no delay for the control keys. Short intervals are limited by system scheduling and IPC. Without T the clicks run as fast as the application and compositor allow.

Record one button at a time. Use left, middle or right clicks inside open windows. Dragging, overlapping presses and popup surfaces are not supported. Clicks during recording reach the application. Playback uses the nearest window edges and can target another workspace. If an app rearranges its controls, record again. A missing window can stop playback after preceding steps have already run.
