# Credits

Fog City Fury is made by Dave (davkdavk) with contributors. The game, its server, its editor and its tools are free
software under the GNU General Public License, version 3 or (at your option) any later version: see [LICENSE](LICENSE).

## What the game is built on

| What | Used for | Licence |
| --- | --- | --- |
| [SDL 2](https://www.libsdl.org) | windows, input and sound on PC and Android | zlib |
| [xsdk](https://github.com/xenosworks/xsdk) by Mena / xenosworks and contributors | the Xbox 360 build (no Microsoft tooling, no leaked SDK material) | MIT |
| "Dolphin" by Tarnyloo (Blend Swap #83681) | the dolphins: see [models/dolphin/README.md](models/dolphin/README.md) | CC-BY 3.0 |
| [Universal Animation Library](https://quaternius.com/packs/universalanimationlibrary.html) (Pro) by Quaternius | the people on foot: the mannequin and its animation clips (3.9.0; the Pro pack's eight-way clips 3.9.3), baked by [tools/bake_anims.py](tools/bake_anims.py) into src/data/anim_ual.h | CC0 1.0 |
| [Rajdhani](https://fonts.google.com/specimen/Rajdhani) Bold, (c) 2014 Indian Type Foundry | every word on screen (3.6.10.61): [assets/fonts](assets/fonts), baked by tools/bake_font.py into src/data/font_sdf.h | SIL Open Font License 1.1 ([assets/fonts/Rajdhani-OFL.txt](assets/fonts/Rajdhani-OFL.txt)) |
| [Barlow](https://github.com/jpt/barlow), (c) 2017 The Barlow Project Authors | the website's text: [site/fonts](site/fonts) | SIL Open Font License 1.1 ([site/fonts/OFL.txt](site/fonts/OFL.txt)) |
| "Grind" by headshot | the gauntlet map built into the game (5.7.2): [gauntlet/grind.bsp](gauntlet/grind.bsp), baked by [tools/embed_map.py](tools/embed_map.py) into src/data/grind_bsp.h. The layout is the map maker's own; the Quake 2 textures it names are not shipped, the game draws its own in their place | GPL-3.0, with the game |
| "amap3" | a gauntlet map built into the game (5.8.4): [gauntlet/amap3.bsp](gauntlet/amap3.bsp), baked by [tools/embed_map.py](tools/embed_map.py) into src/data/amap3_bsp.h. The user's own map, made with MAPGEN; the textures it names are drawn by the game's own stand-ins | GPL-3.0 (with the game) |
| "spirit2dm1" (awaiting resurrection), (c) 2002 Tim "spirit" Schaefer | a map built into the game (6.5): [gauntlet/spirit2dm1.bsp](gauntlet/spirit2dm1.bsp), its source [spirit2dm1.map](gauntlet/spirit2dm1.map) and its [readme](gauntlet/spirit2dm1.txt), baked by [tools/embed_map.py](tools/embed_map.py) into src/data/spirit2dm1_bsp.h. Its textures are not shipped; the game draws its own in their place | GPL-2.0 or later ([gauntlet/spirit2dm1.license](gauntlet/spirit2dm1.license)) |
| Gauntlet map textures (5.8.5) | drawn in code by [src/engine/q2tex.h](src/engine/q2tex.h), and [tools/texturize](tools/texturize/fcf_texturize.cpp) to give a map them: our own, nothing of id's | GPL-3.0 (with the game) |
| The Free Firearm Sound Library, by Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney | the guns' shots (5.8.3): [sounds/README.md](sounds/README.md), src/data/sounds_fx.h | CC0 |
| 150 Combat Sound Effects (untamedpixels, gathering Kenney, CoMiGo, Kronbits and lentikula) | explosions, punches, glass, a squelch, sparks, the goggles' charge, a medkit's heal (5.8.3): [sounds/README.md](sounds/README.md), src/data/sounds_fx.h | CC0 |
| Kenney (kenney.nl): Impact Sounds, RPG Audio, Interface Sounds, Sci-fi Sounds; and more of the 150 Combat Sound Effects | footsteps, hits, cartridge cases, falls, doors, lifts, crashes, thrusters, the menus (6.9.2): [sounds/README.md](sounds/README.md), src/data/sounds_world.h | CC0 |
| [eSpeak NG](https://github.com/espeak-ng/espeak-ng) | the mini Wardens' radio voices (6.7): spoken with it by [tools/sounds/fcf_wardenvoice.py](tools/sounds/fcf_wardenvoice.py), then roughened, into src/data/sounds_voice.h. The program is not shipped | GPL-3.0 or later |
| "Eyeball Monster" by Nate_003 | the Eye: see [models/eyeball/README.md](models/eyeball/README.md) | as said there |
| Free CC0 Guns & Explosives Pack by 3dmodelscc0 | the guns: see [models/guns/README.md](models/guns/README.md) | CC0 |

Everything else (the cars, the racer, the Wardens, the towns, the sound and the music) is made by the game's own code.

## Code and ideas from other projects

Code brought in, with its authors, where it came from, its licence and what was changed:

| Project | Authors | Where it is | Licence | What was changed |
| --- | --- | --- | --- | --- |
| [Recast & Detour](https://github.com/recastnavigation/recastnavigation) (commit 9f4ce64, 2026-02-27) | Mikko Mononen and contributors | `third_party/recastnavigation/` (used by `src/actors/nav.h` through `src/engine/nav_lib.h`) | zlib ([License.txt](third_party/recastnavigation/License.txt)) | The files are unchanged; `Recast/` and `Detour/` Include and Source are laid flat in one folder. `nav_lib.h` renames a few file-local helpers while it reads them into the game's one translation unit. |
| [Jolt Physics](https://github.com/jrouwe/JoltPhysics) (5.7.0) | Jorrit Rouwe | `third_party/jolt/` (used by `src/engine/rigid.cpp`): cases, chips and dirt | MIT ([LICENSE](third_party/jolt/LICENSE)) | Nothing: the library's own folder, as it is |
| [minimp3](https://github.com/lieff/minimp3) | lieff | `third_party/minimp3/`: your own music | CC0 1.0 | Nothing |
| [stb_image](https://github.com/nothings/stb) | Sean Barrett and contributors | `third_party/stb_image.h`: reading pictures | public domain or MIT | Nothing |
| [Quake III Arena](https://github.com/id-Software/Quake-III-Arena) bot AI (`code/game/ai_dmq3.c`, `ai_dmnet.c`) | Id Software, Inc. (1999-2005) | `src/game/showdown.h`: `q3Aggression`, `q3AttackMove`, `q3CheckAttack` and the fight nodes in `botThink` | GPL v2 or later | Adapted, not copied whole: `BotAggression`, `BotAttackMove`, `BotCheckAttack` and the Battle_Fight / Chase / Retreat / NBG nodes rewritten for this game's fighters, guns, metres and step rate; Quake's area system is replaced by Detour paths. |

The small behaviour tree in `src/engine/bt.h` is our own; its selector and sequence nodes follow the shape of
[BehaviorTree.CPP](https://github.com/BehaviorTree/BehaviorTree.CPP) (MIT), none of whose code is used.

Projects we still mean to draw on:

| Project | For | Licence |
| --- | --- | --- |
| [TORCS](https://sourceforge.net/projects/torcs/) and [Speed Dreams](https://www.speed-dreams.net) | racing lines, braking and overtaking for the computer drivers | GPL v2 or later |
| [SuperTuxKart](https://github.com/supertuxkart/stk-code) | drifting and weapon use for the computer drivers | GPL v3 or later |

## Adding someone else's code

- Its licence must allow use in a GPL v3 program (zlib, MIT, BSD, Apache 2.0, GPL v2-or-later and GPL v3 do;
  GPL v2-only does not).
- Keep its copyright and licence notices in the files, and add a row to the table above.
- Models, textures and sounds: your own work, CC0, CC-BY or CC-BY-SA, with a credit line. No ripped game assets.
- Never anything from Microsoft's leaked XDK.
