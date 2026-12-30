# Fog City Fury: the plan

What's being built, in order. Each step is one patch and one release; tick it off here when it's out.

## Out since the last update

> **Handoff (2026-12-02, for a fresh session).** Where the track cache stands: 3.6.9 to 3.6.9.2 are in (src/trackcache.h,
> bgbuild in src/combat.h: body reads or builds-and-keeps, fill() keeps tracks in the menus, buildOrLoad for one-go
> loads; proofs: tests/run_tests.py render_the_track_cache_keeps_reads_and_rebuilds, --viacache races identical). Not
> yet seen on a real 360: the next console log answers it. Look for "probe:" (can it write, MB/s, which place),
> "cache:" (tracks kept, read and unpack ms, MB per file), "load: the uploads: ... MB" and "load: ... at most N a frame"
> (3.6.6: is the swoop hitch gone), "memory free ... at the lowest" (3.6.9.2). Gameplay comes first now (the user):
> The 360's log of 2026-12-03 (the first with the cache): its drive (game:, 22 GB free) writes 21.7 MB/s, reads 6.7 to
> 13 MB/s; a preview is 7 to 10.6 MB packed (24 to 47 MB of meshes), a full map 22 to 25 MB (55 to 74 MB); unpacking
> runs at about 60 MB/s; a full build 2.3 to 3.7 s, a preview 1.3 to 1.9 s; free memory 280 to 350 MB in the menus; the
> frame 40 to 56 fps on the results screen with gpu_wait 8 to 16 ms (GPU bound), UI 2.3 to 2.9 ms. So on the 360 the
> CORRECTION (3.6.10.6.1): those read rates were the cache's own code, not the drive (a SATA disk, 100 MB/s): stdio's
> default buffer made about 1 KB requests. Fixed (setvbuf 1 MB, one fread). Re-measure from the next log before
> deciding on full maps from the drive on the 360 (tcache::fulls()) and on previews packed in RAM (3.6.9.3).
> 3.6.10 the Eye is done. Then the user's list of 2026-12-03 (OpenGL 4.6, the sea and the cars done; 3.6.10.14 editor islands and water
> physics, 3.6.10.15 people and guns, 3.6.10.18 the cars' body tessellated, 3.6.10.19 building surfaces: all done by 3.6.10.24, the weapon wheel left out), and
> 3.6.10.16 heat, 3.6.10.17 the reward loop. Numbers only go up: a new release takes the next number after the last
> released one and the rows still to do are renumbered after it. Windows: GitHub builds with GCC 10
> MinGW (win32 threads): no std::mutex / std::thread outside FCF_GFX_XSDK (use jobs::Mx, SDL threads). Then 3.6.9.3 (tracks laid out by distance in cells:
> plan at the end of this file; agreed with the user) and 3.6.11
> (the 360's frame, from its perf-top lines). Later: HIGH on GL 4.6 for the PC (the user's cards: RTX 3060, RX 5600 XT,
> RX 7800 XT, GTX 1060 3 GB (the oldest: HIGH on 3.6.10.24 runs okay on it, 2026-12-04); screen-space reflections first; Vulkan ray tracing only maybe, the 5600 XT has no RT hardware). GitHub from the sandbox (found 2026-12-03):
> `gh auth status` says the token is invalid, but REST calls work: `gh run list`, `gh api repos/davkdavk/fogcityfury/...`
> (job logs: `gh api .../actions/jobs/<id>/logs`), and starting the builds:
> `gh api repos/davkdavk/fogcityfury/actions/workflows/android.yml/dispatches -f ref=master`. A manual run on master
> publishes the release and its tag for the README's newest "What's new" version by itself. Not possible from the
> sandbox: pushing tags with git, GraphQL (`gh release ...`), and uploading release files. So the user's OpenCode only
> builds the XEX (xsdk), runs the Xenia gate and uploads it (as `lean.xex`, the name every release uses).

| Release | What |
|---|---|
| 2.9.9.22-23 | Skinned people on foot; the Sand Elemental as a skinned body with hands |
| 2.9.9.24 | Eyeball Nate comes up out of the sand in free roam |
| 2.9.9.25 | Real guns (the CC0 pack) |
| 2.9.9.26 | Crouch fix; stand left or right of the screen |
| 2.9.9.27 | The AK's scope |
| 2.9.9.28 | Roof snipers in free roam; look up; the 360's shaders checked by its own compiler in the tests |
| 2.9.9.29 | Sniper rifle, hand grenades, a skinned polar bear, skinning on the graphics card, touch AIM and NADE |
| 3.2 | The world built on all cores (3.1) with wide maths (3.2); `--threads`, `--nosimd` |
| 2.9.9.31 | No stray AI rockets in free roam; in races only with a clear line |
| 2.9.9.30 | Harbour Deep off the track screen (Dust Bowl races its roads); the AK automatic; scopes 2.5x and 5x; proper gun sounds |

## The plan (one list: release numbers only, each row done or not done)

Done and released: loading on every core (3.6.2), the 360's sky and world shaders at half the cost (3.6.1), the
PC's HIGH graphics: textured guns, fog with light in it, night lights, wet streaks, ambient occlusion (3.4-3.6).
History of how we got here: CHANGELOG.md and docs/RELEASES.md.

| Release | What | Done when | State |
|---|---|---|---|
| 3.6.3 | The 360's frame measured properly: perf-top's parts of a frame end with the frame (the HUD's ran on into the next one: the 5-8 ms was that), the particles' moving and drawing named apart, and timed on the CPU's time base (50 MHz) instead of a clock that moves once a millisecond | a console log with perf-top lines from 3.6.3 | done (released when tagged) |
| 3.6.4 | Tracks built in the background: a preview of the track you rest on on the track select (meshes only round the start), stopped when you move on; the full map during the fly-in. And the console's proof: worker start lines, a load line with each thread's work and the 360's memory | the track select never freezes on the console, and its log shows the workers working | done (released when tagged) |
| 3.6.5 | Handing a built track to the game: the 360's log showed 1-2 s a preview and 2.8 s for the full map on the game thread, nearly all graphics uploads. The per-allocation log lines (a drive write each) gone; the chunk cutting on a flat table and on the build thread | the console's "load: ... on the game thread" line well under a second | done: about half a second less on the console, but the fly-in got a hitch (fixed in 3.6.6) |
| 3.6.6 | No hitch in the handover: 3.6.5 still uploaded a built track in one frame (about 300 ms in the 360's fly-in). Spread over frames, a few ms each; a stopped build's queued uploads dropped | the console's load line: no frame of the handover over a few ms | done (released when tagged; waits for the console log) |
| 3.6.7 | The other guns textured on HIGH: the Makarov, the Suomi and the shotgun, from the same CC0 pack | all six guns on HIGH from their own maps | done |
| 3.6.8 | The drive probe: can the 360 write a folder of files where it runs, read them back intact, replace one safely, and how fast (the track cache's first step; the 360 build had never written a file) | the console's "probe:" lines: every byte right, the MB/s | done (waits for the console log) |
| 3.6.9 | The track cache: the seven tracks built once per build of the game in the menus and kept on the drive compressed (the 360: in its own chunks); previews, full maps and the boot track read instead of built; a server's tracks kept as remix tracks and read when the server names it; a loaded world exactly the built one (20 races); stale or damaged files built again | the console's "cache:" lines: a track read in well under a second | done (waits for the console log) |
| 3.6.9.1 | The cache on every platform but the web, with size limits (the user's figures: the 360 800 MB of the eMMC, 8+ GB free on its hard disk; Android 6+ GB RAM, 64 GB; PC 32 GB, 2.5 TB): server tracks least recently used first over it | limits kept | done |
| 3.6.9.2 | The cache's memory on the 360: unpacked a batch of blocks at a time straight into the world (no whole 50 MB decompressed copy beside it), packing frees as it goes; the 360's free memory logged round every cache read and write ("memory free N MB before, M at the lowest") | the console's cache lines: the lowest free memory | done (waits for the console log) |
| 3.6.9.3 | Tracks laid out by distance, in cells (the user's split, made general; plan in "The track layout by distance" below): the plan and the cells round the start (the preview) kept compressed in RAM for all seven (about 55-70 MB), so flicking is only a decompress; picking a track reads the rest, nearest cells first, during the swoop (held a beat if needed). The first half of streaming | flicking instant, the full map in by the end of the swoop, on the console | not done (after the console log shows the cache working) |
| 3.6.10 | Gameplay, first step (the user: gameplay before graphics): Eyeball Nate as the Wardens' eye. He stares while he can see you, a full stare marks you and sends the mini Wardens; shoot his eye (the pupil x3) to blind him for a reward | the Eye's test: stares, marks, two or more minis sent, blinded by the game's own bullets | done |
| 3.6.10.1 | The Windows build fixed: GitHub's MinGW (Ubuntu 22.04, GCC 10, win32 threads) has no std::mutex, used by the track cache since 3.6.9.1; it uses the job system's lock (SDL's) | the release runs green | done |
| 3.6.10.2 | The PC on OpenGL 4.6 (the user: "Lets switch to 4.6"): 4.6, then 4.5, then 3.3 as before; shaders compiled for what it got; the same picture | the 4.x and 3.3 pictures the same | done |
| 3.6.10.3 | HIGH on 4.x: the sea. The user's Quake 3 water mod (github.com/davkdavk/Quake3-Watermod) made for an open sea: ripples simulated in a compute shader in a window that follows the camera (splashes, wakes, the shore turns them back), the sea tessellated near the camera; the swell and the physics unchanged | splashes and wakes that spread and cross, seen on the user's cards | done here on a software renderer; waits for the user's cards. Still to port from the mod: refraction of what's under the water, the underwater view |
| 3.6.10.5 | HIGH: the cars finer and their lamps glass (the user agreed: tyres and lamps first, as the demo showed the blocks were the crude part): round-shouldered tyres with tread, glass lenses with reflectors drawn behind, the body x3 from its curves | glass lamps, round tyres | done |
| 3.6.10.6 | The 360's first run with the track cache (log of 2026-12-03): out of memory while keeping a full map (crash), 6 s to change track and 5 s hung in the fly-down (packing and writing before handing over). Fixed: hand over first, keep only on quiet screens with memory free, less memory to pack, previews only on the 360, a cache-only build never adopted; the heights' texture by rows (a 90 ms frame at each handover) | the console: no crash, a track change in 1 to 1.5 s, the fly-down waiting only for the build, no frame over a few ms in the handover | done (waits for the console) |
| 3.6.10.6.1 | The cache's files in large requests: the slow reads in the 360's log (7 to 13 MB/s) were stdio's 1 KB buffer, not the drive | the console's read times at the drive's speed | done (waits for the console) |
| 3.6.10.13 | HIGH on 4.x: the sea's refraction (the sea bed and what is in the water seen through it, absorbed by depth) and fish in the shallows (the user: "add fish as well like the tunnels") | the shallows turquoise to deep blue, shoals under the surface | done (the view from under the water still to port). With it: online, a player out of the car is seen in races and results, not only on a roam server (the user's report) |
| 3.6.10.21 | HIGH on 4.x: the view from under the sea (the last of the Quake 3 water mod); Wardens' feet, mini Wardens and UFOs falling in push the simulated water (the user's asks of 2026-12-04; with it his second pick, building surfaces: brick, stone, concrete, steel on HIGH; next: reflections that show the world) | under the surface the water's murk and the surface overhead; a Warden's step seen in the sea | done |
| 3.6.10.22 | HIGH on 4.x: reflections that show the world (the user's third pick of 2026-12-04): the sea and wet roads mirror what is on the screen | screen-space reflections, the sea in the refraction copy, the road in last frame's; seen only on the software renderer so far, wants a look on the user's cards (28 steps a pixel of sea or puddle) | done |
| 3.6.10.23 | The editor places islets with shallows of sand and water to reach them (keys on them with the KEYS tool); water physics: a car floats on the real wave surface before it sinks, drag by depth, wading depth (the user's ask of 2026-12-04; was the 3.6.10.14 row) | an islet placed, its key reached over the bar; a car afloat off the pier | done (the user: the island editor works, 2026-12-04) |
| 3.6.10.24 | Reload animations (the user's ask of 2026-12-04; the weapon wheel left out at his word) and the cars' bodies tessellated on HIGH (was part of the 3.6.10.5 row's plan) | a reload's magazine out and in; a car's curves cut finer near the camera (small on HIGH's already fine bodies) | done |
| 3.6.10.25 | The user's asks of 2026-12-04: ramps and jumps crafted with flowers; a jetski on Bayside Breaker's lake in free roam (his own licensed model baked privately, never committed: 3DLowPoly's licence allows it only inside a compiled game); the track select faster (the first part of 3.6.9.3: previews kept packed in memory) | a ramp built and jumped; the jetski ridden; a flicked-back preview from memory | done (online roam has neither ramps nor the jetski yet; the 360's flick times want its log) |
| 3.6.10.26 | The user's asks of 2026-12-04 evening: the jetski buoyant, not stiff; random waves per lap like Wave Race; a 3-2-1 start once lined up; the rider natural; the hull's reflection | the course raced with the countdown, new waves each lap, airs off them | done (next if wanted: Kerner's whole-hull buoyancy; leaning, wipeouts) |
| 4.3 | Jetski jumps that work | standing out of the water, on sand bars too | done |
| 4.4 | The user's 1-5: the tracks, enemy AI navigation, a sound engine, interiors for every building, light probes | three new jetski tracks; bots up and down ladders; reverb, echo and muffling by place; a lobby or hall in every building; probes lighting the rooms | done |
| 4.4.1 | Lobbies with floors, not blue | the floor over the ground, no grass, the walls fully indoors | done |
| 4.5 | Real rooms on every floor; lobbies fixed | rooms behind every street window; lobbies enterable, clean, not blue | done |
| 4.5.1 | More resolutions | 4:3, 5:4, 16:10, ultrawide | done |
| 4.5.2 | Cars grounded on wet roads | no sky reflected under a car | done |
| 4.5.3 | A camera lens option | the town looks its size next to the car | done |
| 4.6 | Quake 2's monsters, items and barrels; Quake 2 off for now | from your own Quake 2, by the shop portal, only with --q2 or FCF_Q2_FIND=1 | done |
| 5.0 | Racing and battle royale | three courses an island, no guns in races, the campaign; the battle royale, the gauntlet, domination, one server, the lobby | done. Next: nothing more on this engine. FCF 2 is a new one (no 360) |
| 5.0.1 | Gauntlet bots find their way | the Quake 2 arena's own walking mesh; guns only where they can be walked to | done |
| 5.0.2 | Polish: barriers, town, queue, bots | race fences; the town's ground; the gauntlet queue; smarter bots; domination on foot | done |
| 5.0.3 | Ray tracing lighter on AMD; F3 frame timer | traced lights and fog light picked in one pass, no per-pixel table | done |
| 5.0.4 | Night ray tracing cheaper; four racing and four battle royale lobbies | fog light culled per pixel, 4 steps; F3 CPU time; lobbies.sh split | done |
| 5.0.5 | Gauntlet ladders and lifts; battle royale bots round buildings | ladder climbing and nav links; lifts in the battle royale; island flow field, steering, unpinning | done |
| 5.0.6 | Bots drive cars; no falling through gauntlet maps | driving bots stepped; no floorless steps in a Quake 2 level | done |
| 5.0.7 | Stairs without the machine-gun footsteps | step down 0.6 m; footstep rate limit | done |
| 5.1.0 | Vulkan renderer (Linux, experimental) | gfx_vk.h, generated SPIR-V shaders, compute water sim; matches GL on lavapipe | done |
| 5.1.1 | Vulkan renderer on Windows | loader opened at run time (vk_loader.h); windows-vk | done |
| 5.1.2 | Ray tracing on the Vulkan renderer | rt on the renderer's device, no GL interop | done |
| 5.1.3 | F3 frame timing on Vulkan | GPU timestamps; CPU without waits | done |
| 5.1.6 | RT shadows fixed on Vulkan; BR lobbies stay up | finest ground to the ray tracer; netReact off on BR servers | done |
| 5.1.7 | Real aiming, bots back off, rockets in races, tidy chevrons | hip cone, settled bot aim, no assisted headshots | done |
| 5.1.8 | On-foot camera stays out of walls | every collider, a lens with width, snap in | done |
| 5.1.9 | Feet on the gauntlet's stairs and lifts; the radio in BR | foot plant on the animated body, lifts carry, radio file found and re-read | done |
| 5.1.10 | Running fixed after 5.1.9's foot planting | drop by floor heights, real ball height | done |
| 5.2.0 | Ray tracing on async compute alongside the shadow maps and reflections | split frame, compute queue, join at the main pass | done (to be measured on the 7800 XT) |
| 5.2.1 | Rooftop routes to rooms with stashes; a punch with any gun | routes, roof rooms, stash crates, Q punch, jab and cross | done |
| 5.2.2 | Swim in the sea; shoot from the air; cut and reopen the canopy | sea swimming, air fire, cut canopy as static | done |
| 5.2.3 | Smarter bots: cover, earlier retreat, stash climbing, domination roles | findCover, domRoles | done |
| 5.3.0 | Vulkan on Android | libmain_vk.so, a Vulkan probe, OpenGL ES fallback, surface lifecycle | done (first run on phones by the user) |
| 5.3.1 | The Android APK with Vulkan builds | SDL_vulkan.h path on Android | done |
| 5.3.2 | Vulkan on Android starts | the same shader text as the desktop; a fresh try after an update | done |
| 5.4.0 | Proper swimming | surface, diving and breath, climbing out, pier ladders, guns away, bots swim | done |
| 5.4.1 | Swimming lighter and quicker; bots drive better; no stashes in the sky | wake, speeds, botCar, roofRooms | done |
| 5.4.2 | 50 bots; cars left anyhow in the fields; parked cars still | NSLOT 51, layVehicles, squat | done |
| 5.5.0 | Blender cars, points and parts, a faster field later on | carkit, upgrades.h, aiLevelNow | done |
| 5.5.1 | Photographed brick and concrete walls | walltex.py, walltex.h, FS_WORLD | done |
| 5.5.2 | Photographed stone, plaster, steel and weatherboard walls, with alternates | walltex.py, walltex.h, FS_WORLD | done |
| 5.5.3 | The Stallion's wheels straight (importer fix) | fcf_car.py, model_stallion.h | done |
| 5.5.4 | New body for every bot; Bruiser tidied; jetskis over the tunnels | ualbody.h, carkit.py, bruiser.py, jetski.h | done |
| 5.6.0 | Glass chests with beating hearts; heads blown off; death sequences; meat, sparks and cogs | gore.h, ualbody.h, foot.h, br.h | done |
| 5.6.1 | Armour (flak jacket, helmet, kevlar pants, boots); the spine as one column | ualbody.h, foot.h, showdown.h, br.h, FS_CAR | done |
| 5.6.2 | The flak jacket covers the chest and the backs of the arms | ualbody.h | done |
| 5.6.3 | --log for driver reports (the GTX 1060's tiled water and sky) | game.cpp | done |
| 5.6.4 | See-through silver armour | ualbody.h, FS_CAR | done |
| 5.7.0 | Gunfire on the map, a compass, holo and IR scopes, a suppressor, airstrikes | kit.h, foot.h, br.h, showdown.h, FS_POST | done |
| 5.7.1 | Attachments on and off (U, J), rarer scopes, heat through the scope, gunfire within 60 m | showdown.h, br.h, input.h, FS_POST | done |
| 5.7.2 | Grind built in, the holo at your eye, heat only in the scope, night and weather in the battle royale | grind_bsp.h, foot.h, kit.h, br.h, FS_POST | done |
| 5.7.3 | A slimmer holo sight | kit.h | done |
| 5.8.0 | IR goggles: a cone of heat sight, glowing lenses | kit.h, ualbody.h, FS_POST, br.h | done |
| 5.8.1 | Heat views from temperature, not light; IR heat only at the eye; the gauntlet closes at the second-to-last phase | shaders.h, kit.h, gfx_gl.h, gfx_vk.h, gauntlet.h | done |
| 5.8.2 | A bigger holo window with a pinstripe frame | kit.h, hud.h | done |
| 5.8.3 | Recorded sounds; attachments on better guns; night and wet weather, longer rings; a rounded goggles beam; the winner planted; gauntlet bots off ledges | gunsfx.h, sounds_fx.h, foot.h, br.h, nav.h, gauntlet.h | done |
| 5.8.4 | Four guns and two medkits in each gauntlet duel; amap3 built in | gauntlet.h, q2level.h, amap3_bsp.h | done |
| 5.8.5 | Vulkan on Android finds its shaders (the gauntlet on the phone); textures for the gauntlet maps; fcf_texturize | shaders.h, game.cpp, q2tex.h, q2level.h, tools/texturize | done |
| 5.8.6 | A point-and-click texture painter for gauntlet maps | tools/texturize/fcf_texpaint.cpp, q2tex.h | done |
| 5.8.7 | The gauntlet map set on the menu; curved corners and lined-up textures in the painter | gauntlet.h, hud.h, input.h, settings.h, fcf_texpaint.cpp | done |
| 6.0 | Quicker loading; the engine in layers, standing without the game; a second small game; a new website | src/, engine/a12.h, examples/island, tools/dev.py, site/ | done |
| 6.1 | Buildings you can walk into, every floor; loot indoors, bots upstairs; the battle royale balanced; a how to play | towers.h, br.h, foot.h, scene.h, lesson.h, editor.h, tests/br_balance.py | done |
| 6.2.1 | Longer rounds, lasers, sniper Wardens, cars that wreck, smashing glass, lift buttons, humming loot, reactive gauntlet water | laser.h, brwardens.h, brcars.h, glass.h, interior_play.h, q2pool.h, q2water.h, br.h | done |
| 6.2.2 | Simpler keys on foot, medkits you carry, goggles that follow the mouse, camera rumble, rain round the plane | kit.h, foot.h, feel.h, showdown.h, input.h | done |
| 6.3 | LAN games: host and join from the title screen | lan.h, server.cpp, brserver.cpp | done |
| 6.4 | Doors in the hillsides into a BSP and out; grown trees on the PC; lifts and doors on foot | complex.h, deepart.h, trees.h, world.h, interior_play.h | done |
| 6.4.1 | The base: nothing reaches you from above, your own map in it | complex.h, minis.h, foot.h | done |
| 6.5 | The bunkers' sniper rifle, Eye and guards; bunkers on every island; duos; less popping; quicker in the base | basewatch.h, eyeball.h, complex.h, world.h, br.h, scene.h | done |
| 6.6 | A map behind each bunker, lifts, battle royale keys, forests, config files and a console; Career and Champ out | complex.h, br.h, world.h, trees.h, cvar.h, mapcfg.h | done |
| 6.7 | Jolt Physics for cases, chips and dirt; more particles; bent air; the bunkers ray traced; Warden squads with chainguns; bots see and hear; credits | rigid.h, debris.h, warp.h, senses.h, basewatch.h, q2level.h, trace.comp | done |
| 6.8 | New grass, blade by blade, that moves, is trodden down and hides you | meadow.h, shaders.h VS_MEADOW, world.h grassTall | done |
| 6.9 | Buildings in pieces, brought down by your rockets; ragdolls (out with 6.9.2) | crumble.h, ragdoll.h, collapse.h, rigid.h | done |
| 6.9.2 | Fixes: rooms dark up close, windows, recorded sounds, the gauntlet's lift, flames and sights | shaders.h, towers.h, gunsfx.h, sounds_world.h, q2walk.h | done |
| 6.9.3 | Fixes: the lift and the dead, grass on paving, cases quieter, the pickup sound | debris.h, rigid.h, world.h, sounds_world.h | done |
| 6.9.4 | Fixes: the gauntlet's lift carries you every time; falling buildings crack like buildings, without stalling | q2walk.h, complex.h, crumble.h, rigid.cpp | done |
| 6.9.5 | Flowers and grass no longer pop in; a draw distance slider | meadow.h, shaders.h VS_MEADOW, detail.h, scene.h | done |
| 6.9.6 | Buildings break up as themselves, with what is in them, after a warning | crumble.h, collapse.h, physobj.h, shaders.h | done |
| 6.9.7 | Any number of buildings down, and cheaper heaps | collapse.h, crumble.h, shaders.h | done |
| 6.9.8 | Ray tracing without the stutter; monsters, eyes and doors cost less | rt_vk.h, trace.comp, ualbody.h, interior_play.h | done |
| 6.9.9 | The Xbox 360 code taken out | 56 files in src/, xenon/ | done |
| 7.0 | Battle royale bots with battle plans; suppressors seated | brplan.h, br.h, kit.h, foot.h | done |
| 7.0.1 | Bots find their way, and through windows; a car before each race; the Stallion | brway.h, br.h, campaign.h, carspec.h | done |
| 7.0.2 | Battle royale guns at 60% of their damage | foot.h, brwardens.h | done |
| 7.0.3 | Every building collapses as its own type: concrete, brick, glass, stone, timber, iron, earth | world.h, collapse.h, crumble.h, rigid.cpp | done |
| 7.0.4 | F1: every control on one screen while you play | keycard.h | done |
| 7.0.5 | `--stream`: played on the PC, watched on an Xbox 360, a phone or a TV | stream.h, docs/STREAMING.md | done |
| next | Grenades and skill levels for battle royale bots; crowd steering | br.h | planned |
| 4.2 | High ray tracing better than Medium; roofs steady | the bounce as soft light of its own; roofs drawn once | done |
| 4.1 | Building interiors | shops with real interiors, lit as rooms, doors, switches, stock; less ray tracing flicker | done |
| 3.9.15 | Quake 2 maps never lit | evenly lit, not rainbow noise | done |
| 3.9.14 | Ray tracing denoised across the picture | a spatial pass after the temporal one | done |
| 3.9.13 | Physics objects | bins, crates, drums and cones knocked about | done |
| 3.9.12 | Collision everywhere | the whole drawn world solid on foot | done |
| 3.9.11 | The portal shop marked | a column of light over it | done |
| 3.9.10 | Quake 2 levels that work | doors, buttons, lifts, triggers, water and its light | done |
| 3.9.9 | A Quake 2 level through a shop portal | your own Quake 2's maps, drawn and walked | done |
| 3.9.8 | The triangle collider | rocks and trunks solid, climbed and stood on, by their shape | done |
| 3.9.7 | Clean ray tracing, on Windows too; the jetski rider | the body refitted in place for the rays, Windows traces, the rider on the seat holding the grips | done |
| 3.9.6 | The rocket launcher | the grenade launcher fires rockets, from the car's own count | done |
| 3.9.5 | Fixes and the town's ground | clean high ray tracing, a natural carry, ladders both ways, open shop doors, the ground laid from the buildings | done |
| 3.9.4 | Weapon handling, ladders, boardwalks | both hands on the gun, carried one-handed at a run, gripping fingers, the body's traced shadow; ladders and rooftop boardwalks | done |
| 3.9.3 | Eight-way movement (the user's Pro pack) | strafing and backpedalling on their own clips | done |
| 3.9.2 | Backward running and the 360's animated body (the user) | reversed clips backing away; GPU skinning in two halves | done |
| 3.9.1 | The camera on foot moved in jumps (the user) | it follows steadily | done |
| 3.9.0 | Movement (the user): real animation, a snappy controller, a tighter camera | the mannequin animated from the user's library; at speed and stopped at once; a floatier jump; the camera closer | done |
| 3.8.5 | Buildings on phones and the web; the jetski (the user) | shops, doors and real windows on Android and the web; the ski's ride height, jumps solid, no flames | done |
| 3.8.4 | Walk-in shops; textures on the styled buildings (the user) | doors and collision in the shops; earth render and corrugated iron | done |
| 3.8.3 | Real wall textures, part one (the user) | the town's brick, stone, concrete, steel and weatherboard as textures | done |
| 3.8.2 | Real windows and rooms (the user) | real holes, glass and rooms on the street faces' lower floors; the painted rooms still | done |
| 3.8.1 | Shops in every district (the user) | shops in the desert's pueblos and the docks' warehouses | done |
| 3.8.0 | Proper buildings, part one (the user) | modelled window sills and heads; shops on Midnight Mile; no painted room under the shop glass | done |
| 3.7.6 | Captures; the water by the bank (the user) | frames the user can send that draw again here; the sea bed and shadows once; no ski in the water | done |
| 3.7.5 | The road on hills (the user) | one light up the hill and over the brow, on every machine | done |
| 3.7.4 | The road ahead and the water round the jetski (the user) | the traced light to the horizon; past the bonnet; the sea bed round the ski | done |
| 3.7.3 | Real shops behind the windows; the road ahead no longer goes black; the picked weather holds (the user) | shops seen through real glass, lit and traced; one light across the road; no surprise rain | done |
| 3.7.2 | Traced sky light, light through the fog, contact-sharp shadows (the user: 3, 4, 7) | awnings, lanes and tunnels darken; shafts and shadows in the fog; shadows sharp where things meet the ground | done |
| 3.7.1 | Traced refraction through the sea; the grass and fallen buildings agree with the traced light; a far shadow map (the user) | the sea bed where it really is; no line of sunlight across the grass; no shadow from a building that fell | done |
| 3.7 | Traced lamps, neon and headlights; the bounce (the user) | shadows from every light at night; coloured bounced light by day | done |
| 3.6.10.73 | Ray-traced lighting with Vulkan (the user) | sun shadows to the horizon and contact occlusion, traced every frame; the road lit at last | done |
| 3.6.10.72 | The houses look like houses (the user) | painted doors, bays matching, no shopfronts on homes, framed windows, weatherboard | done |
| 3.6.10.71 | Collapses stay on their own lot (the user) | the flattened area turns with the building | done |
| 3.6.10.70 | Buildings along the road, a service lane and side streets (the user) | rows turned to the road, a lane behind, every third backstreet through to the road | done |
| 3.6.10.69 | The jetski sits in the water (the user) | drawn 22 cm lower than it floats, 12 cm back up on the plane; the rider with it | done |
| 3.6.10.68 | Waves over and behind shoals (the user) | rolls die in shallows; a lee behind each shoal, by the way the waves travel | done |
| 3.6.10.67 | W in the track editor (the user) | W makes a water race, no longer read as up | done. |
| 3.6.10.66 | Car feel and sound, volumetric fog, water races and shoals, 360 façades and water (the user) | springs, handbrake, tyre voices; banks of fog in a pass; W, channels, SHOALS; façade atlas and lean water on the 360 | done. |
| 3.6.10.65 | Android water bands and jetski controls (the user) | wake strips follow the swell and fade; a jetski touch layout | done. |
| 3.6.10.64 | Moving on foot (the user: clanky) | momentum, arcs, plants, spring turning, lean, kerbs, gaits, foot IK, idle, surface footsteps | done. |
| 3.6.10.63 | Flickering roofs on the 360 (the user) | ledges are rings, not lids; crowns sunk in | done. |
| 3.6.10.62 | Architecture (the user) | cornices, bases, bands, pilasters, mansards with dormers, crowns, glass fins, L-shaped flats; PC and 360 | done. |
| 3.6.10.61 | Rajdhani (the user) | all text from a distance-field atlas, every platform | done |
| 3.6.10.60 | The camera's moments (the user) | crash cam, big-air framing, slide swing, walls pulled in front of | done |
| 3.6.10.59 | Rooms with walls (the user) | rooms a few windows wide | done |
| 3.6.10.58 | Floors behind the windows (the user) | offices, flats, hotels, lofts and shops inside | done |
| 3.6.10.57 | Façade layers (the user) | a texture array of twelve layers on the walls | done |
| 3.6.10.56 | Motion blur and depth of field (the user) | every platform's motion blur; depth of field on OpenGL 4 | done |
| 3.6.10.55 | The Eye in every city (the user) | up through any open ground, every track | done |
| 3.6.10.54 | The web build again (the user) | buildCarMeshes for every platform | done |
| 3.6.10.53 | The Giant Cactus; weapons in roam; Wardens lit; the car on land (the user) | Dust Bowl's last challenge; guns and rocket crates roaming; red lights on Wardens; Marine Mayhem's car respawns on the beach | done. Next: a boss for each district |
| 3.6.10.52 | Sea kinds and sunken jumps; landing thud; buildings on the ground (the user) | SEA tool, jump depth, buoys; camera thud; the touchdown fix; footprints sampled | done. Next: a stunt course track using them; the downtown towers' own style |
| 3.6.10.51 | Rolls across the racing line; flowers for air (the user) | slow and fast, single and double rolls in water races; flowers for landing jetski air | done |
| 3.6.10.50 | Windows with rooms behind them; Marine Mayhem's race waves (the user) | interior mapping on PC and phones, a lighter 360 version; the demo sets in races | done. Next: the downtown towers' own style |
| 3.6.10.49 | The buildings and the land between the roads (the user) | district styles; rocks, plants, wreckage | done. Next: interior-mapped windows (the user: the windows' stretched sky; real windows and internals: interior mapping recommended, the 360 a lighter one); the downtown towers' own style |
| 3.6.10.48 | Wardens not counting or not coming (the user) | every Warden counts; sooner when wanted | done. Next: the buildings and terrain revamp (district styles; rocks, plants, wreckage) |
| 3.6.10.47 | The portal's rim artifacting (the user) | one smooth ring, nothing lying on anything | done |
| 3.6.10.46 | The portal opens once free roam's objectives are done (the user: a list per track) | three objectives a track, on screen | done. The thresholds are a first guess: tune from play |
| 3.6.10.45 | A portal to drive into, back to the track screen (the user); Marine Mayhem twice as fast on the 360 but still poor | the portal on every track in roam; the riders at 60 Hz | done. Next: things to do roaming Marine Mayhem (the user: keep roam, add a purpose: buoy challenges, jumps, pickups); the riders' physics on the 360's other threads if still slow |
| 3.6.10.44 | The user: a dent in the water where the riders were; can't get into the parked car in roam | both fixed and tested | done |
| 3.6.10.43 | Marine Mayhem still 8 fps on the 360 (the user's log: the CPU, growing with the wakes) | the wake's curve from a table, faint ripples skipped, the strips' heights once a point | done; next if needed: the riders' physics on the 360's other threads |
| 3.6.10.42 | The stutter before the countdown (the user: do the loading during the pan down, then 3, 2, 1) | the pan waits for smooth frames; Marine Mayhem (2 to 5 fps on the 360 while the nine computer riders raced, 60 once they stopped): the wakes worked out far less, far riders feel none, far skis drawn simple | done; next if still slow: the riders' physics on the 360's other threads |
| 3.6.10.41 | Marine Mayhem locks the 360 when starting (the user) | the log to say where; fcf-args.txt to start Xenia there | open: waiting on the 360's log |
| 3.6.10.40 | A game from start to finish (the user: lots of gameplay elements but not really a game). Phase 1 of 3: the skeleton | districts, events, unlocks, the finale, saving. Next: phase 2, a boss for each district, their showdowns, the heat, fewer Wardens once a district is taken; phase 3, the intro, story moments, the ending; the 360 keeping its campaign | phase 1 done |
| 3.6.10.39 | The parked car's wheels in the air (the user: check little things like that) | each wheel on the ground, flat paving, trees kept off | done |\n| 3.6.10.38 | Water-race consistency (the user: waves half the size and random; can't get off the ski; riders in mid-air after the race; the car on the seabed in the menus) | each fixed and tested; skis turned into cars when paused, found looking | done |
| 3.6.10.37 | The licensed jetski in the game without a models folder (the user: can we just put the model in there; TurboSquid's licence: compiled in, a proprietary format, never a file for end users) | baked from the private repo in each release job; the same 25,178 triangles; none of the zip in the program | done |
| 3.6.10.36 | Marine Mayhem (the user: half a bay and half water through a narrow stretch between two islands, ten racers like the normal races; on jetskis, given the same care as the cars) | three laps in about 71 s each; the others jump, land mostly clean, wipe out a little, leave wakes; none stuck | done |
| 3.6.10.35 | Randomised roaming waves about as big as the course's last laps (the user: make the level interesting) | 0.7 to 0.95 m, a new set every 25 to 50 s, on the jetski and on foot | done |
| 3.6.10.34 | The wake from the stern, cutting through the water; the jetski reacting to wakes and ripples (the user) | wake on every machine; through a laid wake it rocks about a third more; 360 water shader cost unchanged | done |
| 3.6.10.33 | The jetski as a vehicle with guns (the user: turn off the Wave Race for now; holster and draw, ride one-handed, both hands down the sights into sniping) | draw, holster, one-handed to either side, refused behind, both hands down the sights coasting, all tested | done |
| 3.6.10.32 | Wave Race feel, part one (the user: how do we make it feel as good as Wave Race): rider lean, landings, a tuning file the user edits on the console, videos of a ride. Next: the camera, longer readable swells, a buoy power meter, carving spray and rumble | clean landings 83% set up, 45% not, diving wipes out; lean forward turns 2.35 rad/s against 1.82 | done |
| 3.6.10.31 | Cleanup the user agreed to: the report one reading per line (a slot slipped in .30), the jetski settings named | output byte-identical, a full jetski race included | done |
| 3.6.10.30 | Roll that matches speed and turning (the user: heaps of roll which does not correlate) | lean 0.83 to 0.94, off 6 to 3 degrees, rocking halved | done |
| 3.6.10.29 | The jetski zip on the 360 (the user: what do I do with jetski.zip) | found beside the XEX via game: | done |
| 3.6.10.28 | The jetski connected to the waves (the user: "it actually felt like there was no connection to the waves at all") | pitch follows the water at racing speed 0.16 to 0.55, cruising 0.99 | done |
| 3.6.10.27 | The licensed jetski without building (the user: annoying to rebuild for it; "it just needs to sit in a models folder"): the zip read from a models folder. The float like a heavy boat, not a cork (the user, after the 360 test) | the zip as downloaded shows in a release build; rocking under way about a third (jskiWobble 75 to 24 over a minute), still air off later laps | done |
| 3.6.10.16 | Gameplay: heat. Your mayhem in free roam (wrecking cars, shooting buildings, taking Warden crates) raises it, hiding and time cool it; more heat, more minis (roof snipers, then jet drops, then a full Warden); storms and night make them bolder; tunnels and bridges ambush points. The Eye's mark is a jump in heat | heat that rises and falls and is felt | not done |
| 3.6.10.17 | Gameplay: a reason to win and the loose ends tied. An audit of every mechanic (keys, crates, shields, ghosts, MANIC records, rockets by level, the championship, the showdown, roam after the race) and what each leads to; a design doc for the whole loop (reputation from races: cars, guns, districts taken from the Wardens, the space track and UFO unlocked by the championship final) for the user to approve | the doc approved | not done |
| 3.6.11 | The 360's frame: whatever the console log shows the game thread's drawing (9-13 ms) goes on, made cheaper or moved to the worker threads (with VMX where it is maths) | perf-top shows it gone, and races faster on the console | not done (waits for the log) |
| 3.6.12 | The 360's GPU: occlusion queries, so buildings hidden behind others aren't drawn (the GPU took 18 ms a frame) | races hold 60 fps on the console, or as near as it gets | not done |
| 3.6.13 | The 360's fog: in slices blended in its eDRAM, like the PC's fog | the 360 has fog like the PC's | not done |
| 3.6.14 | The cars and the people textured on HIGH. They are original procedural models with no texture source (the guns came from a CC0 pack), so their maps have to be made: in code (paint, tyre tread, cloth) or painted | everything on HIGH is textured | not done |
| 3.7 onwards | Car damage, animation, the streamed city (4.0) | only after everything above | not started |

## 3.0: the world fights back

| Release | What |
|---|---|
| ~~2.9.9.15~~ | **Combat** (in flight, above). Rockets do 30% damage (not an instant wreck) and come back 3 s after you take them. Wardens fire at random buildings every so often after their first misfire. AI cars fire at Wardens and minis too, and raise shields when a rocket is coming. Fix: minis vanishing in the event editor. |
| ~~2.9.9.16~~ | **The sea** (in flight, above). Real waves: layered swells that grow further out, foam on the crests, light that moves with them; boats, wrecks and splashes ride them. Wave size set per track; storms make them bigger. |
| ~~2.9.9.17~~ | **The desert** (in flight, above; sunny, with dust devils rather than sandstorms). A desert theme any track can use: sand and dunes, cacti instead of trees, ruined post-apocalyptic buildings, sandstorms. One track made a desert race. |
| ~~2.9.9.20~~ | **The Sand Elemental** (in flight, above; the new roaming enemies are the sand minis and polar bears). An original sand-and-rock giant that rises from the dunes, punches the ruins down and throws grey rocks at cars; small ones as its minis. A couple of new enemy types roaming the maps. |
| ~~2.9.9.19~~ | **Ice** (in flight, above). An ice theme any track can use: snow and ice for ground, a frozen sea with floes, icy ruins, snow falling. Its minis are polar bears that lumber out and throw big ice cubes; one that hits spins your car out. One track made an ice race. |
| **3.0** | **The web game grows up.** Edit tracks in the browser and submit them; the web game made faster (reflections and shadows sized for the web, render scale, frame pacing). The 3.0 release. |

## After 3.0

- **Android driving:** auto-throttle, steering assist, tilt to steer, fewer buttons.
- **fcfedit on Android:** a touch layer for the editor.
- **release.sh:** one command for the whole release (needs the 360, Windows, Android and Xenia build commands).
- **Fewer release files:** drop the 32-bit ARM server and the emulator build of the APK.
- **The 360 saves its settings.**
- **Smaller:** the Rampage showdown's top-5 server option; AI difficulty on its own Game page; an original "CUBANO" coupé.
- **Optional, needs a force-push:** shrink the repo's history (41 MB, mostly old 360 builds) to a few MB.

## Decisions waiting

- ~~Which track becomes the desert race?~~ Dust Bowl on Harbour Deep's roads, which leaves the track screen (2.9.9.30).
- Fewer release files: yes or no?
- Shrink the history: yes or no?

## The track layout by distance (3.6.9.3: the plan for a fresh session)

Goal: each track's meshes in order of distance from the start, cell by cell, so any first stretch of it is a usable
world: the first stretch is the preview, the rest follows nearest first, and streaming later reads the same list in
pieces as you drive.

- **Cells everywhere.** The 360 already builds and draws the world in 16 x 16 cells of 96 m (FCF_XENOS_CULL: per cell
  ranges of the terrain mesh at 4 levels of detail and of the props by material class, small props apart). The PC
  builds the same layout for the proofs (/tmp/proof.sh style builds with -DFCF_XENOS_CULL). Use it on every platform
  (PC and Android draw it too), so there is one layout to stream.
- **Order.** In buildTerrainCells and arrangeProps, lay the cells out sorted by distance from ts[0] (ties by cell
  number), instead of by cell number. Ranges stay per cell, so drawing doesn't change. The world must stay the same:
  only the order of triangles changes. Update the checksums (TERRSUM / PROPSUM) once, and keep the 80-run proof and
  the 20 races (tests/run_tests.py the_world_is_the_same_on_any_number_of_threads, render_the_track_cache_...,
  tools/raceproof.sh: built vs --viacache) identical between layouts and thread counts.
- **The cache file in three parts.** (1) the plan: every World member but the meshes; (2) the meshes of the cells
  within the preview circle (pvR 320 m + margins: about 50 of 256 cells); (3) the meshes of the rest, nearest first,
  in batches of cells. On the 360 the mesh chunks are cut per batch (gfx_xsdk.h meshPrepare), so a batch is whole
  chunks that are appended to the buffer already uploaded (meshCommitSome with an append mode), never re-cut.
- **In RAM.** Parts 1 and 2 of all seven tracks kept compressed (about 55-70 MB); flicking decompresses one (all the
  cores) and uploads it a few ms a frame. Picking a track reads part 3 from the drive and adds it batch by batch during
  the swoop (introT holds while fullPending, as now; lengthen the swoop if the console needs it).
- **Builds.** The preview build (World::preview) already makes exactly the start circle's meshes and the whole plan;
  the full build makes the rest. With the distance order a full build's first cells are the preview's, so one full
  build gives all three parts.
- **Checks.** A world from parts 1+2+3 the same as a full build (bytes and races); a world from parts 1+2 drawing the
  same as today's preview (pictures); the 360's log: "cache:" lines with the lowest free memory, flick and swoop times.

