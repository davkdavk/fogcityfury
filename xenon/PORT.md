# Xbox 360 port (branch xenon-port)


Toolchain: xsdk (not libXenon). Test in Xenia. Only the xenon-port branch is
pushed to; master is the desktop game, and patches from Claude come in as
files applied with `git am -3 <file>`.

**Since 2.25 there is one 360 build:** `xenon/build_game.sh` makes `build/game/lean.xex` ("Fog City Fury", title
0x46434C31). The diagnostic titles and switches described further down (flat, noise, water, cull, draw-mask, object,
sky-behind, depth-fill, no-prepass, no-Hi-Z, material debug) were removed; those notes are kept as the port's history.
Each program's vertex layout now comes from the shader table (transform.py -> pack_shaders.py -> makeProg).


## Done
- src/platform/platform.h: timing, threads, audio device, gamepad and error dialogs
  are behind plat:: (step 1).
- The game reads its own input event list (step 2a).
- xenon/fcfcar: an xsdk test title drawing the real Stallion with the game's
  car shader compiled for Xenos. Works in Xenia.
- xenon/transform.py + xenon/build_shaders.sh: GLSL to Xenos for all ten
  programs (20 stages). One command; all compile. The world shader is a
  lighter version on the 360 (the full one is too big for Xenos).
- src/actors/carspec.h: car specs shared by the game and xenon/extract_car.cpp.
- Step 2b: every draw call goes through src/platform/gfx.h (the interface, with a
  spec of every function at the top); src/platform/gfx_gl.h is the OpenGL backend.
  Desktop renders byte-identical to before. 61 tests pass, plus the 4
  rendering tests (`python3 tests/run_tests.py --render`).
- `src/platform/gfx_xsdk.h` and the `plat::Display` backend build the real game XEX.
  `xenon/build_game.sh` uses `~/xsdk` and `~/xsdk-gcc`, applies
  `xenon/patches/xsdk-display-lut.patch`, and copies `xenon/dbgprint.txt`
  beside the XEX so startup breadcrumbs appear in Xenia's log.
- The C++ runtime probe passes global constructors, `new[]`, a 64 MiB vector,
  `std::string`, throw/catch, and `fopen` (null without a test file).
- Xenia-specific fixes: bypass XSDK's unsupported timezone import; package
  shader containers in big-endian word order; store each program's own literal
  counts; restore EDRAM targets after resolves; use LDR at 720p to fit EDRAM.
- XSDK sampler rebinding is done immediately before draws. `data(..., true)`
  streams dynamic UI/particle vertices through two fenced 8 MiB arenas;
  `data(..., false)` uses persistent GPU memory for buffers such as skid marks.
- `--xsdk-passes 0..3` selects direct, post, shadow, and reflection passes;
  the XSDK build defaults to 0, so Xenia needs no launch arguments.


## Current Xenia Verification
- Pass-0 XEX reaches `boot: frame 3 complete` in Xenia without a crash. The user
  reports the screen is cyan/black; title text is absent, cars are thin slivers,
  city fronts collapse into a diagonal strip, and ground looks red. The user
  confirms that red surface was not water; the RGH sky-only build shows the sky
  and brown below-horizon colour.
- XSDK source inspection: `gpu_draw.c:595` encodes `size_bytes / 4` (dwords)
  shifted by 2. Xenos' fetch constant size is 24 bits (`xe_gpu_vertex_fetch_t`),
  so its field limit is 16,777,215 dwords, not 65,535. The game nevertheless
  chunks at 5,461 48-byte vertices (262,128 bytes) as a conservative test.
- Allocation instrumentation in `gfx_xsdk.h` checks ranges, failures, and
  running bytes. The 30-second object-test run made 222 app GPU allocations,
  totaling 53,936,128 live bytes including two 8 MiB stream arenas; no null
  allocations, overlaps, or 512 MiB-budget warnings appeared. XSDK itself has
  no fixed GPU sub-pool: `xsdk_gpu_alloc` page-rounds and calls
  `MmAllocatePhysicalMemoryEx` over the physical address range.
- Vertex layout fields in xsdk are ordered `usage, usage_index, format,
  stream, offset_bytes, components, per_instance`; the port now uses designated
  initializers and logs the `world` layout. Xenia reports stride 48 and
  POSITION/FLOAT3/0, COLOR/FLOAT3/12, TEXCOORD0/FLOAT3/24,
  TEXCOORD1/FLOAT2/36, TEXCOORD2/FLOAT1/44. This matches the struct and fcfcar.
- The XEX rebuilt with the current layout and sampler mapping at
  2026-11-19 08:26:31 and reached frames 1-3 in Xenia. Sampler log entries show
  units mapped to xsc slots, e.g. world `uEnv` 1->0, `uShadow` 0->1,
  `uDetail` 6->2; UI `uFont` 3->0; post `uTex` 4->0, `uBloom` 5->1.
- The latest build's `xenia_scan` did not list `lookAt`, `perspective`,
  `drawCar`, `setCommon`, or a named matrix-builder function. It did flag
  `UI::text` (`rldic r10,r10,3,57`), `World::decorate` (`rldic r4,r4,47,1`),
  and `update` (three `rldic` instructions); Xenia silently skips these, so
  the UI result in Xenia is not conclusive.
- The c85f2bd RGH log stopped after repeated `persistent-stream-buffer`
  free/alloc pairs as skid marks grew. `data(..., false)` now starts at 256 KiB,
  doubles capacity, and retires old blocks only after their last-use fence.
- `xenia-hwdiag.log` shows one persistent marks allocation of 262,144 bytes and
  no repeated reallocation during its 30-second run. It also shows ten
  `hardware-frame begin/end` pairs: each begin status is 0, and each 2-second
  fence wait returns status 0 / complete=1. The log calls are `xsdk_log_write`
  to xsdk's synchronous file handle.
- The user reports that 10668cf renders correctly in Xenia, but hangs on the
  RGH console in its first real frame: `present_begin=0`, then fence 548 returns
  `0xC00000B5` / incomplete, and subsequent frames time out. The preceding
  colour-only startup frames work. `xenon/fcfcar` draws and animates its car on
  the same console. Whole-group constant uploads are ruled out by the user.
- The previous full-game XEX was
  `xenon/build/game/fogcityfury.xex`; it reached frame 3 in Xenia, where
  unsupported instructions make visual results unreliable.
- The first six diagnostic masks (0, 1, 64, 144, 6 and 95) isolated the initial
  RGH hang and are recorded below. The current four-title follow-up set is
  built by `XSDK_DRAW_MASKS=ON ./build_game.sh`; outputs are in
  `xenon/build/game/`: `draw_mask_64.xex` UI only, `draw_mask_8.xex` water only,
  `draw_mask_16.xex` all cars only, and `draw_mask_23.xex`
  sky+terrain+props+all cars. Wreckage+pickups is deferred until these four
  pass, as requested.
- `DM_WRECKAGE` is separate from `DM_CARS`; the default mask enables both,
  while the all-cars diagnostics omit wreckage and pickups.
- Each diagnostic logs `draw: <group> queued` immediately before its first-frame
  draw group. The existing `hardware-frame begin/end` fence diagnostics remain
  enabled for the first ten frames. The draw-group markers are limited to the
  first rendered frame to keep the synchronous log concise.
- The mask builds change draw selection only; no framebuffer, texture,
  depth, stream, shader or draw-submission behavior was changed for this test.

## RGH First-Frame Investigation
- Frame order matches the xsdk samples: `plat::beginFrame` obtains a present
  address and `gfx::beginFrame` sets the screen target; `render` selects the
  screen target, configures clear-on-resolve and queues draws; `presentFrame`
  resolves, records a fence, then `plat::endFrame` calls `xsdk_present_end` and
  waits on that fence. `samples/triangle/main.c` and `samples/cube/main.c` both
  set a target, draw, resolve, then end presentation.
- `docs/GUIDE.md` says `xsdk_gpu_set_target` sets a colour target and a depth
  surface in eDRAM, but resets the depth test. `samples/cube/main.c` explicitly
  calls `xsdk_gpu_set_depth_stencil` after setting its target. The first mask-6
  run skipped the sky path that normally turned depth testing back on; its
  see-through buildings were consistent with depth testing being off.
- Step 1 now sets the screen target explicitly with
  `xsdk_gpu_set_target_at(w,h,color_tiles,0)`: the depth surface occupies tile
  0 and the colour surface starts after it. The backend reapplies its cached
  depth/stencil state after every target setup. `gfx::clear` sets depth clear
  to far (`1.0`) and enables colour/depth resolve clears. xsdk's whole-target
  resolve establishes Hi-Z automatically when `xsdk_gpu_hiz_fits` accepts the
  surface; the title does not call a private Hi-Z helper.
- Every target setup after a mid-frame resolve now also calls `Prog::use` for
  the active program and flushes its current uniform groups and sampler slots.
  This restores shader state and texture slot 0, which xsdk's resolve leaves
  unset, before the next draw in pass levels 1-3.
- RGH verification of `xenon/build/game/draw_mask_6.xex` from 8701b43 confirmed
  opaque buildings and working depth. The earlier 6-9 fps result remains; the
  next isolation step is now unblocked.
- `gfx::drawFull` issues `xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, 3)` without
  a vertex stream. xsdk implements that as an auto-indexed draw (`AUTO_INDEX` in
  `src/gpu_draw.c`); `samples/triangle` and `samples/cube` both use vertex
  streams, so neither is a hardware sample of the no-stream case. No stream
  reset was added, keeping the sky diagnostic focused on the existing path.
- `docs/GUIDE.md`, “Memory the GPU reads,” requires aligned GPU memory, volatile
  32-bit writes and invalidation after CPU writes. The game's stream arena copy
  uses volatile word stores and calls `xsdk_gpu_invalidate` before draws; this
  path is retained in the UI diagnostic.
- Pass 0 still binds the existing shadow D24S8 texture and environment cube,
  although that pass does not render either texture first. No fallback texture
  was introduced, so the masks also preserve this suspected game-vs-`fcfcar`
  difference for the requested console comparison.
- Clear-only issues no draw calls. As the guide notes, the first frame after
  `xsdk_gpu_open` resolves whatever was already in eDRAM; a resolve then clears
  eDRAM for the next frame. Startup's colour-only diagnostic frames run before
  the first game frame.
- Logs from the `64dda31` first-pass diagnostic build showed clean first-frame fences for
  masks 0, 1, 6 and 144. The user's visual report: clear-only 60 fps; sky-only
  displays correctly at 20 fps (about 50 ms/frame); car-only displays at 60
  fps; terrain+props displays with see-through buildings at 6-9 fps. The user
  retested mask 6 with 8701b43 and confirmed opaque buildings and working depth;
  performance remains the issue. Frustum and back-face culling remain for step
  3 and have not been changed.
- `runtime:` lines are emitted about once per second with a cumulative frame
  count; subtract adjacent counts to estimate FPS after each performance change.
- On the current four-title set, the user reports that all-cars (16),
  sky+terrain+props+cars (23), and UI (64) run correctly. Water-only (8) hangs
  on frame 1: its log reaches `draw: water queued`, then fence 550 times out
  with `0xC00000B5`. The water group is isolated as the hang source; the group
  test does not yet distinguish its `uHeight` sampling from blending/state.
- FPS from the console: UI-only and all-cars-only are 60 fps; mask 23 is 5-9
  fps; sky-only is about 20 fps. Thus terrain+props and sky dominate current
  frame time, not cars or UI. The 5-9 fps mask-23 reading is the pre-step-2a
  baseline. The user reports the 0533aeb terrain/props depth pre-pass did not
  improve mask-23 FPS; keep that pre-pass. Sky-only's 20 fps is a separate cost.
- Wreckage+pickups-only remains deferred until requested; its previous mask-95
  appearance was not an isolated test, and the title state has no wreckage with
  crates hidden. No synthetic sample wreck was added.
- FPS measurements use `runtime:` lines, emitted about once per second with a
  cumulative frame count; subtract adjacent counts for each interval.
- Water bisection builds use `FCF_WATER_TEST=1|2|3 xenon/build_game.sh` and
  produce `xenon/build/game/water_test_1.xex` (RGBA8 packed height, nearest),
  `water_test_2.xex` (R16F, discard replaced by alpha 0), and
  `water_test_3.xex` (R16F/discard, flat normal). Each changes only the named
  water factor; these are Xenos-only diagnostics, not fixes to default behavior.
- The measured texture source height range is `[-67.266, 82.933]` across the
  four tracks. Test 1 therefore encodes `[-96,96]` as
  `clamp((h+96)/192,0,1)*65535`, with R=high byte and G=low byte; the shader
  decodes using `R*65280 + G*255`. The margin covers every measured terrain.
- Each Xenos program load logs its fragment microcode slots, xsc kill/discard
  and loop presence. Slot count is container `sh_size/12`. Baseline world is
  1184 slots, sky 994, water 2986 (`kill_gt`, no loop). The perf builds report
  world/sky: flat 10/11 slots; noise 468/485. Both perf variants have no kill
  or loop in world or sky. All stages compile with xsc's 64-pixel-GPR budget;
  `xsc.md`'s relevant limits are 64 GPRs, four nested hardware loops and 255
  passes per loop, with discard unsupported inside a hardware loop. There are
  no loops in these fragment programs, and xsc.md specifies no total slot cap.
- Performance builds use `FCF_PERF_TEST=flat|noise xenon/build_game.sh`, both
  `DRAW_MASK=23` and Xenos-only: `xenon/build/game/perf_flat.xex` is the
  geometry ceiling test; `perf_noise.xex` uses a CPU-filled, fixed-seed
  256x256 RGBA8 noise texture on unit 7, all channels equal, linear/repeat, no
  mips. Its `vnoise` is one lookup, `fbm` remains four lookups, and the pass-0
  shadow function compiles to 1. No shader text or water behavior is being
  changed beyond these diagnostics.
- `src/base/shaders.h` remains unchanged. Claude's lean-shader patches are commits
  `eb7fdf2`, `30fa372`, and the black-ground fix (only
  `xenon/lean_shaders.py`; do not edit that file). The latest patch makes the
  lean depth program use the same vertex shader as ground/world. It also removes
  the broken unit-6 detail sample from lean ground/road and uses the sky colors
  instead of the unwritten reflection cube for cars.
  `FCF_PERF_TEST=lean xenon/build_game.sh` builds `lean.xex` and `lean_23.xex`
  by default; all 14 programs / 28 stages compile with glslang and xsc. Default
  lean builds use cell culling, four-level LOD, the depth pre-pass, and draw the
  sky first (`FCF_SKY_BEHIND` and `FCF_SKY_DEPTH_FILL` are not defined).
  The rebuilt default `lean.xex` Xenia capture at
  `/tmp/lean_skyfirst_title.png` shows the sky whole in the title view.
- The Xenos backend assigns the L_MESH vertex-fetch layout to the lean-specific
  `ground`, `road`, `wall`, and `misc` programs as well as `world`/`depth`.
  After rebuilding, `depth.vert.bin`, `ground.vert.bin`, and `world.vert.bin`
  have identical MD5 hashes. Xenia's earlier normal-shader title screenshot
  showed very dark ground/road and a black hill-shaped region over the sky.
- `Prog::set` now writes a uniform to both vertex and fragment constant blocks
  when both declare it. The lean world fragment shader shares `uSkyHor` and
  `uWet` with its vertex shader; leaving the fragment copies zeroed made the
  road's sky-lit color black.
- Comparison titles are disabled by default. CMake options
  `FCF_XSDK_LEAN_NOPREPASS`, `FCF_XSDK_LEAN_SKYFIRST`,
  `FCF_XSDK_LEAN_NOEFFECTS`, `FCF_XSDK_LEAN_DEPTHFILL`, and
  `FCF_XSDK_LEAN_SKY_BEHIND` keep them available for later; setting
  `FCF_XSDK_LEAN_NOHIZ=ON` with `FCF_PERF_TEST=lean` additionally builds
  `lean_nohiz.xex`, which drops Xenos Hi-Z after the screen target is set each
  frame. `FCF_LEAN_DEBUG=mat` separately enables `lean_debug.xex`. The
  no-effects mask is 343 (all default bits except water and effects). Lean
  runtime logs report FPS, slow frames, average update/submission time, and the
  once-per-second GPU fence-wait duration.
- Material diagnostic: build with
  `FCF_PERF_TEST=lean FCF_LEAN_DEBUG=mat xenon/build_game.sh`. It writes to the
  separate `xenon/build/gen_lean_debug` and `xenon/build/perf_lean_debug` paths,
  and copies only `lean_debug.xex`, leaving normal lean shaders and titles
  unchanged. Xenia's `/tmp/lean_debug_materials.png` shows the road red, terrain
  yellow, walls green, and props blue. The sky is whole in some orientations;
  in the problematic direction the black shape remains black in the material
  diagnostic, indicating that region is not colored by the world color pass.
  That direction-dependent omission remains unresolved.
- `lean_debug.xex` logs `bin: cross-chunk triangles=N` after regrouped mesh
  uploads. The Xenia log reports `N=0` for `props`, `small-props`, and
  `terrain`. The chunker checks and flushes at source-triangle boundaries, so
  no split fix or vertex duplication was needed.
- The user reports lean water no longer hangs. Their previous console readings
  were `lean` 25 fps, `lean_23` 27 fps, and `lean_sky_behind` 44 fps (often 60),
  before the depth-pre-pass vertex fix. No console visual or FPS result has yet
  been reported for the latest combined lean+culling+sky-behind build.
- The `lean_depthfill.xex` experiment (`FCF_XSDK_LEAN_DEPTHFILL`) writes the
  lean sky's 0.99998 depth over the pass-0 target before the world pre-pass and
  color pass. The user reports the black cut-off persists in Xenia, disproving
  the frame-start-depth theory; this variant is no longer built by default.
- Open issue: "sky drawn after the world (LESS_EQUAL, depth writes off) is hidden
  in one view direction in Xenia and on the console; not the sky shader
  (simulated), not the prepass, not water or effects, not depth left at frame
  start; sky-first is used meanwhile". All default lean titles are now sky-first.
- Noise-coordinate review for the Xenos mask-23 shaders: world coordinates are
  within +/-768. The largest active input is world `vnoise(vP.xz*3.1)`, about
  2381; terrain `fbm` reaches about 1400 at its last octave and sky-cloud `fbm`
  about 300. `floor`'s integer part is exact at these magnitudes; float spacing
  after the `/256` scale is about 0.06 texel at 2381. The dormant burnt-car
  `fbm` branch can reach about 19k (roughly 0.5 texel fractional spacing); no
  burnt cars are drawn in mask 23. Water's largest spatial input is about 1.3k.
  Slow `uTime` offsets remain, and direct `hash()` uses such as stars are
  unchanged.
- Console results: `perf_flat` is about 30 fps steady; `perf_noise` is 8-9 fps
  (correcting the earlier 15-20 estimate). Water tests 1 and 2 hang, while test
  3 runs. This isolates the water hang to the `wh()` normal/noise work; neither
  the packed height texture nor replacing discard alone removes it. The default
  water shader remains unchanged.
- The 0533aeb depth pre-pass is retained but did not improve mask-23 FPS. The
  Xenos-only culling path now partitions the world into shared 16x16 (96 m)
  cells. Terrain uses four contiguous index ranges per cell over the same
  vertices (steps 1, 2, 4, and 8), with a skirt on each edge at every level.
  LOD0 is under 120 m, LOD1 is 120-300 m, LOD2 is 300-600 m, and LOD3 is beyond
  600 m; road cells use LOD0 under 120 m. CMake cache variables
  `FCF_XENOS_LOD_NEAR`, `FCF_XENOS_LOD_FAR`, `FCF_XENOS_LOD_ULTRA`, and
  `FCF_XENOS_ROAD_LOD0` tune those distances.
- Props are grouped into per-cell index ranges. Buildings and larger scenery
  are assigned as whole objects; tree, street-lamp, warehouse-trail-lamp, and
  dumpster batches use the small-prop mesh, omitted when their cell bounds are
  beyond 300 m. Freeform road and terrain-side triangles use their segment or
  centroid cell. The renderer extracts six VP planes, culls cell AABBs, sorts
  visible cells near-to-far, and logs visible/total cells, cells and terrain
  indices per LOD, separate terrain/props index totals, and visible small-prop
  cells once per second.
- Build the three mask-23 flat-shader comparisons with
  `FCF_XSDK_CULL_TEST=ON xenon/build_game.sh`: `cull_only.xex` (culling, LOD0,
  pre-pass on), `cull_lod.xex` (culling+LOD, pre-pass on), and
  `cull_lod_noprepass.xex` (culling+LOD, pre-pass off). All three built and
  packaged successfully; the Xenos backend range draw and the XSDK build compile.
  Initial console measurements: `perf_flat` 30 fps, `cull_only` 37 fps,
  `cull_lod` 47 fps, and `cull_lod_noprepass` 48 fps. The console presents at
  60 or 30 fps; `cull_lod` holds 60 with fewer than about 100 visible cells and
  drops to 30 around 140-160 cells on wide open-ground views. The first culling
  log incorrectly reported `propsIdx=0`: props were already drawn from their
  per-cell ranges, but the flat path accumulated their indices in the terrain
  counter. The counters are now separate. The cull line is time-based (once per
  simulation second) instead of requiring an exact frame-number multiple, which
  could be skipped when rendering and simulation rates differ. The rebuilt lean
  XEX prints repeated cull lines in an Xenia smoke run; a sample is
  `cells=124/256 ... terrainIdx=98304 propsIdx=71400 smallCells=16`. Other
  captured `propsIdx` values were also positive. Xenia reports unsupported GPU
  register writes, so it verifies logging/counters only; verify visuals and
  counts on the console.
- Desktop tests after these changes: 61 headless tests pass, and
  `python3 tests/run_tests.py --render` passes 64/64 including the GLES render
  smoke test. Desktop world generation and full-mesh draw path remain selected
  unless the Xenos culling compile flag is enabled.
- Do not start later fbm baking or per-vertex fog until the user reports the
  new four-level LOD comparison. No back-face culling or additional shader
  optimization is included here.
- Unfixed xost GLSL math sites: `FS_COMMON::hash` uses `sin(dot(p, ...))` on
  world/cloud coordinates (line 37); `FS_WATER` uses `sin(depth*9-uTime*2.5)`
  (line 290); `FS_RING` uses `sin(uTime*10)` (line 339); `FS_POST` hashes cell
  coordinates through `sin(dot(id, ...))` (line 366). `mod` is used with
  world coordinates in `FS_WORLD` (lines 123, 133), block parity (150), and
  checker UVs (211), where exact multiples may be wrong. No shader `cos` or
  `atan` calls were found. These are recorded only; not fixed yet.
- The conservative 262,140-byte fetch cap has been built and run in Xenia; it
  reaches frame 3. The user reports it did not change the corruption.
- `xenon/build/game/fogcityfury_objects.xex` cycles terrain, props, water, and
  cars every three seconds; its log says which is active. Pass 0 draws UI after
  the direct scene path, and sampler units are rebound before each draw, but
  title text still needs visual confirmation.
- `xenon/build/game/xenia-objects-final.log` and
  `xenia-objects-final-console.log` contain the latest object-test run. Modes
  0 terrain, 1 props, 2 water, and 3 cars all logged repeatedly. Startup reaches
  frame 3. Pixel screenshots must come from the user's Xenia window (this
  environment cannot capture its Vulkan surface).
- The LUT workaround is reproducible: `build_game.sh` applies the patch under
  `xenon/patches/` to `~/xsdk`; Xenia does not emulate display register 0x1928.
- XEX path: `xenon/build/game/fogcityfury.xex`.
- Xenos sound uses a pthread feeder over `xsdk_audio_*`: the game mixer stays
  stereo/interleaved at 48 kHz, then the feeder writes front L/R into the
  six-channel planar 48 kHz frame and zeros the other channels. `audioPause`
  queues silence; the same mutex protects mixer callbacks and one-shot tones.
  Xenia reports increasing `played` frames and `silent=0`; playback has not been
  verified by ear or on the RGH console. Desktop remains 44.1 kHz.
- Xenos controller Y axes are negated to SDL's positive-down convention, with
  `-32768` saturated to `32767` to avoid signed overflow.
- Xenos UDP networking uses the XSDK POSIX socket layer. `init()` starts XAM's
  network once and logs the link/console IPv4 address; sockets are non-blocking
  and closed with `close()`. XSDK `getaddrinfo` handles numeric IPv4 addresses
  directly and hostnames through XAM DNS. Xenos logs resolved names, every
  received packet's type/length, each send result, join/server timeouts, and
  `net loop alive` once a second. LAN joining still needs RGH testing.
- XEX artifacts are ignored by Git (`*.xex`); do not commit built console binaries.
- Lean XEX = FCF_PERF_TEST=lean only. Check it with strings | grep 'cull: cells' before uploading.
- Before uploading a release XEX, test that exact production-built file in Xenia for 60 seconds, confirm the perf log keeps updating without a GPU-wait failure or multi-second frame, and keep the run log beside the artifact.
- Saves remain disabled/not implemented on the 360.
- Real RGH 360 testing is in progress; wait for the user's visual result before
  changing rendering behavior beyond diagnostic draw masks.
- Startup screen diagnostics (XSDK only): red after `openDisplay`, orange after
  `gfx::init`, yellow after all `makeProg` calls, green after `ui.init`, cyan
  after texture setup, blue after car meshes, purple after `startGame`, then
  white when startup is complete. Each checkpoint is held for 0.5 s; the last
  colour shown identifies the last completed step. The main loop then alternates
  white and black once per second for 5 s before normal rendering.


## Starting the XEX somewhere other than the title (3.6.10.41)
- The 360 has no command line. Put `fcf-args.txt` beside the XEX (whitespace between options) and the game reads
  it as one; the log says `boot: N options from fcf-args.txt`. Remove the file for a normal start.
- Marine Mayhem's first race: `--campdone 7,7,7,7,7,0 --camp 5 0`. Any campaign district D's event E: `--camp D E`
  with `--campdone` opening it (one mask per district, bits 1, 2, 4 for its three events).
- A water race logs `marine: ...` once at each step the first time it is taken: the last one in the log is where it
  stopped.


## Later (don't start unless asked)
- Big-endian data: save files, network packets, anything read from disk.
- Saves on the 360.
- Splitting the full world shader so the 360 town matches the PC.


## Rules
- Desktop tests must stay green: `make all && python3 tests/run_tests.py --render`.
- Commit small, push xenon-port often.

## Shaders and models on the 360: the standard (2.9.9.28)

**Models.** A new model (a gun, a monster, a car part) needs no shader work. It is converted to a C header by a
`tools/blender/fcf_*.py` script (textures baked to vertex colours, quantised arrays) and drawn with the existing
mesh programs (`misc` on the 360), which every platform already compiles. Moving parts are skinned on the
graphics card (2.9.9.29, `src/actors/skin.h`): up to ten bones, each vertex's two bones and weight packed into its material
number, the bones' rows as uniforms `uB0`..`uB29` read by `VS_MESH` and the 360's `WORLD_VS` with `uSkin` on. A new
skinned model uses `skin::Body` and needs no shader work either. Keep to that and a model can't break the 360 build.

**Shaders.** The 360 compiles `xenon/lean_shaders.py` (its own lean programs) and the game's `FS_POST` (through
`fix_post` in `xenon/transform.py`) with xsdk's xsc. Its limits, which the PC's compiler doesn't have:

- 64 registers per pixel or vertex shader. `post.frag` is the tight one: 58 in 2.9.9.25 and 2.9.9.28.
- Only some GLSL.std.450 instructions lower: no `atan(y, x)` (#25), no `cos`, no integer `==`. Stick to what
  the other 360 shaders already use (pow, exp, sin, sqrt, length, normalize, mix, step, smoothstep, clamp,
  min/max/abs, floor, fract).
- No early `return` from `main`. No extra texture fetches late in `FS_POST` (each one held 4 or 5 registers).

**Adding to `FS_POST`.** A PC-only feature that would push the 360 over goes between `// @name-begin` and
`// @name-end` marker comments in `src/base/shaders.h`. `fix_post` swaps the block for a plainer 360 version (for
example the AK scope: `@scope-begin`/`@scope-end` → `SCOPE_360`, with the bend done up front in
`SCOPE_360_BEND` so it needs no second fetch). Put it last in `main`, after the blur loop, so nothing in it
stays live through the heavy part.

**The check.** `python3 tests/run_tests.py every_360_shader` runs `xenon/build_shaders.sh` with the real xsc and
prints every stage's registers. It warns at more than 60. It needs xsdk with its PC shader library built:
`bash xenon/get_xsdk.sh` sets one up in `/tmp/xsdk_dl/xsdk` (or use `~/xsdk`, or set `XSDK`). Without one, the test
says the 360 shaders were NOT checked. `the_360_post_shader_uses_only_what_its_compiler_takes` is a quicker
instruction check that needs only glslang.
