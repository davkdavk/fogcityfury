# Eyeball Nate

The creature that heaves itself up out of the sand in free roam (src/game/eyeball.h, 2.9.9.24).

- **Model:** "Eyeball Monster – 3D Game-Ready Creature Asset" by **Nate_003**: https://nate-003.itch.io/eyeball-monster-3d-game-ready-creature-asset
- **Terms:** bought on itch.io (name your own price) for use in this game; the page offers it for use in your own game
  projects. No separate licence file came with it. What's in the repo is a reduced conversion (above), not the
  original files. Credit: Nate_003.
- **In the game:** `src/data/model_eyeball.h`, made from the .blend by `tools/blender/fcf_eyeball.py` (needs `pip install bpy`):
  the textures are baked into vertex colours, the tentacles slimmed to 6% of their faces, the subdivision taken down,
  the cornea (see-through in Blender) left out, and the iris painted by position (orange, a dark rim, a slit pupil).
  The .blend itself is not kept in the repo (11 MB); regenerate from the original.
