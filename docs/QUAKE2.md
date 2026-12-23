# Quake 2 in Fog City Fury

The game can read a level from your own copy of Quake 2. Nothing of id's is shipped: maps, textures, models and skins are
read at run time from your `baseq2` folder (its `.pak` files, or loose files), found automatically in a Steam library or
given with `--q2 DIR` (or `FCF_Q2`). A `.bsp` put beside the game is used too. Only the original's maps (IBSP 38) are
read; the 2023 remaster's (QBSP) are not yet.

## Off by default (4.6.2)

The user turned it off for now: the game doesn't look for a Quake 2. Give `--q2 DIR` (or `FCF_Q2=DIR`), or set
`FCF_Q2_FIND=1` to search the Steam libraries and the game's folder as before.

## Getting there

- **Through a shop (3.9.9).** In free roam, the first shop with a door has a portal inside it (a column of light over it
  shows which). The level lies far under the town, so neither is seen from the other; a portal behind you at the
  level's start brings you back.
- **Killed in the level (4.6.1)** you come back at its start. (4.6 had a title-screen entry for it; the user didn't
  want one, so the shop portal is the only way in.)
- Tests: `--q2 DIR --q2map NAME --q2go` (in as soon as you are on foot), `--q2at X Z YAW` (metres from its start).

## The level (`src/engine/q2level.h`)

Its faces drawn with its own textures (`.wal`, through `pics/colormap.pcx`'s palette) and its own baked light; solid
through the triangle collider (`World::ctris`); its doors, buttons, lifts and triggers run as Quake 2 runs them; its
water volumes swum in.

## Monsters, items and barrels (`src/game/q2mon.h`, 4.6)

Read from the map's entities. Each model is Quake 2's `.md2` (frames of vertices, each frame named: `stand01`, `run03`,
`attak112`, `pain201`, `death105`...); the animations are found from those names. Skins are `.pcx`. Monsters are lit by
the floor's baked light under them and drawn between frames at ten a second.

- **Monsters** (`MONS[]`: model, skin, health, speed, attack, damage, range, reload; flying or not). They stand till
  they see you (in front of them, or close) or hear you fire, then come for you: straight when they can see you, by the
  nav mesh (`nav.h`, built over the level when it loads) when they can't. Their attacks: a blaster bolt, a shotgun, a
  machine gun, a rail, rockets (they explode), or their hands. Hit, they may flinch; killed, they fall and stay down,
  and fire their `deathtarget`. Skill: medium (entities flagged not-on-medium, `0x200`, are left out).
- **Items** (`ITEMS[]`), picked up by walking over them: health and armour; Quake 2's weapons given as ours (shotguns:
  SHOTGUN; machinegun: SMG; chaingun and hyperblaster: RIFLE; grenade and rocket launchers and the BFG: ROCKET;
  railgun: SNIPER) with their ammo; keys; quad damage (thirty seconds of four times the damage).
- **Barrels** (`misc_explobox`) explode when shot, hurting what is near.
- Your shots, rockets and punches hit them (target codes 500 + k in `foot.h`); lock-on finds them. In the level, its
  walls stop rounds and hide you (`canSee` and `shootLine` test the triangle collider there).
- Report: `"q2mon"`: monsters, alive, after you, killed; items, taken; barrels; shots at you, hits; models and skins
  read; triangles drawn; single player.
- Test data: `tools/make_q2_test.py` writes `maps/fight.bsp` with box models in the same formats.

## Water that moves (6.2)

`src/engine/q2pool.h` finds each pool and runs a grid of ripples on it, on the processor (the sea's sum, from the author's
Quake3-Watermod, GPL-2). `src/game/q2water.h` is what disturbs it, what slime and lava do to people, and how bots keep out of
deep water and climb out of it. A pool nobody has touched sleeps. Tests: `FCF_POOLTEST`, `FCF_POOLPUT`.
