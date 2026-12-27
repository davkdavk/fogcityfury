# Tuning the game

Since 6.6 the game's numbers are not locked inside it. Change them in a file, or while you play.

## The files

The first time you play, the game makes a folder called `config` beside itself (or `fogcityfury-config` beside your saves, if it may
not write there). In it:

- `tuning.cfg`: every number, what it does, its default and its limits. Take the `//` off a line and change the number. Save the file
  and the game reads it again as you play.
- `maps.cfg`: which map is under each island, and which maps the gauntlet uses. It is read as an island or a match starts.

You can split `tuning.cfg` into as many `.cfg` files as you like: `guns.cfg`, `battle.cfg`. They are read in the order of their names.
A line the game does not understand is passed over, and the console says which.

Your own maps (Quake 2 format, `.bsp`) go in a folder called `maps` beside the game. In `maps.cfg` they go by their names:

```
bunkers hilltop mymap
bunkers lagoon amap3 mymap lift grind
gauntlet grind mymap
```

An island has three bunkers. Name one map and it is behind all of them; name up to three and each has its own, in order. `lift` or `door`
after a map says how you get down to it. Without either, amap3 has a door and every other map a lift.

## The console

The key under ESC (`` ` `` or `~`) opens it. Offline, the game waits while it is open.

| Type | For |
| --- | --- |
| `eye_stare_time` | what it is, and what it stands at |
| `eye_stare_time 5` | setting it |
| `list gun` | everything with "gun" in it |
| `list opt_` | the options screen's settings, which you can set here too |
| `changed`, `reset` | what you have changed; everything back |
| `save` | write what you have now to `tuning.cfg` |
| `god`, `give all`, `give sniper` | cheats |
| `island summit` | free roam there |
| `maps` | what `maps.cfg` says |

TAB finishes a name, and UP brings back what you typed before.

## Codes

Type `HJBGOD` in the game for god mode, on or off, or `HJBALLSTUFF` for god mode and every item. Each letter still does what it always
does, so the console is the tidier way in a fight.

## Online

Everyone has to have the same game, so online the numbers stand at their defaults and the cheats are off. Your options still count.

## For developers

`src/base/cvar.h`. A tunable is a reference, used as the constant it replaced:

```cpp
static float& STARE_T = cv::f("eye_stare_time", 2.2f, 0.1f, 60, "seconds in its sight before the alarm");
```

Tests and `--sim` runs read no files; `--set NAME VALUE` and `--config FOLDER` are for them.

## New in 7.0

| Name | What it does | As it comes |
| --- | --- | --- |
| `bot_plans` | battle royale bots make battle plans (0: they loot, and fight whoever they meet) | 1 |
| `br_damage` | battle royale: how much of its damage a gun does, whoever holds it (1: as before 7.0.2) | 0.6 |
| `bot_ways` | battle royale bots look for a way through buildings and windows (0: they feel their way) | 1 |
| `bot_marks` | how many bots may be after the same person at once | 2 |
| `bot_snipers` | the share of those left who may be lying in wait at once | 0.34 |

## New in 6.7

| Name | What it does | As it comes |
| --- | --- | --- |
| `fx_debris` | cases and chips lying about at once (0: none) | 420 |
| `fx_impacts` | dirt, dust and sparks where bullets land | 1 |
| `fx_air` | dust, pollen, sparks and fireflies in the air | 1 |
| `post_lens` | how much lasers, blasts and hot air bend the picture | 1 |
| `rt_bunker_lamps` | how bright the bunkers' lamps are when ray traced | 3.2 |
| `bot_view`, `bot_hearing` | how wide bots see, in degrees; how well they hear | 200, 1 |
| `bot_hunt` | how often a battle royale bot goes to see what it heard | 0.45 |
| `bunker_shooters` | how many Wardens fire at once | 2 |
| `bunker_grenades`, `bunker_grenade_every` | whether they throw them; seconds between | 1, 11 |
| `bunker_search_time` | how long they look for you, in seconds | 26 |
| `warden_spool`, `warden_chain_rate`, `warden_chain_damage` | their chainguns: seconds to spin up, seconds a round, damage | 0.5, 0.065, 0.4 |

## New in 6.8

| Name | What it does | As it comes |
| --- | --- | --- |
| `fx_meadow` | the new grass (0: the old tufts) | 1 |
| `grass_height`, `grass_density`, `grass_distance` | how tall, how thick, how far off | 1, 1, 1 |
| `grass_hide` | how tall grass must be, in metres, to hide someone crouching (2: never) | 0.7 |

## New in 6.9.8

| Name | What it does | As it comes |
| --- | --- | --- |
| `rt_scale` | the size rays are traced at, of the picture (0.2 to 1); 0 is the preset's own: Low a half, Medium and High all of it | 0 |

## New in 6.9.6

| Name | What it does | As it comes |
| --- | --- | --- |
| `collapse_warning` | seconds a building warns before it comes down to rockets (0 to 20) | 4 |

## New in 6.9.5

| Name | What it does | As it comes |
| --- | --- | --- |
| `opt_draw` | DRAW DISTANCE, %: grass, flowers, trees, rooms and small things (25 to 100) | 100 |
| `grass_distance` | how far the grass goes, on top of `opt_draw`; 1 is 440 m at 100% | 1 |

## New in 6.9.3

| Name | What it does | As it comes |
| --- | --- | --- |
| `snd_cases` | how loud spent cases land (0: silent) | 1 |

## New in 6.9.2

| Name | What it does | As it comes |
| --- | --- | --- |
| `rockets_to_fell` | rockets a building takes before it comes down (0: it never does) | 4 |
| `fx_collapse` | pieces a falling building breaks into (0: it sinks, as before) | 260 |
| `fx_ragdolls` | the dead fall limb by limb (0: the old falls) | 1 |
| `ragdoll_push` | how hard a hit throws the body | 1 |
