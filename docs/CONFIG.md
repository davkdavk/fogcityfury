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
