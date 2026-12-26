# The guns' sounds

Real recordings, from **Snake's Authentic Gun Sounds** and **Snake's SECOND Authentic Gun Sounds** by SnakeF8
(F8 Studios): https://f8studios.itch.io/snakes-authentic-gun-sounds and
https://f8studios.itch.io/snakes-second-authentic-gun-sounds-pack. Free; "all sounds can be used commercially, and
credit is not needed": credited here as thanks. Made for Soldiers' Descent (https://f8studios.itch.io/soldiers-descent).

In the game (2.9.9.30): `src/data/sounds_guns.h`, made by `tools/sounds/fcf_gunsounds.py` from the two unzipped packs
(needs numpy and scipy), and played by `src/engine/gunsfx.h`. Each sound is cut to its start, capped with a fade, mixed down
to mono, levelled, resampled to 32 kHz and squeezed to 4-bit IMA ADPCM (about 250 KB in all):

| In the game | From the packs |
|---|---|
| AK (rifle) | 7.62x39 Single; AK Reload Part 1 / Part 2; AK Rack as it comes up |
| Sniper | 7.62x54R Single with the Mosin Bolt Cycle after it; .308 Magazine Part 1 / Part 2; the bolt as it comes up |
| Pistol | 9mm Single; 9mm Pistol Reload 1 / 2; 9mm Pistol Rack as it comes up |
| SMG | 9mm Single Isolated (dry), a touch higher; the AK's reload |
| Shotgun | 20 Gauge Single with the pump (Pump Reload Full Fast) after it; Pump Shell Load per reload |
| Launcher | 20 Gauge Single Isolated, slowed and lowered, with a made whoosh |
| An empty gun | 9mm Pistol Dry Fire |

Fists (a thud) and a grenade's pin are still made in `gunsfx.h`.

## 5.8.3: more recorded sounds (CC0)

`src/data/sounds_fx.h`, made by `tools/sounds/fcf_fxsounds.py` (numpy, scipy) from two CC0 packs the user sent. Their
shots are now used in place of the guns' shots above; the reloads, racks and dry click are still Snake's, and the
shotgun's pump and the sniper's bolt are still mixed in after their shots.

- **The Free Firearm Sound Library** by Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney (CC0;
  https://opengameart.org/content/the-free-firearm-sound-library, the "Prepared SFX Library"):

| In the game | From the library (close takes) |
|---|---|
| Pistol | Colt 1911, .45 (A_42P) |
| AK (rifle) | AK-47, 7.62x39 (C_28P) |
| SMG | PPSh, 7.62x25 (P_30P) |
| Shotgun | Winchester Model 12, 12 gauge (K_22P), with the pump after it |
| Sniper | Mosin Nagant, 7.62x54R (M_21P), with the bolt after it |

- **150 Combat Sound Effects** (CC0; https://opengameart.org, by untamedpixels, gathering sounds by Kenney, CoMiGo,
  Kronbits and lentikula, each CC0): explosions (Kenney's Sci-fi Sounds: low_frequency_explosion_000,
  explosion_crunch_003 and _004; CoMiGo's BlastImpact_01), punches (Kenney's Impact Sounds: impact_punch_heavy_000 and
  _002, impact_punch_medium_001), breaking glass on a car blowing up (CoMiGo's BreakGlass_01 and _02), a squelch when
  a body is blown apart (Kenney's slime_000) with sparks (Kronbits' Retro Electric Sparks 01), the IR goggles charging
  up (Kronbits' Retro Charge 07) and a medkit's heal (lentikula's Healing Spell Impact 3).

## Everything else (6.9.2)

All that isn't a gun comes from CC0 recordings: Kenney's Impact Sounds, RPG Audio, Interface Sounds and Sci-fi Sounds (https://kenney.nl),
and more of the 150 Combat Sound Effects above. `tools/sounds/fcf_worldsounds.py` names the file behind each one, cuts, mixes and levels
them, and writes src/data/sounds_world.h: 50 groups, 137 takes. `./fogcityfury --gunsounds DIR` writes them all out as WAVs.
Still made by the game: the engines and tyres, the wind, rain and thunder, a dolphin, a laser's note and the logo's chime.
