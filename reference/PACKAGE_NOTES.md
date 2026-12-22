# Package notes

This package separates the supplied material into documentation (`docs/`) and source (`src/`). `docs/OVERVIEW.md` preserves the opening overview from the original document in a readable format.

## Included source files

- `src/platform/gfx_vk.h` — Vulkan device/capability skeleton. Raster functions are stubs, and `rtFrame()` contains placeholders rather than BLAS/TLAS and dispatch implementation.
- `src/shadow_vis.comp` — ray-query sun visibility compute shader.
- `src/denoise.comp` — temporal visibility denoiser.

## Planned files referenced but not supplied as file contents

The original build plan mentions these, but the document did not provide their contents as separate code payloads: `src/platform/gfx.h`, `src/gfx_vk_rt.h`, `src/shaders_rt.h`, `src/game/settings.h`, and `Makefile`.

Accordingly, this is an organized source/specification package, not a complete or ready-to-build Vulkan backend. The included `gfx_vk.h` explicitly leaves raster draw calls unimplemented.
