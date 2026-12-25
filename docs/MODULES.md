# Splitting the engine from the game: the map

For the owner, and for AI models doing the work. Measured on the real code at 5.8.7 (a script read every file and noted
which names it uses from which other file). The aim: the **A12 Engine** is a set of parts with clear edges, Fog City
Fury is a game built on it, and a small change rebuilds quickly.

## Where it stands (6.0)

Steps 1, 2, 3, 4, 5 and 7 below are done; step 6 is not.

- **The engine stands alone.** `src/engine/a12.h` is its front door: one include, and nothing of Fog City Fury's comes
  with it. `examples/island` is a whole small game made from it. The tests `the_engine_stands_without_the_game` and
  `the_layers_only_reach_down` keep it so.
- **`game.cpp` is the main program again**: 928 lines, from 1,501. The things it held for others are in `game/state.h`,
  `actors/car.h`, `engine/weather.h` and the rest.
- **A change here builds in about a minute** (`make dev`, tools/dev.py), from two: the pictures, sounds and maps are
  compiled once and kept.
- **It is still one program file.** `src/game.cpp` pulls in every header in a fixed order, and they share global
  variables. Every platform is built that way.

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
| Platform | `platform.h` `platform_vk.h` `jobs.h` `prof.h` `simd.h` `glload.h` `paths.h` `vk_loader.h` `gfx.h` `gfx_gl.h` `gfx_vk.h` `gfx_xsdk.h` `progkey.h` |
| Base | `base.h` `detail.h` `nav_lib.h` `shaders.h` `rt.h` `rt_vk.h` `walltex.h` `facades.h` `watersim.h` `particles.h` |
| Engine | `a12.h` `world.h` `towers.h` `q2pool.h` `the_world.h` `weather.h` `waves.h` `trackfile.h` `tracks_dir.h` `trackcache.h` `driveprobe.h` `audio.h` `engine_snd.h` `gunsfx.h` `mp3music.h` `radio.h` `net.h` `modelload.h` `gltf.h` `interior.h` `q2tex.h` `q2level.h` `deepart.h` `trees.h` `bt.h` |
| Actors | `rules.h` `grid.h` `car.h` `carspec.h` `cars.h` `model.h` `driving.h` `fighter.h` `foot.h` `skin.h` `ualbody.h` `kit.h` `gore.h` `grenade.h` `nav.h` `combat.h` `physobj.h` `jetski.h` `senses.h` `ragdoll.h` |
| The game | `debris.h` `crumble.h` `warp.h` `meadow.h` `br.h` `brwardens.h` `brcars.h` `glass.h` `q2water.h` `lesson.h` `gauntlet.h` `showdown.h` `minis.h` `mech.h` `wardenfx.h` `campaign.h` `xp.h` `objectives.h` `portal.h` `marine.h` `crafted.h` `upgrades.h` `events.h` `collapse.h` `jetdrop.h` `desert.h` `ice.h` `elemental.h` `eyeball.h` `cactus.h` `dolphin.h` `q2mon.h` `netshd.h` `netroam.h` `netbr.h` `settings.h` `state.h` `camera_state.h` `feel.h` `interior_play.h` `q2walk.h` `q2tele.h` `tune.h` `console.h` `basewatch.h` `complex.h` `lan.h` `netclient.h` `serverlist.h` `ufo.h` `capture.h` `update.h` `scene.h` `hud.h` `input.h` `game.cpp` |
| Tools | `editor.h` `evedit.h` `editors.h` `tools/texturize/` |
| Data | `*_data.h` `model_*.h` `sounds_*.h` `*_bsp.h` `*_spirv.h` `vk_shaders*.h` `anim_ual.h` `font_sdf.h` |

## Where files still reach up

The engine: nowhere. Between actors and the game:

| File | What it takes from above | The cure |
|---|---|---|
| `combat.h` | includes the Wardens (`mech.h`, `wardenfx.h`) | rockets are told what they can hit, by a list |
| `nav.h` | dropped guns, ladder wishes (`showdown.h`) | it is told what's in the way, by a list |
| `settings.h` (game) | nearly everything: it also holds the touch buttons | two files: settings, touch layout |

The first is named in the layer test, which lets no other in. The second is a name used without an include, which that
test can't see: only the engine, compiled alone, is checked that closely.

## The steps

Each is a release of its own. **Move** steps change no behaviour, and the check is exact: the compiler's input
(`g++ -E -P`) is the same before and after, or for reordered code the test reports (`--sim`, `--dump`) are the same bytes.

| # | Step | What you get | Risk | Kind |
|---|---|---|---|---|
| 1 | **Quicker loading.** Done (6.0) | tracks load 3 to 4 times sooner | low | speed |
| 2 | **The data on its own.** Pictures, models, sounds and maps in `src/data/`, built once here and kept. Done (6.0) | about 25 s off every build here | low | move |
| 3 | **Empty the cupboard.** The shared things in `game.cpp` into `state.h`; `main()` stayed. Done (6.0) | one place to look; every later step needs it | low | move |
| 4 | **Folders for the layers**, and a test that fails if a file uses a layer above its own. Done (6.0) | the tangles can only shrink | low | move |
| 5 | **Cut the reaches** in the table above, a file at a time. Done for the engine (6.0) | the engine stands without the game | medium | change |
| 6 | **Engine and game compiled apart.** Not started | a change to the game doesn't rebuild the engine | medium | change |
| 7 | **A tiny second game** on the engine in `examples/` (an island, a car, no Wardens) built by the tests. Done (6.0): a buggy, an island, eight lanterns | proof that it is an engine | low | new |

Step 6 needs the shared globals declared in one place and defined in another, in about 25 engine files, on every platform.
It would take a game change from about a minute to perhaps half that.

## Not worth doing

- **Splitting every header into its own compiled file.** The shared state would have to be opened up everywhere, for a
  gain step 6 mostly gives already.
- **A plug-in system, scripting or a scene editor.** Months each, and no game here needs one yet.
- **Rewriting the 360's part.** It stays working by construction and is parked.

## Rules for whoever does it

- Android, Windows, the web and the 360 compile `src/game.cpp` as one file. That stays true through step 5; a split
  build is an extra way to build, for working on the game here, until step 6 is proven on all of them.
- `src/base/shaders.h` keeps its text exactly: the ready-made Vulkan shaders are found by it.
- The order of random numbers never changes, or worlds and online matches differ.
- One step to a branch, and never mixed with a feature.

## Jolt Physics (6.7)

`third_party/jolt` is Jolt 5.7.0, unchanged. The game never includes it: `src/engine/rigid.cpp` does, and is compiled with it into
`build/jolt/linux.a` or `win.a` (about a minute, once). `src/engine/rigid.h` is all the game sees, a dozen plain functions.
Without `FCF_JOLT` (Android, the web, `make JOLT=0`) they do nothing.

- Its world is ten times the game's size, because Jolt is made for things of 10 cm and up.
- `src/game/debris.h` builds the ground under the pieces 4 m at a time, from the triangle collider, the ground's height and what is
  solid. New things to collide with only have to be in one of those.
- It is for show. Nothing in it may move the game's own things, or races and online games would come apart. The test
  `cases_and_dirt_land_and_lie_still` holds that.
