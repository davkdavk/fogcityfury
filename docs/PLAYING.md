# Fog City Fury: Player's Guide

Fog City Fury is an arcade street racer: steep hills and big air, rockets and nitro, exploding wrecks,
undersea tunnels, shortcuts and hidden keys. Race nine opponents, roam freely, fight it out on foot after
a rampage race, race friends online, and build and share your own tracks.

This guide is for players. If you want to build the game yourself or work on its code, see `README.md`.

## Contents

1. [Getting the game](#getting-the-game)
2. [Controls](#controls)
3. [Game modes](#game-modes)
4. [Racing tips: nitro, rockets, wrecks, weather](#racing-tips)
5. [On foot](#on-foot)
6. [Free roam: mini Wardens, flowers and levels](#free-roam)
7. [Hidden keys](#hidden-keys)
8. [Playing online](#playing-online)
9. [Making your own tracks](#making-your-own-tracks)
10. [Options](#options)
11. [Where your progress is saved](#where-your-progress-is-saved)
12. [Running your own server](#running-your-own-server)
13. [Troubleshooting](#troubleshooting)

## Getting the game

Download the version for your system from the **Releases** page on GitHub
(<https://github.com/davkdavk/fogcityfury/releases>). Nothing needs installing.

| System | What to download | How to start it |
|---|---|---|
| Windows (64-bit) | `fogcityfury.exe` | Double-click it. Needs a graphics driver with OpenGL 3.3 (any PC from the last ten years) |
| Linux (64-bit) | the Linux client | `./fogcityfury` in a terminal (add `--fullscreen`). Needs glibc 2.31 or newer |
| Android | the `.apk` | Open it on your phone and allow installing from this source. Android 5.0 or later |

Windows may warn that the program is from an unknown publisher: choose **More info**, then **Run anyway**.

## Controls

The game works with a keyboard, a gamepad (Xbox-style) or a touch screen. Every keyboard key for driving
can be changed in **Options** (F1 on the title screen or the pause menu).

**Press F1 while you play** to see every control on one screen: driving, on foot and the battle royale, with your
own keys if you have changed them, or the pad's buttons if you play with one. The game waits (online it goes on).
**Enter** takes you to the page where you change them; F1 or Esc puts you back.

### Driving

| Action | Keyboard | Gamepad |
|---|---|---|
| Steer | Left / Right, or A / D | Left stick |
| Accelerate | Up, or W | Right trigger, or A |
| Brake / reverse | Down, or S | Left trigger, or B |
| Nitro | Shift | Right shoulder |
| Fire a rocket | F, or E | Left shoulder |
| Handbrake (drift) | Space | X |
| Back on the road | R, or Backspace | Back |
| Change camera | C | Y |
| Get out of the car / back in | G | |
| Change weapon (on foot) | Q, or 1 to 6 | RB, or Y for the last one |
| Scope heat vision on / off (needs IR goggles) | The number of the gun in hand, again | D-pad left |
| IR goggles on / off | H | D-pad right |
| Use a medkit you carry | 7 | D-pad down |
| Grenade (on foot) | G, away from cars | D-pad up |
| Aim down the sights (on foot) | Right mouse button (hold) | Left trigger (hold) |
| Music on / off | M | |
| Pause | Esc | Start |
| Full screen | F11 | |
| All the controls | F1 (while playing, or in Options) | X (in Options) |
| Options | F1 (title screen or pause menu) | X (in the menus) |

### Menus

Up / Down / Left / Right move around, **Enter** (pad A) chooses, **Esc** (pad B) goes back.

### A game on your own network

**LAN GAME** on the title screen (L), for players on the same Wi-Fi or cable. Nobody needs an internet server.

- One player picks **HOST A GAME**: a race, free roam, the battle royale or domination, then OPEN THE LOBBY.
- The others open LAN GAME too. The host's game shows up in the list by itself; pick it and press Enter.
- It starts when everyone is ready. The game lasts as long as the host is in it. Everyone needs the same version.
- Windows may ask the host whether to let the game through the firewall: allow it on private networks.
- Not in the list? The host's lobby shows its address. The others add it under ONLINE (O, then A). Some guest Wi-Fi
  keeps devices apart, and then neither way works.

### Touch screens

On Android the buttons are always on screen; on a Windows or Linux touch screen they appear the moment
you touch it. Steer with the stick on the left; the buttons on the right accelerate, brake, fire and so on.

## Game modes

Choose the mode on the track screen.

- **Race.** You against nine opponents over 1 to 9 laps. Each checkpoint adds time to the clock: run out
  and the race is over. Press Enter during the fly-over at the start to skip it.
- **Roam.** No clock and no traffic: explore, hunt for keys, and take on the mini Wardens (see
  [Free roam](#free-roam)).
- **Manic.** A time trial against your own ghost over the laps you set.
  - You're alone on the track, starting from the middle of the start line. There are no rockets or shields,
    and no countdown clock.
  - Your best lap on that track drives with you as a see-through ghost, and GHOST under the clock shows,
    live, how far ahead (green) or behind you are.
  - Each lap's time shows as you cross the line, and each checkpoint gives a split against the ghost.
  - Beat your best lap and it becomes the new ghost. The results list every lap and your total, and the best
    total for each track and lap count is kept as the record.
- **Online.** Race other people (see [Playing online](#playing-online)).

There are six tracks built in: Hilltop Heights, Bayside Breaker, Summit Switchbacks, Midnight Mile, Lagoon Loop and
Twin Isles (an endurance track: races are twice the laps you pick). Two more come with the game: Dust Bowl, the desert,
and Frostbite, the ice. (Harbour Deep left the track screen in 2.9.9.30; Dust Bowl races its roads.) Four cars, each with its
own character: RipDog (quick off the line, good in the dirt), Stallion GT (all-rounder), Katana RS (fastest,
poor off-road) and Bruiser 4x4 (slower, goes anywhere).

The whole island is drivable: leave the road, cut corners, drive along the backstreets or over roofs.
Deep water sinks you, and hitting a wall at over about 110 km/h blows the car up.

### Battle royale: what the bots are up to

The bots arm up first, then make a plan: snipe someone, hunt them, wait by a crate, bring down the building they are in, or get into the next
circle early. Firing without a suppressor shows them where you are. A flash in the distance is a scope trained on you: move. When you are out,
the line under WATCHING says what that bot is doing.

## Racing tips

**Nitro.** Hold Shift (right shoulder) for a hard push: about 25% more top speed. A full tank lasts
2.5 seconds and refills in 10. Run it dry and it locks until you let go and it builds back up. It only works
with the wheels on the ground, and not before the green light.

**Rockets.** Drive through a green crate for two rockets (one set per lap). A red LOCK bracket marks the
car they will chase; press F to fire. A car that is hit explodes and is out for a few seconds.

**Rocket start.** Press accelerate in the last moment before the lights go green (less than half a second before) for a burst off the line. Holding it down any earlier doesn't count.

**Wrecks.** Every car that blows up leaves a burning shell for about ten seconds. The shell is solid, so
drive round it.

**Stuck or facing the wrong way?** Press R (pad Back) to be put back on the road, pointing the right way.

**Shortcuts and tunnels.** Many tracks have shortcuts off the main road, and some have glass-roofed
tunnels under the sea. The opponents use them too.

**Weather.** Pick it per track on the track screen. Rain (about 18% less grip, puddles, spray), fog (you
can't see the corners coming) and storm (heavy rain, lightning, about 26% less grip) all change how you
have to drive. Online, the server picks the weather.

## On foot

Press **G** to get out of the car and walk, run and fight; press it again near your car to get back in. In
a rampage showdown everyone is on foot. **F** fires, **Q** changes weapon, and **Shift** sprints (it uses
stamina). Weapons are fists, pistol, rifle, SMG, shotgun and grenade launcher; you start with your fists
and pick the others up.

**Aiming down the sights:** hold the **right mouse button** (on a pad, the **left trigger**). The camera
comes in over your shoulder and zooms, a crosshair appears (it turns red over something you would hit),
and you face where you look. Left and right now **strafe** instead of turning, and your shots go exactly
where the crosshair is, high or low, so you can pick off mini Wardens sniping from the rooftops. Let go
and the usual lock-on aiming is back.

**Pick-ups in town:** boxes of rounds (olive, with a brass band) and medkits lie on the paths between the
buildings, away from the road, about 30 on each track. Each box of rounds tops up every gun you have, and
a medkit gives back 50 health. Each comes back 40 seconds after it is taken.

**Medkits** go in your bag, up to three, unless you are at half health or below: then one is used at once. Press
**7** to use one you carry.

**Which side you stand on** (handedness) is under Options, Sticks.

**Hits:** a shot to the head does double damage (a yellow marker and a bright tink), and numbers rise off
whatever you hit (white body, yellow head, blue armour). The crosshair opens as you fire fast, so short
bursts land better than holding the trigger down. Each gun kicks the view up a little; it settles back on its
own. The pistol, SMG and shotgun lose damage at range, but the rifle doesn't.

**Rooftop snipers:** on some tracks, mini Wardens wait at the edge of a roof. They leave drivers alone, but
once you're on foot they shoot at you when they can see you. Aim down the sights and any gun brings them
down.

**Dolphins** can't be hurt. Shoot one and it laughs at you.

## Free roam

In Roam mode, **mini Wardens** (person-sized versions of the giant Wardens) drop in now and then, alone or
in groups of three. There is no warning: each one shows as a **red dot** on the minimap. They jetpack towards
you, fight hand to hand when you are on foot, and shoot at your car when you are driving.

- **Every weapon** hurts them: fists, every gun, grenades, and the car's rockets (which home on one ahead if there is no car to lock on to).
- Each one you beat drops **flowers**: walk or drive over them to collect them.
- **Don't run them over.** You may, but you lose the flowers you were collecting towards your next level,
  and a big Warden fires a rocket at you.
- Your car has **health** in Roam: it smokes when badly hurt and blows up at zero.

Flowers add up to **levels**, and each level unlocks a lasting bonus:

| Level | Flowers | Bonus |
|---|---|---|
| 1 | 10 | Tough skin: more health on foot |
| 2 | 25 | Iron lungs: sprint for longer |
| 3 | 45 | Steady aim: your shots spread less |
| 4 | 70 | Armour plating: start on foot with armour |
| 5 | 100 | Hard hitter: your shots do more damage |
| 6 | 140 | Reinforced car: gunfire and rockets hurt your car less |
| 7 | 190 | Nitro tank: nitro refills faster |
| 8 | 250 | Green thumb: double flowers |

The levels count every flower you have ever picked up, so **spending flowers** never costs a level:

- **Ramps and jumps.** In the car, press **V** (gamepad: click the right stick) for a ramp on the ground ahead
  of you, pointing the way you are going: 12 flowers. Hold it for half a second for a **big jump**: 30. It
  needs room: land, fairly level ground, clear of buildings, walls, other ramps and the water. If there isn't room,
  or you haven't the flowers, nothing is spent. Up to eight stand at once; they go when the track changes or you
  leave Roam. (Offline Roam only for now.) The key can be changed in Options, Controls (BUILD RAMP).

**The jetski.** On Bayside Breaker a jetski is moored at the edge of the lake between the town and the causeway.
Get out of the car, walk up to it and press **G** (gamepad: D-pad down) to ride it with the car's controls. Ride
to the shore and press G again to step off. NITRO (Shift; gamepad RB) is a boost. Once you're on it, a **buoy
course** appears round the lake: stop behind the start gate, in the lane and facing it, for a 3, 2, 1 start
(moving off early is a false start), then three laps against the clock, with new waves each lap, between the red buoys
(on your left) and the yellow (on your right). Each second outside them costs a second. Your best time is kept.
(Offline Roam only for now.)

The bonuses count offline. Online, everyone is equal.

### Bringing buildings down

Four rockets into the same building bring it down (6.9.2), from the car's launcher or the one you carry. After the third, ONE MORE WILL
BRING IT DOWN comes up. Everyone inside is lost with it, you too, so stand back. Four buildings a race can fall. Offline only.

### Hiding in the grass

Crouch (C) in the tall grass and HIDDEN comes up: bots more than 7 metres off cannot see you, though they still hear you
run. It ends when you stand up, and for a moment after each shot. Short grass by the roads hides nobody.

### The doors in the hills

Every island has three concrete bunkers, dug into a hillside (on Bayside and Midnight Mile, under a mound), with a lamp on a
mast over it. Walk up to the door and it opens. The passage behind it leads into an underground base with good guns, armour and
medkits; the same way leads out. Each leads to a base of its own. On the bigger maps the way
down is a lift: walk in, the door shuts, and it opens again at the bottom.

**The Wardens down there (6.7)** work together. Two fire to keep your head down while the others move from cover to cover or come round
the side, and one may throw a grenade (a GRENADE marker shows where). Their chainguns whine for half a second before the first
round. Get out of sight and they search for you, then go back to their rounds. They hear shots and running feet, so crouch
(C) to go unheard.

**In battle royale (6.6)** the bunkers are locked. Some crates have a key (a tall gold light stands over it), and a sniper Warden always
drops one. One key opens all three and marks them on your map. There are no guards then, but the ring still burns you if it passes the door.
Offline only, solo or duos; a partner waits outside.

**What is down there (6.5).** The sniper rifle, in a violet light: in free roam it is nowhere else. The Eye hangs in a room near it and
looks slowly round. In its sight for two seconds, and the alarm goes: every mini Warden in the base comes for you, and up to three more.
Shoot it (the pupil hurts most) or blow it up; another opens after 75 seconds. Four mini Wardens stand about the rifle, and see what is in
front of them, so you can come up behind them. On your own map the rifle lies where its railgun is, or as far from the doors as it can.

**Your own base (6.4.1).** Make a folder called `base` beside the game and put a Quake 2 format map in it: `base.bsp` for every
island, or `hilltop.bsp`, `bayside.bsp`, `summit.bsp`, `midnight.bsp`, `harbour.bsp`, `lagoon.bsp`, `twin.bsp` for one. The game finds the wall for the door
itself: flat, 3 m wide and 2.5 m high, on an outside edge of the map (nothing for 7 m behind it), with 2.5 m of level floor before
it. If there is none, it says so and uses the built-in map. The map's shape, light, lifts, doors, water, weapons and health are
kept; its surfaces are drawn in the base's own materials, picked by the texture's name (rust, panel, conc, tread, grille,
hazard, dark, lamp; any other: panel walls, tread floors). Leave the island and come back to load a changed map.

### The golden UFO and the space race

Somewhere off the road on every track, a **golden UFO** hovers over a clearing, with a beam of light going
up into the sky so you can find it from far away. It is only there in Roam (offline, or on a roam server).

Drive (or walk) under it and stay still for two seconds. Ten seconds later you are racing on the secret
**Space Ring**: a road of see-through green slime with gold and silver stars inside, wrapped round a planet
covered in the game's islands, with nothing but stars underneath. The strip of rock each side is narrow:
go over the edge and you fall into space (you are put back on the road a moment later).

Offline it is you against the bots, and afterwards you go back to the title screen. On a roam server
everyone goes to space together, and after the race the server goes back to roaming.

## Hidden keys

Every built-in track (except Twin Isles) hides **five keys**: on roofs, down backstreets, at the end of
a jump. Roam mode is the easiest way to look for them. Listen for a faint metal jingle: you hear it when a key you haven't found is close. Collect all of them to unlock the **gold chrome**
paint. One key on every track is inside a warehouse with its roller door open, at the end of a backstreet
lined with orange lamps.

Tracks you make yourself can have their own hidden keys too (see below).

## Playing online

1. On the title screen press **O** (pad Y). The server list shows each server's name, track, players and
   ping. `thadav.com` is the public server.
2. Choose a server with Up / Down and press **Enter**. **A** adds a server by address, **Del** removes one,
   and **N** sets your player name.
3. Pick your car, then press **Enter** in the lobby when you are ready. The race starts when everyone is
   ready. Up to 10 players.

After each race the server moves on to the next track.

### Sharing your own track

In the lobby press **T** (pad Y, or SHARE TRACK on a touch screen), pick one of your tracks and press
Enter. Everyone else sees a **map of your track** and votes: **Y / Enter** (pad A) to play it, **N / Esc**
(pad B) for no. If more say yes than no, everyone races it and **keeps a copy** in their own tracks.
Afterwards the server goes back to its own tracks.

You can share one track every two minutes.

## Making your own tracks

On a PC, open **fcfedit** (the editor; the game itself has none since 2.9.9.12). It starts on the track screen: press **F4** to edit the track shown (a built-in track is edited in place and
saved as `events/trackN.fcft`; F8 in the editor brings the original back, SHIFT+F4 edits a copy) or **F6** to start a new one. Number keys pick the tool:

| Tool | What it does |
|---|---|
| 1 Road | Drag the road's points; click the road to add a point, right-click a point to remove it |
| 2 Hills | Add hills, and lagoons (hills below sea level) |
| 3 Tunnel | Click where the road goes down and where it comes back up, for an undersea tunnel. Click a shortcut to put the whole shortcut in a tunnel |
| 4 Cuts | Click where a shortcut leaves the road and where it rejoins |
| 5 Jumps | Place ramps by the road |
| 6 Keys | Hide up to five keys for others to find |

On a phone, tap **EDIT** or **NEW** on the track screen: the tools are buttons along the bottom, one finger
drags and taps, two fingers move the map and pinch to zoom. With a gamepad, **X** edits and **Back** starts a
new track; the left stick moves a pointer and **A** clicks. The full list is in
[EDITOR.md](EDITOR.md).

Press **Enter** to drive your track at once and **F4** to come back to the editor. You can also pick the sky,
the weather and the song. Your tracks save automatically and appear in the track list. **Del** on the track
screen deletes one of your own tracks.

Each track is a small `.fcft` text file in your tracks folder (see below). Send the file to a friend and
they can drop it into their tracks folder, or share it online from the lobby.

## Options

Press **F1** on the title screen or in the pause menu. **Tab** switches between the two pages.

- **Controls.** Pick an action, press Enter, then press the key you want. Each action has two keys. Del
  clears one, F5 puts the defaults back.
- **Video.** Window or full screen, resolution, anti-aliasing, anisotropic filtering (keeps the road sharp
  into the distance), vsync, and **brightness** (lower it if the picture looks washed out; 100% is the
  original look). On a slow computer, a lower resolution in full screen is a real speed-up.
- **Draw distance** (on the Video page). How far off grass, flowers, trees, rooms and small things are drawn. 100% is everything; turn it down on a slow machine.
- **Effects** (on the Video page). **Water rings**: the size of the rings cars and splashes leave on the water
  (off up to 300%). **Splash mist**: how much spray goes up when something lands in the water (off up to 200%).
  **Grass**: how thick the grass grows (off up to 150%; turn it down on a slow machine).

## Where your progress is saved

| | Progress | Settings | Your tracks |
|---|---|---|---|
| Windows | `%APPDATA%\fogcityfury.sav` | `%APPDATA%\fogcityfury.cfg` | `%APPDATA%\fogcityfury\tracks\` |
| Linux | `~/.fogcityfury.sav` | `~/.fogcityfury.cfg` | `~/.fogcityfury/tracks/` |
| Android | inside the app | inside the app | inside the app |

To type `%APPDATA%` paths, paste them into the address bar of a File Explorer window.

## Running your own server

Download the server for your system from the Releases page (Linux, Windows, and ARM for a Raspberry Pi) and
run it:

    ./fogcityfury-server

It needs no graphics and listens on **UDP port 27015**. Players on your network join it by your computer's
address. For players over the internet, forward UDP port 27015 on your router to that computer.

Useful options (`./fogcityfury-server --help` lists them all):

| Option | What it does |
|---|---|
| `--name NAME` | the name shown in the server list |
| `--laps N` | laps per race |
| `--track N` | the first track (0 to 6) |
| `--weather 0-3` or `random` | clear, rain, fog, storm |
| `--tracks FOLDER` | also run the custom tracks in that folder; players download them automatically |
| `--roam` | a free-roam server: everyone drives and walks the same island |
| `--no-uploads` | players can't share tracks |

## Troubleshooting

**The game won't start on Windows / Linux.** Update your graphics driver: the game needs OpenGL 3.3. On
Linux, if the downloaded build won't run on your distribution, build it from source (see `README.md`).

**It runs slowly.** In Options > Video, turn down DRAW DISTANCE and GRASS, lower the resolution, turn anti-aliasing off, or turn vsync off.

**The picture looks too bright or washed out.** Options > Video > Brightness.

**"SERVER VERSION MISMATCH" online.** You and the server have different versions. Download the latest
release.

**"SERVER IS FULL".** All 10 places are taken, or that address already has the most players allowed from one
connection (4).

**"NO RESPONSE FROM SERVER" or "CONNECTION LOST".** The server is down, the address is wrong, or a firewall
is blocking UDP port 27015.

**A shared track didn't start.** The lobby voted no, or you shared another one less than two minutes ago.

