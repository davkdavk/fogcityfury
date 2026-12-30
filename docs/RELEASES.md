# Release notes

Every release's "What's new", newest first. The latest is also at the top of the README; `CHANGELOG.md` has one line per release.

## What's new in 7.0.4

- **F1 shows every control on one screen while you play:** driving, on foot, the battle royale and the keys that always work. The part you are in is lit up.
  It shows your own keys if you have changed them, or the pad's buttons if you play with one.
- The game waits while it is up. Online it goes on behind, and you can still move.
- **Enter** goes to the page that changes the keys. F1 or Esc puts you back in the game.
- The page that changes the keys is easier to read: its headings no longer sit on the first row.
- **Online:** 7.0.4 plays with 6.5 to 7.0.3.

## What's new in 7.0.3

- **Every building comes down as what it is.** Each one breaks up from its own walls, windows and roof, whether or not you can go inside.
  Before, a building without rooms was swapped for a plain block as it fell.
- **What it is made of decides how it goes:**
  - **Concrete** pancakes into slabs, in grey dust.
  - **Brick** sheds its walls in chunks and loose bricks first.
  - **Glass towers** lose their panes from the top down.
  - **Stone** leans, then drops in a few big blocks.
  - **Timber houses** lean over and split into long boards and splinters.
  - **Iron sheds** lose the roof first, then the walls fold down in sheets.
  - **Mud brick**, in desert towns made in the editor, slumps into clods and a lot of dust.
- Each has its own dust and its own noise.
- **Fixed:** some of a falling building went through the ground, as much as a third of it. It all lands now, so the heaps are fuller.
- **In the browser:** the web version is built from 7.0.3 too. There a falling building still sinks into its rubble in one go: the browser has not
  got the physics that breaks it up.
- **Online:** 7.0.3 plays with 6.5 to 7.0.2.

## What's new in 7.0.2

- **Battle royale guns do 60% of the damage they did,** in your hands and everyone else's, so a fight lasts long enough to fight back. That goes
  for the rocket launcher's splash and the Warden snipers too. A headshot still does double. A rocket that lands on you, and a sniper beam that
  sets you alight, still kill.
- **Fixed:** the left hand is back on the sniper rifle.
- `br_damage` in the console or config file sets it (1 is how it was).
- **Online:** 7.0.2 plays with 6.5 to 7.0.1, but each shot does what the shooter's version says, so everyone should update.

## What's new in 7.0.1

- **Bots know their way about.** They look for a real way over what is actually there: doors, stairs, furniture, walls and windows. They no
  longer jiggle on the spot at a stairwell, a doorway or the edge of the circle, and if there is no way to something they go for something else.
- **Bots smash windows and climb in,** or out, when that is the short way. A door close by still wins.
- **You can punch a window out too.** Any punch breaks the pane in front of you.
- **They make up their minds:** once running they keep running, and they don't go straight back for someone they just ran from.
- **Pick your car before every race.** A race picked on the map asks which car first. Before, that was hidden in the garage.
- **A better Stallion GT.** It used to spin its wheels sideways out of slow corners and crawl. Now it hooks up and pulls, turns in quicker and gets
  off the line faster. The handbrake still swings the tail out.
- **Online:** 7.0.1 plays with 6.5 to 7.0. In a race against 7.0 players, your Stallion is the quicker one.

## What's new in 7.0

- **Battle royale bots have a battle plan.** They arm up first (a proper gun, rounds, armour or a medkit) and stay out of fights they don't
  need. Then each picks a plan by what it carries, and keeps to it:
  - **Snipe:** pick a mark, find a roof or a corner with a clear line to them, settle, shoot, move, shoot again.
  - **Hunt:** go after someone, and come at them from the side.
  - **Ambush:** lie up by a crate nobody has opened, and wait.
  - **Bring it down:** you hid in a building and they have rockets.
  - **Take position:** into the next circle early, to a good spot in it.
- **You are a mark like anyone else.** A shot without a suppressor gives you away, as it does them. No more than two are ever after the same person.
- **A scope trained on you glints** before it fires, so look for the flash.
- **Watching after you're out?** It says what they are up to: SNIPING BAZZA.
- **They press home an advantage:** hurt, or caught reloading, and they come in on you. They run from a building that is about to fall.
- **Suppressors sit on the barrel** on every gun. The sniper rifle's had come right off it, and the rifle itself was held pointing upwards.
- **Bots' cars ride on their suspension.** They tilt with the hill, squat, dive, lean into bends and steer their front wheels, where they
  slid about dead level. Parked cars sit on the slope they were left on.
- **Fixed:** a bot up a tower that fancied a car walked into the wall until the fog got it.
- **Online:** 7.0 plays with 6.5 to 6.9.9.

## What's new in 6.9.9

- **The Xbox 360 code is gone.** That version stopped being a target in 6.4. Its code still ran through 56 of the game's files, which made
  every change harder. The game itself plays the same: what every other version is built from was checked and is identical.
- **Credits:** the makers of the 150 Combat Sounds were on the list, but never on the screen. Now they are.
- **Online:** 6.9.9 plays with 6.5 to 6.9.8.

## What's new in 6.9.8

- **Ray tracing no longer hitches as you move.** Each building or tree that loaded in or out made the graphics card stop and wait, and
  threw away the smoothing of every shadow: a stutter and a flash of grain. Neither happens now.
- **Less work for ray tracing** after a building has fallen, and for the shadows of people in the distance.
- **Try Medium on a fast card.** `rt_scale 0.5` in the console traces it at half size, so you get lamp shadows and contact shadows
  for about a quarter of the rays.
- **Gauntlet monsters, giant eyeballs and doors** cost less too.
- **Online:** 6.9.8 plays with 6.5 to 6.9.7.

## What's new in 6.9.7

- **No more limit of four buildings.** Every building your rockets can bring down comes down, for the whole match. (Phones keep the
  limit. So do the collapses a track or its Wardens set off by themselves.)
- **Cheaper heaps.** Rubble you cannot see is not drawn, and from a distance it is simpler. Once a heap has settled, the pieces buried
  inside it are thrown away.
- **Several at once.** Buildings going down together take turns in the background, so they do not fight the picture for the processor.
- **Online:** 6.9.7 plays with 6.5 to 6.9.6. Rockets bring buildings down only offline.

## What's new in 6.9.6

- **A falling building is the building itself.** Its own walls, windows, lit rooms, floors and stairs crack and come down. It used to be
  swapped for a plain block with painted windows and curtains first.
- **What is inside falls too.** Boxes, barrels and bins tumble down with it. In the battle royale, its loot crates and guns land in the
  street. Doors, lifts and switches no longer hang in the air.
- **You are warned.** After the last rocket a building groans, shakes, sheds dust and sounds an alarm for four seconds. Near it, the
  screen says "WARNING! BUILDING UNSTABLE!"
- **Cheaper to watch.** The pieces go to the graphics card once and it moves them from there.
- **Dust and rubble in the battle royale.** A building there came down with hardly any dust and left no mound.
- **Online:** 6.9.6 plays with 6.5 to 6.9.5. Rockets still bring buildings down only offline.

## What's new in 6.9.5

- **Flowers no longer pop up in front of you.** They were only drawn within 24 m. Now they reach across the field, thinning out with
  distance, and each one grows in as you come instead of appearing.
- **Grass reaches 440 m**, up from 118. Blades and ferns grow in too. Doors, lifts, crates and loot are drawn from further off.
- **Draw distance slider** in Options > Video. 100% is everything, and it starts there. It moves grass, flowers, trees, the rooms inside buildings and small things
  together. Turn it down on a slow machine: 50% costs about what 6.9.4 did. In the console it is `opt_draw`.
- **The camera no longer flattens the grass.** Low behind you, it left a hollow that followed it about. Now the grass stands, and only
  the blades right at the lens go thin.
- **Online:** 6.9.5 plays with 6.5 to 6.9.4.

## What's new in 6.9.4

- **The gauntlet's lift carries you again, every time.** If you stood where it lands, it touched you and went back up, over and over. Now
  it slides you out of the way, lands beside you, and you step on. And in a second match on another track it could rise without
  you, its floor gone. Both are fixed on all three maps.
- **Falling buildings no longer stall the game.** The whole fall is worked out on a spare processor core and played back, and the graphics
  card is sent only what moves.
- **They come down like buildings.** Walls crack into jagged slabs of every size instead of squares, the building leans and breaks up as
  it meets the ground, dust rolls out from its foot, and it leaves a heap of rubble. `fx_collapse` in the console sets the pieces.
- **Online:** 6.9.4 plays with 6.5 to 6.9.3.

## What's new in 6.9.3

- **Nobody drops through the gauntlet's lift.** The dead did: their bodies fell through it as it moved. Lifts and doors now carry whatever
  lies on them, in the towers too.
- **No grass through the pavers**, round buildings or along the kerb.
- **Quieter cartridge cases**, about a third of what they were. `snd_cases` in the console sets them.
- **The gong is gone from pickups.** A gun is racked as you take it; anything else is a hand on leather and a latch. The game's other
  notes are softer too.
- **Online:** 6.9.3 plays with 6.5 to 6.9.2.

## What's new in 6.9.2

- **Buildings come down in pieces.** The walls break into panels, windows and all, and the floors into slabs. They fall from the bottom
  up, smash into each other and pile up on the street. Drive through the heap and it moves.
- **Your rockets can do it.** Four into the same building bring it down, from the car or on foot, and you are told when one more will
  do. Anyone inside goes with it. Up to four buildings a race. Offline only.
- **Ragdolls.** The dead fall the way they were hit: thrown by a shotgun, folded over a ledge, rolling down a hill. Their gun drops
  beside them. Cars push them about.
- A fallen building's rooms are gone too. Before, you could still walk on floors that were not there.
- The pieces and ragdolls are for Windows and Linux only.
- **Rooms no longer go dark as you walk up to a building.** They had been lit one way from afar and another within about 50 m. Now
  they are the same at any distance.
- **New windows** on the buildings you can't enter: blinds, curtains, nets and shades that glow at night, and shutters or steel bars
  at street level. The painted rooms with false depth are gone, and nothing appears behind the glass as you get close.
- **Sounds are recordings again.** Footsteps, hits, cartridge cases, falls, doors, lifts, crashes and menus had always been
  made by the game, and beeps still played over the guns' reloads. All of them are now recordings, a few takes of each. 48 can play at
  once, not 16, so a shot is no longer cut off in a busy fight.
- **Bots no longer pass through the gauntlet's lift.** They wait beside it, step on and ride it, and it goes back up rather than
  come down on someone.
- **Exhaust flames and rifle sights are no longer bent** by the heat haze.
- **Online:** 6.9.2 plays with 6.5 to 6.8.

## What's new in 6.8

- **New grass.** The fields are thick with it now, blade by blade, out to about 120 metres. Wind runs across it in waves, the sun shines
  through it, and there are wildflowers and seed heads. The hills are greener to match.
  - It parts round your legs, cars leave flattened tracks, and blasts lay it flat. It stands up again after a while.
- **Hide in it.** Crouch in the tall grass and bots cannot see you from more than 7 metres. HIDDEN shows on the screen when it works.
  Standing up or shooting gives you away.
- GRASS in the video options still sets how thick it grows, for slower cards. The new grass is for Windows and Linux only.
- **Online:** 6.8 plays with 6.5 to 6.7.

## What's new in 6.7

- **Real physics for brass and rubble** (Jolt Physics). Every gun throws out its cases. They bounce, ring, roll and pile up, and they
  scatter when you walk through them or a blast goes off. Bullets knock chips off walls and clods out of the ground.
- **Many more particles.** What a bullet kicks up depends on what it hits: earth, sand, snow, stone or metal. Blasts throw dirt.
  Dust hangs under the bunkers' lamps, and now and then a lamp spits sparks. There is pollen by day and there are fireflies by night.
- **Bent air.** The sniper's laser bends the picture round its beam, blasts send out a ring, and hot barrels and nitro shimmer.
- **Ray traced light in the bunkers.** Every lamp casts real shadows and its light comes back off the walls. It needs a card that
  traces, with ray tracing on in the options. Without one, the bunkers look as they did.
- **Wardens fight as a squad.** The bunkers' mini Wardens keep your head down, move from cover to cover, come round the side, throw
  grenades and talk on the radio. Lose them and they search for you.
  - They use their chainguns, here and in town. The barrels spin up first, so you get a warning.
  - Their lasers and the sniper Wardens' are hair thin.
- **Bots see and hear.** They see what is in front of them and hear guns and footsteps. Crouch to creep up on one.
- **Credits** after the start-up logo: who made what the game stands on. A key skips each.
- **Online:** 6.7 plays with 6.6 and 6.5. Cases, chips and the new light are for Windows and Linux only.

## What's new in 6.6

- **Three bunkers, three maps.** Every bunker on an island now has a map of its own behind it: amap3, spirit2dm1 and Grind. Each has
  its own sniper rifle, guards and Eye.
  - amap3 you still walk straight into. The bigger maps have a lift down.
- **Bunkers in battle royale.** They are locked, and some crates have a key. One key opens all three, and shows them on your map. Sniper
  Wardens always drop one. The ring still closes on you down there. Offline, solo and duos.
- **Forests, and bigger trees.** Small woods of coast redwoods, oaks and birches stand on open ground outside the towns, with
  ferns under them. Windows and Linux only.
- **Settings in files, and a console.** Press `~`. About a hundred numbers can be changed there or in the `config` folder, and changes to a
  file show at once. `maps.cfg` says which map is behind each bunker and which are in the gauntlet. See
  [docs/CONFIG.md](docs/CONFIG.md).
  - Type HJBGOD in free roam for god mode, or HJBALLSTUFF for that and everything you can carry.
- **Career and Champ are gone** from the track screen. Your level and its points are kept.
- **Fixed:**
  - A bunker door on Hilltop Heights, and others, looked like solid wall.
  - In spirit2dm1 the stairs sent you back to the door, ledges would not let you walk off, and unseen walls stood in the way.
  - Coming out of a bunker, your car, the fog and the rain appeared only at the door.
  - The space race, the portal and your car could be set off from the bunker under them.
  - On the water tracks' choosing screens, cars stood on the sea bed.
- **Online:** 6.6 plays with 6.5.

## What's new in 6.5

- **The bunkers hold the sniper rifle.** In free roam it is found nowhere else. Four mini Wardens stand guard over it, and the
  Eye watches from the roof of a room near it. Stay out of its sight, or shoot it: if it stares at you for two seconds the
  alarm goes, and more Wardens come running.
  - The Eye is gone from the islands, and so are the Wardens it sent.
- **Three bunkers on every island,** Bayside and Midnight Mile too. Where there is no hill to cut into, a bunker has a mound of
  its own.
- **A new map: spirit2dm1** ("awaiting resurrection") by Tim "spirit" Schaefer. It is in the gauntlet, and it is the base under
  Summit, Midnight Mile and Lagoon Loop. Its teleporters work.
- **Duos.** Battle royale in teams of two: you and a bot partner who jumps with you, keeps by you and goes for whoever shoots
  you. Each of you has the gauntlet once, and the last team standing wins. Offline for now.
- **Quicker in and round the bunkers.** The town over your head was still being drawn, and its grass grown again every frame
  when you looked out of the door.
- **Less popping.** The insides of buildings, their fronts and the trees keep their detail much further off, and room lights
  fade in and out instead of switching.
- **Fixed:**
  - A canopy opened off a roof cleared the fog in one frame. The fog comes down with you now.
  - The concrete pillar in the base that you could walk through is gone. It was the bunker's outside, drawn at the wrong end.
  - Someone standing right against you could push you into a wall in the base.
- **Online: everyone needs 6.5.** The islands have changed.

## What's new in 6.4.1

- **No more invisible Wardens in the base.** Mini Wardens on the grass above could punch you through the ground. Nothing on
  the island reaches you down there now. They stop and wait while you are inside, and you can see them through the door on
  your way out.
- **No way out through the walls.** The base's windows were not solid, and jumping at a wall or a pillar could pull you through
  it. Both are fixed, in the gauntlet too, and the bunkers' outer columns are solid. If you ever do end up outside, you are
  put back in the passage.
- **If you die in the base** you come back in its passage, not in the middle of the island.
- **Your own base.** Put a Quake 2 format map in a folder called `base` beside the game: `base.bsp` for every island, or
  `hilltop.bsp`, `summit.bsp`, `harbour.bsp`, `lagoon.bsp` or `twin.bsp` for one. The game finds a wall and cuts the doorway
  itself. [How it works](PLAYING.md#the-doors-in-the-hills).
  - Round its corners first, if you like, with the map painter (`fcf_texpaint`, Round corners): the base's panels run round a
    curve as one sheet.
- Plays online with 6.4.

## What's new in 6.4

- **Doors in the hillsides.** Concrete bunkers stand in the hills of Hilltop, Summit, Harbour Deep, Lagoon and Twin Isles.
  Walk up in free roam and the door slides open on to a passage, with an underground base at the far end: rusted steel, low
  light, good guns. Walk in, and walk out again, with no loading and no fade. The base is a real Quake 2 format map (BSP),
  and the game joins it to the hill whichever way the hill faces.
  - Offline free roam for now. The two flattest islands, Bayside and Midnight Mile, have none.
- **Real trees.** Trunks, branches and leaves in place of the old cones, in five kinds that suit each island, with simpler
  ones far off. On Windows and Linux; phones keep the old trees.
- **Doors and lifts on foot.**
  - A lift comes, and opens, for whoever stands in front of it. You don't have to find the button.
  - Doors are out of your way from the moment they start to open.
  - You can no longer climb through a building's back wall into its stairwell.
  - Glass offices keep the same windows from far off as close up.
- **Gauntlet:** a bot that steps on to a map's small lift finds its way back, instead of running at the wall.
- **Online:** the islands have changed, so 6.4 plays only with 6.4. Servers need updating too.

## What's new in 6.3

- **LAN games, hosted from the game itself.** Pick LAN GAME on the title screen (or press L). One player hosts a race, free
  roam, the battle royale or domination; everyone else on the same Wi-Fi or cable sees it in a list and joins. No server to
  run and no address to type.
  - It starts when everyone is ready, and lasts as long as the host is in it.
  - If it isn't in the list, the host's lobby shows an address the others can add under ONLINE.
  - Windows may ask the host to let the game through the firewall: allow it on private networks.
- **Put right:** when you watched a showdown, your hidden car's headlights stayed on in the road.
- **Online:** plays with 6.2.1 and 6.2.2. LAN GAME needs 6.3 to host, and to find a game by itself.

## What's new in 6.2.2

- **Simpler keys on foot.** H puts the IR goggles on and off. Press the number of the gun in your hand again to turn its
  scope's heat vision on or off; each gun remembers. On a gamepad: D-pad right and left. The U, J and L keys are gone, and a
  gun with a suppressor always uses it. Handedness is under Options, Sticks.
- **Medkits you can carry.** Up to three, used with 7 (D-pad down). At half health or below, one you pick up is used at once.
- **IR goggles point where you look.** Your head and the beam turn a little with the mouse, and the beam starts at the
  goggles, not at your feet.
- **You feel it.** Explosions rumble the camera, less from further off. Being hit tilts and sways the view for a moment, but
  never moves your aim. Shots that land close shake it slightly.
- **Rain fills the sky** from the plane, not only a circle round it.
- **Online:** plays with 6.2.1.

## What's new in 6.2.1

- **Longer battle royale rounds.** A match takes about eleven and a half minutes, up from eight. Most of the extra comes
  before the first two rings, so there is time to explore, and few people fall without finding a gun.
- **Loot boxes hum.** You hear one from outside its building. The hum gets louder and quicker as you get nearer, and a better
  box has a higher note.
- **The sniper rifle fires a laser,** each player's in their own colour. A shot to a chest with no armour on it can set it
  alight, and then the body blows up like a rocket. If it's you, you see it all, now and then in slow motion.
- **IR goggles are the only way to see heat.** With them, every scope and sight you use can see it too: U switches it.
  Legendary guns no longer bring their own. Their beam comes from your face now, and goes where it points.
- **Sniper Wardens.** One or two jet down onto the rooftops every minute or two and shoot at anyone they can see. Bring one
  down for its rifle. (Offline matches only.)
- **Cars you can wreck.** They bump and shove each other, run people over, take damage, catch fire and blow up. Get out in
  time, or you go with it.
- **Windows smash** in the walk-in buildings when shot, blasted or run through, and stay broken.
- **Lifts have buttons.** Press G to call one. Inside, choose the floor with the mouse wheel or Page Up and Page Down, then G.
- **The gauntlet's water moves.** Each pool ripples off its own walls when people, shots or blasts disturb it. Lava and
  slime hurt. Any water in your own maps does the same.
- **Put right:** rain falls where you are, not only round your car. Buildings no longer change with a jump as you drop in.
  Buildings with no power are dark inside only. Rails no longer cross the doorways of sheds.
- **Online:** everyone needs 6.2.1, servers too. It does not play with 6.1.

## What's new in 6.1

- **You can go into the buildings.** The painted-on windows are gone from the blocks, flats, painted houses, neon and glass
  towers: behind the glass are real rooms, on every floor, with stairs, a lift and a way onto the roof. Hundreds of them on
  each of the big islands, many with a shop at street level. Shops, sheds, cabins and container yards are as they were.
  - Rooms are lit by the day through their windows. Crates and drums inside can be knocked about.
  - Only the buildings near you are drawn in full, so the towns take less memory than before, not more.
- **The battle royale's loot is indoors.** One or two crates in a building. About a third have no power: pitch black inside,
  unless you have the IR goggles. On the biggest islands there are more buildings than crates, so some are empty.
- **Bots use the buildings.** They go in by the door, climb for loot, and come back out. A bot with a sniper rifle sometimes
  picks a hidden spot or a roof, waits there, and moves on when it's found.
- **A fairer battle royale.** Measured over 12 matches between bots:
  - The fog and falls take 3 people a match, down from 9.
  - 18% fall without ever having a gun, down from 27%.
  - The SMG and shotgun make 16% of the kills, up from 9%. The rocket launcher and sniper rifle make fewer.
- **How to play.** On the front menu, press Down or H: a lesson at the wheel, one thing at a time, and a page on each mode.
- **The editor shows which buildings can be used.** Press B for a colour over each plot.

## What's new in 6.0

- **Tracks load three to four times sooner.** On our test machine the average went from 3.7 seconds to 1.2. The islands are
  exactly the same ones.
- **The A12 Engine stands on its own.** The code is in layers now, and the engine uses nothing of the game's.
  - One include, `engine/a12.h`, gives you the engine without Fog City Fury.
  - `examples/island` is a small second game made that way, in 79 lines: a buggy, an island and eight lanterns. `make island`
    builds it. Start your own from there.
  - A test fails if the engine ever leans on the game again.
- **Every gauntlet map on one list.** On the battle royale's menu, press Enter on GAUNTLET MAP: the built-in maps and all of
  your own, each marked.
  - Your own copy of a built-in map (amap3 with new textures, say) is its own entry. Before, the row stuck there and never
    reached the maps after it.
  - Maps are found in the `gauntlet` folder by the game, in `~/.fogcityfury/gauntlet` (`%APPDATA%\fogcityfury\gauntlet` on
    Windows), and beside the game itself.
  - Online matches now use the built-in maps only, so both players in a duel are always in the same one.
- **Battle royale bots don't get stuck hopping.** A bot caught between a tree and a wall could stay there for minutes. It now
  finds its way out in a few seconds. Over a five-minute match on four islands, stuck bots went from 19 to 43 a match down to
  0 to 7.
- **A new website.** It is in `site/`, ready to copy to a web server.
- **The battle royale's menu counts right.** It said 25 players. A match has had 51 for a while.
- **For working on the code:** `make dev` builds the game in about a minute, half the time it took.

## What's new in 5.8.7

- **Set the gauntlet's map.** The battle royale's menu has a GAUNTLET MAP row: random, or any one map, from Grind, amap3
  and the maps in your gauntlet folder. The game remembers it. The map's name shows during a duel, and a map that can't be loaded says why.
  (Online matches still pick their own.)
- **Curved walls in the map painter** (`fcf_texpaint`). Press Round corners and click where two walls meet: the wall
  curves round into the next one, inside corners and outside ones.
  - Each curve is yours to shape: its size, how smooth it is, which wall's texture it carries or a texture of its own.
  - Or round every corner in the map at once. Players and bots walk into curves like any wall.
- **Textures that line up.** Bricks and planks carry on from one wall to the next and round the curves, as you paint or
  for the whole map in one press. Or move, turn and size a texture by hand.
- **Edits you can go on with.** The painter keeps your work in a small `.paint` file beside the map. Open the map again,
  or a new build of it, and it's all still there to change.

## What's new in 5.8.6

- **Paint your gauntlet maps by pointing and clicking.** `fcf_texpaint` (Linux) opens a built Quake 2 map in 3D, drawn
  as the game draws it, with the map's own lighting.
  - Click a wall, floor or ceiling and the whole of it is selected. Shift-click adds more.
  - Move the mouse over a texture to see it on the wall, and click to keep it. Right-click paints straight onto a surface.
  - One piece, whole wall, or everything with the same texture. Undo, redo, or back to the original.
  - It saves `yourmap_tex.bsp` next to the map. The map you opened is never changed.
  - Drop a map on the window, or pick from the list of maps it finds.

## What's new in 5.8.5

- **Vulkan works on Android again.** Phones that run the Vulkan version stopped at once with "The Vulkan renderer is
  missing a shader" and fell back to OpenGL ES, and the message came back after every update. The phone's Vulkan build
  was making its shaders slightly differently from the desktop's, so none matched the prebuilt set. It now makes the
  same ones. The gauntlet, Grind and amap3 included, runs on the phone.
- **Textures for the gauntlet's maps.** Grind and amap3 now have textures of their own instead of plain colours:
  - Grind: mine rock, rusty steel girders, tread plate, grates, ceiling panels, machines with lights, vents and lamps.
  - amap3: plank walls and floors, stone, riveted steel, windows, water and sky.
  - All of them are drawn by the game itself, so they add almost nothing to the download.
- **fcf_texturize, a texture builder for your own maps.** Run it on a built Quake 2 map (.bsp), or drag the map onto
  it on Windows.
  - It lists the map's textures and asks what each should be: rock, wood, stone, steel, grates, lights, windows,
    water, sky and more (`--materials` lists all 39).
  - It writes the new map ready for the gauntlet folder, plus a preview picture.
  - `--set` and `--plan` do the same from the command line or a file, and `--export` saves the textures as .tga for
    your map editor.
  - It's attached to this release for Linux and Windows. `make fcf_texturize` builds it.
- The gauntlet now says four guns lie in the arena, not two.

## What's new in 5.8.4

- **More to fight with in the gauntlet.** Each duel now lays four guns instead of two, no two of the same kind, each
  with its ammo, and two medkits. A bot that's hurt and armed goes for a medkit it can reach, unless the fight is right
  on top of it.
- **amap3 joins the gauntlet rotation.** It's built into the game beside Grind, so every copy of the game has both maps
  with no gauntlet folder needed.

## What's new in 5.8.3

- **Real recorded sounds.** The guns now fire with real recordings from the Free Firearm Sound Library: a 1911 for the
  pistol, an AK-47, a PPSh for the SMG, a Winchester Model 12 for the shotgun and a Mosin Nagant for the sniper.
  Explosions, punches, breaking car glass, the squelch and sparks of a body blown apart, the goggles' charge-up and a
  medkit's heal are recorded too. All CC0, credited in CREDITS.md.
- **Attachments come on better guns.** Suppressors and IR scopes no longer lie about as pickups. A rare or better gun
  comes suppressed, and a legendary one has an IR scope too. **J** and **U** still switch them, and a dropped gun keeps
  its attachments for whoever picks it up.
- **Night and weather.** Three battle royale matches in four are at night. The weather is mostly rain, fog or storm,
  only occasionally clear, and changes as the match goes on. The zone's rings give you a fifth more time.
- **Rounder goggles beam.** The IR goggles' cone sits nearly level, like headlights, and ends in a rounded curve.
- **The winner stands still to dance.** No more sliding around during the celebration.
- **Smarter gauntlet bots:**
  - They jump down off ledges and hop kerbs.
  - The duel's guns go where both fighters can walk to them.
  - A bot that can't reach its goal tries somewhere else.
  - Stuck bots find a way out, which helps on maps made with MAPGEN.

## What's new in 5.8.2

- **A cleaner holographic sight.** The glass is bigger and its frame is a thin pinstripe, about a third of the
  thickness it was, so there's more view and less sight.

## What's new in 5.8.1

- **Heat views read temperature, not light.** The IR scope and the IR goggles now see what's warm, like a real thermal
  camera, so they work the same by day or night:
  - The living glow white hot, and fallen bodies cool over a minute or so.
  - Cars are as warm as they've been driven: a running engine is warm, a car that was just driven hard is hot, and a
    parked one is cold.
  - Burning wrecks are hot and cool off.
  - Tarmac is warmer than grass and earth, and keeps its warmth at night.
  - Lamps and flames are hot. The sky and the sea are cold.
  - Faint outlines and grain show shapes.
  - Guns are lukewarm metal.
- **The IR scope's heat waits for your eye.** The heat fades in only once the scope or IR sight is fully up, not while
  you're still raising it.
- **The gauntlet closes** when the zone's second-to-last phase begins. Nobody new goes in, anyone still waiting for a
  turn is out, and a duel already under way finishes, with its winner dropped back in as before.

## What's new in 5.8.0

- **IR goggles.** A new pickup. Press **L** to switch them on and a cone of infrared sight reaches out from your eyes,
  the way you're looking, like a car's headlights at night. Everything in the cone shows in heat, and fighters in it
  glow white hot. The rest of the world stays normal, all in third person.
- **The goggles glow.** Whoever wears them has round lenses and a strap on their head, and the lenses glow red while
  they're on. Bots wear theirs switched on at night, so you can spot them coming.
- **Rare, but more at night.** Two pairs lie around a map, four on a night match. Crates sometimes hold a pair, and the
  fallen drop theirs.

## What's new in 5.7.3

- **A slimmer holographic sight.** The frame round the lens and the protective arch over it are half as thick, so the
  sight blocks less of your view.

## What's new in 5.7.2

- **Grind, a gauntlet map for everyone.** headshot's map Grind is now built into the game. Every player gets a
  gauntlet without needing Quake 2 installed, and the game draws its own textures on it.
- **A holographic sight you hold up to your eye.** Aiming with the holo brings the camera to your eye. The gun and
  sight sit in front of you, lit by the world: the hooded window, the arch over it, the base with its buttons, a red dot,
  and amber glass that warms and sharpens the view.
- **Heat only in the scope.** The IR scope's purple heat view and the white-hot bodies now stay inside the scope's
  circle. The world round it looks normal.
- **Night and weather in the battle royale.** About one match in four is at night. In offline matches the weather
  changes every two minutes or so: fog rolling in, rain, a storm breaking, the sky clearing.

## What's new in 5.7.1

- **Attachments come off.** Anything you pick up goes in your bag. **U** swaps your sight (holographic, IR, or none)
  and **J** puts the suppressor on or takes it off. The HUD shows what you carry. The fallen drop everything they had.
- **Rarer scopes.** About four holographic sights, three suppressors and two IR scopes lie around a map. Ordinary
  crates hold an attachment one time in twenty. The best crates still always have one, most often an IR scope or a suppressor.
- **The IR scope stays in heat** when a rifle's own scope comes up. Before, it went back to the normal view. Fighters
  glow whiter.
- **Gunfire only shows within 60 m of you**, on the map and on the compass.

## What's new in 5.7.0

- **Gunfire on the map.** Every shot marks the map for three seconds, so you can see where a fight is. A suppressed gun
  leaves no mark.
- **A compass.** A strip under the fog clock shows which way you face, with gunfire ticked on it in red.
- **Attachments.** Three new pickups in the loot and crates, and dropped by the fallen:
  - A **holographic sight**: a red ring and dot, and a little more zoom.
  - An **IR scope**: more zoom, and the world in heat. Cold things go black and blue, warm ones purple and orange, and
    fighters glow white hot.
  - A **suppressor**: your shots are a quiet cough and don't show on the map.
- **Airstrikes.** Every fifth kill in a row earns one. Press **B** to throw red smoke where you aim. Four seconds
  later a jet comes over and drops seven bombs along the line. Bots earn and call them too.

## What's new in 5.6.4

- **See-through silver armour.** Worn armour is now see-through silver that mirrors the sky and sun, with the weave
  caught in its sheen. It's clearer head-on and more silver at a slant. The body, the glass chest and the beating heart
  show through, even under the flak jacket. Pickups lying on the ground, and a helmet shot off, are solid silver.

## What's new in 5.6.3

- **`--log`** writes everything the game reports into `fogcityfury.log` beside the game: the graphics card, its
  driver's vendor and version, and any warnings. A Windows build has no console to show these, so this is the way to
  send them when something draws wrong on a particular card.

## What's new in 5.6.2

- **The flak jacket covers properly.** It now covers the whole torso front and back, the shoulders, and the backs of
  the upper arms down to the elbow. Under it the glass chest and the heart are hidden (and not drawn, which saves the
  work); take it off, or go without, to see them.

## What's new in 5.6.1

- **Armour.** Four pieces in the battle royale's loot and crates, dropped by whoever was wearing them:
  - **Flak jacket:** takes 70% of a body hit while it lasts.
  - **Helmet:** takes most of a headshot, and keeps your head on. A shot through it knocks it off.
  - **Kevlar pants:** take a quarter off body hits.
  - **Boots:** make you quicker on foot and in the shallows.

  Each piece is woven kevlar, shaped from the body itself and bending with it. The flak jacket leaves the glass chest
  and heart showing. The HUD shows which pieces you're wearing and how much of each is left.
- **The spine bends as one column.** It had been three rigid pieces that broke apart in a run.

## What's new in 5.6.0

- **Glass chests and beating hearts.** Every fighter's torso, waist to collar, is clear glass. Inside are a heart,
  its vessels, a steel spine and two brass cogs. The heart beats 56 times a minute when calm and up to 170 in a
  fight: every shot, hit and kill speeds it up, and it settles over about half a minute. It glows on each beat and
  stops after death.
- **Heads come off.** A killing headshot sometimes blows the head off (most sniper and shotgun headshots, over half
  with a rifle, fewer otherwise). The head flies off and rolls where it lands, the neck bursts into meat chunks,
  electric sparks and little cogs, and the body drops to its knees, sways, then falls forward flat. Grenade gibs get
  the same meat, sparks and cogs.
- **The fallen fall.** In the battle royale a downed fighter now lies where it fell for three seconds before the
  gauntlet takes it, instead of vanishing on the spot.
- The glass chest is drawn wherever bodies are bent on the graphics card (everything but `--cpuskin`); `--noglass`
  shows the solid body.

## What's new in 5.5.4

- **Every bot has the new body.** The animated body only had room for 32 fighters, a limit left over from 25-player
  matches. Since matches went to 51, bots 32 onwards and the jetski riders fell back to the old model. Now all of them
  get the new one.
- **The Bruiser, tidied.** Its tubes no longer balloon up close (each is one even diameter), the bull bar is a
  rectangular frame of square steel, the bumpers are crisp, the headlights are proper lamps with indicators, and the
  tailgate is flat and square with tail lamps on the corners. The Katana and Ripdog get the same cleaner tubes and
  bevels.
- **Jetskis ride over the harbour tunnels.** The tunnel's strip had counted as dry land for the jetski too, a wall
  across the water. Now you can cross wherever the sea is over the tube's roof.

## What's new in 5.5.3

- **The Stallion's wheels run true.** The model had its front wheels steered in Blender, and the importer kept one of
  them as it was, so every wheel sat toed out and wobbled as it spun. The importer now straightens a wheel onto its
  axle and measures it by its height. The Stallion is re-imported, and its body sits 2 cm lower, on its tyres as
  modelled. The other cars were already straight. A new test checks every car's wheels.

## What's new in 5.5.2

- **Every wall kind is photographed now.** Stone, plaster, steel and weatherboard join brick and concrete, from CC0
  Poly Haven scans: stone_brick_wall_001, large_sandstone_blocks, plastered_wall, beige_wall_001, rusty_metal_03 and
  wood_peeling_paint_weathered. Stone buildings are cut-stone or sandstone blocks; concrete ones are cast or
  plastered; houses are painted boards or smooth render. Each building picks one of the two. The rusty sheet and the
  peeling paint lie over the drawn ribs and board laps, so sheds still read as cladding and houses as timber. Each
  scan's largest stains are evened out so the tiling doesn't show. PC on high detail only, as before.

## What's new in 5.5.1

- **Photographed walls.** Brick and concrete buildings now carry real material scans (CC0: ambientCG's Bricks074 and
  Poly Haven's concrete_layers) on a PC on high detail: each brick's variation, worn mortar, stains and pores, with
  the scan's relief and shine. The building keeps its own colour, so the streets do too. More materials (stone, steel,
  weatherboard, corrugated iron, plaster, roofs) drop in with `tools/walltex.py`. Android and the 360 keep the drawn
  walls; `--nowallphoto` shows them on a PC too.

## What's new in 5.5.0

- **New car models, made in Blender.** The Stallion GT is your own saloon; the Katana RS (a low wedge with a wing), the
  Bruiser 4x4 (a pickup with a bull bar, light bar and snorkel) and the Ripdog (a wide rally hatch with a light pod)
  are built from code with a new kit (`models/carkit.py`), as the Ronin was. The Ronin, the Cubano and the Banana stay
  as they were. The cars drive as before.
- **Points and parts.** Campaign and career races pay points: more for a better place, and more the further on you
  are. Spend them in the **garage** (the row under the events on the campaign map): engine (top speed), turbo
  (pick-up), tyres (grip and turn-in) and gearbox and weight (pick-up and turn-in), in four stages each (street, sport,
  race, pro), for each car. Online races stay stock.
- **The field gets faster.** The AI racers' pace climbs through the campaign (0.93 in the first district, 1.05 at the
  finale) and the career's five races (0.95 to 1.05). Full parts are worth about a tenth off a lap: by the finale a
  stock car is that far behind. Free races are as they were.
- **MANIC is a time trial again.** It had been a plain race since 5.1.7 (a line of code had slipped into a comment).
  The same kind of slip had kept a track's place out of its world-cache key since 3.7.6: maps rebuild their cache once.

## What's new in 5.4.2

- **50 bots in the battle royale** (51 in the plane, you included). The gauntlet's queue holds six bots at most, so a
  match still ends in about seven and a half minutes; every bot finds its way and climbs ladders (the bots' path finding
  had room for 32).
- **Cars left anyhow.** Twenty cars across the island, most of them out in the fields and lots, at any angle; one in
  four somewhere near a road. Bots look further for one when they have a long way to go.
- **Parked cars no longer copy your braking and accelerating** (they kept your car's nose dip and squat).

## What's new in 5.4.1

- **Swimming is lighter and quicker.** A swimmer leaves a much smaller dent in the water (a third of a wader's push,
  smaller rings, none floating still), and swims about 15% faster at every pace.
- **Bots drive better.** They pick their way by what is clear ahead (walls, trees, water, drops, the map's edge),
  keep to the roads where they can, brake before things and for sharp turns, turn like a car instead of on the spot,
  and back out of a dead end before giving up. Over six test matches 38 drives in 54 got where they were going
  (7 in 60 before), and 14 ended stuck (53 before).
- **No more supply boxes floating in the sky.** The rooftop rooms were kept from the last world built, so the battle
  royale put its roof stashes in mid-air over buildings that weren't there (and left the new map's rooms out).

## What's new in 5.4.0

- **Proper swimming.** You float at the surface with your head out, riding the swell, with a breaststroke, or a faster
  crawl when you sprint (it uses stamina). Strokes splash and you hear them.
- **Diving.** Crouch (or look well down as you swim) to dive; under water you swim the way you look, jump takes you up,
  crouch down, and letting go floats you back up. An AIR bar shows your breath (about 22 s, more with the lungs you've
  earned); run out and the water hurts till you surface.
- **Climbing out.** Swim at a ledge you can reach and you haul yourself out; beaches you just swim in and stand up. The
  piers have a swim ladder down each side, so you can climb out onto the deck, or climb down into the sea.
- **Guns are put away in the water**, for everyone: no shooting, aiming or punching while swimming.
- **Bots swim too.** An armed bot goes into the water after someone swimming out of its reach, and a bot in the sea
  with nobody to chase swims for the shore (no more being washed ashore when it lands in the sea).

## What's new in 5.3.2

- **Vulkan on Android starts.** 5.3.1's Vulkan game stopped with "the Vulkan renderer is missing a shader": the
  Android build made its shaders' text a little differently from the desktop build (no ray tracing or HIGH code), so
  the prebuilt shaders weren't found. It now makes the same text; ray tracing stays off on phones without it.
- **A failed Vulkan try is forgotten on update.** A phone that fell back to OpenGL ES after a failed Vulkan start
  tries Vulkan again once the app is updated.

## What's new in 5.3.1

- **The Android APK is back** with Vulkan in it (5.3.0's Android build stopped on where SDL's Vulkan header is found on
  Android; that release has no APK). Everything in 5.3.0 holds: the Vulkan game where the phone's driver can run it,
  OpenGL ES elsewhere and after a failed try.

## What's new in 5.3.0

- **Vulkan on Android.** The APK now carries the game twice: with the Vulkan renderer and with OpenGL ES. On start it
  checks the phone's Vulkan driver (a Vulkan 1.3 device with push descriptors, as recent Snapdragon, Tensor and
  Dimensity phones have) and runs the Vulkan game where it can, the OpenGL ES one elsewhere. Vulkan costs the CPU far
  less per draw, and phones run out of CPU first. If the Vulkan game does not get five seconds drawn (a driver crash or
  hang), the next launch uses OpenGL ES, and keeps to it. Going to the background and back, and turning the phone, are
  handled. No ray tracing on phones.

## What's new in 5.2.3

- **Smarter bots.** Hit and hurt, or reloading with you near, a bot runs for a spot out of your sight (still shooting
  while it can see you), crouches there till it has reloaded or got its breath, then comes back out. Hurt and outgunned
  it breaks off sooner. An armed bot near a roof's stash climbs to it up the ladders.
- **Domination as a team.** Every second each side gives its bots roles: a defender on each flag it holds (two where
  you are at one), the rest at your weakest flag, a third of them at the next so you cannot stack one.

## What's new in 5.2.2

- **Swim in the sea.** Walk off a beach and past chest deep and you swim, as in the gauntlet's water (it used to stop
  you at a metre deep). Come down in the sea under a canopy and you swim ashore yourself.
- **Shoot from the air.** Falling or under the canopy, the gun in your hand fires, the way you look.
- **Cut the canopy.** Under the canopy, **space** cuts it away: it drifts off untethered, turns to TV static and goes
  out a block at a time. **Space** again opens a fresh one (and if you leave it, one opens itself near the ground).
  Falling off a roof or a boardwalk, **space** opens a canopy too.
- **Smarter on roofs:** a bot stuck on a roof with no way down goes over the edge on a canopy. Bots no longer aim
  their landing at the roof stashes, and they keep out of the deep sea.

## What's new in 5.2.1

- **Ladders and boardwalks lead somewhere.** Every ladder is now a route to a room on a roof: up it to a room on that
  roof, or up it and across a boardwalk to a room on the far roof. A concrete hut with an amber lamp over its door, the
  door toward the way you arrive. No boardwalk without a ladder up to it, no ladder onto a pitched roof, a crown or
  into a parapet, no room among the tanks and air-conditioning. In the battle royale each room holds a **roof stash**:
  a supply drop's loot and more (a legendary or epic gun, a rocket launcher or sniper rifle besides, armour twice, two
  medkits, rounds). Bots leave the stashes to whoever climbs.
- **Punch.** **Q** (PUNCH on a touch screen) throws a punch with whatever gun is in hand: the gun lowers, a jab or a
  cross by turns, the gun comes back up. The body now shows every punch (the animation library's jab and cross on the
  upper body, the legs carrying on), with the fists too. Bots that are right on someone punch as well.

## What's new in 5.2.0

- **Ray tracing alongside the rest of the frame (Vulkan).** On a GPU with a compute queue of its own (every Radeon
  from the RX 6000 series on, and most others), the ray tracing now runs on it at the same time as the graphics queue
  draws the shadow maps, the cube map and the reflections, instead of after them. The frame is recorded in a new
  order: the ray tracer's instances are gathered from the shadow pass's draws first (without drawing), the G-buffer is
  drawn, and the trace and denoise go to the compute queue; only the main pass waits for them. The picture is the same,
  pixel for pixel. F3 says **ASYNC COMPUTE** on the ray-tracing line when it is on. `FCF_VK_ASYNC=0` turns it off (the
  old order), `FCF_VK_ASYNC=force` splits the frame the same way on one queue (for testing). The log says which queue
  the ray tracing got.

## What's new in 5.1.10

- **Running is back to normal.** 5.1.9's feet on the gauntlet's stairs dropped the body to whichever foot was lowest,
  and running, one foot is always up in its stride: it dropped every stride. Now the body drops only for a lower floor
  under a foot (a step down, a slope), as before 5.1.9. And a knee bends for the floor only when a foot would really be
  in it (the ball of the foot had been taken as 3.5 cm up, and on a flat road a stride in five bent a knee for nothing).
- Going up a step the body eases up again, the knees taking it, instead of snapping up each stair.
- The feet still stand on the gauntlet's stairs and lifts.

## What's new in 5.1.9

- **Feet on the floor in the gauntlet.** On a Quake 2 map's stairs the body's feet went into the steps: the hips were
  lowered by the old body's legs, not the animated one's, and after each step up it was drawn still down on the step
  below. Now each foot stands on what is under its heel and its ball, the knee bending for the higher step, and the
  hips sink only as far as the lower foot needs. A foot 5 cm or more in the floor went from about 1 frame in 60 to
  about 1 in 1000. Riding a lift, you go up with it in the same step instead of a frame under its floor.
- **The radio plays in the battle royale.** A match runs as a showdown, and the showdown had kept its own song.
- **The radio finds its station.** `music/radio.txt` is looked for beside the game as well as where it was started
  from (a shortcut started it elsewhere); it is read again while the game runs, so a station added or changed plays
  without a restart; and a file Notepad saved (with a byte-order mark), or with a blank line or spaces before the
  address, works.

## What's new in 5.1.8

- **The camera stays out of walls** on foot, on the island and in the gauntlet. It now looks for everything solid
  (the Quake 2 maps' walls and the town's walls and props, not only the buildings' boxes), checks the edges of the
  view as well as its middle, pulls your shoulder in when you stand against a wall, and comes in at once when you
  turn or walk into one instead of easing in late. In a bot-played test it was behind something in 373 of 10,536
  frames on the island and 52 of 7,200 on a gauntlet map; now none, on all four maps.

## What's new in 5.1.7

- **Aiming is aiming.** From the hip a gun has a real cone: no more no-scoped headshots across the map (a hip-fired
  sniper is a guess). Down the sights is where the accuracy is. With a mouse, hip fire goes where your crosshair is,
  with no lock-on; on a pad the lock only takes someone near the crosshair, and a locked shot hits the body, never
  the head. Bots are the same: wild for their first second on you, steadier once they have tracked you standing
  still, and only a bot that has settled its aim can hit the head (bot headshots in a match: about 1 in 20 hits
  before, about 1 in 400 now).
- **Bots step back.** Too close, they no longer run rings round each other: they back off and come in again.
- **Rockets are back in races,** with the rocket crates, shields and the bots' rockets (the rampage mode stays gone).
- **Tidy chevrons.** The barriers' chevrons keep one even beat the length of each fence, instead of starting again at
  every post; and they show over the water now (the sea's surface had covered them).
- **Gauntlet ladders:** climbing a Quake 2 ladder is silent and you climb it hand over hand, gun away.
- **Battle royale cars are solid** on foot: no walking into one someone is in.

## What's new in 5.1.6

- **Ray-traced shadows the shape of the buildings again.** Since 5.1.4 the Vulkan build hands the ray tracer its
  ground in cells, and the buffer holds every level of detail stacked: the coarse copies of the hills stood above
  the ground and cast blobs. The ray tracer gets the finest ground only, as the shadow map does; RT High matches
  5.1.3's picture again.
- **Battle royale lobbies stay up.** The lobby flashed and you were back at the title, every time: the racing
  side's check for a dropped connection ran on the battle royale's lobby too (the same screen). And a lobby picked
  from the server list before its answer came is now joined as a battle royale, not a racing server.

## What's new in 5.1.5

- **A cheaper ray-traced denoise on Medium.** Medium traces no bounce, but the spatial denoise pass was still spreading
  a bounce that wasn't there; it now skips those taps — about half a millisecond a frame on an RX 7800 XT, the picture
  unchanged. Out-of-range lights are also rejected before the square root in the trace.
- **`--prof` shows the GPU too.** Alongside the CPU time per part of a frame, it now prints each pass's GPU time
  (timestamps round the passes) on the Vulkan builds, so you can see where the frame actually goes.

## What's new in 5.1.4

- **The Vulkan renderer culls the world.** The world is drawn in cells (as the Xbox 360 and phones already do): the
  cells outside the view are skipped, and neighbouring cells joined into one draw. The picture is unchanged — every
  cell at full detail, the PC's grass, the shop windows, the race barriers and the ray-traced lighting all kept —
  only the work the camera cannot see is dropped. On a fast card the win is modest (the frame is pixel-bound); on a
  weak one it is large. The OpenGL, Android and Xbox 360 builds are unchanged.

## What's new in 5.1.3

- **F3 tells the truth on Vulkan.** The Vulkan builds' F3 line now shows the whole frame's GPU time (timestamps
  round the frame's commands), and its CPU time no longer counts the wait for the GPU or the screen. Before, with
  vsync on, the CPU figure was the vsync wait (61 FPS, CPU 16.2 ms) and the GPU figure was the ray tracing alone;
  the ray-tracing line now says RT GPU.

## What's new in 5.1.2

- **Ray tracing in the Vulkan builds.** `FogCityFury-Vulkan-Linux` and `FogCityFury-Vulkan-Windows.exe` now have
  the ray-traced lighting (Low, Medium, High), running on the renderer's own Vulkan device. The OpenGL build's ray
  tracer had to hand its pictures across to OpenGL every frame; here there is one device and nothing to hand over.
  On a software Vulkan device the ray-traced High frame matches the OpenGL build's to within 0.04 per channel.
- Your GPU needs Vulkan ray queries (RX 6000 and later, RTX 20 and later); without them the presets say so and the
  game plays with ray tracing off.

## What's new in 5.1.1

- **The Vulkan renderer on Windows.** The release now has `FogCityFury-Vulkan-Windows.exe` beside
  `FogCityFury-Vulkan-Linux`. Both open the Vulkan loader your graphics driver installs when they start, so they
  need no extra files. Without a Vulkan 1.3 driver the game says so and points you to the OpenGL build.
- Still no ray tracing in the Vulkan builds: compare their frame rate against the OpenGL build with ray tracing off.

## What's new in 5.1.0

- **A Vulkan renderer (Linux, experimental).** The release now has `FogCityFury-Vulkan-Linux` beside the OpenGL
  build. It draws the same game through Vulkan 1.3: every shader is compiled ahead of time (`src/vk_shaders.h`,
  made by `make vk-shaders`), and the sea's ripple simulation runs as a Vulkan compute shader. On a software Vulkan
  device its pictures match the OpenGL build's frame for frame (tracks 0-6, night, medium detail, the title, the
  Quake 2 gauntlet level, the battle royale).
- **Not in it yet:** ray-traced lighting (the Vulkan build plays with ray tracing off; it moves onto this renderer
  next), and a Windows build. Compare its frame rate against the OpenGL build with ray tracing off.
- Build it yourself with `make vulkan` (needs the Vulkan headers and loader: `libvulkan-dev`). See docs/VULKAN.md.

## What's new in 5.0.7

- **Stairs sound like stairs.** A Quake 2 stair is 0.5 m. That was more than the old 0.35 m step down, so going down a
  flight was a fall and a landing thud on every stair, which sounded like a machine gun. Now you step down stairs on
  your feet. Footsteps also never play faster than one every 0.16 s.

## What's new in 5.0.6

- **Battle royale bots drive the cars they get into.** Since 5.0, a bot that got into a car just sat there: the car
  never moved and the bot never got out. Now it drives towards where it was going, or the circle, and gets out when
  it's close, stuck, under fire, or after 45 seconds.
- **No falling through Quake 2 maps.** On a gauntlet map you can't step into a spot with no floor under it at all,
  such as a gap in a wall the collision missed.

## What's new in 5.0.5

- **Ladders and lifts work in the gauntlet.** The Quake 2 map's ladders are climbed by pushing into them, as in
  Quake 2: pull away to climb down, jump to let go. Its lifts, doors and buttons now run during the battle royale for
  whoever is in the level. Duel bots take ladders and lifts on their way round the map. They finish a climb once
  started, and wait beside a lift until it comes down for them.
- **Nobody falls out of a gauntlet map for ever.** A duelist who goes through the floor is put back at the nearest start.
- **Battle royale bots no longer get stuck on buildings.** Off the walking mesh a bot feels ahead and goes round what
  is in its way. Running for the circle, or getting nowhere, it follows a map of the whole island in 2 m cells that
  goes round buildings, rocks, walls and water. The map is built a slice a frame, so there's no hitch. Bots give up
  on loot they can't get nearer to, along with anything beside it, and a bot caught fast in something is let out.
  Bots stuck in one place for 8 s dropped from 57-83 a match to 0-17.

## What's new in 5.0.4

- **Faster ray tracing at night, at full resolution.** The light through the fog now finds the few lamps that can
  reach each pixel's line of sight once, instead of weighing every lamp at every step, and takes four steps instead
  of six. It still averages over frames, so it looks as smooth.
- **F3 shows CPU time too**, so you can see whether the processor or the graphics card is holding a frame back.
- **Servers: four racing lobbies and four battle royale lobbies.** `deploy/lobbies.sh` now starts lobbies 1-4 as
  racing ("THADAV.COM RACING 1" ...) and 5-8 as battle royale with domination by vote ("THADAV.COM ROYALE 1" ...).
  `FCF_BR` sets how many are battle royale. The server's `--help` lists the battle royale flags, and a battle royale
  server no longer stops on a racing flag.

## What's new in 5.0.3

- **Ray tracing is lighter on AMD cards.** The traced lamp, neon and headlight light and the light through the fog
  no longer keep a big per-pixel table of every light (which AMD cards push out to slow memory). They pick their
  lights in one pass instead, with the same result, so High should run noticeably faster on cards like the RX 7800 XT.
- **F3 shows a frame timer:** frames a second and milliseconds, and with ray tracing on, the preset, the size it
  traces at and how long the GPU spends on it.

## What's new in 5.0.2

- **Race barriers.** Glowing green see-through fences with chevrons pointing the way the race goes run down both
  sides of every race in one clean line, two car widths (3.5 m) out from the kerbs, so the track is the track. They're
  solid and cut off every road, street and field that leads away. Where the road forks, the two inner fences meet in
  a point. Free roam and the battle royale have none.
- **The town looks like a town.** Narrow lanes run down the sides of the buildings and stop just past the last one.
  Every building stands on its own paving with a kerb, and everything else is the island's own grass. The stray
  asphalt patches, grey wash and lawn squares are gone, on every island.
- **The gauntlet is a queue.** Downed while a duel is on, you queue and watch it. When it ends, one fighter goes
  back in and one is out, and the next two in the queue fight. Nobody is turned away. Online duels can now pick up
  their guns, so they end properly instead of running to the time limit.
- **Smarter bots.** Bots land spread out over the island, loot before they fight, don't start fist fights, break
  off when they're hurt and outgunned, and don't all chase the same crate. Most are still standing a minute in.
- **Domination** is on foot: no cars, and you come back on your feet at a flag your side holds or at your start.
- **Fixes:** gauntlet explosions are no longer heard or felt in the city (and you hear the duel you're watching);
  "STUCK? PRESS R" no longer shows at full speed on gravel and rally courses; the minimap fits the course you're on.

## What's new in 5.0.1

- **Gauntlet bots know their way round.** The duel's arena gets its own walking map, made from the Quake 2 map's own
  rooms, corridors and stairs when it loads. Bots now go round walls, up stairs and through doorways to the guns and to
  you, instead of walking straight into the nearest wall. Most duels now end well before sudden death.
- **Guns only where you can walk to them.** The two guns are laid only at item spots you can reach on foot, not on
  ledges, crates or lifts.
- Quake 2 monsters in free roam use the same map (built from the level alone), and it no longer replaces the battle
  royale bots' map of the island while a duel is on.

## What's new in 5.0

The last version on this engine. The title now asks one thing: **RACING** or **BATTLE ROYALE**.

**Racing**
- **Three courses on every island.** The road, a gravel course out in the country, and a rally circuit on dirt with
  jumps. Pick one on the track screen's COURSE row. Gravel and dirt have a little less grip than tarmac; the tarmac
  runs through unbroken where they cross it.
- **Natural ground.** The town's paving and back lanes only where buildings stand; empty blocks are grass.
- **No guns in races.** No rockets, crates, shields or showdowns: just driving. Weapons stay in free roam and the
  battle royale.
- **A campaign with a start and a finish.** A short story the first time, six districts of three races each (road and
  gravel: top three; the rally: win it), the final race on the Space Ring, an ending, and NEW GAME on the map.
- The championship and the garage's career race the three courses too.

**Battle royale** (from Pub Dick's BG)
- **25 drop in, one walks out.** The plane, the canopy, loot crates and supply drops, the closing fog, cars, 24 bots.
- **Ammo in the shops.** Every street-level shop has a box of rounds on its floor.
- **Bots drive.** A bot with a long way to go takes a car, and gets out to fight.
- **The gauntlet.** Downed for the first time, you are not out: you wake in a 1v1 arena and wait. When the next player
  is downed there is a countdown, two random guns lie somewhere in the map, and the winner parachutes back onto the
  island. A timer runs: at 45 seconds it is sudden death, face to face with pistols; level at 90, both are out. Out for
  good, you watch the gauntlet's duels. The arenas are Quake 2 (.bsp) deathmatch maps you put in a
  `gauntlet` folder beside the game; none are shipped. With no maps there, downed is out.
- **Domination.** Two sides, three flags inside a ring, first to 300. Taking a flag lowers theirs and raises yours over
  15 seconds. Downed, you parachute back in six seconds later.
- **Scavenge.** Less ammo per gun and per box: keep looting. Bots loot before they fight.

**Online**
- **One server for everything:** `fogcityfury-server` runs races as before, `--royale` the battle royale and
  `--domination` domination. The server list shows which is which.
- **A proper lobby** for the battle royale: everyone there, who is ready, the clock to the drop, and votes for the
  island and the mode (the arrow keys).

Removed: heat, lines and rivals, "the city remembers", and the rampage mode.

## What's new in 4.6

- **Quake 2 is off for now.** The game no longer looks for a Quake 2, so there's no portal in the shop and no column
  of light over it. To turn it back on, start the game with `--q2 <your baseq2 folder>`, or set `FCF_Q2_FIND=1` to have
  it look in your Steam libraries as before.
- **When it's on: Quake 2's monsters, items and barrels.** Everything the map places is read from your own Quake 2
  with its own models and skins, animated: soldiers, infantry, gunners, berserkers, gladiators, tanks, flyers and the
  rest. They wake when they see or hear you, hunt you round the map, and fight each their own way (blaster bolts,
  shotguns, machine guns, rails, rockets, fists). They flinch when hit and fall when killed. Health, armour, weapons,
  ammo, keys and quad damage are picked up by walking over them; Quake 2's weapons become ours. Barrels explode when
  shot. The level's walls stop bullets and hide you. Killed there, you come back at the level's start.
- **Tests brought up to date** for 4.5.1's resolutions and 4.5.3's camera lens row.

See docs/QUAKE2.md. Nothing of Quake 2's is shipped: it is all read from your own copy.

## What's new in 4.5.3

- **A camera lens option** (Options, video page, CAMERA LENS). The chase camera's lens is now NORMAL by default, a
  little narrower than before, and the camera sits a little further back, so the car stays about the same size on the
  screen while the town round it looks bigger. WIDE is the old look; NARROW goes further.

## What's new in 4.5.2

- **Cars sit on wet roads.** In the rain the road mirrored the bright sky right under each car, so it looked like it
  was floating on a sheet of light. Under a car the water now reflects its dark underside.
- **Cars sit on the road.** Each car has a soft contact shadow round its footprint, so its wheels sit on the ground
  instead of over a small shadow in the middle.
- **Ray tracing works again.** The first 4.5.2 set two of its new shader values before the shader was in use. That left
  an error behind that the ray tracer took for its own, and it turned itself off ("NOT ON THIS MACHINE"). Fixed, and
  the ray tracer no longer takes another part's error for its own.

## What's new in 4.5.1

- **More screen resolutions.** The list had only widescreen 16:9 sizes. It now has 4:3, 5:4 (1280x1024), 16:10 and
  ultrawide sizes too: 800x600 up to 3840x2160.

## What's new in 4.5

- **Real rooms behind every window on the street, on every floor.** The upper floors used to show a painted picture of
  a room. Now every window facing a street has a real room behind it, all the way up: floor, ceiling, walls, a lamp,
  furniture, blinds and curtains.
- **You can walk into buildings again.** Some buildings had their ground floor's collision stored twice, and only one
  copy was removed for the lobby, so an invisible block filled it. Every copy goes now. Doors with a planter or a thin
  wall in front of them no longer get a lobby.
- **Lobby floors are clean.** The floor sits over every bit of ground in the room, its walls and doorway, so neither
  the ground nor grass comes through it.
- **No stray triangles in lobby corners.** Pieces of the rooms behind the windows above, and awnings and signs, that
  reached into a lobby are removed.
- **No more blue rooms.** The interiors' textured surfaces shared a material number with the space track's planet, and
  took its blue glow of air round the rim wherever they stood. Lobbies and shop interiors are now lit only as rooms.
- **Rooms survive a restart.** The track cache didn't keep the rooms, their doors and stock, or the lobbies, so a town
  loaded from the cache had its rooms lit as outdoors. It keeps them now (cache format 12).
- **No invisible ladders.** A town built again kept the last town's ladders: you could climb where none stood.

## What's new in 4.4.1

- **Lobbies have a proper floor.** Where the ground rose inside a building it showed through the lobby's floor, grass
  and all. The floor now sits over the highest ground in the room, and no grass grows indoors.
- **Lobbies are no longer blue and speckled.** Their walls were treated as half outdoors, so the sky's blue, the sun's
  shadow map and the ray tracer's noisy guesses showed on them. A room's own walls now count as fully inside: lit by
  its lamps and light probes, a warm white.

## What's new in 4.4

- **Every building has a ground floor you can walk into.** Offices and blocks of flats have a lobby behind a door on
  the street: a reception desk, sofas, plants, lift doors and ceiling lights. Warehouses have a hall with pallet racking
  and crates. On Fog City's main track that is over 150 rooms. They are solid to walk round, bots can find their way
  in, and they are lit and sound like rooms.
- **Light probes indoors.** Each room near you keeps four light probes that hold the light of its lamps bounced off
  the floor, walls and ceiling, and the daylight coming in through its front. Rooms are lit softly from them, at every
  ray tracing setting. On High, the traced bounce light takes over.
- **A new sound engine.** Where you stand changes how things sound: a shop is a small bright room, a tunnel a long
  echoing hall, a street between buildings gives a slap of echo, open ground is dry. Shots and engines behind a
  building come through quieter and muffled. A sound to one side reaches your far ear a fraction later and duller. The
  music dips a little under loud gunfire, and the mix is levelled so a fire-fight doesn't turn to mush.
- **Enemies climb ladders.** Bots on foot now find their way onto rooftops by ladder and back down again.
- **Three new jetski tracks:** Storm Point, Coral Lagoon and Harbour Dash, each about 1.6 km. With Marine Mayhem
  that makes four.
- **Fixes.** The faint stripes on interior walls (the distant shadow map) are gone, in the shops too.

## What's new in 4.3

- **Jetski jumps work on sand bars.** On a water track every jump is now a jetski jump. A jump placed on a sand bar
  used to turn into a road ramp, which jetskis ignore.
- **Jetski jumps stand out of the water.** A jump's top used to sit just under the surface, with the rest of it below,
  so only the tip showed. Now its foot is just under the water (or on the sand) and it rises its full height out of the
  sea. In the editor, a jump's depth is now how far its foot sits under the water.

## What's new in 4.2

- **High ray tracing no longer looks worse than Medium.** High adds traced bounce light. It used to be added on top of
  the game's own fill light, which lifted every shadow and made the picture flat and milky, and it was filtered like
  sharp lamp light, so it shimmered. Now bounce is soft light of its own: traced at a quarter of the pixels each frame,
  averaged over many more frames and spread widely across each surface. It replaces the fill light instead of adding to
  it. High keeps Medium's contrast and adds gentle light reflected off sunlit walls.
- **Curved and sawtooth warehouse roofs no longer flicker,** with or without ray tracing. Each roof panel was drawn twice
  in the same place, and the two copies fought over every pixel.

## What's new in 4.1

- **Shops have real interiors.** Most shops on every track now have a proper interior: a grocer, a café, a hardware
  store or a boutique, sized to fit the shop. Each has textured floors and walls, stocked shelves, counters and tills,
  tables and chairs, clothes rails, a drinks fridge, and a stock room at the back.
- **Interiors are lit as rooms.** Inside, light comes from the shop's lamps and through its windows, and the outdoor
  fog and haze stay outside. Your eyes adjust a little when you step in.
- **Things to do inside.** The stock-room door swings open as you walk up and shuts behind you. A light switch by the
  entrance turns the lamps off and on, and the crates and drums in the stock room can be knocked about.
- **Less ray tracing flicker.** Roofs and walls seen at a shallow angle no longer flicker as you walk past.
- **Make your own interiors.** Interiors are glTF (`.glb`) files, the standard format Blender exports. See
  `docs/INTERIORS.md` for how to make one and add it to the game.

## What's new in 3.9.15

- **Quake 2 levels no longer show rainbow noise.** Maps that were never run through Quake 2's lighting step have no
  baked light. The game used to read random data as light for them. Now those maps show evenly lit, as Quake 2 itself
  shows them, with gentle shading so the shapes still read. Lit maps keep their real lighting.

## What's new in 3.9.14

- **Much less ray tracing noise.** The denoiser now smooths across the picture as well as over time. It averages each
  pixel with its neighbours on the same surface and stops at edges, so walls, shadows and your body lose the speckle
  without going blurry. It helps most on buildings close up and on anything that has just come into view.

## What's new in 3.9.13

- **Physics objects.** Wheelie bins, wooden crates, oil drums and roadworks cones now stand around town. Drive into
  them and they fly, tumble and roll. Walk into them on foot and you shove them along, sometimes knocking them over.
  Explosions throw them, and shots knock them.

## What's new in 3.9.12

- **Everything that looks solid is solid on foot.** You can no longer walk through houses' pitched roofs, front steps
  and bay windows, lamp posts, sea walls or wreckage. You can climb onto them and stand on them like the rocks.
  Leaves and plants can still be walked through.
- **Quake 2 levels are easier to load.** A `.bsp` dropped next to the game loads with no flags. Steam libraries on
  other drives are found too.

## What's new in 3.9.11

- **No more hunting for the Quake 2 portal.** A tall pink column of light now rises over the shop that has the portal.
  You can see it from anywhere on the track, and it's only there when the game finds your Quake 2.

## What's new in 3.9.10

- **Quake 2 levels work now.** Doors open as you walk up to them, and buttons open the doors they're linked to.
  Locked doors stay shut and show their message. Lifts carry you up, and triggers fire.
- **You can swim** in a level's water: crouch to dive and jump to come up. The water is see-through.
- **The level's own lighting** now lights you and your weapon, as well as the walls.

## What's new in 3.9.9

- **A portal into Quake 2.** Walk into the first shop and a small portal waits inside the door. Step through and you're
  in a Quake 2 level: its textures and its own baked lighting, solid underfoot, with stairs to walk up and blocks to
  jump on. Another portal behind you at the start brings you back to the shop. Doors are drawn but not working yet, so
  you can walk through them.
- **It uses your own Quake 2.** The game doesn't include any Quake 2 maps or textures. It reads them from your copy's
  `baseq2` folder, found by itself in the usual Steam places or set with `--q2 FOLDER`. Pick a map with `--q2map NAME`;
  the default is `base1`. A single `.bsp` dropped into `baseq2/maps` works too. If no Quake 2 is found, there's no
  portal. Maps from the original game are read; the 2023 remaster's aren't yet.

## What's new in 3.9.8

- **Rocks are solid, and you can climb them.** You can no longer walk through rocks on foot: you bump into them and slide
  round them. Small ones you step up onto. A jump or a mantle gets you up onto bigger ones, where you can stand. It
  follows the rock's real shape, not a box.
- **Tree trunks are solid on foot.** Cars still pass through them as before, so the racing is unchanged.
- **Under the hood: a triangle collider.** It works alongside the old boxes and ground, so anything shaped by triangles
  can now be made solid. It's the first step towards walking around arbitrary levels.

## What's new in 3.9.7

- **High ray tracing is clean.** Your body moving in front of the camera kept wiping the image's smoothing and rebuilding
  part of the scene every frame. It's now updated in place, so high settles like it did before the new body arrived.
- **Ray tracing on Windows.** The Windows build has ray tracing now, like Linux. Without a Vulkan driver it falls back
  to the shadow map.
- **The jetski rider sits properly.** Down on the seat, leaning forward, feet in the footwells, knees bent and hands
  closed round the handlebar grips. With a gun out, the right hand holds it and the left keeps the bars. It used to
  float above the seat with the hands short of the bars.

## What's new in 3.9.6

- **The grenade launcher is now a rocket launcher.** It fires a rocket straight and fast with a smoke trail, at whoever
  you're locked on to or wherever you aim, with the same big blast.
- **One stash of rockets.** On foot, your rocket launcher fires the car's rockets. Fire them from the car or on foot and
  they come off the same count, and crates and pickups top up the same count, up to what your level holds. Get out of
  the car with rockets and the launcher is in your hands.

## What's new in 3.9.5

- **High ray tracing is clean again.** In 3.9.4 it had gone noisy, because sending your body to the ray tracer every
  frame threw away its smoothing each time. The body now goes over as a moving object and the picture settles as before.
- **A natural carry when you run.** The arm hangs by your hip and swings with your stride, and the gun hangs from your
  hand, muzzle forward and down. It used to ride up across your chest at odd angles.
- **Ladders both ways.** Walk off a roof's edge at the top of a ladder and you climb down it, then step off at the foot.
- **Shop doorways are open.** The stone base along the older buildings used to run straight across their shop doors.
- **The town's ground is laid out properly.** Tarmac only on the backstreets and lanes, a kerb along every edge, a
  footpath along the streets and round every building, and grass on the empty lots. Streets no longer run under
  buildings, and the random cobble and grime patches are gone. (Not on the Xbox 360, which keeps its own ground.)

## What's new in 3.9.4

- **Proper weapon handling.** Fighters now hold their guns the way people do. Standing or aiming, the stock sits in the
  shoulder, the right hand wraps the pistol grip and the left hand is palm-up under the handguard, fingers round it.
  When you run, the gun drops into the right hand by your side and the left arm swings free; stop and both hands come
  back onto it. The pistol is held out in two hands, and the launcher rests on your right shoulder.
- **Hands that grip.** The mannequin's fingers now curl. Before, they were flat paddles.
- **Elbows the right way.** The arms bend down and out from the body instead of folding backwards.
- **Your whole body casts a shadow.** With ray tracing on, you used to cast only the gun's shadow.
- **The head follows your aim.**
- **Ladders and rooftop boardwalks.** Up to 90 ladders on building sides per district: walk into one and hold forward
  to climb, then step onto the roof at the top. Jump to let go. Up to 30 plank boardwalks with rails join rooftops of
  matching height across the gaps between buildings.

## What's new in 3.9.3

- **Real strafing and backpedalling.** With Quaternius' Pro animation pack (CC0), the jog and the crouched walk now
  go eight ways round: forward, back, left, right and the diagonals. While you aim, your legs step the way you're
  actually moving and your chest stays on the target, blending smoothly between directions. Sprinting and walking stay
  forward, and anything off to the side uses the jog.
- **Two ways to go down.** Some fighters fall one way and some the other.

## What's new in 2.9.9.14

- **Real engine sounds.** Every car has its own engine, synthesised: the Stallion's lopey V8, the Katana's screaming
  turbo four, the Bruiser's deep truck V8, the Ripdog's warbling turbo five, the Ronin's high-revving little four.
  You hear the cylinders fire (sharper under load), the exhaust's rumble and rasp, pops and crackles when you lift,
  the turbo's whistle and hiss, a cut on each upshift, and the limiter. The three nearest other cars are heard too:
  louder close by, panned left or right, and pitched up coming at you and down going away. The AUDIO page's ENGINES
  volume sets it.

## What's new in 2.9.9.15

- **Rockets hurt, they don't just wreck.** A rocket takes 30% of a car's health and knocks it about; one into a car
  with 30% or less left wrecks it. The same for you, the bots and online (your health shows online once you're hit).
- **Crates come back.** A rocket crate you take is back 3 seconds later, not next lap.
- **Wardens get restless.** Once a Warden has misfired, it turns its cannon on a building near it every 20 to 40
  seconds and fires. The building comes down while there's a collapse to spare; after that the roof just blows.
- **The bots fight back.** A bot with its rocket goes for a mini Warden ahead of it before any car, and has a go at a
  big Warden close ahead when there's nothing else (in races; in free roam the minis are still yours to fight). Each bot has a shield a lap and gets it up against about half
  the rockets coming for it.
- **Editor:** mini Wardens set off after another moment (a Warden's hit) no longer vanish when you click away.

## What's new in 2.9.9.16

- **A sea with real waves.** Four long swells, the longest 115 m, roll in from the open sea. Their crests come to
  points and their troughs are broad, the way real swells are. They grow the further out you look, so the sea heaves
  to the horizon, and a storm makes them far bigger. Each track has its own size of sea (Twin Isles, open water all
  round, the biggest); a track file's `waves` line sets it (0 to 3). Boats, wrecks and anything else afloat ride them.
- **Run them down.** A mini Warden on the road in a race goes down under a car doing more than 25 km/h, yours or a
  bot's. No flowers lost: that's free roam's rule.

## What's new in 2.9.9.17

- **The desert.** A new track, **Dust Bowl**: sun-baked sand and dunes, red rock on the slopes, saguaro cacti where
  the trees would be, and the town in ruins: walls broken off short and burnt black at the break, stubs of wall
  standing up, empty holes where the windows were, rubble at their feet. Dust devils wander the open sand, spinning
  dust up in tall funnels (for looks: they touch nothing).
- **Any track can be a desert:** a track file's `theme desert` line does it.

## What's new in 2.9.9.18

- **Two new cars, open from the start:** the **BANANA RACER** (slippery when ripe: quick, light, a bit loose) and
  the **CUBANO GT** (the big smoke: a giant cigar, its tip glowing). Both original, made for the game.
- Their tyres have proper sidewalls.

## What's new in 2.9.9.19

- **The ice.** A new track, **Frostbite**: two snowbound islands and a frozen channel, snowy pines, snow on the roofs
  and snow falling.
- **Polar bears.** They lumber out beside the road ahead of you and lob big ice cubes at where you'll be. One that
  hits spins you out (a shield takes it); about a quarter land. A rocket knocks a bear out, and so does driving into
  one, though that costs you most of your speed.
- **Any track can be ice:** a track file's `theme ice` line does it.

## What's new in 2.9.9.20

- **The Sand Elemental.** On a desert track (Dust Bowl), a giant of packed sand and grey rock rises out of the sand
  beside the road ahead of you, waist-deep, dust pouring off it. It smashes the ruins beside it down with both
  fists, and hurls grey boulders at where you'll be: one that lands takes a quarter of your car and most of your
  speed (a shield takes it). Rockets wear it down until it crumbles back into the sand; leave it behind and it sinks
  away, to rise again further on.
- **Sand minis.** The desert's minis are small sand elementals with rock heads and glowing eyes. They come out by the
  road and throw rocks that dent your car. Rockets or your bumper put them down.

## What's new in 2.9.9.21

- **The desert and the ice come with the game.** The first time it runs, the game puts **Dust Bowl** (the desert,
  with the Sand Elemental) and **Frostbite** (the ice, with the polar bears) into your tracks folder: they're on the
  track screen after the built-in tracks. Delete one and it stays deleted.
- **Xbox 360: tracks.** The 360 has Dust Bowl and Frostbite from inside the game, and now keeps the tracks it races
  online, like the other platforms (beside its save file, listed in `fcf-tracks.txt`).
- **The Banana Racer sits right:** upright and centred over its wheels, tips curving up (it was lying on its side).

## What's new in 2.9.9.22

- **People on foot move like people.** Their bodies are one smooth surface now: each arm is one piece from shoulder
  to glove, each leg one from hip to boot, and they bend like skin at the elbows, knees, shoulders, hips and neck
  (it was separate parts, hinged, with caps at the joints). Every move they had (running, sprinting, crouching,
  sliding, rolling, mantling, jumping) bends the new body. Same suit, stripes, gloves, boots and helmet. (Xbox 360:
  the jointed bodies, for now.)
- **Releases from your phone:** the Actions tab's Run workflow button publishes the newest version (it said v1.31).

## What's new in 2.9.9.23

- **The Sand Elemental, alive.** It's one body now, of packed sand and grey rock, with a skeleton inside: it bends at
  the waist, its arms bend at the shoulders and elbows, its head nods. It rises with its fists breaking the sand
  first; it wades through the dunes towards the ruin it means to smash, rolling from side to side as it goes; it
  raises both fists, bent back, and brings them down; it winds its arm right back and hurls. Darker than the dunes, so
  it stands out. Great rounded shoulders, broken plates of rock on its chest, a lumpy stone head with a heavy brow over
  its glowing eyes and a jutting jaw, and real hands: broad palms, thick stone fingers, curled. (Xbox 360: the blocky
  Elemental, for now.)

## What's new in 2.9.9.24

- **Eyeball Nate.** In free roam, every so often one heaves itself up out of the sand in front of you with a puff of
  sand and a growl: a great veined eye with a slit pupil, a spiked rim, its tentacles writhing. It turns to watch you
  wherever you go, growls if you come close, and after a while sinks back down. On desert sand, or a beach anywhere
  else. A rocket pops it; drive into it and it ducks back under. (Xbox 360: its tentacles hold still.)
  Eyeball Monster model by Nate_003 (nate-003.itch.io).

## What's new in 2.9.9.25

- **Real guns.** On foot you carry real-looking guns now, not boxes: a Makarov pistol, an AK-47 with its wooden
  furniture and curved magazine, a Suomi KP submachine gun and a pump shotgun. Your right hand on the grip, your left
  under the AK's handguard, on the Suomi's stock and on the shotgun's pump. Models from the Free CC0 Guns &
  Explosives Pack by 3dmodelscc0 (3dmodelscc0.itch.io), public domain. (The rocket launcher is as it was.)

## What's new in 2.9.9.26

- **Crouching fixed.** Going down into a crouch (or getting up), a leg could swing a whole turn round at the hip. It
  was the sum that finds where the foot goes: with the foot right under the hip it could answer a full turn instead
  of none. It always could; the smooth bodies made it plain to see.
- **Stand on either side of the screen.** Options, CONTROLS: ON FOOT, YOU STAND: LEFT OF SCREEN (the camera over your
  right shoulder, as it was) or RIGHT OF SCREEN (over your left). You still hold the gun right-handed; aiming down the
  sights follows the side you pick.

## What's new in 2.9.9.27

- **The AK has a scope.** Raise it (aim down the sights) and you look through it from your own eye, close in. The
  glass bends the picture toward its edge, the colours part there, light catches in a thin bright ring at the rim, the
  coatings tint it and throw faint ghosts, and the tube's shadow creeps in on one side as you turn, move and breathe.
  Round it sits the eyepiece in 3D (a machined lip, the black body, a ridged rubber cup), and past that the world is
  out of focus. A fine crosshair with thick posts, a red dot that brightens on something you'd hit, and the range.
  Raising it is one smooth move: the camera glides from over your shoulder up into your eye as the zoom comes in
  and the scope arrives at your eye; lowering it glides back.
  The pistol, SMG and shotgun still aim over your shoulder.
  On the 360 the scope is plainer (the bent glass, its rim light, the eye's shadow and a lit eyepiece; no colour
  fringes, ghosts or blurred world round it), as the full one is too much for its pixel shaders.

## What's new in 2.9.9.28

- **Snipers on the roofs in free roam.** Now and then (the first after about half a minute, then a minute or so
  apart) one or two mini Wardens turn up on a roof near you, mostly the way you're looking: "SNIPER ON A ROOF".
  On foot, a red laser finds you before each shot. Break their line of sight or run across it and the round
  misses. Shoot them off the roof, or leave: they jet away after a couple of minutes, after a minute if you stay in
  the car, or once you're 200 m off. Three at most at once. Offline, on the town tracks, and not where a track turns its roaming minis off.
- **Look up.** On foot you can look up to about 83 degrees, nearly straight up (a controller could only look a
  few degrees up before, a mouse 60). The camera moves out over your shoulder as you look up, so it stays above
  the ground and you see the sky, not your arm. On a touch screen, hold your aiming finger near the top or bottom
  of the screen to tilt the view.
- **360 shaders are checked before they reach the 360.** The tests now run the 360's own shader compiler (xsdk's
  xsc) on every 360 shader and print each one's registers out of 64. The AK's scope on the 360 now bends the
  picture without an extra texture read, so its post shader is back to 58 registers, the same as 2.9.9.25. New
  models need no shader work. `xenon/PORT.md` has the rules.

## What's new in 2.9.9.29

- **A sniper rifle.** Weapon 6, from the CC0 guns pack: a bolt-action rifle with its own scope, twice the AK's power.
  It hits hard (a body shot nearly kills, the head does), slowly, with a big kick, at full damage out to 240 m: take
  a rooftop sniper off its roof from the street. It unlocks at seven keys; it's in a rampage's ring too; bots that
  pick it up keep their distance. Key 6 picks it.
- **Hand grenades.** G on a keyboard, the D-pad's up on a controller, NADE on a touch screen: a grenade (the pack's
  frag grenade) thrown where you're looking. It bounces off the ground and walls and goes off 2.4 s later with the
  grenade launcher's blast. Carry three at most; free roam gives you two once you've a gun, a box of rounds adds one,
  and a showdown starts you with two. The count is on the weapon panel.
- **A proper polar bear.** The ice tracks' bears are one smooth body now, not boxes: thick fur, a snout and black nose,
  round ears, legs that bend. It walks on its diagonals and rears up on its hind legs to throw its ice cubes.
- **Skinning on the graphics card.** People on foot, the Sand Elemental and the polar bear are each sent to the
  graphics card once; each frame only their bones go, and the vertex shader bends them. So the 360 has the smooth
  bodies now too, at any distance, and a crowd costs no more than rigid figures did. (`--cpuskin` is the old way.)
- **Touch: AIM and NADE buttons.** AIM (beside JUMP) toggles aiming down the sights, so the AK and the sniper scope up
  on a phone too; while aiming, your finger turns the view and FIRE fires. NADE throws a grenade.
- **Switch shoulders as you play.** H on a keyboard, the D-pad's right on a controller: you to the other side of the
  screen (saved, as the controls page's setting). On foot, the D-pad's up is now a grenade; RB still changes guns.

## What's new in 2.9.9.30

- **Harbour Deep has left the track screen.** Dust Bowl, the desert, races its roads now. Your keys and best laps on
  every other track stay where they were. (The Harbour Deep remix sample is gone from `tracks/` too.)
- **The AK is automatic.** Hold the trigger: about 600 rounds a minute from a 30-round magazine (60 carried), each
  round lighter than before. It kicks like an AK: every round climbs the view a little and wanders side to side, so a
  long burst walks up off the target; short bursts, crouched or down the sights, stay on it.
- **The scopes zoom less.** The AK's is 2.5 times, the sniper's 5 times (they were about 6.7 and 13).
- **Proper gun sounds: real recordings.** Every gun fires its own recorded round, from Snake's Authentic Gun Sounds
  packs (free, credited in `sounds/README.md`): the AK a 7.62x39, the sniper a 7.62x54R with the Mosin's bolt worked
  after it, the pistol a 9mm, the SMG the same round dry, the shotgun a 20 gauge and its pump. Each gun's reload is its
  own (the magazine out, and in), it racks as you bring it up, and an empty one clicks dry. They come from where the
  shot was: louder and on that side, duller far off. Built into the game (all platforms, the 360 too); `--gunsounds dir`
  writes them out as WAVs.

## What's new in 2.9.9.31

- **No stray rockets in free roam.** The AI cars carry no rockets in free roam (they aren't racing you: bunched up at
  the start, they fired at each other and the rockets flew on into empty buildings). In a race they still get theirs,
  and now only fire with a clear line to the car they're after, not through a building.

## What's new in 3.2

The first two stages on the road to 4.0 (the plan is in `docs/ROADMAP.md`). Nothing looks different; tracks load
faster, and the machinery for a streamed city is in.

- **3.1: a job system.** The game can spread work over all the machine's cores (`src/jobs.h`): one worker a hardware
  thread, on the Xbox 360 five workers each pinned to its own. First use: building the world when a track loads (the
  island's shape, the road stamped into it, the ground's mesh, the ground texture) runs in bands on every core. The
  world comes out the same bytes on one thread or eight; a test checks that on three kinds of track, and that a race
  on it runs the same. `--threads N` sets how many (1: none).
- **3.2: wide maths.** `src/simd.h`: four floats at a time from one source, which the compiler turns into SSE on a PC,
  NEON on a phone and VMX on the 360. First use: the terrain's noise, four octaves in one go. The same bytes as the
  plain maths (`--nosimd`); the same test checks it. Particles' drag is worked out once a frame, not once a particle.
  On the 360 the noise's whole-number multiplies stay one at a time (VMX has no 32-bit multiply; what the compiler
  built in its place stops the Xenia emulator).
- On the two-core test machine a track's world builds roughly a quarter faster (about 145 ms, from about 190).
  Machines with more cores should gain more; the 360's gain is not measured yet. A frame's own CPU work was already tiny, so frame rates don't change: on the 360 that is the pixel shaders'
  job, next on the plan.

## What's new in 3.3

- **The 360's sky costs a quarter of what it did.** The sky is drawn over the whole screen every frame. The space
  track's stars and nebula were a branch inside its pixel shader, and the 360 runs both sides of a branch on every
  pixel, so every track paid for them: 215 instructions and 5 texture reads a pixel. The space sky is now a program of
  its own (`skyspace`), and the plain sky is 56 instructions and 1 texture read. Nothing looks different. (The frame
  rate this buys on a console is not measured yet; your earlier test had the sky alone at about 20 frames a second.)
  The tests keep the plain sky short from now on.

## What's new in 3.4

- **A DETAIL setting: HIGH or LEAN.** On the VIDEO page (the tenth row), kept in your settings. HIGH is where the
  new graphics go from here on; LEAN is the game as it was, and is what the Xbox 360, phones and the web version
  always use (they show "LEAN (THIS MACHINE)"). A desktop starts on HIGH.
- **Real textures on the AK, the sniper rifle and the grenade (HIGH).** They were one flat colour a corner. Now each
  wears its own maps from the CC0 guns pack: the colour (the AK's wood grain, worn metal, the grenade's lettering), a
  normal map (the magazine's ribs catch the light) and how rough and how metal each part is, so the steel shines and
  the wood doesn't. A 512 by 512 colour map and 256 by 256 for the others, packed (DXT) inside the program; no new files. Changing the
  setting swaps the models at once.
- The other guns, the cars, the people and the tracks are not textured yet; this is the pipeline's first use
  (`docs/TEXTURES.md`). The 360 build leaves the texture data out altogether, so its size and speed don't change.

## What's new in 3.5

- **Fog that lies in the streets (HIGH).** The fog is thickest at ground level where you are and thins as it rises
  (half as thick every 17 m), so in fog weather the streets fill up and roofs and hills stand out of it.
- **Light in the air (HIGH).** Along every pixel's line of sight the game checks, in 14 steps, whether the sun reaches
  the air there (the same shadow map that shadows the ground). Sunlit air glows towards you, mostly when you look
  towards the sun; air in a building's or a tree's shadow stays dark. On a clear day this is a soft glow round the
  sun. In fog and rain it is much stronger: a low sun burns through the fog in a warm haze. At night your headlights'
  beams show in the air ahead of the car.
- LEAN (the Xbox 360, phones, the web, or DETAIL set to LEAN) draws the fog exactly as before. Fog in the 360's own
  way (slices blended in its fast eDRAM) is still to come.

## What's new in 3.6

Everything here is on HIGH (DETAIL on the VIDEO page); LEAN, the Xbox 360, phones and the web look as before.

- **The town lights up at night.** The street lamps on the city's corners now really light what is near them: the
  street, the pavement, the walls and your car, with a soft cone of light in the air under each. The four nearest
  other cars' headlights light the road ahead of them, and their beams show in fog and rain like yours. (The old
  painted-on pools of lamp light on the pavement are gone on HIGH; they appeared even where no lamp stood.)
- **Wet roads at night.** In the rain, the lamps and oncoming headlights leave long streaks of reflected light down
  the wet tarmac. Wet pavements in town now reflect the buildings and their windows, not only the sky.
- **Ambient occlusion.** The sky's light no longer reaches every corner equally. The feet of the walls and the
  pavement along them are darker, and corners darkest, so buildings sit on the ground instead of floating on it.
  Worked out once when a track loads, from a map of where the buildings stand.

## What's new in 3.6.1 (3.3 finished)

- **The 360's world shaders cost half what they did.** Every world shader on the 360 (ground, road, walls, the rest)
  carried the player's headlights inside an `if`. The 360's shader compiler runs both sides of an `if` on every pixel,
  so by day every pixel of the world paid for headlights that were off: about as much again as everything else in the
  shader. Now each has a day program without them and a night program with them, picked by the track, and the night
  ones work out the headlights without the `if`. Instructions a pixel, from xsc itself:

  | | ground | road | walls | the rest | wet road | space planet |
  |---|---|---|---|---|---|---|
  | 3.6 | 113 | 117 | 99 | 88 | 219 | 163 |
  | by day now | **49** | **53** | **40** | **36** | **109** | |
  | by night now | 64 | 67 | 55 | 50 | 123 | **86** |

  With 3.3's sky (215 to 56), every full-screen surface the 360 draws is now well under half its 3.2 cost. Nothing
  looks different. The tests hold these numbers from now on.
- **The real console's own breakdown.** The 360's perf log (dbgprint.txt) gets a second line each second,
  `perf-top:`, naming the game thread's six slowest parts of a frame in ms. On a PC, `--prof N` prints the whole table.

## What's new in 3.6.2 (3.1 and 3.2 finished: a track load on every core)

- **A track loads on all of the machine's threads, not just its ground.** 3.1 put the ground on the worker threads;
  now the rest of a load is there too: every building (its random numbers drawn in order first, then all the
  buildings made at once and joined back in order), the trees, the street lamps, the sea, the 360's grass, the 360's
  sorting of the town into cells for culling, the Wardens' routes, and joining it all together. The 360 has five
  workers besides the game's own thread; your console's log showed a track taking 4.7 seconds to load.
- **The showdown's walking map builds on all threads.** It was built in one go as the showdown began (about 70 to 90 ms
  on a PC, far more on the 360: a stall mid-game). It is now built as 16 tiles at once. On two threads it takes about
  half as long.
- **Wide maths where loading does its heaviest sums.** Stamping the road into the ground now tests four squares at a
  time (no square roots), only working a square out exactly when the road might be nearer to it: a third faster on its
  own, on top of the threads.
- **The same world, byte for byte.** Every track's buildings, props, collision boxes, sea and (in the 360's cell
  layout) terrain cells were checked against the previous build on 1, 2, 6 and 8 threads, and whole races play the
  same. The walking map is the one thing that changed shape (16 tiles instead of one piece); it covers the same ground
  and is the same on any number of threads.
- Measured on the two-core test machine, the biggest city track's world (fastest of seven): 224 to 194 ms on one
  thread, 155 to 128 ms on two. About 70% of the build now spreads over the threads (it was 60%). How much the 360 gains
  with its six hardware threads, its log will show: the load is the `update` spike in a `perf:` line.

## What's new in 3.6.3

- **The 360's frame, measured properly.** 3.6.1's `perf-top:` lines (in dbgprint.txt) named the HUD as 5 to 8 ms a
  frame and particles as 3 to 4.5. Both were wrong: the HUD is drawn last, and its timer only stopped when the next
  frame's first part began, so it took in the wait for the screen; and the particles' moving and drawing shared one
  name. Every part now stops in the function that started it, the two particle parts have their own names, and on the
  360 the parts are timed on the CPU's time base (about 50 MHz) instead of a clock that moves once a millisecond
  (the log says the rate it measured: `prof: time base ... Hz`). The `perf:` line's totals were right and are
  unchanged: in a race the game thread spends 11 to 13 ms a frame building the drawing, which is what to cut next.
  A console log from this version says where those milliseconds really go.

## What's new in 3.6.4

- **The track select doesn't freeze any more.** Each track used to be built in full the moment you rested on it,
  with the menu stopped until it was done (the console's log: 4 to 5 seconds a track). Now it is built in the
  background on the worker threads while the menu keeps running, and you can flick through the tracks as fast as you
  like: moving on stops the build in progress and starts the next.
- **Only what the menu shows, first.** Resting on a track builds a preview: the whole map's plan (the ground, the
  road, where every building and tree will go) but buildings, trees, lamps and ground only within about 300 m of the
  start line. Because the plan is the whole map's, what the preview shows is exactly what the full map has there.
  On a PC a preview takes a little over half the time of the full map.
- **The rest during the fly-in.** Picking the track starts the race on the preview straight away; the full map is
  built in the background during the fly-in and the countdown (seven seconds together) and swapped in when it is
  ready. If it isn't ready by the end of the fly-in, the countdown waits for it. Distant buildings (and, at sunset,
  their long shadows) appear when it comes in.
- **Proof for the console.** dbgprint.txt gets a line from each worker thread as it starts (which hardware thread it
  asked for and which it is on), and a `load:` line for every build: each part's time, the work each thread did
  (`chunks main 519 w1 258 ...`: workers at 0 aren't working), and the 360's memory: what is free and what the game
  holds. Free roam, the championship, the career and online races still build the full map before they start.

Older releases: [docs/RELEASES.md](docs/RELEASES.md).

## What's new in 3.6.5

- **The 360's track select stalls less.** 3.6.4's console log showed the previews building in the background as planned,
  but each one then took 1 to 2 seconds on the game thread to hand over, and the full map 2.8 seconds: nearly all of
  it putting the meshes into graphics memory. Two things made that slow, and both are fixed:
  - **The log.** Every piece of graphics memory taken or given back wrote a line to the hard drive, and each line is
    a write that waits for the drive. A mesh is cut into dozens of pieces, so that was about 115 lines a preview.
    Those lines are gone; running out of memory and overlaps are still logged. Each mesh still gets its one line.
  - **Cutting meshes into pieces the 360 can draw.** The 360 draws at most 5,461 points per piece, so every mesh is
    cut up first. That used a hash table per index (about 2 million of them for a track's ground). It is now a flat
    table, which gives exactly the same pieces (checked on 40 random meshes), and it runs on the background
    thread as part of the build. Only copying into graphics memory is left for the game thread.
- What to look for in the next console log: the "load: the preview ... on the game thread" figure should drop well
  below a second. That's not proven yet: this machine can't time the 360's CPU.

## What's new in 3.6.6

- **No hitch in the fly-in.** 3.6.5 made handing a built track to the game cheaper, but still did it all in one
  frame: on the 360 the full map's upload landed mid-swoop as a pause of about 300 ms. Now the upload is spread
  over many frames, about 3 ms each, while the menu or the fly-in carries on, and the track is swapped in only when
  all of it is there.
- **Flicking through tracks no longer piles up work.** A build stopped because you moved on kept its uploads queued,
  and the next track's handover did them too. They are dropped now.
- The console log's "load: ... built in the background" line now says how many frames the uploads were spread over,
  the worst single frame, and the last frame (the swap). The worst frame is the number that shows whether
  the hitch is gone.
- On the 360 the copy into graphics memory writes whole words four at a time (it was a small copy of variable length
  per word), and the log has a second line for each handover: how many MB were uploaded, and how long went on asking
  the kernel for memory, copying, and flushing it for the GPU. The next log shows which of these is worth cutting.

## What's new in 3.6.7

- **All six guns textured on HIGH.** The Makarov, the Suomi and the shotgun join the AK, the sniper and the grenade:
  their own colour, normal and metal/roughness maps from the same CC0 pack, through the same converter. The three
  already in the game came out byte for byte the same. LEAN (the 360, phones, the web) is unchanged.

## What's new in 3.6.8

- **The first step of the track cache: the drive probe.** The plan (docs/ROADMAP.md): the seven tracks built once per
  install or update and kept on the drive compressed, in the 360's own chunk format; every track's preview in memory
  from boot, so the track select never waits; the full map read from the drive when you pick it; and tracks from a
  server built, stored and kept as remix tracks. All of that needs the 360 to write files and read them back, which
  the 360 build had never done (only xsdk's log writes). So at boot, on its own thread, the 360 now checks where it
  can keep them (where the XEX runs from, then the hard disk), writes 16 MB, reads it back checking every byte, and
  checks that a file can safely replace another. The log gets three lines starting "probe:" with the speeds and the
  free space, and the probe deletes what it wrote. A PC does the same with `--driveprobe`.
- The cache's packing is in too, not yet used by the game: `--viacache` sends a track load through it (built, packed,
  unpacked, packed again) for the tests. On a PC a full track is 50-59 MB of data with its meshes, packed to about
  18 MB, and a loaded world packs back to exactly the same bytes.

## What's new in 3.6.9

- **The track cache.** A built track is now kept on the drive and read back instead of built again:
  - **What's kept:** everything the build made (the ground, the roads, everything a car can hit, the world's cells)
    and its meshes in the form they are uploaded in. On the 360 that means already cut into its 5,461-point chunks, in
    its own byte order, so reading one never cuts or converts anything. Compressed (LZ4's block format, our own
    coder) in 1 MB blocks that all the cores pack and unpack at once.
  - **Where:** a folder `fcfcache` where the XEX runs (else the 360's hard disk), with `stock` (the seven tracks:
    `trackN-preview.trk` and `trackN-full.trk`) and `remix` (tracks a server sent, by their contents).
  - **When:** in the menus, once for each build of the game, a background thread builds and keeps each track's
    preview, then its full map, and any server track you've been sent. A new XEX builds them again (each file names
    the build that wrote it). Never during a race.
  - **Then:** flicking through the track select reads previews from the drive instead of building them; the race's
    full map and the boot track are read too, and a server's track when the server names it.
  - **Safe:** each file is written beside its place and renamed over it, carries its length and a checksum; a stale,
    half-written or damaged file is simply built again.
- On a PC (`--trackcache` to try it) the seven tracks keep 6-10 MB a preview and 16-21 MB a full map, about 230 MB
  in all; a full map reads in 34 ms and unpacks in about 100 ms. A race on a track read from the cache goes exactly
  as on one built (checked on 20 races, both layouts). The 360's figures come with its first log: lines starting
  "cache:".
- Not yet: all seven previews kept in graphics memory from boot (the track select instant). It waits for the 360's
  MB figures, so the memory it takes is known first.

## What's new in 3.6.9.1

- **The track cache on every platform but the web, with a size limit.** The 360: 800 MB where the XEX runs, 4 GB if
  it has to use the hard disk; Android 2 GB; a PC 4 GB. The seven tracks always stay; a server's tracks go least
  recently used first when it's over, and a new build of the game drops the old build's server tracks (they'd never
  be read again). `fcfcache/remix/index.txt` keeps the list. A test run that saves nothing (`--nosave`, `--sim`)
  leaves the cache off unless it asks (`--trackcache`).

## What's new in 3.6.9.2

- **The track cache uses less of the 360's memory.** Reading a track used to hold the whole decompressed data (about
  50 MB) beside the file and the world it fills. Now a few blocks are decompressed at a time, on all the cores, and
  go straight into the world. Packing frees each part as soon as it's done with it. The 360's log gives the free
  memory before each cache read or write and the lowest it went: "memory free N MB before, M MB at the lowest".
- The plan for the next step, tracks laid out by distance in cells (the preview and the rest of the map as one list,
  the first half of streaming), is in docs/ROADMAP.md.

## What's new in 3.6.10

- **Eyeball Nate is the Wardens' eye.** In free roam, once he's up out of the sand, he stares at you while he can see
  you (within 130 m, nothing in the way): a deep red beam builds from his pupil to you, a lock-on tone climbs, and
  "THE EYE IS WATCHING YOU" comes up. Get behind something or out of range and the stare fades. If it fills (three
  and a half seconds), **he has marked you**: he shrieks and the mini Wardens are sent where he saw you, snipers onto
  the roofs round you, or minis jetting down beside you with machine guns out on the sand where there are no roofs.
- **Shoot him first.** The eye takes bullets, the pupil three times as hard, and every hit sets his stare back. Put
  enough in and **he's blinded**: he screams, sinks, and leaves you something (on foot two grenades and a magazine,
  in the car a rocket). A rocket still pops him outright.
- The first step of making free roam a place where things happen to you, not just a road between races. Next, as
  agreed: heat (your mayhem draws the Wardens out) and a reason to win races. Plan in docs/ROADMAP.md.

## What's new in 3.6.10.1

- **The Windows build works again.** The releases from 3.6.9.1 to 3.6.10 failed on GitHub: its Windows compiler (MinGW
  from Ubuntu 22.04) has no `std::mutex`, which the track cache's list of server tracks used. It now uses the job
  system's lock (SDL's on Windows), as the rest of the game does. Nothing else changes; the Eye is as in 3.6.10.

## What's new in 3.6.10.2

- **The PC runs on OpenGL 4.6.** It asks the graphics driver for 4.6, then 4.5, and only then the 3.3 it used before,
  so an old card still runs the game as it was. The shaders are compiled for the version it got. Nothing looks
  different yet: this is the ground for what HIGH gets next (the sea simulated and tessellated, building surfaces,
  smoother cars). `--gl33` starts the game on the old path. Android, the web and the 360 are unchanged.

## What's new in 3.6.10.3

- **The sea's ripples are simulated (HIGH, on OpenGL 4.x).** The first thing built on 4.x, from the author's Quake 3
  water mod (github.com/davkdavk/Quake3-Watermod), made for an open sea:
  - **Real ripples.** A compute shader runs the wave equation on a 256 m square of water round the camera, in
    half-metre cells, 60 times a second. Anything that lands in the water (a car, a rocket, a dolphin, a UFO) pushes
    it, and so does a car or a person moving through it: a wake. The ripples spread, cross each other and turn back
    at the shore. They replace the eight drawn rings.
  - **A sea with shape.** Near the camera the water is cut finer (tessellation, finer the nearer it is), so the swell
    and the ripples are real geometry, with foam on the sharp crests.
  - **The rolling waves and the physics are unchanged.** The swell is the same sum as before, and it is what the
    game's physics reads. The ripples are looks only.
- LEAN, a card without OpenGL 4.x, Android, the web and the 360 draw the sea as before. `--nowsim` does too, to compare.
- Tested here only on a software renderer (OpenGL 4.5): not yet seen on a real graphics card.

## What's new in 3.6.10.5

- **The cars on HIGH, finer and with glass lamps.**
  - **Tyres** with a real section: sidewalls that bulge, rounded shoulders, tread blocks cut across and two grooves
    round them, and three times as many sides.
  - **Headlights and tail lights of glass.** A domed lens in a thin bezel instead of a block. Behind the glass, drawn by
    the shader with depth so it shifts as you move: a headlight's two chrome reflector bowls with their rings and a
    hot bulb in each (bright with the lights on), a tail light's grid of red reflector cells (brighter at night, much
    brighter braking). On the glass: the sky, as glass reflects it, and a sharp glint of the sun.
  - **The body three times finer** from its own curves, so the arches, the nose and the reflections run smooth.
- Changing DETAIL rebuilds the cars. LEAN (the 360, phones, the web) is unchanged.
- Not yet: GPU tessellation of the body (the next step, for its outline up close), the bumpers, grille and mirrors
  still as blocks, and the Blender cars (Banana Racer, Cubano, Ronin) as they were.

## What's new in 3.6.10.6

- **The 360's crash, the 6 seconds to change track and the 5 second hang in the fly-down, fixed.** All three were the
  track cache of 3.6.9, and the console's log showed each:
  - **The crash was the 360 running out of memory.** Keeping a full map took far more memory than reckoned (the log:
    free memory down to 114 MB, 29, 6, then a 99 MB request refused), and it was done on the results screen too. Now:
    the packing sizes its buffer once (it was briefly held twice over) and gives each mesh back as it is written;
    keeping only happens on the quiet screens (title, car select, options, garage) with 220 MB free; and the 360 keeps
    previews only. Its drive reads at 7 to 13 MB a second, so a full map from it would be no faster than building one.
  - **A track you are waiting for is handed over at once.** It was packed and written to the drive first: about
    3 of the 6 seconds for a full map, 1.5 for a preview.
  - **A build made only for the cache can never become the game's world.** With its file already there such a
    "build" builds nothing, and the empty world could be swapped in when its track was the one last looked at.
- **A 90 ms stutter at every handover gone on the 360:** the ground's heights went to the graphics card in one frame;
  now a few rows a frame, like the meshes.
- What the log showed working: the 360 writes and reads its own files (every byte right), a preview from the cache
  arrives in about 1.0 to 1.5 s against 1.4 to 1.9 s built, and all six threads take part.

## What's new in 3.6.10.6.1

- **The track cache reads and writes its files in large requests.** They went through the C library's default
  buffer, about 1 KB at a time on the 360: thousands of small requests, 7 to 13 MB a second from a SATA drive that
  does 100. A file is now read in one request and written through a 1 MB buffer. 3.6.10.6's notes blamed the drive:
  that was wrong, it was this code. The drive probe times the read alone now (the check was inside the timing).
- Everything in 3.6.10.6 (below in docs/RELEASES.md): the 360's out-of-memory crash, the slow track change and the
  hang in the fly-down fixed.
- Not changed yet: the 360 still keeps previews only. Whether full maps from the drive are worth it there is decided
  by the next console log, now that the read time means something.

## What's new in 3.6.10.13

- **You can see into the sea (HIGH, on OpenGL 4.x).** Refraction, the next part of the author's Quake 3 water mod:
  the sea's shader looks through the surface at what is behind it, bent a little by the waves and the ripples. The
  water between takes the red first, then the green, so the sea bed shows turquoise in the shallows and fades to
  deep blue as it drops away. Anything in the water is seen through it: a car's wheels, the rocks, the fish.
- **Fish in the shallows.** Shoals like the ones outside the tunnels' glass, in water 1.5 to 9 m deep near you:
  each circles its own patch, always the same shoal in the same place, in four colours.
- `--norefr` draws the simulated sea without either, to compare. LEAN, cards without OpenGL 4.x, Android, the web and
  the 360 are unchanged.
- Not yet from the mod: the view from under the water.
- **Online: a player who gets out of the car is seen by the others.** People on foot were only passed on by a roam
  server; in an ordinary online race, and on its results, the others saw the car standing there with nobody beside
  it. The server now passes them on in races and results too. It needs the new server as well as the new game.

## What's new in 3.6.10.21

- **The view from under the sea (HIGH, on OpenGL 4.x).** The last part of the author's Quake 3 water mod. With the
  camera below the surface the world fades into the water's blue-green within some tens of metres; the surface
  overhead is a window straight up (the world above, bent by the waves, and the sun through it) and a dim mirror
  everywhere else; the sea bed and the fish are there to see.
- **Wardens and UFOs move the water.** A Warden's foot coming down in the sea is a great push on the simulated water,
  with spray, and its legs stir the water between steps. A UFO shot down into the sea hits it hard and stirs it as it
  settles and sinks. Mini Wardens, and anyone else on foot, leave a wake when they wade.
- **Walls made of something (HIGH).** A building's walls are now brick, cut stone, cast concrete or steel cladding,
  picked by the building's colour: brick in courses with mortar, stone blocks with bevelled edges, concrete panels with
  seams, tie holes and rain streaks under the sills, ribbed steel sheets with riveted joints that shine and show the
  sky. Each bends the light by its own relief. It is drawn as near as it can be seen and fades to the plain wall
  beyond, so nothing shimmers far off. `--nowalls` shows the plain walls, to compare.
- **Fixed while doing it:** a slip in the first draft of this release left every picture without its brightness and
  shadows; a test now reads the sources for that kind of slip.
- LEAN, Android, the web and the 360 are unchanged; the sea's part needs OpenGL 4.x.

## What's new in 3.6.10.22

- **Reflections that show the world (HIGH, on OpenGL 4.x).** The sea and the wet road were mirrors of the sky (the road
  also of a blurred picture taken round your car). Now the mirrored ray is walked through the picture already drawn:
  the sea shows the town on its shore, the trees, the cars and the Wardens standing over it; a wet road shows the
  finish gantry, the buildings and the cars where they really stand, sharpest in the puddles. Where the ray finds
  nothing (off the screen, or the sky) the old reflection stays. `--nossr` shows the sea and road as they were.
- The road uses last frame's picture and the view it was taken with, so it costs one copy of the picture a frame in
  the wet and nothing in the dry; the sea uses the copy its refraction already takes.
- LEAN, cards without OpenGL 4.x, Android, the web and the 360 are unchanged.

## What's new in 3.6.10.23

- **Islets in the track editor.** A seventh tool, ISLETS: click the sea within 300 m of a shore and a small flat
  island rises there, with a sandbar of shallow turquoise water from the nearest land that cars and people can cross.
  Drag it, + and - for its size, R for a lighthouse, up to six a track. Hide a key on it with the KEYS tool: the key is
  reached along the bar. In the file: `islet x z  radius R  lighthouse`.
- **A car floats.** Deep water no longer swallows a car at once. It plunges, bobs up and rides the real surface (the
  swell and the tide) for about three seconds, the water slowing it, with a little paddle from the throttle and a
  little steering: enough to get back to the shallows if they are close. Then it takes water, settles and sinks.
- **Water drags by its depth.** A car in the shallows is slowed more the deeper it is; on foot, ankle deep hardly
  slows you and waist deep is a slog. A sandbar at mid tide is as it was.
- The computer's cars are as they were (deep water is the end of them).

## What's new in 3.6.10.24

- **Reloads you can watch.** The left hand leaves the gun, pulls the magazine, lets it drop, takes a full one from the
  pouches on the belt and pushes it home. The AK's, the Suomi's and the sniper rifle's magazines are their own pieces
  of the models now, so the one in the gun really comes out; the Makarov's magazine is seen out of the grip; the
  shotgun is fed shell by shell from the belt. Everyone does it: you, bots, other players online. The belt carries
  magazine pouches.
- **Car bodies tessellated (HIGH, OpenGL 4.x).** Cars near the camera go through the graphics card's tessellator:
  curved panels are cut finer the more they bend and pushed out onto the curve, so a wing, roof or bonnet loses its
  last facets. On HIGH the bodies were already built three times finer (3.6.10.5), so the change is small: it shows
  in the outline and the highlights up close. `--nocartess` turns it off to compare.
- LEAN, Android, the web and the 360 get the reloads; the tessellation is HIGH on OpenGL 4.x only.

## What's new in 3.6.10.25

- **Build ramps with your flowers.** In free roam, in the car, BUILD RAMP (V; on a gamepad, click the right stick) puts
  a ramp on the ground ahead of you, pointing the way you are going, for 12 flowers. Hold it for half a second for a
  big jump, for 30. It needs room: on land, on fairly level ground, clear of buildings, walls, other ramps and the
  water. If there isn't room, or you haven't the flowers, nothing is spent and you are told why. Up to eight stand
  at once; they go when the track changes or free roam ends. Offline free roam only for now.
- **Levels count every flower you have ever picked up,** so spending them on ramps never costs a level. Running a
  mini Warden down still takes away the flowers towards your next level.
- **A jetski on Bayside Breaker.** In free roam a jetski is moored at the edge of the lake between the town and the
  causeway. Get out of the car, walk to it and press GET OUT / IN (G; the D-pad's down) to ride it: accelerate, brake
  and steer as in the car, NITRO for a boost. It handles like a jetski: it steers with its thrust (off the throttle it
  barely turns), gets up on the plane above about 25 km/h, slides out in a hard turn, banks into it, lifts its nose
  under power and rides the swell and its own wake. It leaves a wake in the water (simulated on HIGH), has its own
  engine note, and runs aground at the shore. You sit astride it, feet planted in the footwells and hands on the
  bars. Ride to the shore and press G to step off onto dry land.
- **A buoy course appears when you get on it.** It's a loop round the lake about 900 m long, 24 m wide, edged with
  red buoys on your left and yellow on your right, with a start gate. Cross the line to start: three laps against
  the clock. Each second outside the buoys adds a second to your time and slows you down. A lap counts only if you
  went all the way round. Your best time is saved.
- **Faster track select.** A track's preview, once read, is kept in memory packed, so flicking back to it reads
  nothing from the drive. Flicking past a track gives up its unpack at once, so the wait before one starts is
  0.2 s, down from 0.45 s. On the track screen a preview's uploads take up to 10 ms a frame, up from 3. On the 360 a
  preview is kept in memory only while at least 230 MB stays free, and all are let go below 200 MB.
- **Your own licensed models (home builds).** `tools/private_model.py` bakes a model you hold a licence for into
  `src/private/`, which git ignores. A build on a machine that has it uses it; GitHub's builds keep the game's own.
  The first is the jetski: `python3 tools/private_model.py jetski <your jetski zip>`.

## What's new in 3.6.10.26

- **The jetski floats properly.** Four points of its hull are each held up by the water over them, so it sits about
  20 cm deep, bobs and rocks with its own momentum, dips and rocks as you climb on, rises on the plane (bow first),
  leans into a turn against the water's push, lifts its nose under power, and leaves the water off a crest to come
  down nose first with a splash.
- **Waves on the lake, new each lap.** Like Wave Race, each lap brings a new set: random directions, lengths of 12 to
  30 m, bigger every lap (a light chop while you wait, up to about 0.8 m on the final lap). The jetski rides exactly
  the waves that are drawn.
- **A 3, 2, 1 start.** Stop behind the start gate, in the lane and facing it, and the countdown begins. Moving off
  before GO, or out of the box, is a false start, and you line up again.
- **The rider moves with it.** They lean with the jetski and further into the turn, turn their shoulders and push
  and pull the bars as you steer, take the bumps in their knees, and keep their head level.
- **Cleaner reflections.** The jetski's own hull no longer smears into the water's reflection right beside it.

## What's new in 3.6.10.27

- **Your own licensed jetski: put the zip in a `models` folder.** No script and no building. Put the jetski zip you
  bought, as downloaded (or the files out of it), in a folder called `models` beside the game, or in your game folder
  (`~/.fogcityfury/models` on Linux, `%APPDATA%\fogcityfury\models` on Windows, beside the XEX on the 360). The game
  reads the .obj and its colour texture itself when it starts, whichever build you run, GitHub's downloads included.
  The model is never in the repository or in any download, and the web version never reads it. A broken or missing
  one means the game's own jetski.
- **The jetski rides like a heavy boat, not a cork.** It floats on 15 patches of its hull instead of 4, with the mass
  and inertia of a 420 kg ski and its rider. The water steadies it as it moves, so chop shorter than the ski
  averages out, it settles straight after a bump, and it rocks about a third as much under way. It still leaves the
  water off a crest, because the water lets go of a hull lifting out of it. The lean into turns is unchanged.

## What's new in 3.6.10.28

- **The jetski rides the waves you see.** At racing speed it barely followed them before: measured, its pitch
  matched the water's slope under it at only 0.16 (1 is exact), because it answered the water at about the same
  rate the waves passed under it, so it rocked to its own beat. It now holds the water about twice as quickly,
  with just enough damping to stop it overshooting: 0.99 cruising, about 0.55 racing over the big lap-three waves,
  where at full speed it leaves the water off the crests as a real ski does. It sits as deep as before. The waves
  while you roam or wait at the line are a little bigger (15 to 22 cm), so there is something to ride.

## What's new in 3.6.10.29

- **Your jetski zip on the 360.** Put `jetski.zip` in a `models` folder beside the XEX (or right beside the XEX). The
  console has no working folder, so the game now looks in the XEX's own folder (`game:`) the way it finds the
  events folder. The first tries are written to the log.

## What's new in 3.6.10.30

- **The jetski leans with your turn, not the waves.** On the plane the rider holds the lean the turn asks for, and
  the waves' side slope tips it far less; in the air the rider levels it so it lands flat. Racing, its roll now
  matches your speed and turning at 0.94 (0.83 before), about 3 degrees off on average instead of 6, and it rocks
  half as much.

## What's new in 3.6.10.31

- **Tidier code, same game.** The test report (618 readings the tests check) is written one reading per line, each
  with its own value, instead of one 3,121-character format line whose values had to line up by position (one
  slipped the day before). The jetski's floating is set by one named, commented block of settings, and measuring it
  is apart from the physics. Nothing plays differently: the report is byte-for-byte the same, a full jetski race
  included.

## What's new in 3.6.10.32

- **Lean on the jetski.** Left stick up and down (I and K on a keyboard) moves your weight. Forward, the nose digs
  in: it turns about a third tighter and grips. Back, the nose lifts: a wider turn but more speed, and more air off
  a crest. In the air, it is how you set up the landing.
- **Landings count.** Come down flat and you keep your speed and gain a little. Nose in and it digs and loses
  speed. Very crooked, nose deep or rolled hard, and you wipe out: thrown, the ski stopped, a moment to get going
  again. Setting up its landings, the autopilot lands 83% of them clean; leaning forward in the air, it wipes out
  and doesn't finish.
- **Tune it yourself.** Every setting of the jetski is in `docs/jetski.cfg`, each with a note on what it does.
  Copy it into your models folder as `jetski.cfg`, change a number, get off the jetski and back on, and ride it:
  no restart and no rebuild, on the 360 too. A line the game doesn't understand is skipped and logged.
- **Spray that doesn't blind you.** Landings threw up the splash meant for an explosion: a 15 m column and mist
  that hung for seconds, which the ski then drove through with the camera. It now throws two low sheets of spray to
  the sides that are gone in under a second (found in the first video of a ride: 0.7 s of white screen in 18 s).
- **Videos of a ride.** `tools/jetvideo.sh out.mp4` records the jetski round the course without a display.

## What's new in 3.6.10.33

- **The jetski is just a ride for now.** Getting on no longer brings up the buoy course and its countdown; the lake
  has its gentle waves and it's yours to ride. (The course is still there for later.)
- **Guns on the jetski.** Y on a pad (Q on a keyboard) draws whatever gun you have, or puts it away. Out, you hold
  it in your right hand and keep your left on the bars: it points where you look, out to either side (not behind
  you), and RB (the mouse, or F) fires it, with the same lock-on as on foot and a wider spread, one-handed from a
  moving ski. Hold LB (the right mouse button) to aim down the sights with both hands: your shoulders turn to it, a
  sniper's scope comes up, and with nothing on the bars the ski coasts straight. X reloads, D-pad right picks the
  next gun. On a pad, boost moves to A while you ride, since RB is the trigger.

## What's new in 3.6.10.34

- **A wake that cuts through the water.** The jetski's wake now starts right at its stern: a white trail of churned
  water from the back, and a V of waves spreading off it at the classic angle, curving with your turns and lasting
  about six seconds. It used to be round ripples pushed in a little way behind it, only on a PC at HIGH, so it
  seemed to start late; the 360, phones and the web had none.
- **The jetski rides over wakes.** The wake is real water to it: come round and cross your own, or cut through a
  wake in your path, and it bumps and rocks (about a third more rocking through a fresh wake). It also feels the rings
  from splashes. What it feels is exactly what is drawn, on every machine.
- How: one description of the wake, which the game and the graphics both work out. A PC works it out for every
  pixel of water and moves the surface itself at HIGH; the 360, phones and the web lay the trail and the V on the
  water as soft strips of foam, so the 360's water shader costs no more than before.

## What's new in 3.6.10.35

- **Rolling waves on Bayside Breaker's lake.** Since the buoy course was switched off, the lake only had its gentle
  waves, too small to ride. Now it has rolling sets as big as the course's last lap had (about half a metre to 85 cm),
  there whenever you roam, on the jetski or not. Every 25 to 50 s one of its two wave trains dies away and comes back
  from a new direction, length and size, so the lake keeps changing; one at a time, so the water never jumps.
- Under the bonnet, for what comes next: the jetski's physics is its own function, and a track file can say a track
  is raced on the water (`water`) and have up to six islands centred off the map.

## What's new in 3.6.10.36

- **Marine Mayhem: a jetski race.** A new track that comes with the game: half out in a bay between two headlands,
  half round an island and back through the narrow strait between two islands, buoys marking the course. Ten racers
  on jetskis, a race like any other: the grid, the countdown, three laps, places, rockets and shields, the results.
  About a minute a lap, the same as a lap in a car.
- **The other riders ride real jetskis.** Every ski in the race runs the same physics as yours: the computer riders
  steer, throttle, lean and set up their landings, and their skis do the rest. They jump the swell, carve, sometimes
  wipe out, bump you as hulls, and each leaves its own wake that you ride over (and they ride over yours). Four skis
  with their own top speed, thrust, turn and grip; your car choice picks yours.
- **Big rolling sets over the course**, a new one every half minute or so, as on Bayside Breaker's lake.
- Your licensed jetski model is used for every racer if it is in your `models` folder; `models/jetski.cfg` tunes
  every ski, read again at each start.
- **New bundled tracks now reach players who had the old ones.** Before, the game put its bundled tracks in your
  tracks folder only on its very first run. Now it remembers them one by one: a new one goes in, and one you deleted
  stays deleted.

## What's new in 3.6.10.37

- **The licensed jetski is built into the official downloads.** The Linux, Windows and Android builds (and the 360's,
  built on the owner's machine) carry the jetski model compiled in, so it's there with no `models` folder: on
  Bayside Breaker's lake and for all ten racers in Marine Mayhem. Its licence allows it only inside the compiled
  game, in a form ordinary software can't open, so the model never appears as a file: the build turns it into the
  game's own triangles, scrambled, and the original stays in a private repository. The source here and the web
  version keep the game's own jetski. A `models` folder still wins if you have one.
- For builders: `python3 tools/bake_models.py <your jetski zip>` bakes a model you own into your own build
  (`src/private/`, which git ignores).

## What's new in 3.6.10.38

- **Calmer, livelier water for the jetski.** The rolling sets on Bayside Breaker's lake and Marine Mayhem are half the
  height they were (0.15 to 0.4 m), and each set now surges and lulls every few seconds, so no two passes over it are
  the same. Marine Mayhem's open-sea swell is halved too.
- **Get off your jetski in a water race.** Slow down at a shore and press the exit key to step onto the beach; press
  it again by the water's edge to get back on. Out on open water you're told to ride to the shore.
- **Your car is parked by the water.** On the car and track screens, a water track shows your car on the shore beside
  the start, not on the seabed under the grid; in the race it stays parked there while you ride.
- **Fixes:** after a water race, roaming on no longer leaves the other riders sitting in mid-air where their jetskis
  were; pausing a water race keeps the jetskis as jetskis (they turned into cars behind the pause menu).

## What's new in 3.6.10.39

- **Your parked car sits properly by the water.** On Marine Mayhem it stood level over the sloping promenade with its
  wheels in the air; now each wheel rests on the ground under it, on the flattest bit of paving near the start, and no
  tree grows through it (the camera on the car and track screens no longer circles into one).

## What's new in 3.6.10.40

- **A campaign: take back Fog City.** Press ENTER on the title and you get the district map. Fog City has six
  districts, each held by the Wardens: Hilltop Heights, Bayside Breaker, Midnight Mile, Dust Bowl, Frostbite and Marine
  Mayhem. Each has three events, each opened by the one before:
  1. **Race:** finish in the top three.
  2. **Roam:** take down six mini Wardens in free roam. Once they're down you're taken back to the map.
  3. **Rampage:** the race with guns, then win the showdown on foot. On the water, where there's no showdown, win
     the race.

  Taking a district opens the next. Take all six and the finale opens: a race on the Space Ring to win. Your progress
  is saved (on a PC; the 360 keeps no files yet).
- **Free play** is the map's last row: the car screen, any track, any mode, as before.
- This is the campaign's first pass, the skeleton that runs start to finish. Bosses, story moments and rewards for each
  district come next.

## What's new in 3.6.10.41

- **Tracking down the 360 locking up on Marine Mayhem and Bayside Breaker.** The 360 build now logs, once each, every step a water race and the jetski
  takes the first time it takes it (the licensed jetski loading, its mesh, the first ski and rider drawn, the buoys,
  the wake), so its log shows where it stops. And because the 360 takes no command line, an `fcf-args.txt` beside the
  XEX now gives it one: `--campdone 7,7,7,7,7,0 --camp 5 0` starts it straight into Marine Mayhem, in Xenia too.
- Building a water track is quicker: the check that keeps buildings off your parking spot worked the spot out again
  for every building it tried (68 ms to 10 ms on a PC; the same world).

## What's new in 3.6.10.42

- **No stutter going into the countdown.** The camera's pan down over the grid now waits at its end until the whole
  track has finished loading *and* the game is running smoothly again (eight smooth frames in a row), then the
  3, 2, 1 starts. Before, the last of the loading landed on the countdown and it stuttered. On a slow machine it waits
  5 seconds at most.
- **Marine Mayhem runs much faster** (on the 360 it fell to 2 to 5 frames a second while the others raced):
  - feeling the wakes cost most of the riders' physics: each hull now picks out the wake rings that can reach it once
    a step, and the wakes are worked out once a moment, not for every patch of every hull (3.5 times less work);
  - a rider more than 70 m from you rides the swell and the lake's sets without the wakes' ripples, which can't be
    seen from there;
  - a jetski more than 45 m from the camera is drawn as the game's own simple model rather than the 25,000-triangle
    licensed one: a few pixels tall at that distance, it looks the same.

## What's new in 3.6.10.43

- **Marine Mayhem on the 360, again.** Its log showed the race starting at about 33 frames a second and sinking to 13
  over the first few seconds, as the ten boats' wakes built up behind them: the CPU, not the graphics chip. Three
  things fed on the wakes, and each is far cheaper now:
  - the wake's shape is read from a table rather than worked out with `expf`, which the 360's cores do slowly, for
    every wake ring near every patch of every hull;
  - a splash ripple too faint to matter is passed over before any `expf` or `sinf`;
  - the foam strips take the sea's height once a point along the wake, not once for every corner of every strip.

## What's new in 3.6.10.44

- **Drive your car on Marine Mayhem.** Roaming the track (after the race, or in free roam): ride to the shore, get off,
  walk to your car parked by the start and press the exit key to drive it. Your jetski stays floating where you left
  it; walk back to it and press the exit key to ride again. In the race itself, the car stays parked.
- **No more dents in the water after a water race.** Once the race ended the other riders were hidden, but each kept
  pushing the water down where it had stopped, and their wakes' foam stayed. Both go with them now.
- **The computer riders' jetskis vary again.** Since 3.6.10.42 they had all been on the same kind of ski.

## What's new in 3.6.10.45

- **A portal out of free roam.** On every track, a portal stands beside the road near the start line, facing it: a
  dark frame round a turning pink vortex, on level ground clear of buildings (on Marine Mayhem, out on the water).
  Turn off the road and drive, ride or walk through it and you're back
  on the track screen to pick where to go next (in a campaign district's roam event, back on the district map). It's
  only there while you roam, never in a race.
- **Marine Mayhem faster again on the 360.** The computer riders now step at 60 times a second (30 when they're more
  than 70 m from you) rather than 120: on the 360 their physics was most of the frame, and a slower frame made the game
  take more steps a frame, slower still. Yours still steps at 120.

## What's new in 3.6.10.46

- **Free roam has objectives, and they open the portal.** Each track has three, shown top right with your progress;
  until they're done the portal stands dim and closed. Finish them and it lights up: drive through to pick your next
  track. Each track's are made from what it has:
  - Hilltop Heights: find the keys, take down six Wardens, a 1.5-second jump;
  - Bayside Breaker: find the keys, take down six Wardens, 60 km/h on the lake's jetski;
  - Midnight Mile: find the keys, take down six Wardens, 190 km/h on its straights;
  - Dust Bowl: bring down the Sand Elemental, six Wardens, a 1.5-second jump;
  - Frostbite: three polar bears, six Wardens, 200 km/h;
  - Marine Mayhem: 75 km/h on the jetski, a half-second jetski jump, drive your car 150 m;
  - other tracks: their keys if they have them, six Wardens, a jump.

  A campaign district's roam event is its own objective (six Wardens): done, the portal opens and takes you back to
  the map, rather than the game whisking you there.
- **Fix:** starting free roam on Marine Mayhem put your jetski on the beach by your car, stuck. It starts on the water.

## What's new in 3.6.10.47

- **The portal's rim is clean.** Its frame was 64 flat pieces, with the glowing lip's faces lying exactly on the ring's,
  so the inner rim flickered and every joint was jagged. It's now one smooth ring: a glowing band round the opening and
  a glowing inside, dark metal outside, and the vortex's sparks kept inside the opening rather than cutting into it.

## What's new in 3.6.10.48

- **Every Warden counts.** Free roam's "take down Wardens" objective (and a campaign district's roam event) counted only
  the roaming mini Wardens; the rooftop snipers and the Wardens that jet in from a track's triggers didn't count. Now
  every one you take down does.
- **Wardens come sooner when you need them.** Once a group is down and your objectives still want Wardens, the next
  group lands within 20 seconds instead of 45 to 80. With the objectives done, they keep their usual pace.

## What's new in 3.6.10.49

- **Each district builds its own way.** Fog City's buildings had all been the same boxes with the same window grid.
  Now each part of the city has its own architecture:
  - **Hilltop Heights:** rows of painted Victorian houses on the steep streets, gables to the road, white cornices,
    bay windows and front steps (the tall towers downtown stay);
  - **Midnight Mile:** art deco towers that step back as they rise, with fins up their faces, a stepped gold crown and
    spire, neon round every step and neon signs over the pavement;
  - **Bayside Breaker, Harbour Deep and Marine Mayhem's shore:** warehouses with sawtooth or curved roofs and roller
    doors, stacked container yards and gantry cranes by the water;
  - **the desert:** whole adobe pueblos among the ruins, beams poking out under their roofs;
  - **the ice:** log cabins under snow with warm windows, and orange research huts with masts and dishes;
  - **everywhere:** Warden propaganda billboards on the town's roofs.
- **Rocks, plants and wreckage by the roads.** Rock clusters in each land's own stone (grey, red desert rock, ice rock
  with snow on top) and now and then a big outcrop you can hit; bushes on the grass, dry shrubs in the desert and on the
  ice, reeds at the water's edge; burnt-out cars and crashed Warden drones in scorched patches.
- On the 360 the buildings are lighter (no fins or front steps) and there are half as many rocks and plants.

## What's new in 3.9.2

- **Backing away looks right.** When you back off while aiming, the walk and run play backwards, so your feet step
  back instead of running forwards on the spot. To the side, the legs still turn toward the way you're going.
- **The animated body is drawn on the graphics card.** It goes up once and the card bends it, in two halves (the legs
  and hips; the chest, head and arms). That's lighter on every machine, and it's how the 360 can draw the new body
  too, once it passes the Xenia check.

## What's new in 3.9.1

- **The camera on foot follows you steadily again.** In 3.9.0 it moved in jumps: it went a metre, stopped, then went
  another metre. A note in the code had swallowed the line that makes it keep up with you. That's fixed, and the
  check that looks for this kind of slip now catches this case too.

## What's new in 3.9.0

- **People on foot move with real animation.** Everyone on foot is now a smooth mannequin moved by real animation
  clips: Quaternius' Universal Animation Library (CC0), which you sent over. Standing, walking, jogging and sprinting
  blend into each other by speed, with the feet in step with the ground. There are clips for crouching, jumping,
  landing, rolling, getting hit, going down and riding. When a gun is held, the arms reach for it, and the legs turn
  the way you run while the chest stays on where you're aiming. Start with `--oldbody` to see the old body.
- **Snappy movement.** You get to full speed in under a tenth of a second and stop just as fast, and changes of
  direction happen at once, with no run-up, slow arcs or plants. The jump is higher and floatier (about 1.3 m, 0.7 s),
  and you can steer it properly in the air. Start with `--oldmove` to feel the old way.
- **A tighter camera on foot.** It sits closer over your shoulder and keeps up with you. It also widens a little when
  you sprint, easing in and out, and dips when you land.

## What's new in 3.8.5

- **Shops on phones and the web.** The Android and web versions now have the shops too: real rooms behind the glass,
  doors you can walk through, and the first floor of real windows above. They're lighter than on a PC: the rooms are
  only drawn near you, the goods on the shelves are simpler, and the window sills are only on the lower floors facing
  the street. The 360 doesn't have room for them, so it keeps the painted shopfronts.
- **The jetski rides higher.** Your own tuning from jetski.cfg is now the default: the ski is drawn 17 cm higher, so
  the hull sits on the water instead of sinking into it.
- **You can't ride through a jump in the sea any more.** Ride at one from its tall end or its sides and it's a steel
  block: you hit it and stop, just like running onto the shore.
- **No nitro flames off a jetski.** Boosting on the water still shoves the camera and makes its sound, but no jets of
  flame shoot out of the back of the ski.

## What's new in 3.8.4

- **Walk into the shops.** Each shop now has a doorway you can walk through on foot. It's a person's width, so cars
  can't get in. Inside, the walls, the glass, the walls between shops, the counters and the shelf units are all
  solid. Dumpsters are kept off the shop side of a building so they don't block a door.
- **Textures on the desert's and the docks' walls.** The pueblos are rendered in smooth earth plaster with trowel marks
  and fine cracks. The warehouses are clad in corrugated iron with rust running down from the nail lines.

## What's new in 3.8.3

- **Real textures on the town's walls.** Brick, cut stone, cast concrete, steel cladding and weatherboard are now
  proper textures, not a pattern the graphics card works out pixel by pixel. Each brick and block has its own colour,
  with chipped edges, pitted faces, mortar set into the wall and broad patches of soot. The light catches the joints and
  edges, and the detail holds further away without shimmering.

## What's new in 3.8.2

- **Real windows on the street.** On the first three floors above the shops, the windows facing a street are real holes
  in the wall now. Each one has the wall's thickness round it, a pane of glass, and a room behind: an office with a
  desk and a screen, a flat with a sofa or a bookcase, or a hotel room with a bed. There's a lamp in the ceiling (on in
  some rooms, off in others), and blinds or curtains in some windows.
- **No more swimming windows.** The rooms the game still paints behind the windows higher up are now drawn from a fixed
  point, like a photo, so they don't slide and stretch as you move.

## What's new in 3.8.1

- **Shops in the desert and at the docks.** The pueblos in Dust Bowl's town open onto market shops along the street, and
  half the warehouses in a harbour town become a shop row (a chandler's, a fish market). Each has a real room behind the
  glass, the same as the shops in town. A building on a gentle slope gets them too, with a step up at the low end.

## What's new in 3.8.0

- **Modelled window frames on the town's buildings.** Every window above the shops now has a real stone sill and head.
  They stand out from the wall, catch the light and throw real shadows down the face. Only the streets near you are
  drawn, so the frame rate stays the same.
- **Shops on Midnight Mile.** The art deco towers have their ground floors opened into shops like the rest of the
  town: 421 of them, each with a real room behind the glass. The fins up the towers now start above the shopfronts
  instead of cutting across them.
- **No painted room under the shop windows.** A strip under each shop's glass used to show a second, painted room with
  a checked floor, as if it were outside on the footpath. It is now plain wall.

## What's new in 3.7.6

- **Capture a frame for a bug report (F12; on a phone, three fingers on the screen).** Saves the picture and a text file:
  the command line that draws that frame again (track, mode, weather, ray tracing, detail, the camera's place and aim,
  the size), where you and your ski are, and the game's whole report. On a PC they go in `fcf-captures` beside your
  save; on Android in `Android/data/<the game>/files/captures`.
- **The water by the bank: the sea bed and shadows once, not twice (ray tracing).** The sea bed's picture comes from one
  place only, so nothing under the water is doubled and there is no line across it near you; the water's surface no
  longer takes a shadow of its own as well as the sea bed's.
- **No jetski seen in the water ahead of it or under it.** The water only shows what really lies below its surface, not
  the ski and rider from the picture it looks through.

## What's new in 3.7.5

- **No more dark band across the road on hills (every PC, phone and Xbox 360).** Round a corner, where the road climbs
  ahead higher than your eyes, the road went almost black from a line onwards, and the line moved as the view tilted.
  The road's surface was taken as facing down wherever it was above the camera; it now faces the way the road does.
- **Phones and the 360: no dark squares of ground past 100 m.** The coarser ground drawn far off no longer falls in the
  shadow of the finer ground the shadow map is drawn from.

## What's new in 3.7.4

- **No band across the road at a distance (ray tracing).** Far ahead, where one pixel covers metres of road, the
  picture could not find the traced light for it and fell back to the shadow map, in a band that slid down the road as
  you looked up. It now matches by how much ground the pixel covers, so the traced light reaches the horizon.
- **The bonnet view gets traced light past the bonnet (ray tracing).** With the camera inside your car, the car itself
  was in what the ray tracer saw and hid the road from it, so the sunlight seemed to stop just past the bonnet.
- **The sea bed shows right round your jetski (ray tracing).** Where the point seen through the water was hidden behind
  the ski or its rider, the water showed a plain colour in a half circle; it now shows the sea bed straight through.

## What's new in 3.7.3

- **Real shops behind the windows (PC).** Along the town's streets, the shop windows at street level are real openings
  now, with glass in them, and real shops behind: a grocer's shelves of goods and a till, a cafe's counter, coffee
  machine and tables, a clothes shop's rails. Their ceiling lights glow, and with ray tracing on they light the rooms at
  night; by day the sun falls in through the glass onto the floor. The glass reflects the sky at a glance and lets you
  see in head on.
- **No more black band across the road ahead (ray tracing).** Far ahead, where the road is seen almost edge on, the ray
  tracer could take it as facing away from the sun and leave it dark from a line onwards; that was also the dark
  patches like building shadows where no building stands.
- **The weather you pick stays (quick races and free roam).** An event file's weather (a starting sky, an event that
  turns it, a drifting sky) plays only in career races, campaign events and the event editor's test drive, where the
  race is the script's own. Elsewhere it had been turning tracks to rain whatever you chose.
- **Neon lights are kept in the track cache**, so a track read from the cache lights its neon for the ray tracer.

## What's new in 3.7.2

- **The sky's light knows what's overhead (ray tracing, Medium and High).** The rays that found contact shadows now
  look 25 m (40 on High) for what stands between a surface and the sky. Under an awning, down a narrow lane or in a
  tunnel the sky's light is properly cut, so those places darken the way they do in life; a wide street hardly changes.
- **Light through the fog is traced (ray tracing, Medium and High, with the fog on HIGH).** By day, buildings, bridges
  and trees cut real shafts of sunlight through the haze as far as you can see. At night, cars and walls cast shadows
  through the glow of the street lamps and headlights, so a beam in the fog shows the car's shadow inside it.
- **The grass no longer glows (every PC setting).** Each blade was lit as if it lay flat facing the sky, so on a slope
  turned from the sun, or in a dip, the ground darkened and the grass did not. Blades now take the slope of the ground
  they grow from, and their lower halves are shaded by the tuft round them.
- **Sharper shadows close in (ray tracing, Medium and High).** The sun is a wider disc, so a shadow is pin-sharp where
  a pole meets the ground and softens the further it falls, as real shadows do.

## What's new in 3.7.1

- **You see through the water properly (ray tracing, Medium and High).** Each ray from the camera now bends where it
  enters the sea and is followed to what it meets: the sea bed, a pile, a hull. So the bottom shows where it really is
  (nearer and shallower than straight through), and things under the water show even where the picture had nothing to
  copy from, such as the edge of the screen or behind a boat.
- **No more line of sunlight across the grass.** With ray tracing on, the grass was the one thing still lit by the old
  shadow map, which only reaches a short way; past its edge the grass was in full sun while the ground under it was in
  traced shade. The grass now takes the traced light of the ground it grows from.
- **A fallen building takes its shadow with it (ray tracing).** The ray tracer still had the building standing, so its
  shadow stayed on the street after it came down.
- **Shadows carry on into the distance with ray tracing off (PC, HIGH).** A second, wider shadow map covers 840 m, so a
  hill's or a building's shadow no longer ends in a line a little way ahead of you.
- **Smoother with ray tracing on.** Growing new grass as you move no longer makes the graphics card stop and wait.
- `--rtview 3` shows where each pixel's sunlight came from: green traced, red the near shadow map, blue the far one.

## What's new in 3.7

- **Lamps, neon and headlights cast real shadows (ray tracing, Medium and High).** At night, every pixel now traces rays
  to the lights round it: the street lamps, the neon on the Deco buildings, your headlights and the other cars'. Lamp
  posts, cars, people and buildings block that light, so neon washes the front of the building it hangs on but not the
  street round the corner, and a car in your headlights throws a long shadow ahead. The lights are as bright as before;
  what's new is that things stand in their way.
- **Light bounces (ray tracing, High).** One more ray per pixel picks up the colour of whatever is nearby, lit by the
  sun, the sky or its own glow, and brings that light back. A sunlit wall warms the pavement beside it, shaded streets
  get a little light from the buildings round them, and neon tints the ground near it.
- **The Linux download has ray tracing.** GitHub's Linux build now has the Vulkan headers, so the Linux client on the
  release page has it built in. The game still starts, with the shadow map, on a machine without Vulkan.

## What's new in 3.6.10.73

- **Ray-traced lighting, through Vulkan (PC, Linux).** On a card that can trace rays (RTX 20 and later, RX 6000 and
  later, Intel Arc), Vulkan now runs beside OpenGL on the same card and fires real rays every frame. Each pixel sends a
  ray at the sun, so shadows reach as far as you can see, not the ~100 m round the car the shadow map covers, and they
  soften at the edges over a few frames. On Medium and High, a short ray into the space around each pixel also darkens
  corners, kerbs and the ground under cars. Pick **Off, Low, Medium or High** under **VIDEO → RAY TRACED LIGHTING**. The
  game picks Low on a dedicated card and Off otherwise, and falls back to the shadow map if anything goes wrong.
  Windows, phones, the web and the 360 keep the shadow map for now. Details are in `docs/RT.md`.
- **The road gets the sun.** The road's triangles face downward, so the dry road was lit as if it faced into the
  ground: it never had direct sunlight, and cars never cast sun shadows on it. It does now, in every build, so dry roads
  look brighter.

## What's new in 3.6.10.72

- **The houses look like houses.** Up close, the Victorian row houses broke the spell, and these fix that:
  - **Front doors:** the door was a pale slab the colour of the steps, standing out like a headstone. It's now a
    painted door (red, green, navy, black, ochre or plum) in a white surround with a fanlight over
    it, up grey stone steps.
  - **Bay windows:** a bay was a shade off its house's colour, and the shader picks a wall's finish from its colour,
    so brick met plaster where the bay joined the house. The bay is now exactly its house's colour.
  - **Ground floors:** houses no longer get shop awnings, roller shutters and shop windows. Their ground floor has
    proper windows like the floors above.
  - **Walls:** most houses are painted weatherboard, lapped boards in the house's own colour, as the real ones in
    San Francisco are. The rest stay brick.
- **Every window has a frame.** Windows used to read as bare grey holes by day. Every window that isn't a shopfront
  now has a frame and a sill: white on houses, a darker reveal on other buildings. Houses' sash windows have glazing
  bars, and all glass shows a little more sky, so it reads as glass. (PC, phones and web; the 360's leaner wall shader
  is unchanged.)

## What's new in 3.6.10.71

- **A falling building no longer drags its neighbours down.** Since the buildings were turned to face the road in
  3.6.10.70, the area flattened under a collapse was a square laid square to the map round the turned building, so it
  reached into the next building along the row and pulled its corners to the ground. The area now turns with the
  building and reaches only 1 m past its sides (2.5 m front and back, for its steps and porch). Only what stood on
  the fallen lot loses its height for collisions too.

## What's new in 3.6.10.70

- **The buildings line the road.** They used to stand on a square grid that took no notice of the road. Now a row of
  buildings runs along each side of it, every one turned to face the road, with its front on the promenade and a narrow
  passage between each two. Out of town the houses by the road face it too, set further back behind a verge.
- **Paths that serve the buildings.** A service lane runs behind each row, all the way along the road, so every
  building has a way round the back. Every third backstreet goes on through the row as a side street and meets the
  road. The other backstreets start at the service lane and run on into the blocks behind. The street lamps light the
  blocks behind the lane. On the 360 the lane is painted too (the side streets are left as paving there, to keep its ground shader short).
- **Snipers and the eye watch you from where they can see you.** A roaming rooftop sniper now picks a roof that can
  see you, and Eyeball Nate comes up where he can see you. The rows along the road had hidden you from many spots.
- **The editor:** a track you draw gets the same rows, lane and side streets along its road, in its town patches.
  Nothing to set.

## What's new in 3.6.10.69

- **The jetski sits in the water.** It used to look as if it floated on top of the water. Now it is drawn about
  22 cm lower, so the sides of the hull are wet and the waves wash along them. When it gets up on the plane at speed,
  it rises about 12 cm of that back out. The rider moves down with it, and the rivals' skis sit the same way. Only
  the drawing changed: it handles exactly as before. The two new numbers, `DRAW_SINK` and `DRAW_SINK_PLANE`, are in
  `jetski.cfg` if you want to tune them.

## What's new in 3.6.10.68

- **Waves break over shoals and leave calm water behind them.** Rolling waves now die away in water shallower than
  about 1.6 m, so they fade as they cross a sandbar, reef or rocks. Behind a shoal, in the direction the waves are
  travelling, the water stays calm: calmest just behind it, spreading a little to the sides, with the waves building
  back over about 250 m. The sea's long swell has its lee too. Shallower shoals shelter more, and rocks and reefs a
  little more than sand. Your jetski rides the same calmer water you see.

## What's new in 3.6.10.67

- **W makes a water race in the track editor.** In 3.6.10.66 it only panned the map, because outside a race the game
  reads W as the up arrow. In the track editor W is W again; the arrow keys still pan.

## What's new in 3.6.10.66

- **Cars with weight.** The body is on springs: it dives under braking and rocks back as the brakes come off, squats
  under power, and rolls into corners and over through a flick. Braking shifts a little more weight forward, so the
  nose bites on the way into a corner. The handbrake eases on and lets go over a third of a second, so you can hold a
  drift and catch it instead of snapping straight.
- **Tyres with a voice.** The wheels roll: a low roar on the road that rises with speed, gravel crackling in town
  lots, a swish on grass, a crunch in sand and snow, a slosh in water, fading from one to the next. A skid on the road
  squeals, a tone that climbs the further you slide. Smaller landings thump the suspension.
- **Volumetric fog (PC, HIGH).** Fog now lies in banks that drift down the streets on the wind, thickest at street
  level and gone 30 m up. The sun throws shafts through it between buildings, and at night the street lamps, the other
  cars' beams and your headlights glow in it. In foggy weather the streets close in. It's worked out once a frame at
  half size, so it's cheaper than the old light in the air, which every surface worked out for itself.
  `--novolfog` turns it off.
- **Fog by height everywhere.** On phones, the web and the 360 the fog now thins with height as on the PC, so
  hilltops and rooftops stand out of it and streets sit in it.
- **Water races in the editor.** **W** makes any track a water race. On one, the ROAD tool's 9 and 0 set how wide
  the course's channel is at each point, from a 16 m canal to an 80 m strait.
- **Shoals.** The new **SHOALS** tool (F9) lays sandbars, reefs and rocks in the sea at a depth you choose. The swell
  dies and foams over them, cars can wade across, and a jetski scrapes and slows over shallows and grounds on anything
  under 35 cm. A shoal across a race course is kept skimmable. The SEA, ISLETS and SHOALS tools are now on the touch
  toolbar too.
- **360: façades.** The building façades (shop signs, shutters at night, posters, air conditioners) now appear on the
  360. They're drawn at start-up as on the PC and packed into one texture, since the 360 has no texture arrays.
- **Two old slips fixed.** Since 3.6.10.52 a landing no longer rumbled the controller, and a jump placed in the
  editor no longer kept buildings and props off its run-up: in each case a note in the code had swallowed the line
  after it. Both are back, and the test that guards against it now catches these forms too.
- **360: better water.** A finer ripple up close, light glowing through the wave crests, a broad path of sunlight
  under the glint, and foam in streaks at the shore, over shoals and on whitecaps.

## What's new in 3.6.10.65

- **Jetski controls on a phone.** Riding a jetski on Android used to leave the on-foot buttons on screen (RUN, JUMP,
  ROLL and a walking stick), none of which ride it. Now it has its own: the steering stick on the left (push it up to
  lean forward, down to lean back), GAS, BRAKE and BOOST on the right, GUN to draw your gun (then FIRE), and OFF to
  get off.
- **No more square bands across the water on Android and the web.** There, wakes are drawn as strips of foam, and at
  racing speed each rider's trail lay as a straight pale slab up to 40 m long and 4 m wide, cutting through the swell.
  Wakes now follow the waves, fade out 14 m behind the boat, are narrower and fainter, and break up into patches of
  foam. Other riders' wakes on the PC look better too.
- The water shader no longer reads the PC's ripple simulation where there isn't one (phones and the web), which on
  some phone GPUs could put blocks of height on the sea.
- On the jetski the camera follows it directly again; this afternoon's trailing on-foot camera lagged behind at
  jetski speeds.

## What's new in 3.6.10.64

- **On foot, you move like a person.** You build up to speed instead of being at a full run in a seventh of a second,
  and a stop takes a step or two. Changing direction arcs round (tight when walking, wider flat out), and turning
  right round at a run plants a foot and pushes back. The body turns smoothly and leans into turns. Kerbs and steps are
  taken over a few frames, and the camera rides over them instead of jumping.
- **Walk, run and sprint each have their own gait.** A walk has short steps, loose arms and the hips rising over each
  step. A sprint has long strides, high knees and pumping arms. The step length matches the speed, so feet don't skate
  any more. The pelvis turns with each stride and drops a little on the swinging side, and you lean into a start and
  back on a stop. Feet are set on the ground under them on slopes and steps. Stand still a while and you shift your
  weight from foot to foot and look about.
- **Footsteps that sound like the ground:** hard road and pavement, grass, sand or snow, splashing water, or the
  metal of a car's roof. They're made in the game, and other players' steps can be heard close by. A sprint across
  sand, snow or open grass kicks up a little dust.

## What's new in 3.6.10.63

- **No more flickering roofs on the 360.** 3.6.10.62's cornices were drawn as whole slabs, so their tops lay over each
  roof only a few centimetres above it, and the 360's depth buffer couldn't tell the two apart. Cornices and bands are
  now just a ring around the wall, so the real roof (its colour, its tank, its shadows) shows on every platform.
  Crowns, crown steps, lantern caps and glass fins now sink slightly into what they stand on instead of resting level
  with it, and dormer windows stand clear of the dormer.

## What's new in 3.6.10.62

- **Architecture.** The city's buildings have real shape now, on the PC and the 360. Older blocks stand on a stone
  base, with a band over the shop fronts, bands every few floors, corner pilasters and a cornice that throws a shadow
  line. Mid-rise flats get mansard roofs with dormers, and some are L-shaped, with a lower back wing. Towers can end
  in a green copper pyramid, a lit lantern under a spire, or a stepped top. Glass towers have fins up every bay and a
  spandrel band at every floor. The 360 gets the same shapes, a little sparser.

## What's new in 3.6.10.61

- **New lettering.** Every word the game shows (the HUD, the menus, the messages, the title) is in Rajdhani Bold, a
  squared-off, slightly technical typeface, instead of the old 5 by 7 pixel font. Letters have their own widths, are
  sharp at any size and any resolution, and carry a thin dark outline and a soft drop shadow so they read over
  anything. The same on the PC, phones, the web and the 360. Lower case works now too.

## What's new in 3.6.10.60

- **A camera with moments.** Wreck a car near you, or wreck your own, and the camera cuts low to the side of it for a
  beat while the slow motion plays, then swings back to the chase. Off a long jump it eases back and up and looks
  down at where you'll land, so the jump is a moment and not a bump. In a slide it moves out to the slide's outside
  and widens a little, so you see the car's flank sweep round instead of the world turning. And when a building gets
  between it and your car it comes in in front of it at once, then eases back out as the way clears.

## What's new in 3.6.10.59

- **Rooms with walls.** 3.6.10.58's offices and lofts ran a room across the whole floor, past the end of the building,
  so their floors and ceilings went on with no side wall. An office room is now three or four windows wide and a loft
  four, each with its walls, and rooms are a little shallower and darker towards the back.

## What's new in 3.6.10.58

- **Floors behind the windows, not a box per window.** A room now runs across as many windows as the building's kind
  gives it, and each building has its own insides: OFFICES are open floors 12 m deep with columns, rows of desks and
  a grid of ceiling light panels, some windows behind blinds, and at night a whole floor is lit or dark together;
  FLATS have rooms two windows wide with painted walls, furniture, pictures and curtains; HOTELS a room a window,
  each with a bed and a warm lamp; LOFTS are open and two storeys high, with a brick back wall, beams overhead and a
  concrete floor; and at street level SHOPS run deep, with shelves of goods, a counter and a tiled floor.

## What's new in 3.6.10.57

- **Streets with character.** The buildings' walls now carry the things that make one street unlike the next, picked
  bay by bay and building by building: grime running down from the sills, shops with a sign board and a striped
  awning in their own colour (some shut behind roller shutters, more of them at night), posters pasted up and torn,
  graffiti tags, rising damp at the foot of the wall, air conditioners and window boxes of flowers under the windows,
  cracked plaster with the brick showing through, drainpipes and sagging cables, ivy climbing some buildings (over
  their windows too), and old painted adverts faded high on others. All drawn by the game when it starts, a texture
  array of twelve layers, on the PC, phones and the web (the 360's walls have their own lighter shader).

## What's new in 3.6.10.56

- **Motion blur.** The world smears as the camera swings and rushes past (the near road and its lines most), while
  your car, or you on foot, stays sharp. MOTION BLUR on the video page: OFF, LOW (the default) or HIGH. It lasts a
  60th of a second however fast the game runs, and it is on every platform: on a PC with OpenGL 4 it knows how far
  away everything is; on the 360, phones and the web it blurs from the camera's turning alone, on top of the speed
  blur that was already there.
- **Depth of field.** When the camera lingers (the pause menu, the results, the race's fly-in, aiming down the sights
  on foot) the background goes soft and what you're looking at stays sharp. DEPTH OF FIELD on the video page, ON by
  default; it needs OpenGL 4 (a PC).

## What's new in 3.6.10.55

- **Every city has its Eye.** The Eye (the Wardens' eye: it stares you down, marks you and sends the Wardens) only ever
  came up through sand, so only Dust Bowl really had one. Now it heaves itself up through any open ground on every
  track while you roam: grass, dirt, snow, a park or an empty lot in town, with a burst of whatever it broke through.
  Never on the road, in the water, or in or on a building. Shoot its pupil to blind it, or pop it with a blast.

## What's new in 3.6.10.54

- **The browser version builds again.** Since 3.6.10.5 the cars' meshes were made only outside the browser build, so
  the web version stopped linking. Fixed, and the web build is 3.6.10.53's game. Nothing else changes.

## What's new in 3.6.10.53

- **The Giant Cactus.** Dust Bowl's last challenge before the portal. Once its other objectives are done, a saguaro 24 m
  tall bursts up out of the sand ahead of you: arms up, red eyes under heavy brows, a jagged mouth and a crown of pink
  flowers. It fires fans of spines at you and slams the ground when you get close (the shockwave bounces your car).
  At half its health it is furious: faster volleys, sooner slams, its flowers gone red. Gunfire anywhere on it,
  rockets, a launcher's rounds, grenades and your bumper all hurt it; a health bar shows how it's going. Down, it
  topples over and the portal opens.
- **Weapons in free roam.** Every track's pick-ups now include guns (an SMG, a shotgun, a rifle, a launcher and a
  sniper rifle among the ammunition and medkits), there after a race too, and the rocket crates work while roaming
  (they were for races only, so from the car nothing could bring down the Sand Elemental). Your own launcher's rounds
  and grenades now hurt the Sand Elemental, the polar bears and the eyeball, as a car's rockets do.
- **Wardens you can find.** While your objectives want Wardens, each landing is announced and each Warden has a tall
  red light over it, seen from across the town.
- **Marine Mayhem: your car stays on land.** Driven into the sea, it sinks once and comes back on the beach where it
  was parked. It used to come back on the racing line, which is the sea, and sank and blew up again and again.
- **Every objective can be done.** A track's jump objective now fits its ramps (Dust Bowl, with none, asks for top speed
  instead), and Marine Mayhem's sea rolls while you roam too, so its jetski jump is within reach.

## What's new in 3.6.10.52

- **The sea has kinds, and you lay them out.** The track editor has a new SEA tool (key 8). Click the water to make a
  stretch of sea, drag it, + and - for its size, R for its kind: calm, swell (the demo's rolling sets), slow rolls,
  fast rolls, or mixed rolls (slow and fast, one crest or two). With nothing chosen, R sets the rest of the sea; left
  on AUTO, a water race gets mixed rolls and roaming gets the swell. A stretch is full strength in its middle and blends
  into the sea round it at its edge. Up to four a track. Rolls aim across the racing line where they are wanted.
  The physics and every platform's water shader (the 360's too) work out the same waves, so you ride what you see.
- **Jumps under the sea.** On a water track a jump placed in the sea stands with its lip at a depth you set (, and .
  in the JUMPS tool, from 1 m out of the water to 3 m under). When the water over it drops (a trough of the swell, the
  flat water between rolls) the deck is bared, your jetski rides up it and flies off the lip; under a crest you skim
  straight over. At 0 m a jetski on calm water always meets it; at 0.3 m (the default) the swell decides; deeper, only
  rough water bares it. A yellow buoy each side of the lip shows where to aim. The computer riders ride them too.
- **A thud when you land.** The chase camera gives a small, quick knock when your car or jetski comes down (a few cm,
  a fraction of a degree of roll, gone in a third of a second), bigger the harder you land. Fixing it found an older
  bug: a car coming down off a jump counted as landed a frame early, so the landing's suspension squash, camera dip
  and BIG AIR message never happened. They do now. Another car landing near you no longer dips your camera.
- **Buildings sit on the ground.** A building's base was set from the ground at its corners and middle only, so a dip
  under a wall left it standing on air. Now the whole footprint is checked every 2.5 m. Its steps and containers reach
  down to the slope under them, and Frostbite's research huts have a footing.
- **Fixes.** On a custom track, the town and the rocks are kept clear of the editor's jumps (a dumpster once stood
  at a jump's foot). A crash with a fresh save folder, from the track cache, is fixed.

## What's new in 3.6.10.51

- **Rolls across the racing line.** In Marine Mayhem's races the sea now sends rolls across your path: a sharp crest
  with flat water behind it, slow (28 m apart) or fast (70 m apart, quicker and higher), one crest or two close
  together. Each set lasts 14 to 20 seconds, then the water calms for a few seconds before the next. They are aimed
  across the line about 50 m ahead of you, from one side or the other, so you meet them head on. The 360 draws the same
  rolls, and the physics floats every ski on exactly what you see.
- **Flowers for air.** Land a jetski after half a second or more in the air and you earn a flower, plus one more for
  every 0.4 s beyond that, up to five. They count towards your levels like any other flowers.

## What's new in 3.6.10.50

- **Rooms behind the windows.** Every window had been the same stretched reflection of the sky. Now each one looks
  into a room (the trick is called interior mapping): as you drive past you see its back wall, floor, ceiling and side
  walls shift with your view, each room its own (the paint, a wood or carpet floor, furniture against the back wall, a
  picture, curtains half drawn in some), dim by day and lit warm or cool at night when its lights are on. The sky is
  only a faint reflection on the glass now, stronger at a glancing angle. On the 360, a lighter version: each window its
  own room colour and brightness, darker in from the frame, its shader no longer than before.
- **Marine Mayhem's races roll again.** Races there ride the bigger rolling sets from the jetski demo (0.3 to 0.8 m,
  surging), which turned out just right to race on; roaming and Bayside's lake keep the calmer ones.

## What's new in 2.9.9.12

- **The editor stands on its own.** All the editing (tracks, events, test drives) is in **fcfedit** alone, which
  opens on its track screen: F4 the track editor, F6 a new track, F7 the events, ENTER a test drive. The game itself
  no longer has the editors, so it's smaller and has no editing keys to hit by accident. It still plays custom tracks
  and their events.
- **Rockets lock on ahead, minis first.** A rocket only locks on to what's in front of you (the half ahead), and a
  mini Warden there before any car.
- **Downloads:** the editor is its own file in each release: `FCFEdit-Linux` and `FCFEdit-Windows.exe` (2.9.9.13).

## What's new in 2.9.9.10

- **The web game's close-up shading.** Shadows round your car and the reflections on it were missing in the browser
  (the shadow map and the reflection cube were left unbound after their own passes); now it looks as it does on PC.
- **The web build works again.** 2.9.9.8 and 2.9.9.9's radio code broke the browser build (backslashes in its
  JavaScript); fixed, and the page takes a command line for checking a scene (`?arg=--state&arg=3`).
- **Android:** NITRO accelerates too (one thumb for both); a thumb on GAS stays on GAS (sliding onto DRIFT or BRAKE
  no longer lets go of the throttle), and a touch just off its edge counts; the speedometer sits just above GAS.

## What's new in 2.9.9.10

- **The web game's close-up shading.** Shadows round your car and the reflections on it were missing in the browser
  (the shadow map and the reflection cube were left unbound after their own passes); now it looks as it does on PC.
- **The web build works again.** 2.9.9.8 and 2.9.9.9's radio code broke the browser build (backslashes in its
  JavaScript); fixed, and the page takes a command line for checking a scene (`?arg=--state&arg=3`).
- **Android:** NITRO accelerates too (one thumb for both); a thumb on GAS stays on GAS (sliding onto DRIFT or BRAKE
  no longer lets go of the throttle), and a touch just off its edge counts; the speedometer sits just above GAS.

## What's new in 2.9.9.9

- **Sound settings.** Options has an **AUDIO** page (TAB to it; LB/RB on a pad): MASTER, MUSIC, ENGINES, EFFECTS and
  WEATHER volumes (0-150 %), where the races' music comes from (RADIO / YOUR OWN / OFF), and **RACE SONG**: one of
  the mp3s in your `music` folder for every race, or each track's own. Saved; on every version, the web game too
  (whose race song is each track's own, from the site).
- **fcfedit is the whole editor.** It opens on the track screen, the hub: **F4** the track editor (a built-in track
  in place, SHIFT+F4 a copy), **F6** a new track, **F7** the track's events, ENTER a test drive. **F7** in either
  editor opens the other on the same track; ESC in the event editor goes back to the track screen. In the track
  editor **M** picks the track's music from the mp3s in `music/` (it writes the event file's `music` line). The game
  itself has all of this too (F7 on its track screen).
- **The radio takes the best stream.** From a playlist it plays the highest bitrate its titles name (AAC / Ogg
  entries last, since the game plays MP3), and shows it: `RADIO: PLAYING 256 KBPS`. The station is louder (as loud as
  your mp3s); the web game plays it at the browser's full volume under your MASTER and MUSIC settings.

## What's new in 2.9.9.8

- **The radio on the Xbox 360.** The XEX streams the station itself: put `radio.txt` (or `radio.pls`) in the `music`
  folder beside the XEX. The 360 has no https, so it needs the station's **http** address (or an http relay).
- **A music button on the pad:** RB on the pause screen or the title cycles RADIO / YOUR OWN / OFF (M on a keyboard).
  The pause screen shows which is on.
- **The radio says what it is doing** (on screen and in the log): connecting, playing, lost, an https address the
  360 cannot use, or a stream that isn't MP3 (an AAC or Ogg one).
- **Web game:** a `.pls` / `.m3u` address in `radio.txt` is read and its first stream played (if the station allows
  another site to read it; if not, it says so: then put the stream's own https address there).

## What's new in 2.9.9.7

- **https stations, and the station's playlist file.** Save a station's `.pls` (or `.m3u`) as `music/radio.pls`
  (or paste its text into `radio.txt`) and the game plays it, trying each entry in turn. https addresses now work on
  PC and Windows too (through `curl`, which Windows 10+, macOS and Linux have; on Windows it runs hidden). The web game
  plays the playlist's first entry in the browser (it needs to be https).
- **The built-in G-funk songs are off.** You hear your mp3s and the radio; where a track has neither, it is quiet.
  `gfunk 1` in `fogcityfury.cfg` brings them back.

## What's new in 2.9.9.6

- **Internet radio in the races.** Put a station's stream address on the first line of `music/radio.txt` (a
  Shoutcast / Icecast MP3 stream such as `http://host:port/stream`, or its `.pls` / `.m3u`) and the races play it,
  cross-faded over the game's music; the menus keep `main.mp3` and the showdown its own. **M** cycles RADIO → YOUR OWN
  → OFF (saved). Lost stream: your own music comes back and it retries every few seconds. PC, Windows and Android read
  `http` streams; the web game plays it in the browser and needs an `https` stream (its page is https); not on the 360.
  `--radio URL` for one run. Check a station's terms before you ship it in a game.

## What's new in 2.9.9.5

- **Your own music.** Put mp3s in a `music` folder beside the game and each track plays its own:
  `main.mp3` for the menus, `track0.mp3` … `track6.mp3` (numbered like the event files: `track1.mp3` goes with
  `track1.fcfe`), `showdown.mp3`, and a custom track's name (`MYTRACK.mp3`).
  A track's event file can name another with a line `music funky` (plays `music/funky.mp3`). Online the event file is
  the server's (the lobby's `events` folder), so **the server picks each track's song**; every player hears it if they
  have that mp3, and the web game fetches it from `music/` beside its page. No file: the built-in song, as before.
  Songs loop and cross-fade (1.5 s). Any bitrate and sample rate; 320 kbps is fine. The file is read off the game
  thread and decoded a frame at a time on the audio thread, so nothing stutters. fcfedit: `music NAME` / `music none`.

## What's new in 2.9.9.4

- **Weather starts where the file says.** A track's lap-1 weather event is now the sky from the grid on (and online, in
  the lobby before it), so nothing snaps when the lights go green; the later events turn smoothly from there.

## What's new in 2.9.9.3

- **Bots fight fair.** Each AI car gets one rocket a lap and fires it at a car close ahead; they no longer take crates,
  shields or ghosts.
- **Wrecks are ghosts.** A wrecked car flickers, you drive straight through it, and it is gone in five seconds.
- **No edge fling, on every track.** The car now drives on the road exactly as it is drawn (flat across, from its centre
  line) instead of the 3 m height grid under it, which near the edges was up to half a metre out and bumpy. And the climb
  a car carries off the ground is the road's over the last couple of metres, not one frame's lip. Steep crests still
  launch you; the city's gentle bridges lift the quicker cars only.
- **AI drivers: Easy, Medium, Hard.** On the Options sticks page (TAB to it). Hard is how they drove before; Medium
  is 8 % slower, Easy 16 %. `--ai 0|1|2` on the command line.
- **Lobbies.** The events' weather now plays online too (the server runs it, clients blend it). `deploy/lobbies.conf`
  gives each lobby its own flags; tracks rotate; lobbies read the `events` folder.
- **The web game is online only**: Enter on the title goes straight to the lobbies.

## What's new in 2.9.9.2

- **Race online in the browser.** The web game now joins the lobbies: it talks WebSocket through the site, and
  `fogcityfury-wsbridge`, run with the lobbies, passes it on to them. Browser, desktop, Android and 360 players race
  together. Setting it up: `docs/WEB.md` (one Apache line, and the bridge beside the lobbies).

## What's new in 2.9.9.1

- **Eight online lobbies.** `deploy/fcf-lobbies.sh` sets up eight dedicated servers on one Linux machine, 10 players
  each, on UDP 27015-27022, as services that start with the machine. The online screen lists all eight at thadav.com
  (an existing list gets the new ones added once). See `docs/NETWORK.md`.

## What's new in 2.9.9

- **Play it in your browser** (the first step of 3.0). `make web` builds the game for a web page: the same game,
  compiled to WebAssembly, drawn with WebGL2, about 4 MB with nothing else to download. Saves and your tracks are
  kept in the browser. Single player for now; online lobbies come next. Putting it on a site: `docs/WEB.md`.

## What's new in 2.9.8.6

- **Bring in any car.** `tools/blender/fcf_car.py` takes a car model as it comes (`.blend`, `.glb`, `.fbx`, `.obj`,
  `.dae`... or the `.zip` it was downloaded in) and puts it in the game: it finds the wheels, the front, the paint, the
  glass and the lights itself, cuts it to a size the 360 is happy with, and adds it to the car screen. See
  `models/README.md`.
- **Secret cars.** An added car can be hidden behind a code (`--code`): type it on the main menu and it is unlocked
  (saved with your settings).

## What's new in 2.9.8.5

- **Wardens stand aimed.** A Warden with a misfire to come stands at its spot facing where the rocket goes, cannon on
  it, from the start of the race. Once it has fired it turns back onto its beat and walks (offline; online they walk
  as everyone sees them).
- **fcfedit: the track's own crates, shields and ghosts are yours to edit.** Click one of the faint ones and they all
  become placed ones where they stood: drag them, `DEL` the ones you don't want.
- **fcfedit: the lap each comes out.** Select a crate, shield or ghost and press `+` / `-` to set the lap it appears
  (`SHIFT` for all of its kind). Saved as `lap N` on its `pickup` line.

## What's new in 2.9.8.4

**The track editor edits THE track, not a copy.**

- **F4** on a built-in track now edits that track itself. It saves as `events/track0.fcft` ... `events/track6.fcft`,
  in the same folder as the track's race files, and the game reads it over the built-in shape at start (PC, Android
  and the 360: copy the events folder beside the XEX as before). The track keeps its name, hidden keys and tune.
- **SHIFT+F4** still makes a copy of your own (the old F4).
- **F8** in the editor puts the original back (the file goes). Deleting the file does the same.
- Online, everyone races the original tracks (the server and the other players have those).
- **The 360: buildings coming down no longer choke it.** Their dust is a tenth of the puffs there (a little bigger),
  and a small mesh made mid-race (the rubble) no longer sets aside 3 MB to build.

## What's new in 2.9.8.3

**The career begins: five races for each track.**

- **CAREER** on the track screen (MODE) opens the track's **race list**: its five races, each one's name, mode (race
  or rampage), weather and laps, and your best place in it.
- **Pick one and race.** It starts like any race, the camera coming down from above, with you on the grid **where
  you finished last time on this track** (the first time, at the back).
- After the race, ENTER roams on and ESC goes back to the list.
- **Each race is its own event file**, built in fcfedit: race 1 is the track's own file (`track0.fcfe`), races 2-5
  are `track0-r2.fcfe` ... `track0-r5.fcfe`. F1-F5 in fcfedit pick the race, and the strip under the top bar sets its
  name, mode, weather and laps. Without a file, a race has its default (a clean race, a storm, a rampage, a storm
  rampage, the final).
- **fcfedit: deleting a mini Warden (or anything) works with a placing tool on.** With R, H or G on, a click on
  something already there placed a crate on it; now it selects it. DEL says what it deleted, and "NOTHING SELECTED"
  when nothing is.
- **Ghosts.** A new pick-up: use it for **7 seconds when you pass straight through other cars** (the racers, and
  other players online on your screen). Two round each lap; fcfedit places them too (`G`).
- **Shields and ghosts are held, then used.** Drive through one and it's kept (up to 3 of each); use it when you
  choose. The panel above your rockets shows what you hold and which is selected.

  | | Keyboard | Xbox 360 / pad | Touch |
  | --- | --- | --- | --- |
  | Use the selected one | `X` | D-pad up | the SHIELD / GHOST button |
  | Switch shield / ghost | `Z` | D-pad left / right | SWAP |

- **Levelling up: how many rockets you hold.** Every race you finish earns experience (more the higher you place);
  each level, every 10, holds one more rocket: **5 to start, up to 10**. Each crate gives two, up to what you can
  hold, and that crate is gone for you until your next lap (the others stay). Rockets, shields and ghosts are only
  picked up in races, not while roaming. Your level shows on the results.

## What's new in 2.9.8.2

- **Xbox 360: the events folder found where it really is.** The console has no working folder, so `events\` beside
  the XEX wasn't found. It now looks in `game:\events`, `game:` being the folder the XEX was started from wherever
  it's kept (any drive, any folder). The log lists every try.

## What's new in 2.9.8.1

- **Your car drives itself after the flag.** While the results are up, the autopilot takes your car on round the
  track (no nitro, no rockets) until you press ENTER to roam on, or leave to the menus. It's not online or in the
  showdown.
- When the clock runs out the results say **RACE OVER**, not TIME UP.

## What's new in 2.9.8

- **Your fcfedit events on the Xbox 360 without a rebuild.** Copy the `events` folder (the `track0.fcfe` ...
  `track6.fcfe` files fcfedit saves) beside the XEX; the 360 reads it at the start of each race, over the events built
  into the game. Without the folder nothing changes.

## What's new in 2.9.7

- **fcfedit: ROAM MINIS on or off.** The groups of three mini Wardens that drop in while you roam a track aren't
  placed events, which is why they never showed in the editor. **ROAM MINIS** at the top of the event list (`E`)
  turns them off for the track; your own placed mini Wardens still come, roaming or racing.

## What's new in 2.9.6

- **fcfedit: rocket crates and shields, one by one.** `R` and `H` put them where you click. Once a track has any,
  they replace its own; drag to move, `DEL` to remove.
- **fcfedit: mini Wardens one by one, and armed.** SPLIT turns a group into one event per mini Warden, each with its
  own roof spot and landing ring. Each gets a **WEAPON**: its one rocket at the car (a rifle at you on foot, for the
  rooftop ones), or a **MACHINE GUN** that fires bursts at your car, from the ground or from the roof.

## What's new in 2.9.5

- **A STICKS page in the options** (TAB, or LB / RB on a pad, to the third page):
  - **STEERING SENSITIVITY** (50–200 %) shapes how the car turns for each push of the left stick (a pad on PC, Android
    and the Xbox 360) and of the touch steering stick. Higher turns more for a small push; lower is finer around the
    middle; a full push is always full lock. A small graph shows the curve.
  - **AIM STICK** (25–300 %): how fast the right stick turns you on foot.
- **Android: a steering stick.** In the car the left thumb gets a wide thumb-stick wherever it lands in the lower left:
  slide right to steer right; past full lock the middle follows your thumb, so the way back is short. **TOUCH
  STEERING** on the STICKS page brings back the old < and > buttons; **TOUCH STICK WIDTH** sets how far the thumb
  slides for full lock (narrow, medium, wide).

## What's new in 2.9.4

- **fcfedit's preview has a tape.** While previewing a race in the event editor: `F5` pauses, `F6` / `F7` go back and
  on (5 s, `SHIFT` 1 s, a single step when paused), `F8` / `F9` play it from 0.1x to 4x, `F10` jumps to just before the
  last event that went off, `HOME` to the start. A panel under the race clock marks each event on the tape and the race
  time it went off at, so trigger lines and timings can be tuned without driving the lap again. Going back replays
  the race exactly; drive during playback to take over. See [docs/FCFEDIT.md](FCFEDIT.md#the-previews-tape).
- Smoke, sparks and the camera's shake no longer draw on the race's dice, and cars start a race with nothing left
  over from the last one, so a race run twice from the same start is the same race.

## What's new in 2.9.3

- **Roam on after the race.** On the results screen, ENTER (A on a pad, ROAM on a touch screen) carries the race's
  world on as free roam, from where your car stopped. The racers go home; the mini Wardens and the town's ammunition
  and medkits come out, and the keys are there to find. ESC (B, MENU) goes back to the menus as before. After a
  rampage's showdown too, back in your car. Not after an online race, a championship round or the editors' test
  drives. Leave the roam from the pause menu.

## What's new in 2.9.2

- **Bumping has consequences for the computer drivers too.** Their cars take damage the way yours does: hard knocks
  (from you or each other), bursts beside them, and whatever they are knocked into. A hurt car smokes, then burns;
  at no health it is wrecked, and back on the road whole after the usual wait. Their damage never slows them down.
- **Their health shows over their cars** once they have been hurt: green, amber, then red, close by.
- **A hard side knock puts them off the road.** They slide off onto the verge for a few seconds, slower on the dirt,
  and steer back on; a building or deep water in the way is a crash (into the sea, a wreck). A nudge never does it,
  and nothing knocks them off a bridge or out of a tunnel.
- They mend slowly as they drive, as your car does. Not in MANIC or online.

## What's new in 2.9.1

Back to basics.

- **The computer drivers are the 2.8 ones again, with three things added.** The 2.9 racing line, defending and slides
  are gone. Now:
  - across the road they steer like cars: the sideways speed builds and eases off, and the nose points the way the
    car is going (no more sliding sideways on a rail);
  - they go round a slower car on one side and stay on that side until they are past;
  - with no room either side they sit behind it instead of driving into it.
- **The stock tracks carry no scripted events.** Every trigger line and event (misfires, collapses, leaps, mini
  Warden drops, weather changes) is gone from the seven tracks, ready for your own in fcfedit. Dolphin pods and
  Warden posts stay.
- **No guns lying about outside rampage.** The town has ammunition and medkits only; guns are in the showdown ring.
- **The drive to the showdown ring looks right.** Cars sit on the road instead of sinking into its edges, nose up a
  hill instead of down, and steer smoothly, turning more gently the faster they go.
- **Android on foot:**
  - the GUN button shows the gun in hand, in its rarity's colour, with the rounds in the magazine;
  - a tap on it opens a menu of the guns you have;
  - a finger on the right of the screen is the crosshair and the trigger: the shot goes where it is, locking on to
    anyone right by it. Held at the right edge or near the middle, the view turns that way;
  - DUCK is now CROUCH.

## What's new in 2.9

- **The computer drivers race a proper line.** Before each race the game works out a racing line for the track
  (wide in, clip the apex, wide out), how fast each bend can be taken on it, and where the braking has to start.
  The drivers follow it instead of the middle of the road, each with a slightly different idea of it.
- **They overtake.** A driver that catches a slower car goes round the side with more room; with no room it sits
  behind until there is, instead of driving into it. On a straight, a driver being caught eases a little towards the
  side it is being passed on.
- **They slide.** Hard through a bend the tail steps out, the tyres smoke, and the car carries a little more speed.
- The method follows the robots of TORCS and Speed Dreams; the code is our own (see [CREDITS.md](CREDITS.md)).
  Rockets, shields and shortcuts work as before.

## What's new in 2.8

- **Showdown bots find their way.** The game now builds a walking map of the ring with Recast & Detour, and the
  bots use it to go round buildings, walls and parked cars instead of walking into them.
- **Showdown bots fight like Quake III's.** Their fighting is adapted from the Quake III Arena bot code: they
  circle-strafe at the range their gun likes, jump and crouch in a fight, chase to where they last saw you, and
  back off for a medkit or a better gun when hurt or under-armed. Each has its own character (skill, reaction
  time, how much it jumps and crouches, how it holds the trigger).
- **You can circle-strafe.** With the mouse or a pad's right stick to look, sideways is a pure sidestep and the
  racer faces where you look. (With keys or a touch stick alone, the view still swings round as you sidestep.)
- A small behaviour tree (`src/bt.h`) now lays out what a bot does each step.
- The game is free software under the GPL v3 or later; see [CREDITS.md](CREDITS.md) for what it is built on.

## What's new in 2.7.2

- **Rampage bots take the quickest way to the ring, not the shortest.** The road is fast, paved backstreets are
  slower and dirt is slow, and they drive at those speeds. So they stay on the road, cut through the alleys where
  that saves time, and go across country only when the road goes a long way round.

## What's new in 2.7.1

- **The triggers are pedals.** Pull the right trigger part way and the car holds a lower speed; all the way is full
  throttle. The left trigger brakes as hard as you pull it. Small bars above the CAR meter show both pedals while a
  pad is in use, and the 360 writes the raw trigger readings to dbgprint.txt.
- **Aim down the sights with LB** (held) as well as the left trigger. On foot RB is the next gun and Y the last one.
- The 360 title now carries its version (2.7.1).

## What's new in 2.7

Gunplay, along Fortnite lines but in the game's own spirit: quick, clean and satisfying.

- **Weapon handling**
  - Every gun has a magazine. It clicks and reloads itself when empty; R (pad X, touch RELOAD) reloads early. Pistol
    0.85 s, rifle 1.45 s, SMG 1.3 s, launcher 1.55 s; the shotgun loads shell by shell and firing stops it.
  - Quick swaps: 1-5, the mouse wheel and Q (last gun); pad LB/RB and Y; tap or swipe GUN on touch. A swap takes
    0.25 s and cancels a reload.
  - Rarity on gun pick-ups: grey, green, blue, purple, gold. Better guns hit a little harder, spread less and reload
    faster; each glows its colour and its name shows in that colour.
- **Movement**
  - Jump (Space, pad A, touch JUMP), crouch (C or Ctrl, pad B, touch DUCK), slide (crouch while sprinting), and
    climbing onto low walls, crates and cars (jump at them). Roll moves to V / Left Alt / the right stick.
  - Crouched you're slower, steadier and harder to hit; you can stand on bonnets and roofs.
- **The racer, reworked:** broader build, collar, race number on his back, visor, gloves, knee pads, heavier boots.
  Guns held in both hands: low and ready, up at the target, shouldered down the sights. Knees bend and arms swing as
  he runs; poses for jumps, crouches, slides and climbs.
- **Enemies that fight back**
  - Rooftop snipers show a red laser on you for about a second before they fire. Break line of sight and the shot is
    called off.
  - Mini Wardens that land take cover, step out to fire short bursts (their muzzle glows first), and one of a group
    goes round your flank.
  - Mini Wardens are plated: pistol and SMG rounds lose damage at range; shotgun, rifle, grenades, fists and headshots
    go through. A vest no longer covers the head in a showdown.
  - Showdown bots go for a medkit when hurt.

## What's new in 2.6.3

- **Rampage bots reach the ring.** They drive the shortest way there from wherever they are: down alleys, round water,
  straight across open ground when it's clear. All five get in on every track, and nobody is dropped at the ring's edge.
- **The Wardens and UFOs keep moving** while everyone drives to the ring (they used to freeze).
- **Car damage in races.** Walls, other cars, rocket bursts and cars blowing up beside you wear your car down (the CAR
  meter). Hurt, it smokes and loses top speed and pick-up; badly hurt, it burns; at nothing it's wrecked and comes
  back whole. It mends slowly as you drive, fully at the start/finish line or with a shield. Not in MANIC or online.
- **Every weapon hurts mini Wardens:** fists, every gun, grenades and the car's rockets (rifle rounds and grenades used
  to glance off).
- **INCOMING!** flashes when a Warden fires a revenge rocket at you, with a warning tone and an arrow pointing at it
  (and its distance) until it lands.
- **Tidier event messages:** short, upper case, one colour for warnings, one for good news, one for information,
  and no repeats piling up.
- **Your car stays drawn** in the in-car camera when you're out of it.
- **Dolphins leap higher:** about 5.5 m up over 16 m, each leap a little higher or lower, bigger dolphins higher.

## What's new in 2.6.2

- **Every track's script is reworked so each lap plays differently.** Everything is set off by lines across the
  road just ahead of you, so it happens where you can see it.
  - **Lap 1:** a Warden misfires and a tower comes down. On Midnight Mile, where no Warden stands by the road, the
    first tower simply gives way.
  - **Lap 2:** another building collapses on its own, with a shake and "THE CITY IS COMING DOWN!".
  - **Lap 3:** a third comes down, with "IT'S ALL COMING DOWN!".
  - Each track keeps its one Warden where it was, because moving Wardens changes how they fight the race.
  - **Every lap:** dolphins leap beside the road just as you pass.
  - **Weather:**
    - Bayside Breaker and Lagoon Loop: a storm breaks on lap 3.
    - Summit Switchbacks: fog rolls in on lap 2.
    - Harbour Deep and Midnight Mile: rain on lap 2.
  - Midnight Mile and Hilltop Heights keep their rooftop snipers. Twin Isles, the endurance track, gets a lap 1
    misfire, its mini Warden drop and dolphins.
- `--survey` also gives the road's direction at each sea spot (for scripting leaps alongside the road). A
  scripted rocket's burst no longer draws on the race's random numbers, so scripted moments don't change how the
  rest of the race plays out.

## What's new in 2.6.1

- **MANIC is you against your own ghost.**
  - You're alone on the track, starting from the middle of the start line.
  - Your best lap on that track drives alongside as a see-through ghost, in step with your current lap.
  - Under the clock, GHOST shows how far ahead (green) or behind you are, live; checkpoint splits compare against
    the ghost too.
  - Beat your best lap and that lap becomes the new ghost. It's kept per track in `<save>.ghostN`.

## What's new in 2.6

Gunplay, part 1 of 4: how a hit feels.
- **Headshots:** a small head hitbox takes double damage, with a bright tink and a yellow marker. A rifle round to
  the head drops a rooftop sniper in one.
- **Damage numbers** rise off whatever you hit: white for the body, yellow for the head, blue for armour. A
  shotgun's pellets add up into one number.
- **Crosshair bloom:** firing fast opens it. Settled, still and down the sights, your first shot goes exactly
  where you aim.
- **Recoil:** each gun throws the view up its own amount, with a little sideways wander, and it drifts back.
- **Kills** get a bigger red marker and a two-note sting.
- **Damage falls off with range** for the pistol, SMG and shotgun; the rifle holds its damage to its full range.

## What's new in 2.5

- **MANIC**, a new mode: a time trial over the laps you set.
  - The field still drives, but as see-through ghosts with no contact.
  - There are no rocket crates or shields on the track, nobody fires (Wardens and mini Wardens included), and
    there's no countdown clock.
  - Lap times show as you cross the line (green when it is your best), and splits at each checkpoint compare
    against your best lap.
  - The results list every lap, the total and the record. The best total for each track and lap count is kept
    (`<save>.trial`).

## What's new in 2.4

- **Aim down the sights on foot:** hold the right mouse button (on a pad, the left trigger).
  - The camera comes in over your shoulder and zooms, with a crosshair that turns red over a target and shows the
    range.
  - You face where you look, and left and right **strafe**.
  - Shots go exactly where the crosshair is, high or low, so rooftops are in reach.
- **Rooftop snipers:** mini Wardens can now stay up at the edge of a roof. Once you're on foot and in their sight,
  they shoot at you. Any gun brings them down, and they come apart into Warden pieces. Hilltop Heights and Midnight
  Mile have them. In fcfedit, a MINI WARDENS moment's THEN THEY setting is now JETPACK DOWN or STAY UP AND SNIPE.
- **Pick-ups in town:** boxes of rounds and medkits on the paths between the buildings, away from the road. There
  are about 30 a track, and each comes back 40 seconds after it is taken.
- **Dolphins laugh:** shoot one (or lob a grenade at it) and it chatters and whistles at you. It can't be hurt.
- Fixed: the golden UFO, cars and their shadows no longer warp over a building that has come down. Only the
  town's own shapes are flattened where it stood.
- Test flags: `--onfoot`, `--ads`, `--aimat X Y Z`, `--aimmini`, `--aimdolphin`.

## What's new in 2.3

- **Dolphins** (Tarnyloo's *Dolphin*, CC-BY 3.0): pods live in the sea all race. They wander, keep to deep water,
  and surface to breathe with their back and fin cutting the water and a wake behind. At the spots a track sets, the
  nearest one races over, comes out nose first with a small ring, arches over and dives back in with a big splash.
- **Swells and a tide:** the sea's surface moves now. Long rolling swells (gentle on a clear day, bigger in a
  storm, never Wave Race big) fade out in the shallows, and the whole sea rises and falls slowly. The rougher the
  weather, the faster the chop and the more whitecaps.
- **Weather that changes mid-race:** a WEATHER event turns it (the sky, fog, rain, grip and sea all blend over a few
  seconds), and a track can let its weather drift by itself, telling you what's coming.
- **Mini Wardens off the rooftops:** they jetpack down to the roadside and take a shot at you as you pass.
- **Every track has a scripted moment:** towers come down on Hilltop Heights, Summit Switchbacks, Harbour Deep and
  Lagoon Loop. Dolphins leap on six tracks, minis drop on Midnight Mile and Twin Isles, the rain rolls in on
  Midnight Mile's second lap, and the weather drifts on Bayside Breaker and Twin Isles.
- **Online:** a server sends its event files (`--events DIR`, or `events/` beside it), so online races play the
  same moments.
- **fcfedit:**
  - **DOLPHINS** (`D`): click the sea for the pod, then each spot where they leap.
  - **MINI WARDENS:** where cars set it off, the roof, then where they land.
  - **WEATHER CHANGE.**
  - **The event list and timeline** (`E`): every moment, and the laps it happens on. Click a lap to turn it on or
    off, and turn drifting weather on or off from there.
  - Paths are drawn for everything that moves: a rocket's line, a leap's arc and a jetpack's drop.

## What's new in 2.29.2

- **fcfedit is much easier to use** (new guide: [docs/FCFEDIT.md](FCFEDIT.md)):
  - **Warden misfires in one click.** Click a Warden and choose **+ MISFIRE**. It gets its own trigger line, a rocket
    and a message. Drag the red ring onto a building and that building comes down when the rocket hits; on the ground
    it just explodes.
  - **New moments, step by step** (`N`): choose what happens, then click what the bar asks for (where cars set it off,
    the Warden, the building...). **+ THEN…** chains the next step after any step.
  - **A chain box** spells out the selected moment in plain words ("WHEN YOU CROSS WARDEN 1 TRIGGER → WARDEN 1 FIRES
    AT BUILDING 528, IT FALLS → MESSAGE").
  - **Changing track:** **< PREV / NEXT >** buttons, or the `<` `>` keys.
  - Plain names: EXPLOSION, MESSAGE, BUILDING FALLS, TRIGGER lines. A Warden's rocket is drawn from that Warden.
- Hilltop Heights' script is just the Warden misfire now (the confusing rooftop rocket from 2.28 is gone)

## What's new in 2.29.1

- The water sliders do three times what they did: WATER RINGS raises the rings' waves 3x (and still sets their size),
  SPLASH MIST throws 3x the spray (1.5x on the Xbox 360, where overlapping spray is what its GPU likes least)

## What's new in 2.29

- **Buildings come down.** A rocket aimed at a building with "brings it down" set, or a collapse event, drops it into
  its own dust: concrete slabs thrown out, rubble left on the lot (and cars meet the rubble, not the old walls). Up to
  four a race
- **Warden misfires:** a rocket can be fired from a Warden's cannon (Warden 1-4, or the nearest), wherever it has walked
  to, with a flash at the muzzle
- In fcfedit: FIRED FROM and BRINGS IT DOWN on rockets, key 7 for a collapse
- Hilltop Heights: on the first lap a Warden's cannon misfires and the tower ahead on the left comes down

## What's new in 2.28.1

- fcfedit saves again: CTRL+S (and CTRL+Z, SHIFT for fine steps, ALT to drop a target off a building) were read after
  the keys were let go, and W A S D were taken as arrow keys; there is a SAVE button at the top right as well

## What's new in 2.28

- **Scripted events on any track**, and **fcfedit**, the event editor to make them (see `docs/EVENTS.md`): draw
  trigger lines across the road, place rockets, blasts, splashes, shakes and messages, and set for each what sets it
  off (a line, a lap starting, a race time, another event), on which laps, after what delay, how often, by what chance
  and by whose car. Aim a rocket at a building by dropping its target on it; set where each Warden starts walking.
  Preview a race with the events in the editor, then save
- Hilltop Heights has the first script: a rocket streaks across the road ahead as you pass the gate, every lap
- `make fcfedit` (Linux) and `make windows` (fcfedit.exe); the same editor is in the game with `--evedit`

## What's new in 2.27

- A new car: the **Ronin 120**, an early-70s Japanese sedan, light, rear-driven and eager to turn. Round headlights,
  chrome bumpers and door mirrors, steel wheels; it takes any paint like the others
- It is the first car made in Blender: the Blender conduit (`tools/blender/fcf_model.py`) brings a model into the game
  for every platform, trims it to the triangle budget, and bakes its soft shading (in the wheel arches, under the
  bumpers, between the panels) into a texture the car shaders use, on the Xbox 360 too
- Online, an older version of the game shows the Ronin as a Stallion

## What's new in 2.26

- Under the bonnet: game.cpp (3,150 lines) is split into eight files by job: serverlist, settings, combat, driving,
  update, scene, hud and input (game.cpp keeps the start-up and the main loop, 740 lines). The 95 lines over 300
  characters are broken up. The compiler sees exactly the same code as 2.25 in every build: nothing in the game changes

## What's new in 2.25

- Under the bonnet: the Xbox 360 build is one title now, "Fog City Fury" (the bring-up's test builds and their
  switches are gone, about 300 lines), and every 360 shader gets its vertex layout from the shader build itself, so
  a new effect can't go missing the way the space track's planet did
- Nothing in the game changes: same look, same handling, same tracks

## What's new in 2.24

- A town that looks like one: stepped towers, office towers on shop podiums, blue glass office blocks, round glass
  towers, brick flats with balconies, and warehouses with sawtooth roofs and roller doors by the water
- On the roofs: parapets, air-conditioning plant, stair houses, water tanks, masts with red aircraft lights, helipads
- At street level: shop signs that glow at night and canvas awnings over the shop windows
- Every building stands where it did and is the same size and height (only its look changed), so the routes,
  shortcuts and keys are all where they were
- Xbox 360: the space track's planet is back and its road is see-through again (their shaders never got the mesh
  vertex layout, so the planet drew nothing and the road came out solid)

## What's new in 2.23

- The Wardens walk more like something alive and heavy: they turn onto their path gradually, shift their weight
  over the foot that carries it, rise and settle with each step, roll heel to toe, and rock when a foot comes down
- They track the UFOs: the head follows them in, the cannon comes half up while one circles, then fully on it, led
  ahead so the rounds meet it; a UFO is always brought round in front of the Warden before it is shot
- The cannon is a proper rotary gun now: it winds up, fires a burst of about 35 rounds with muzzle flashes and
  tracers walking onto the target, kicks with every round, throws out brass cases that tumble, bounce and ring on
  the ground, then winds down smoking
- Xbox 360: the space track's shaders rewritten without the features the console's compiler may refuse

## What's new in 2.22

- Xbox 360: the space track's road is see-through slime with gold and silver sparkles inside it, the sky is full of
  stars, and the planet has its own shading (clouds, the sea catching the sun, the glow of its air, town lights at night)

## What's new in 2.21

- Sliders in Options > Video for the size of the water rings, the amount of splash mist and how thick the grass is

## What's new in 2.2

- A secret track: find the golden UFO in Roam (follow its beam of light), park under it, and race the Space Ring,
  a road of see-through green slime with stars inside, round a planet made of the game's islands
- On a roam server the golden UFO takes everyone to space together, then back to roaming (servers need updating:
  protocol 11)

## What's new in 2.11

- Anti-aliasing now also smooths edges inside surfaces (lit windows, road lines) and very bright edges, which
  multisampling alone left jagged
- Grass reaches further (about 190 m) in three steps of detail and takes the ground's colour at its far edge, so you
  no longer see it arrive

## What's new in 2.1

- Grass no longer pops in: it fades in with distance, with a second, lighter ring of grass out to about 125 m
- Grass on the verges along the road in town
- Landing in the water throws up a column of mist
- A third UFO for every Warden, and some come down in the sea with a splash

## What's new in 2.0

- Track editor on phones (touch) and with a gamepad
- Grass in the fields that sways in the wind (PC and Android); roadside grass on the Xbox 360
- Splashes: cars, bullets and blasts leave rings on the water (PC and Android)
- Custom tracks get a sandy beach along every shore, and town keeps off it
- New touch controls: round buttons with icons, tappable server and track lists
- Keys jingle faintly when you are near one
- Wardens lob rockets over buildings; mini Wardens come in groups of three
- Xbox 360: headlights on the night circuit

## What's new in 1.74

- Xbox 360: no longer dropped from online lobbies while it builds the track
- Cleaner waterline where undersea tunnels meet the sea

## What's new in 1.73

- Shared tracks go to a vote: the lobby sees a map of the track and says yes or no
- Everyone who plays a shared track keeps it; the server then goes back to its own track
- Tidier towns on custom tracks; nitro pickups on the starting grid

## What's new in 1.72

- Shortcuts can be tunnels: in the editor's Tunnel tool, click a shortcut (right click takes it back up)
- A shortcut can no longer start or end inside a tunnel
- Brightness setting in Options > Video (starts at 85%; 100% is the old look)

## What's new in 1.71

- Share your own tracks online: SHARE TRACK in the lobby (T / Y) sends one to the server and everyone gets it
- Server: --no-uploads turns sharing off

## What's new in 1.7

- Online roam: fogcityfury-server --roam (everyone shares the same mini Wardens)
- Servers can host custom tracks: fogcityfury-server --tracks DIR (players download them on joining)
- Mini Wardens can be hurt with fists, pistol, SMG and shotgun; fists are always selectable

## What's new in 1.6

- Free roam: mini Wardens drop in now and then (red dots on the map). Beat them with your fists for flowers that level you up and unlock attributes. Run one over and the Wardens fire back.
- Track editor: place jumps and hide up to five keys on your own tracks. Del on the track screen deletes one of your tracks.
- Smoother shortcut joins; bots brake for them.

## What's new in 1.5

- **Track editor (PC).** Build your own tracks in the game: on the track screen press **F4** to edit the
  track shown (a built-in track is edited in place, saved as `events/trackN.fcft`; SHIFT+F4 for a copy) or **F6** to start from scratch. Drag the road,
  raise hills and dig lagoons, lay undersea tunnels and shortcuts, pick the sky, weather and song, then
  press **Enter** to drive it and **F4** to jump back. Tracks save as small text files (`.fcft`) you can
  share. See `docs/EDITOR.md`.
- **Twin Isles**, a new endurance track: two islands joined by two glass-roofed undersea tunnels and a
  causeway, two hill shortcuts, four Wardens, and its own G-funk tune. Races run twice the laps you pick.
- The undersea tunnels are dry inside, the camera stays inside the tube against the wall, and the
  glass-section road edges match the tunnel's tint. Fish keep to deep water; UFO wrecks never land in a tunnel.
- Bots and the autopilot slow down and steer round Warden feet and falling UFOs; reset puts you on a
  clear lane past anything blocking the road.
- Online play needs everyone on 1.5 (new track list).

## What's new in 1.47

- Harbour Deep and Lagoon Loop bring undersea glass-roof tunnels, dry roads below sea level, surface causeways and new music.

## What's new in 1.46

- Two shortcuts on every track; Wardens shoot down UFOs that land as solid wrecks (road wrecks obstruct traffic) and plant giant flowers; Warden feet are solid; showdown bots no longer run at unreachable rings; the showdown has its own song. Xbox 360 now ships the verified lean XEX.

## What's new in 1.45

- A G-funk song for each track and the showdown; the Xbox 360 release now uses the verified lean XEX (previous downloads were plain builds).

## What's new in 1.44

- Town streets now meet the main road with a grass verge, kerbstone and brick promenade, on PC, Android and Xbox 360.

## What's new in 1.43

- Nitro jets you can see; rain shows on the 360; the shortcut is one smooth curve with kerbs; windows sit properly on the buildings; town paving meets the road cleanly.

## What's new in 1.42

- Nitro jets you can see; rain shows on the 360; the shortcut is one smooth curve with kerbs; windows sit properly on the buildings.

## What's new in 1.41

- Two Wardens on every track, walking round the buildings with their feet on the ground.

## What's new in 1.40

- **The Warden**: a giant harbour mech idles by Sunset Causeway, then patrols beside the road on every track.
- **Shadows draw each piece of ground once**, reducing duplicate work on Android and Xbox 360.

## What's new in 1.39

- **Faster on Android**: phones and tablets draw the world in chunks, as the Xbox 360 does: nothing out of view, simpler ground in the distance, small props only up close. It looks the same.
- **Shadows** draw each piece of ground once (the 360 drew it four times over).

## What's new in 1.38

- **Sunset Causeway shortcut**: a backstreet route through town gives racers and bots another way to the finish.
- **Shields**: a shield pick-up protects a car from one hit.
- **Bot rockets and car bumps**: opponents can fire rockets and cars now jostle instead of passing through each other.
- **Xbox 360 port**: the full game runs on RGH/JTAG consoles, with cross-play against PC and Android.
- **Controller button prompts**, a faster track select, and a new H.J.B Enterprizez start-up logo.
- **Network hardening and protocol 7**: malformed packets are ignored; all clients and servers must use the matching protocol.

## What's new in 1.37

- **Xbox 360 port**: the full game now runs on RGH/JTAG consoles, with cross-play against PC and Android.
- **Controller button prompts**: menus show the matching gamepad buttons.
- **Faster track selection**: previews build only for the track you stop on.
- **New start-up logo**: H.J.B Enterprizez in spinning gold blocks.
- **Network hardening**: malformed or impossible car-state packets are ignored.
- **Online compatibility**: protocol is unchanged, so version 1.36 players can still join.

## What's new in 1.31

- **West-coast funk soundtrack**: a new swung score with drums, a gliding bass, electric piano and a
  high sliding lead, replacing the metal soundtrack.
- **Shorter grab phase**: the showdown countdown to grab guns and take position is 15 seconds, down from 30.
- **Ready-up screen restored online**: the lobby lists every player with READY or WAITING, shows
  how many are ready, and shows the start countdown.

## What's new in 1.3

- **Showdown at the finish line**: the top three finishers fight on foot at the finish, not at a
  separate site. The three cars are parked round the line and you get out beside them.
- **Podium drivers fight**: the other two drivers are on foot too, as fighters with their own guns.
- **Shrinking ring**: the ring starts wide, tightens after about 50 seconds of fighting, and closes
  hard once two fighters are left. Outside it, your health drains in steps.
- **Pick-ups**: guns, medkits and body armour lie around the ground during the 15 second grab phase.
  Race places matter: the winner starts with 50 armour, second with 25.
- **Better character and gun models**, with recoil, flinch and a fall animation.

## What's new in 1.2

- **Showdown camera**: on foot, the view follows the person from behind, so you can see who you are
  fighting. The race clock now stops at the finish, and the rampage race shows its time.
- **Showdown site**: a beacon marks the site on the road, with its distance and direction on the HUD.
- **Gun and health panel**: your current gun and health sit at the bottom of the screen during the showdown.

## What's new in 1.1

- **Rampage mode** (third option on the mode menu): a race, then a showdown. The winner drives to a site halfway
  round the track, gets out, has 30 seconds to grab guns, then fights the others on foot. A ring
  closes in once two fighters are left; stand outside it and your health drains. Last one standing wins.
- **On foot**: press G to get out of a car that has almost stopped, and G again beside it to get
  back in. Walk with the steering and throttle keys; walls and cars stop you.
- **Guns**: pistol, SMG (hold to fire), shotgun and rocket launcher. Change weapon with Q. Guns unlock
  as you collect hidden keys: 5, 10 and 20 keys in total.
- **Cleaner touch controls** on Android: buttons are frameless and see-through, and light up while held.
- **Build and release fixes**: the Windows and ARM64 server builds are now verified on every release,
  and the Android APK ships with the release when it builds.
