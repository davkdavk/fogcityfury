# 5.0 The City Remembers (`src/city.h`)

Released in 5.0. The idea: the game's systems (jumps, collapsing buildings, the Wardens, rival cars, the weather) met
nowhere, and nothing you did lasted. Now one loop runs through them, in offline free roam:

1. **You do something.** A jump; a building brought down.
2. **The city records it, for good.** A jump that lands where no line ends is a **LINE**: named (from where it is, a
   roof, a storm), scored (distance + 12 x seconds in the air + 40 on a roof, times 1.1 in fog, 1.25 in rain, 1.5 in a
   storm), marked by a beacon and on the map, and the drive that made it kept (15 samples a second from 4 s before
   take-off). A building hit by two of your rockets (the car's or the launcher's) comes down (`collapse.h`) and is a
   **SCAR**: the newest three stand on later visits as ramps from the road over the back of the lot (collision:
   `W.ramps`; the lot's boxes dropped; a mesh of its own). One collapse a visit can be new (the shaders hide four lots).
3. **Heat and name.** Heat is what you just did (lines, collapses, Wardens downed) and cools; name is the total, kept.
4. **The director answers.** Heat over 1: the Wardens drop in (`jetdrop::spawnRoam`). Name over 150 and you within
   90 m of a line's run-up: a **rival** calls you out. Their car runs your own kept drive of it, sets a score (your
   best x their skill, +3% for each time you have beaten them, up to 1.08), and you have 45 s to beat it on that line.
   Win: name and heat, and they remember. Lose: the line is theirs (red on the map) until you beat their score.
5. **The hunt.** Beat a rival on a line and, a few seconds on, they come for you; with a name over 250 and heat over
   1.5, so does whoever you have beaten most. Their car drives itself anywhere a car can go (steering for you, round
   walls, never into the sea, backing out when stuck) and rams you. Lose them by distance (170 m), by staying out of
   their sight for 12 s, or by taking a line they can't follow (a second and more in the air). A rocket wrecks them:
   they come back faster. After 100 s they back off.
6. **The sky.** Heat held over 1.2 turns the weather on you: rain, then a storm, which is worth half as much again
   on every line. Cooled for a while, it clears.
7. **A scar is a ramp, and a ramp is a new line.**

Five rivals (`RIVALS[]`): VEX, MARROW, THE DUCHESS, KILOWATT, SAINT NOBODY, each a car, a paint, a skill, and a tally
against you.

Kept in `<save>.city-<track key>` (text). Races and online play are untouched: the ramps are taken out, nothing is
recorded, so every game still agrees. Compiles for the 360 (no PC-only code).

Report `"city"`: on; lines, scars; name, heat; found, bettered, felled; scars standing, ramps; call-outs, the
challenge's stage (0 none, 1 called, 2 running, 3 your turn), won, lost; Warden calls; last score; rival's car out.
`"cityRamp"`: the last scar's ramp. `"cityHunt"`: on; hunts, rams, escapes, wrecked, run down; distance; sky turns; weather.
Tests: `--citytest N`, added together (1 a jump made, 2 a building felled, 4 a rival called, 8 a hunt begun, 16 heat set high).

## Not done yet (the 5.0 plan from here)

- On a line, rivals replay your drive; they don't yet drive lines of their own. In a hunt they don't take ramps on purpose.
- The weather multiplies scores and the director turns it; it doesn't yet open or close routes.
- Near misses, drifts and on-foot or jetski stunts don't count yet.
- The driving feel (Directive 05) and the rendering work (08, 09) are untouched.
- The 360 build compiles the module but hasn't been run in Xenia with it.

## The campaign: a start and a finish (5.0)

`campaign.h` ties it together. The first ENTER on the title (`camp::open(true)`) shows three story pages (`story`,
`page`); ENTER turns them, ESC skips, and `seen` is kept in the campaign file. Winning the finale sets `endDue` and
`ended`; the next time the map opens it shows the ending: FOG CITY IS FREE, then what the city remembers (every district's
city file added up by `city::tally`, and every Warden downed in campaign events, kept as `wardens`), then THE END.
With any progress the map has a NEW GAME row: ENTER once asks, twice clears every district and `city::wipe`s each
district's memory, and the story starts again. The map shows each district's lines, scars and rivals beaten. Report:
`campStory` [story, page, seen, ended, wardens]. Near misses (within 2.9 m of another car at 14 m/s apart) and
drifts (slip held 1.5 s over 15 m/s) feed heat and name: `cityStyle` [near misses, drifts].

## The guide (5.0)

`city::goal()` picks the next step on this track, from what the city file already holds, so it carries on where you
left it: 1 no line yet: the nearest real ramp (`W.ramps`, not bridges or sea jumps); 2 no scar yet: with no rockets the
nearest crate standing (`crates`), with rockets the nearest building over 8 m tall, after one hit that same one;
3 `heated` not yet set (the Wardens came to your heat once; kept in the file); 4 name under 150; 5 no rival met yet:
the run-up of your nearest raceable line; then the lines rivals hold, or nothing to point at. `guideHud` draws the
panel under the heat bar and the marker (`career::scr`, or an edge arrow with the distance); `guideStepFx` the cyan
column. Hidden during a call-out or a hunt, which have their own text. Report `cityGuide` [step, has a place, x, y, z,
rockets]. Test `the_city_guides_you` plays the five steps from the start of Hilltop Heights with real input.
