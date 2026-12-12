# Building interiors (4.0)

Interiors are glTF 2.0 binaries (`.glb`): the format Blender exports, any polycount, proper materials. They are built
into the game (`src/interior_data.h`), read at start-up (`src/gltf.h`, `src/interior.h`) and fitted into the town's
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

## Adding one to the game

Put the `.glb` in `assets/interiors/` and run `make interiors` (it rebuilds the sample, then embeds every `.glb` there
into `src/interior_data.h`). Assets must be your own, CC0 or otherwise permitted.

## The sample

`tools/interiors/make_shop.py` makes `assets/interiors/shop_grocer.glb` from nothing: shelving with stock, a gondola, a
counter and till, a drinks fridge, produce crates, a door mat, ceiling panels, and its textures (tiles, plaster,
ceiling tiles, wood, steel, laminate, a packet atlas, produce, crate wood, rubber).

## What is next

Indoor zones (the sky light, sun, fog and rain off inside), indoor lights, doors and switches, physics crates inside,
then a modular kit and a generator that fits rooms to every building.
