# Fog City Fury

An arcade street racer with big air, exploding wrecks, shortcuts, hidden keys, a Warden that drops buildings on
you, and weather that turns mid-race. Online lobbies for up to ten, a track and event editor, your own music or an
internet radio station in the races. Original code, names, tracks and cars. The islands are made as they load.

Runs on **Linux, Windows, Android** and **in the browser** (online only). C++17 and SDL2, OpenGL 3.3
(WebGL 2 in the browser), on the in-house A12 Engine.

- **Just want to play?** The **[Player's Guide](docs/PLAYING.md)**: downloads, controls, modes, online play, the
  editors, troubleshooting. How it all works: **[docs/GAME.md](docs/GAME.md)**.
- **Make tracks and events:** **[fcfedit](docs/FCFEDIT.md)** (the whole editor: tracks, events, test drives).
- **Every release's notes:** **[docs/RELEASES.md](docs/RELEASES.md)**.

## The A12 Engine

Fog City Fury runs on the **A12 Engine**, which is in this repository too: generated island worlds with roads,
towns and weather, a track editor, vehicle and on-foot physics, sound and music, online play, and
a headless test harness. No dependencies beyond SDL2 and OpenGL, and it runs on Linux, Windows and Android.
To make a different game from it, start with `examples/island` and `docs/ENGINE.md`.

## Build and run

    # Debian / Ubuntu / Mint
    sudo apt install g++ make pkg-config libsdl2-dev libgl1-mesa-dev
    # Fedora
    sudo dnf install gcc-c++ make pkgconf-pkg-config SDL2-devel mesa-libGL-devel
    # Arch
    sudo pacman -S gcc make pkgconf sdl2 mesa

    make
    ./fogcityfury              # add --fullscreen, or --size 1920 1080

Or download it from the **[newest release](https://github.com/davkdavk/fogcityfury/releases/latest)**. Each is one file, with nothing to install:

- **Windows:** `FogCityFury-Windows.exe` (64-bit, OpenGL 3.3), or `FogCityFury-Vulkan-Windows.exe`.
- **Linux:** `FogCityFury-Linux` (64-bit, glibc 2.31 or newer), or `FogCityFury-Vulkan-Linux`. Make it executable first:
  `chmod +x FogCityFury-Linux`.
- **Android:** `FogCityFury.apk` (Android 5.0 or later).
- **The editors:** `FCFEdit` (tracks and events), `fcf_texpaint` (gauntlet maps).
- **A server:** `FogCityFury-Server-Linux`, `-ARM64` (Raspberry Pi and the like) or `-Windows.exe`. It listens on UDP port
  27015 and needs no graphics.

Progress is saved in `~/.fogcityfury.sav`, or `%APPDATA%\fogcityfury.sav` on Windows.

### Build from source

    sudo apt install g++ make pkg-config libsdl2-dev libgl1-mesa-dev   # Debian / Ubuntu / Mint
    make                                                               # builds fogcityfury + fogcityfury-server
    ./fogcityfury                                                      # add --fullscreen, or --size 1920 1080

Fedora: `sudo dnf install gcc-c++ make pkgconf-pkg-config SDL2-devel mesa-libGL-devel`.
Arch: `sudo pacman -S gcc make pkgconf sdl2 mesa`.

### Windows

Cross-compiled from Linux with MinGW-w64 (see `AGENTS.md`). Windows and Linux players can race each
other on a server running on either platform.

## Android

The APK is on every release. To build it yourself, see `docs/ANDROID.md`. It uses Vulkan where the phone can, and OpenGL ES 3.0
where it can't.

Touchscreens on Windows and Linux get the same on-screen buttons the moment the screen is touched
(or start with `--touch` to try them with the mouse).

## Controls

| Action            | Keyboard            | Gamepad            |
|-------------------|---------------------|--------------------|
| Steer             | Left / Right, A / D | Left stick         |
| Accelerate        | Up, W               | Right trigger or A |
| Brake / reverse   | Down, S             | Left trigger or B  |
| Nitro boost       | Shift               | Right shoulder     |
| Fire a rocket     | F (or E)            | Left shoulder      |
| Handbrake (drift) | Space               | X                  |
| Back on track     | R (or Backspace)    | Back               |
| Change camera     | C                   | Y                  |
| Music on / off    | M                   |                    |
| Online race       | O (title screen)    |                    |
| Pause             | Esc                 | Start              |
| Fullscreen        | F11                 |                    |
| Options           | F1 (title or pause) | X (in the menus)   |

The keyboard keys above are the defaults; every driving key can be changed
in the options.

> **Game or engine?** [CHANGELOG.md](CHANGELOG.md) sorts every version into what you play and what it is built on.

## What's new in 7.0

- **Battle royale bots have a battle plan.** They arm up first (a proper gun, rounds, armour or a medkit) and stay out of fights they don't
  need. Then each picks a plan by what it carries, and keeps to it:
  - **Snipe:** pick a mark, find a roof or a corner with a clear line to them, settle, shoot, move, shoot again.
  - **Hunt:** go after someone, and come at them from the side.
  - **Ambush:** lie up by a crate nobody has opened, and wait.
  - **Bring it down:** you hid in a building and they have rockets.
  - **Take position:** into the next circle early, to a good spot in it.
- **You are a mark like anyone else.** A shot without a suppressor gives you away, as it does them. No more than two are ever after the same person.
- **A scope trained on you glints** before it fires, so look for the flash.
- **Watching after you're out?** It says what they are up to: SNIPING BAZZA.
- **They press home an advantage:** hurt, or caught reloading, and they come in on you. They run from a building that is about to fall.
- **Suppressors sit on the barrel** on every gun. The sniper rifle's had come right off it, and the rifle itself was held pointing upwards.
- **Bots' cars ride on their suspension.** They tilt with the hill, squat, dive, lean into bends and steer their front wheels, where they
  slid about dead level. Parked cars sit on the slope they were left on.
- **Fixed:** a bot up a tower that fancied a car walked into the wall until the fog got it.
- **Online:** 7.0 plays with 6.5 to 6.9.9.

## For developers and AI models

Start with `AGENTS.md` (the rules and the map), then `docs/` (architecture, handling, network, testing, the
engine). The tests:

    python3 tests/run_tests.py            # everything, about 20 minutes, no display or sound card needed
    python3 tests/run_tests.py radio mp3  # just the tests whose names contain these

`./fogcityfury --sim ...` runs the simulation with no window and prints a JSON report. To apply a set of patches,
build and test in one go: `bash tools/apply-patches.sh <folder with the patches>`.

## Licence and credits

Fog City Fury is free software under the **GNU General Public License, version 3 or later** ([LICENSE](LICENSE)).
You may copy, change and share it, as long as what you share stays under the same licence with its source.

- "Dolphin" by **Tarnyloo** (Blend Swap #83681), CC-BY 3.0: the dolphins. See [models/dolphin/README.md](models/dolphin/README.md).
- **Rajdhani** Bold by Indian Type Foundry, SIL Open Font License 1.1: the game's text. See [assets/fonts](assets/fonts).
- SDL 2 (zlib) carries the PC and Android builds. Recast & Detour (zlib) finds the way on foot; minimp3 (CC0) plays your mp3s; the showdown bots' fighting is adapted from Quake III Arena's bots (Id Software, GPL).
- Everything the game is built on, and the rules for bringing in other projects' code, are in [CREDITS.md](CREDITS.md).
