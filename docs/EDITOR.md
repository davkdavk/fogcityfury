# The track editor and track files

Custom tracks are made in the game (PC: mouse and keyboard) and saved as small text files (`.fcft`).
The code is `src/tools/editor.h` (the editor) and `src/engine/trackfile.h` (the file format).

## Using it

Open **fcfedit** (since 2.9.9.12 the editors are in fcfedit only, not the game). On its track screen: **F4** edits the track shown and **F6** starts a new one. On a built-in track F4 edits
the track itself: it saves as `events/trackN.fcft` (beside its race files) and the game reads that over the built-in
shape at start, on the 360 too; **F8** in the editor puts the original back, and **SHIFT+F4** edits a copy instead.
Online, everyone races the originals. Custom tracks appear in the track list after the six
built-in ones. They are offline only. Their keys are the ones you hide with the KEYS tool (which keys you have found
on each is kept with your settings). **Del** on the track screen deletes one of your own tracks (its file goes).

The editor shows the island from straight above. Every change rebuilds the world a moment later
(about a third of a second) and saves the file.

| Tool (Tab, or 1-8) | Mouse | Keys |
|---|---|---|
| 1 Road | Drag a point. Click the yellow line to add a point. Right-click a point to remove it. | Del removes the chosen point |
| 2 Hills | Click to add a hill, drag to move it. Right-click removes it. | + and - height (below 0 digs water), 9 and 0 width |
| 3 Tunnel | Click the road where it goes down, then where it comes up. Drag the ends. Click a shortcut to put the whole shortcut in a tunnel; right click it to bring it back up. | + and - depth, Del removes it |
| 4 Shortcuts | Click the road where the shortcut leaves, then where it rejoins. Drag the ends. Right-click an end to remove it. | Del removes the chosen one |
| 5 Jumps | Click on or beside the road to put a jump there (it faces the way you drive), drag it. Right-click removes it. | + and - height, 9 and 0 length, R turns it round, Del removes it. On a water track, a jump in the sea: , and . how deep its lip sits (1 m out of the calm water to 3 m under; 0: a jetski on calm water meets it, deeper: only when the water drops that much bares it) |
| 6 Keys | Click to hide a key (up to five), drag it. Right-click removes it. | + and - raise it off the ground (into the air past a jump, or onto a roof) |
| 7 Islets | Click the sea within 300 m of a shore: a small flat island there, with a sandbar of shallow water (cars and people cross it) from the nearest land. Drag it. Right-click removes it. Up to six. Hide a key on it with the Keys tool. | + and - its size, R puts a lighthouse on it, Del removes it |
| 8 Sea | Click the water: a stretch of sea of its own kind (up to four), drag it. Right-click removes it. | R its kind: calm, swell, slow rolls, fast rolls, mixed rolls (with none chosen, R sets the rest of the sea: AUTO is mixed rolls racing, the swell roaming). + and - its size. Del removes it |
| F9 Shoals | Click the sea: a shoal there (up to eight), drag it. Right-click removes it. | R sandbar, reef or rocks; + and - its depth (shallower with +, 0.1 to 3 m under the calm water); 9 and 0 its width, [ and ] its length, `,` and `.` turn it. The swell and the rolling waves die over it, and behind it (the way they travel) the water is calm for a couple of hundred metres; a jetski scrapes and slows in under 75 cm of water and grounds under 35 cm; cars wade it. A shoal across a water race's course is kept at least 60 cm deep there, so racers skim it. |

**Which buildings can be used** (6.2): each building's plot is coloured. Green: every floor can be walked, with stairs, a lift and
the roof. Yellow: the ground floor or its shops. Grey: shut. The white square is the door. Point at one to read it, the count of
each is at the right, and **B** turns the colours off and on.

Everywhere: **W** makes the track a water race (everyone on jetskis, the course dug into a channel; on one, the ROAD tool's **9** and **0** narrow and widen the channel at the chosen point, 16 to 80 m across), wheel (or PgUp/PgDn) zooms, right-drag or the arrow keys move the map, **Z** undoes,
**F2** renames, **K** sky, **X** weather, **M** song, **C** how much city, **G** a new city layout,
**Enter** drives the track (free roam), **T** races it, **F4** comes back from the drive, **Esc** is done.

### On a touch screen (Android)

On the track screen tap **EDIT** or **NEW** (and **DELETE** for one of your own). In the editor the tools are the
row of buttons along the bottom; the rest are down the sides: **DRIVE**, **UNDO**, **DEL**, **+**, **-**,
**WIDE**, **SLIM**, **TURN** and **DONE** on the right, **NAME**, **SKY**, **WEATHER**, **SONG**, **CITY** and
**LAYOUT** and **WATER** on the left (the tools along the bottom now include ISLETS, SEA and SHOALS). One finger does what the left mouse button does: drag a point, tap the road to add one.
Dragging on empty map moves the map; two fingers move it and pinch to zoom. Tap a tunnelled shortcut again
with the TUNNEL tool to bring it back up. While test-driving, pause and tap **EDITOR** to come back.

### With a gamepad

On the track screen **X** edits and **Back** starts a new track. In the editor the left stick moves a pointer
and **A** is the mouse button (hold it to drag). The right stick, or pushing the pointer against an edge,
moves the map; the triggers zoom. **LB/RB** change tool, the d-pad is + and - (up/down) and narrower/wider
(left/right), **X** deletes, **Back** undoes, **Y** or **Start** drives the track, **B** is done. Click the
sticks for sky (left) and weather (right). While test-driving, pause and press **Y** to come back.

The editor is not in the Xbox 360 version: tracks cannot be saved there.

### Ground

The editor decides the ground from the finished shape, every time it rebuilds: road, kerb and shoulder along
the road, paving and buildings in town, grass in the fields, rock on steep slopes, and sand for about 13 m
back from any water (the sea or a lagoon you dug). Town paving and buildings keep off the beach. Moving a road
or digging a lagoon therefore never leaves the old ground behind.

The panel on the right lists what is wrong with the track as built (tight corners, very steep
slopes, a tunnel that never goes under, a shortcut that could not be built); red rings mark the
places. A track with warnings can still be driven.

Limits: 4 to 60 road points, 24 hills, 3 shortcuts, 2 tunnels (click the road twice more for a second one). A tunnel or a shortcut cannot cross
the start line; a shortcut skips less than 45% of a lap; a tunnel needs 260 m to get down and up.
A tunnel gets its glass roof wherever it runs under water, so dig a lagoon (a hill below 0) on its way.
A shortcut in a tunnel goes down about 60 m before it reaches the sea and comes back up just past the far shore
(all on land, it stays under the whole way). It needs 260 m too. A shortcut cannot leave or rejoin the road inside a
tunnel: its end is moved to the tunnel's mouth.

## Where the files are

| System | Folder |
|---|---|
| Linux | `~/.fogcityfury/tracks/` |
| Windows | `%APPDATA%\fogcityfury\tracks\` |
| Android | the app's own storage, `tracks/` |

Every `.fcft` file in the folder is loaded when the game starts (up to 40). `--tracksdir DIR` uses
another folder; `--trackfile FILE` loads one more file and picks it; `--exporttracks DIR` writes the
seven built-in tracks as files (good examples to copy).

## The file

One setting per line. Lines the game does not know are skipped. `#` starts a comment.

    fcft 1
    name    HARBOUR RUN
    sub     A FAST LOOP ROUND THE DOCKS
    seed    7
    land    base 10  noise 3  radius 562  city 0.40
    sky     top 0.07 0.22 0.62  horizon 0.40 0.56 0.80  fog 0.0008
    sun     dir 0.45 0.62 0.38  colour 2.5 2.3 1.95
    night   0
    song    3
    weather rain
    road    -460 -240  -290 -325  -120 -120  120 120  300 315  480 215
    hill    300 318 16 45
    branch  0.75 0.96
    branch  0.46 0.61  210 -40  260 10
    tunnel  0.30 0.42  depth 19  glass 0.33 0.39

| Line | Meaning |
|---|---|
| `fcft 1` | Must be there: the format's version. |
| `name`, `sub` | The track's name (26 letters) and the line under it (52). Capitals, digits, space and `- ' . ! ,`. |
| `seed` | The city's layout: another number, other buildings. |
| `land` | `base` ground height (4-18 m), `noise` roughness (0-5), `radius` of the island (380-640 m), `city` 0.2 (all city) to 0.8 (hardly any). |
| `sky`, `sun` | Colours of the sky's top and horizon, fog density, the sun's direction and colour. |
| `night` | 1: lit windows, stars, headlights. |
| `song` | 1-4, 6 or 7. Left out: the built-in one for its place in the list. |
| `weather` | `clear`, `rain`, `fog` or `storm`: what the track starts with. |
| `road` | The loop's control points, `x z` in metres from the middle of the map (each within 640). Several `road` lines add up. The first point is the start line. |
| `hill` | `x z height radius`. A height below 0 digs; deep enough and it fills with water. |
| `branch` | A shortcut: the fractions of a lap where it leaves and rejoins, then (optional) points it passes through. |
| `tunnel` | The fractions of a lap where the road starts down and is back up, `depth` below the sea (12-26 m), `glass` the fractions between which the roof is glass. Up to two `tunnel` lines. `tunnel shortcut K depth D` puts shortcut K (counting the `branch` lines from 0) in a tunnel instead. |
| `island` | `x z radius`: one island (up to four). Leave them all out for one round island of `land radius`. |
| `wardens` | How many Wardens walk the track, 0 to 4 (2 if left out). |
| `laps` | `x2` or `x3`: an endurance track, raced at that many times the laps picked. |
| `jump` | `u lat  length L  height H` (and `reverse` to face against the way you drive): a jump at that fraction of the lap, that far off the middle of the road (m). Up to twelve. The bots steer round them.. On a water track every jump is the jetski's and takes `depth D`: its foot D metres under the calm water (-1 to 3, 0.3 if left out; under 0, out of it), or on the sand where a bar is higher, and its lip its height above that (4.3). |
| `key` | `x z  height H`: a hidden key, H metres above the ground. Up to five. A key just past a jump, in line with it, is reached off the jump. |
| `islet` | `x z  radius R` (and `lighthouse`): an islet in the sea, its flat top R metres across the middle (8 to 30), reached over a sandbar from the nearest land within 300 m (none in reach, or on land: not built). Up to six. A key on it is reached along the bar. |
| `sea` | `x z  radius R  kind` (kind: `calm`, `swell`, `slow`, `fast` or `mixed`): a stretch of sea of that kind, full strength inside 70% of R and blending out to R. Up to four. `sea default kind`: the rest of the sea (left out: mixed rolls in a water race, the swell otherwise). |
| `water` | On its own: a water race. The course is dug at least 2.6 m under the calm sea wherever it crosses land (a channel 21 m across at full depth, its banks sloping up over 31 m each side). |
| `channel` | `K  W`: at road point K the channel is W metres from the line to its full-depth edge (8 to 40; the usual 10.5), eased along the course between points. |
| `shoal` | `x z  length L  angle A  width W  depth D  kind` (kind: `sandbar`, `reef` or `rocks`; A in degrees): a bar of the seabed raised to D metres under the calm water, W either side of a line L long. A reef is lumpy; rocks break the surface here and there. Up to eight. |

Every number is clamped to what the track builder can take (`trackSanitize`), so a hand-made file
cannot crash the game; a file with fewer than four usable road points is not loaded.

## For developers

- A custom track is a `TrackDef` appended to `TRACKS` (index `NTRACKS` and up, at most `MAXT`). `TRACKS`
  is reserved to `MAXT`, so a `TrackDef` never moves and `World::def` stays valid.
- `TrackDef::deco` says which built-in set of hidden keys a track has; -1 (every custom track) is none.
- `World::gen` counts builds. Anything cached per track must compare `W.gen`, not `W.id`: the editor
  rebuilds the same id (the Warden routes and UFO landings do this).
- Saves, the online protocol and the championship know only the built-in tracks.
- Tests drive the editor without a window: `--ednew` / `--edit` open it, `--edscript "tool 1;down X Z;move X Z;up;key plus;wait"`
  works the mouse in map metres (see `ed::script`). The tests are `track_files_round_trip`,
  `track_files_cannot_crash_the_game` and `the_editor_makes_a_track_you_can_race`.
- Not on the Xbox 360 build (`FCF_GFX_XSDK`): no folder scan and no editor there.
