# Fog City Fury: read this first (people and AI models)

An arcade racer on the in-house A12 Engine: C++17, SDL2, OpenGL 3.3 / WebGL 2. Linux, Windows, Android and the browser. The PC
comes first: since 6.4 the Xbox 360 is no longer a target (its code stays; new shaders and features need not fit it) and
Android is frozen (it is still built and released with every version and must keep working, but never holds back a PC feature). The detailed developer guide is `docs/DEVELOPING.md` (parts of it predate 2.9: the source
layout has grown); the docs in `docs/` cover each part.

## Rules (never break these)

1. Never use or build on Microsoft's leaked XDK. The 360 is built with **xsdk only**.
2. Never run `make test`. The tests are `python3 tests/run_tests.py` (about 20 minutes; give it names to run a few).
3. Never commit built files (the `.gitignore` lists them). Never `git add -A` or `git add .`: add files by name.
4. Never rewrite pushed history: no `reset --hard` on master, `rebase` or `push --force`. Undo with `git revert`.
5. (The Xenia gate and the 360 shader check, rule 7, were for the 360: not needed since 6.4.)
6. A test that fails is rerun once by itself; if it fails twice, stop and report.
7. Only when working on the 360 port itself (see 5): any change to a shader (`src/base/shaders.h`, `xenon/lean_shaders.py`, `xenon/transform.py`) must pass
   `python3 tests/run_tests.py every_360_shader` before it is pushed. It runs the 360's real shader compiler (xsdk's
   xsc) on every 360 shader and prints each one's registers out of 64. See "Shaders and models on the 360" in
   `xenon/PORT.md`. New models need no shader work: they go through the standard model path there.
8. The test report (`printJSON` in `src/game/input.h`) is one `fprintf` per reading: its name and its values on one line.
   Never pack several readings into one format string; values matched by position slip.
9. Licensed models (the jetski: TurboSquid / 3DLowPoly) go into a build only compiled in: run
   `python3 tools/bake_models.py <the jetski zip>` before building, which writes `src/private/model_jetski.h`. Never
   commit `src/private/`, a model zip, OBJ or texture, never put one in a download or the web build, never add a
   button that fetches one. The release workflow bakes it from the private repo `davkdavk/fogcityfury-private`
   (secret `PRIVATE_MODELS_TOKEN`); for the 360's XEX, bake it from the owner's zip on this machine before building.

## If you are applying patches (not writing code)

    bash tools/apply-patches.sh <folder with the fcf-*.patch files>

It applies the patches that aren't in yet, builds, tests, and stops at the first problem. Report its last 20
lines. Don't open `.patch` files, source files or whole logs: read the last lines (`| tail -20`). Run anything
longer than 2 minutes in the background (`nohup ... > /tmp/job.log 2>&1 &`) and check it with `tail -3`. If
anything fails or isn't covered here: stop, change nothing, report.

## Where things are

    src/game.cpp      the one translation unit: includes every header, in order; main() and the command line
    src/platform/     window, input, files, threads; gfx.h and its OpenGL, Vulkan and 360 back ends
    src/base/         base.h (maths, meshes, text), shaders.h (all GLSL), ray tracing, particles, wall materials
    src/engine/       world.h (islands, roads, towns, colliders), sound, network, weather and waves, track files, Quake 2 maps
    src/actors/       cars and driving, people on foot, guns, bots' ways, combat, the jetski
    src/game/         the game: state.h (its shared state), race, battle royale, gauntlet, campaign, Wardens, screens, HUD, input
    src/tools/        the editors (fcfedit only: FCF_EVEDIT_APP)
    src/data/         pictures, models, sounds, maps and ready-made shaders as arrays: made by tools/, never edited or read
    src/server.cpp src/brserver.cpp   the dedicated server      src/wsbridge.cpp   browser players into the UDP lobbies
    A file uses its own folder and those above it in this list, never one below (docs/MODULES.md; a test checks it).
    src/engine/a12.h  the engine's front door: one include, none of the game     examples/island  a small game made from it
    tests/run_tests.py  every test     events/  stock event files     deploy/  lobby scripts     web/  the browser page
    xenon/            the 360 port tools        android/  the Android project     tools/  helper scripts

## Releasing

Each release: a top row in `CHANGELOG.md`, a "What's new in X" section at the top of `README.md` (the previous one
moves to `docs/RELEASES.md`), a tag `vX`, and a GitHub release with that section as its notes.
