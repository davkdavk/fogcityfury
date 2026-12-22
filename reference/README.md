# Fog City Fury — Ultra / RT package

Not part of the upstream tree. Start with [docs/OVERVIEW.md](docs/OVERVIEW.md), then read the files below in order and copy `src/` next to the game's `src/`.
1. [docs/ULTRA_RT.md](docs/ULTRA_RT.md) — what Ultra is, presets, frame order, acceleration structures.
2. [docs/SHADOW_CONTRACT.md](docs/SHADOW_CONTRACT.md) — the `FS_COMMON` branch and the visibility buffer.
3. [docs/BUILD.md](docs/BUILD.md) — files, the `gfx.h` include, the Makefile target.
4. [src/platform/gfx_vk.h](src/platform/gfx_vk.h) — device, swapchain prerequisites, `rtFrame` / `rtPreset`. Raster is stubbed.
5. [src/shadow_vis.comp](src/shadow_vis.comp) — sun visibility compute (`GL_EXT_ray_query`).
6. [src/denoise.comp](src/denoise.comp) — temporal accumulate used by Ultra Low.

The OpenGL, WebGL, Android and Xbox 360 backends stay the default. Ultra is `-DFCF_GFX_VK` on desktop, and it falls back to the shadow map when the device has no ray query.

Floor: RX 6650 XT, 1080p, preset Low, about 60 fps. Do not default that card to High.
