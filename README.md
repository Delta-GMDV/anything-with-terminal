# Anything With Terminal

Give a click a name and run it from any terminal. For example, you can mute Discord while you work on another desktop without moving your mouse.

## Install

With Git installed, run this in a Hyprland terminal.

```sh
git clone https://github.com/Delta-GMDV/anything-with-terminal.git && ./anything-with-terminal/install.sh
```

The installer checks for missing packages, builds the plugin and loads it into Hyprland. Only the package manager needs sudo. If needed, the installer adds `~/.local/bin` to your Fish, Bash or Zsh path. Save your work first because a plugin crash can end the session.

## Try it

Run `awt+ discord mute`, then click the microphone in Discord. That first click counts, so the microphone has already changed state. Run `awt discord mute` to toggle it again.

To record a sequence, run `awt+ w w t command`. Press W, perform the actions, then press W again. Run `awt command` to play them back. Leave out `t` to skip the pauses. Use Linux key names such as F8, leftctrl, key_1 or mouse4. When either control is a key, each key press, mouse press and scroll event counts once. Releases do not count.

| Command | What it does |
| --- | --- |
| `awt+ 3 command` | Record the next three clicks |
| `awt+ 2 3 command` | Skip two clicks and record the next three |
| `awt+ q e command` | Start on Q and stop on E |
| `awt+ q 3 command` | Start on Q and stop after three actions |
| `awt` | List saved names |
| `awt- command` | Delete a recording |
| `awt --help` | Show more examples |

## Compatibility

| Environment | Support |
| --- | --- |
| Hyprland 0.57.2 on CachyOS with and without [Infinite Space](https://github.com/Delta-GMDV/infinite-space) | Tested, work perfectly |
| Arch Linux, EndeavourOS, Fedora, Debian and Ubuntu | Dependency setup included, untested on these distributions |
| GNOME, KDE Plasma, Xfce, Cinnamon, Sway, Niri and X11 window managers | Unsupported/Not tested yet |

###Tested on CachyOS, hyprland 0.57.2. If you have any issues with other distros or environments - let me know!