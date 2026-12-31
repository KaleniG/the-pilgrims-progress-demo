<p align="center"><img src="icon.png" width="128" alt=""></p>

<h1 align="center">The Pilgrim's Progress: The Video Game Demo</h1>

This is the demo of *The Pilgrim's Progress: The Video Game* (2011) by Scott Cawthon, an action
role-playing game after the book by John Bunyan. This runs the Windows version on Linux with Wine.

- [What you need](#what-you-need)
- [NixOS](#nixos) · [Debian, Ubuntu, Mint](#debian-ubuntu-mint) · [Fedora](#fedora) ·
  [Arch](#arch) · [Other Linux](#other-linux) · [Windows](#windows) · [macOS](#macos)
- [Playing](#playing)
- [How it works](#how-it-works)
- [If something doesn't work](#if-something-doesnt-work)
- [Licenses](#licenses)

## What you need

The game itself, `The Pilgrim's Progress The Video Game DEMO.7z`. It is not in the git repository;
the zip version of this project has it, unpacked, in the folder `Game`.

| File | SHA-256 |
| --- | --- |
| `The Pilgrim's Progress The Video Game DEMO.exe` | `7a3207851e961ce3cc1e9faa3698379c91be64d8a33a4aa54489bef5b66812a3` |

Also about 0.6 GB of disk space.

## NixOS

To just try it, without installing anything on your system (needs flakes turned on):

```sh
nix run github:KaleniG/the-pilgrims-progress-demo -- install ~/Downloads/"The Pilgrim's Progress The Video Game DEMO.7z"
nix run github:KaleniG/the-pilgrims-progress-demo
```

To install it, add the flake and turn it on:

```nix
# flake.nix
inputs.the-pilgrims-progress-demo = {
  url = "github:KaleniG/the-pilgrims-progress-demo";
  inputs.nixpkgs.follows = "nixpkgs";
};
```

```nix
# NixOS configuration
imports = [ inputs.the-pilgrims-progress-demo.nixosModules.default ];
programs.the-pilgrims-progress-demo.enable = true;
hardware.graphics.enable32Bit = true;  # the game is a 32-bit program
```

or, with Home Manager:

```nix
imports = [ inputs.the-pilgrims-progress-demo.homeManagerModules.default ];
programs.the-pilgrims-progress-demo.enable = true;
```

Rebuild, then install the game itself once:

```sh
the-pilgrims-progress-demo install ~/Downloads/"The Pilgrim's Progress The Video Game DEMO.7z"
```

After that, *The Pilgrim's Progress: The Video Game Demo* is in your app menu.

From the zip, without GitHub: `url = "path:/where/you/unpacked/it";`, or `nix run path:. -- install`
and then `nix run path:.` in the unpacked folder.

Options, with their defaults:

```nix
programs.the-pilgrims-progress-demo = {
  gameFolder = null;  # where the game goes; e.g. "$HOME/Games/ThePilgrimsProgressDemo"
                      # null: ~/.local/share/the-pilgrims-progress-demo
  package = …;        # the launcher itself
};
```

There is also `overlays.default`, which adds `pkgs.the-pilgrims-progress-demo`.

## Debian, Ubuntu, Mint

```sh
sudo dpkg --add-architecture i386 && sudo apt update
sudo apt install wine wine32:i386 7zip xdotool gcc libx11-dev xwayland libxrandr-dev
```

Then, in the folder with this README:

```sh
./the-pilgrims-progress-demo install    # with the file or a folder behind it, if it is somewhere else
./the-pilgrims-progress-demo menu       # adds it to your app menu
./the-pilgrims-progress-demo            # starts it
```

## Fedora

```sh
sudo dnf install wine 7zip xdotool gcc libX11-devel xorg-x11-server-Xwayland libXrandr-devel
```

Then the same three commands as for [Debian](#debian-ubuntu-mint).

## Arch

```sh
sudo pacman -S wine 7zip xdotool gcc libx11 xorg-xwayland libxrandr
```

Then the same three commands as for [Debian](#debian-ubuntu-mint).

## Other Linux

Install Wine 10 or newer with support for 32-bit programs, and `7z` (or `bsdtar`) for the archive,
`xdotool`, `gcc` with the headers of X11, `Xwayland`. Then use the same three commands as for
[Debian](#debian-ubuntu-mint).

## Windows

The script isn't for it. Unpack the file and start `The Pilgrim's Progress The Video Game DEMO.exe`.
Not tested here.

## macOS

[CrossOver](https://www.codeweavers.com/crossover) may run it, with the same steps as on Windows.
Not tested here.

## Playing

Arrow keys and Enter in the menu; the game explains the rest. Escape or Alt + F4 leaves the game.

All commands:

```
the-pilgrims-progress-demo                  start the game
the-pilgrims-progress-demo install [FILE]   set everything up
the-pilgrims-progress-demo menu             add the game to the app menu (not needed on NixOS)
the-pilgrims-progress-demo status           show what is installed where
```

Everything, also your progress, is in `~/.local/share/the-pilgrims-progress-demo`; to keep it
somewhere else, set `THEPILGRIMSPROGRESSDEMO_DIR` to that folder, or `gameFolder` on
[NixOS](#nixos). To remove everything, delete that folder and, if you used `menu`, also
`~/.local/share/applications/the-pilgrims-progress-demo.desktop` and
`~/.local/share/icons/hicolor/256x256/apps/the-pilgrims-progress-demo.png`.

## How it works

The game gets a Wine folder of its own. It is not changed in any way.

**Full screen.** The game switches the screen to a small resolution. With Wine's setting
`EmulateModeset`, Wine enlarges the picture instead, and the real screen stays as it is.

**While it starts,** the game shows a small window and white areas before its picture. `cover.c`, a
small program, keeps the screen black until the picture is there.

**A screen of its own.** Wine draws the enlarged picture of this game at the left edge of the
screen, but the mouse acts as if it was in the middle. So the script starts the game in an X server
of its own (`Xwayland`, in full screen), where it can move the window to the middle. This needs a
desktop with Wayland; elsewhere, the game starts without it.

Tested in December 2026 with Wine 11.21 on NixOS with GNOME. The other systems are not tested.

## If something doesn't work

- **"the game is already open", but it isn't:** something of Wine is still running;
  `WINEPREFIX=~/.local/share/the-pilgrims-progress-demo/wine wineserver -k` ends it.
- **To see what Wine says:** start it from a terminal with `WINEDEBUG=` in front; the messages are then
  in `wine.log` in the game's folder.

## Licenses

- The script, the Nix files and this text: [MIT](LICENSE).
- The game and its pictures, including the one in `icon.png`: © Scott Cawthon. This project has nothing to do
  with them. Please don't upload the game here or ask for it in the issues.

`./make-zip "The Pilgrim's Progress The Video Game DEMO.7z"` packs this project together with the game into a zip in `dist/`, or in the
folder you name behind it, for your own computers (needs `zip` and `7z`).
