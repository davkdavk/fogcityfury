# Building interiors (4.0)

Interiors are glTF 2.0 binaries (`.glb`): the format Blender exports, any polycount, proper materials. They are built
into the game (`src/data/interior_data.h`), read at start-up (`src/engine/gltf.h`, `src/engine/interior.h`) and fitted into the town's
buildings as each track is built. They are drawn by the world shader like everything else: lit by the sun through the
windows, shadowed, ray traced on High, fogged.

## Making one

- **Metres, +Y up** (Blender's glTF exporter does the axis change itself: keep Blender's +Z up there).
- **The room's street side is z = 0** (the shop window and door); its back wall is at the depth it needs. **x is
  across**, centred on 0.
- **An empty called `fit`**: its scale is the room the interior needs, x wide, y high, z deep. A building's room must be
  at least that big for the interior to be put in it.
- **Shell materials** named `floor`, `wall` and `ceiling`: the engine lays their textures over the room it is put in,
  whatever its size (floor at 1 m a texture, walls and ceiling at 2 m). Meshes with these materials are a preview only.
- **Everything else** is placed as it is, its back to the room's back wall, centred across. It is solid on foot.
- **Textures**: a material's base-colour texture (PNG). Its alpha is how much it shines (0 matt, 1 glossy). Textures
  are scaled to 256 x 256. A material without a texture is drawn in its base colour.
- **Lamps**: materials with an emissive colour are lamps' glow (left out for now: the room's own lights are used).
  Empties called `light...` mark lamps, with a custom property `colour` ("r g b").
- **The file's name** says where it goes: `shop_*.glb` for shops.
- **Anything reaching the top of `fit`** (y = its height) is stretched or cut to the room's own ceiling: partitions and
  wall-height fittings.

## Adding one to the game

Put the `.glb` in `assets/interiors/` and run `make interiors` (it rebuilds the generated shops, then embeds every `.glb`
there into `src/data/interior_data.h`). Assets must be your own, CC0 or otherwise permitted.

## The kit and the generator (4.1)

`tools/interiors/make_shops.py` makes the shops' interiors from nothing: a kit of tiling textures (tiles, boards,
concrete, brick, plaster, wood, steel, packets, paint tins, clothes, produce, pastries, a chalk menu, pegboard, tools,
a mirror...) and pieces (shelving with stock, counters, tills, tables, chairs, clothes rails, racks, a partition with a
doorway), and a generator that lays out four kinds of shop (a grocer, a cafe, a hardware store, a boutique) over the
two widths the town's shop rooms come in (6.6 m and 9.4 m; 7 m deep, 2.6 m high, stretched to each room's ceiling).
Each has a stock room behind a partition, its door, a light switch by the street door, and stock. The game puts the
widest interior a shop takes into it, picked by the shop's place; most shops get one. Textures shared between files
are kept once.

## At play (4.1)

- **Indoors**: every shop room is a room to the shaders: the sky's light only through its windows, its own lamps, none
  of the outside's fog, the eye opened a little inside. `FCF_DEBUG_INDOOR=1` prints the rooms and lamps near the
  camera, `=2` draws them (red: inside; green: the lamps' light).
- **Markers**: `door` (scale: width, height, thickness; extras `colour`): hung on its left, it swings open away from
  whoever comes to it and shuts behind them, solid while shut. `switch`: walked up to, it turns the room's lamps off or
  on. `crate`, `drum`, `bin`, `cone`: physics objects on the room's floor. Only in shops you can walk into.

## What is next

Interiors for every building (cutting doorways into the town's other buildings), more kinds of room, upper floors.

## 4.4: every building

Every building that isn't a row of shops gets a ground floor to walk into (`world.h` `walkInsBuild`, after the ladders
are placed). The door goes in the face nearest the road whose ground is level and open, inside and out, with no ladder
up it. The building's ground box is replaced by walls round the room, a floor slab and a block over it. `cutDoor` cuts
the doorway out of the building's meshes (and the façade's ledges and frames across it) and `clearInside` removes what
the building had made where the room now is. The room is a `lobby_*` (offices, flats) or `hall_*` (warehouses)
template from `tools/interiors/make_shops.py`: its shell, its fittings (solid on foot, except what lies flat on the
floor), its stock, ceiling lamps and a zone. `FCF_NO_WALKINS=1` leaves them out; `FCF_WALKIN_LOG=1` lists them.

The rooms near the camera have light probes (`scene.h` `bakeProbes`): four each, at head height, each an ambient cube
of the lamps' light bounced once off the room and of the sky seen through its front. `shaders.h` `probeAt` blends the
four by position and reads them by normal. PC only (`FCF_HIGH`); the ray tracer's bounce takes over on High.
`--noprobes` turns them off.

## Whole buildings (6.1)

`src/engine/towers.h` (inside `struct World`) draws the buildings you can walk through. `towerPlan()` picks the plots and
grows each to fit, off the streets; `towerMake(t, out, mode, which)` makes one: `TW_DATA` its solids, doors, rooms and
stairs (always there), `TW_NEAR` its picture in full, `TW_FAR` a shell. The looks are `LK_PLAIN`, `LK_FLATS`, `LK_GLASS`,
`LK_DECO` and `LK_HOME`. A storey is 4 m; its shaders know that.

- **Finding a wall:** the town grid holds one box a building. `hullOf` and `hullNear` find the solids inside it.
- **Streaming:** `namespace tws` in `src/game/scene.h` keeps those within 95 m in full (14, or 4 on phones), one made a
  frame. `FCF_TOWERLOG=1` logs what is drawn.
- **To test:** `FCF_NO_TOWERS=1` leaves them out, `FCF_TOWERS=n` limits them, `FCF_TOWERS_ALL=1` lists them in the report.

**Lifts and glass (6.2).** A lift comes when its button is pressed and goes to the floor chosen in the cab
(`interior_play.h`, `stepLift`; tests: `FCF_LIFTTEST`). Panes break (`glass.h`): shot, blasted or run through, and they stay
broken for the match (tests: `FCF_GLASSTEST`). A building's far shell fades off its real one over 0.9 s (`tws::FADE`).
