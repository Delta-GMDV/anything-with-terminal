# Anything With Terminal · v1

Give a click a name and run it from any terminal. For example, you can mute Discord while you work on another desktop without moving your mouse.

## Install

Open a terminal in Hyprland. While this repo is private, you need Git and the [GitHub CLI](https://cli.github.com/) signed in to an account with access.

```sh
gh repo clone Delta-GMDV/anything-with-terminal && ./anything-with-terminal/install.sh
```

The installer checks for missing packages, builds the plugin and loads it into Hyprland. Only the package manager needs sudo. If needed, the installer adds `~/.local/bin` to your Fish, Bash or Zsh path. Save your work first because a plugin crash can end the session.

## Try it

Run `awt+ discord mute`, then click the microphone in Discord. That first click counts, so the microphone has already changed state. Run `awt discord mute` to toggle it again.

To record a sequence, run `awt+ w w t command`. Press W, perform the actions, then press W again. Run `awt command` to play them back. Leave out `t` to skip the pauses. You can use F8 instead of W if you need to type the letter W.

| Command | What it does |
| --- | --- |
| `awt+ 3 command` | Record the next three clicks |
| `awt+ 2 3 command` | Skip two clicks and record the next three |
| `awt+ q e command` | Start on Q and stop on E |
| `awt+ q 3 command` | Start on Q and stop after the third click |
| `awt` | List saved names |
| `awt- command` | Delete a recording |
| `awt --help` | Show more examples |

Press Ctrl+C to cancel. Numbers alone record clicks. A start or stop key also enables keyboard input, shortcuts and scrolling. **Avoid typing passwords while recording.** AWT stores key codes unencrypted in `~/.local/share/awt/commands.db` unless you set `XDG_DATA_HOME`.

## Compatibility

| Environment | Support |
| --- | --- |
| Hyprland 0.57.2 with Lua on CachyOS | Tested with and without [Infinite Space](https://github.com/Delta-GMDV/infinite-space) |
| Arch Linux, EndeavourOS, Fedora, Debian and Ubuntu | Dependency setup included, untested on these distributions |
| GNOME, KDE Plasma, Xfce, Cinnamon, Sway, Niri and X11 window managers | Unsupported |

You need Hyprland headers that match the running compositor. Some distributions don’t ship them. After a Hyprland upgrade, log back in and run `./install.sh` from the project folder to rebuild. On a normal login, AWT loads the plugin the first time you record or replay a command.

Keep the target app open. AWT measures clicks from the nearest window edges. If a button moves when the app changes its layout, record the command again. Use the same keyboard layout for recording and playback.
