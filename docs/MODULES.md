# Splitting the engine from the game: the map

For the owner, and for AI models doing the work. Measured on the real code at 5.8.7 (a script read every file and noted
which names it uses from which other file). The aim: the **A12 Engine** is a set of parts with clear edges, Fog City
Fury is a game built on it, and a small change rebuilds quickly.

## Where it stands

Everything is one program file: `src/game.cpp` pulls in about 100 headers in a fixed order, and they all share the same
global variables. That is simple and it ports well, but:

- **A full build takes 2 minutes** for any change, however small: 121 s, of which about 25 s is reading 69 MB of
  pictures, models, sounds and maps that are typed out as numbers.
- **`game.cpp` is a cupboard as well as the main program.** It holds shared things (the `Car` type, the `player`, the
  camera, the weather, the state of the race) in the gaps between its includes. 57 other files use 165 names from it.
- **Some engine files reach up into the game.** That is what stops the engine being used without this game.

The good news: the biggest engine file, `world.h` (islands, roads, towns, collisions), uses nothing of the game's.

## The layers

    the game       battle royale, gauntlet, campaign, Wardens, minis, menus, HUD
       |
    actors         cars, people on foot, guns, bots' paths, skins
       |
    engine         world, sound, network, Quake 2 maps, tracks on disk, models
       |
    base           maths, meshes, text, shaders, ray tracing
       |
    platform       window, input, files, threads, OpenGL / Vulkan / 360

A file may use its own layer and those below it. Never one above.

| Layer | Files |
|---|---|
| Platform | `platform.h` `platform_vk.h` `jobs.h` `prof.h` `simd.h` `glload.h` `vk_loader.h` `gfx.h` `gfx_gl.h` `gfx_vk.h` `gfx_xsdk.h` `progkey.h` |
| Base | `base.h` `shaders.h` `rt.h` `rt_vk.h` `walltex.h` `facades.h` `watersim.h` `particles.h` |
| Engine | `world.h` `weather.h` `waves.h` `trackfile.h` `trackcache.h` `driveprobe.h` `audio.h` `engine_snd.h` `gunsfx.h` `mp3music.h` `radio.h` `net.h` `netclient.h` `serverlist.h` `modelload.h` `gltf.h` `interior.h` `q2tex.h` `q2level.h` `bt.h` |
| Actors | `rules.h` `grid.h` `car.h` `carspec.h` `cars.h` `model.h` `driving.h` `fighter.h` `foot.h` `skin.h` `ualbody.h` `kit.h` `gore.h` `grenade.h` `nav.h` `combat.h` `physobj.h` `jetski.h` |
| The game | `br.h` `gauntlet.h` `showdown.h` `minis.h` `mech.h` `wardenfx.h` `campaign.h` `career.h` `champ.h` `objectives.h` `portal.h` `marine.h` `crafted.h` `upgrades.h` `events.h` `collapse.h` `jetdrop.h` `desert.h` `ice.h` `elemental.h` `eyeball.h` `cactus.h` `dolphin.h` `q2mon.h` `netshd.h` `netroam.h` `netbr.h` `settings.h` `state.h` `camera_state.h` `feel.h` `saves.h` `tracks_dir.h` `ufo.h` `capture.h` `update.h` `scene.h` `hud.h` `input.h` `game.cpp` |
| Tools | `editor.h` `evedit.h` `editors.h` `tools/texturize/` |
| Data | `*_data.h` `model_*.h` `sounds_*.h` `*_bsp.h` `*_spirv.h` `vk_shaders*.h` `anim_ual.h` `font_sdf.h` |

## Where the engine reaches up

| File | What it takes from above | The cure |
|---|---|---|
| `netclient.h` | the player's car, the weather, wrecks, votes (`combat.h`, `netroam.h`, `netshd.h`) | it hands over what arrived; the game acts on it |
| `net.h` | paint colours (one use) | the number of paints passed in |
| `q2level.h` | fighters, the portal, the camera | split: the map (engine), and the portal and walking about in it (game) |
| `nav.h` | cars, dropped guns, ladder wishes (`foot.h`, `showdown.h`) | it is told what's in the way, by a list |
| `skin.h` | poses and body shapes from `foot.h` | the pose type moves down to `fighter.h` |
| `trackcache.h` `driveprobe.h` `q2level.h` | the save folder, `readFile` from `events.h` | both belong in the platform layer |
| `settings.h` | nearly everything: it also holds the touch buttons | three files: settings, touch layout, saves |

## The steps

Each is a release of its own. **Move** steps change no behaviour, and the check is exact: the compiler's input
(`g++ -E -P`) is the same before and after, or for reordered code the test reports (`--sim`, `--dump`) are the same bytes.

| # | Step | What you get | Risk | Kind |
|---|---|---|---|---|
| 1 | **Quicker loading.** Done, waiting to be released | tracks load 3 to 4 times sooner | low | speed |
| 2 | **The data on its own.** Pictures, models, sounds and maps in `src/data/`, built once here and kept | about 25 s off every build here | low | move |
| 3 | **Empty the cupboard.** The shared things in `game.cpp` into `state.h`; `main()` into `app.h` | one place to look; every later step needs it | low | move |
| 4 | **Folders for the layers**, and a test that fails if a file uses a layer above its own | the tangles can only shrink | low | move |
| 5 | **Cut the reaches** in the table above, a file at a time | the engine stands without the game | medium | change |
| 6 | **Engine and game compiled apart** | a change to the game doesn't rebuild the engine | medium | change |
| 7 | **A tiny second game** on the engine in `examples/` (an island, a car, no Wardens) built by the tests | proof that it is an engine | low | new |

Order matters: 2, 3 and 4 are safe and make the rest easier. 5 is most of the work. 6 only pays once 5 is done.

## Not worth doing

- **Splitting every header into its own compiled file.** The shared state would have to be opened up everywhere, for a
  gain step 6 mostly gives already.
- **A plug-in system, scripting or a scene editor.** Months each, and no game here needs one yet.
- **Rewriting the 360's part.** It stays working by construction and is parked.

## Rules for whoever does it

- Android, Windows, the web and the 360 compile `src/game.cpp` as one file. That stays true through step 5; a split
  build is an extra way to build, for working on the game here, until step 6 is proven on all of them.
- `src/shaders.h` keeps its text exactly: the ready-made Vulkan shaders are found by it.
- The order of random numbers never changes, or worlds and online matches differ.
- One step to a branch, and never mixed with a feature.
