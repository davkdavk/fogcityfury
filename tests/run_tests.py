#!/usr/bin/env python3
"""Fog City Fury test suite. Standard library only.

    python3 tests/run_tests.py            # everything that needs no display (about 20 s)
    python3 tests/run_tests.py handling   # only tests whose name contains "handling"
    python3 tests/run_tests.py --render   # also the rendering smoke tests (needs xvfb-run + Mesa)
    python3 tests/run_tests.py --windows  # also run the Windows build under Wine (needs `make windows` and wine)
    python3 tests/run_tests.py -v         # print the measured numbers for every check

Simulation tests run the game with --sim: no window, no OpenGL, no audio device. The game steps at a
fixed 60 Hz and prints one JSON line of state and metrics (fields are listed in docs/TESTING.md).
The simulation is deterministic, so thresholds here can be tight. If you change handling or a track
on purpose, re-measure and update the numbers in the same commit, and say why in the commit message.
"""
import json, sys
import glob, math, os, re, shutil, socket, struct, subprocess, sys, tempfile, time, wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, "fogcityfury")
EDIT = os.path.join(ROOT, "fcfedit")   # 2.9.9.12 the editors live in fcfedit alone
EDFLAGS = ("--edit", "--evedit", "--edscript", "--evscript", "--ednew", "--edcopy", "--edtouch")
def binFor(args): return EDIT if any(str(a) in EDFLAGS for a in args) else BIN
VERBOSE = "-v" in sys.argv
RENDER = "--render" in sys.argv
WINDOWS = "--windows" in sys.argv
FILTERS = [a for a in sys.argv[1:] if not a.startswith("-")]
CARS = ["stallion", "katana", "bruiser", "ripdog", "ronin"]
NTRACKS = 7
NTRACKS_KEYS = 6   # (Twin Isles, the seventh, has no hidden keys)
PI = "3.1416"

results = []          # (name, status, detail)
_current = []         # failures of the running test


def sim(*args, seconds=5.0):
    """Run a headless simulation and return the JSON report as a dict."""
    # 5.0 races have no weapons; the older tests were written round them, so they get --raceguns (the old combat race)
    # unless they ask for the 5.0 race (--noraceguns) or race a course
    sa = [str(a) for a in args]; old = [] if "--noraceguns" in sa or "--course" in sa or "--camp" in sa or "--br" in sa or "--dom" in sa else ["--raceguns"]   # (the campaign's races: as they are now)
    cmd = [binFor(args), "--sim", "--seconds", str(seconds)] + old + [str(a) for a in args]
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=180)
    if p.returncode != 0 or not p.stdout.strip():
        raise RuntimeError("sim failed: %s\n%s" % (" ".join(cmd), p.stderr[-400:]))
    return json.loads(p.stdout.strip().splitlines()[-1])


def dump(track):
    """The built world: track length, checkpoints, keys (with their scripted routes) and ramps."""
    p = subprocess.run([BIN, "--sim", "--raceguns", "--track", str(track), "--dump"], capture_output=True, text=True, timeout=120)   # (5.0 --raceguns: the race's crates, as before)
    return json.loads(p.stdout)


def keyrun(track, key, *extra, seconds=None):
    """Drive the route the level registered for a key (see World::addKey). `--gas` in extra = flat out, no steering."""
    secs = seconds or dump(track)["keys"][key]["seconds"] + 3
    return sim("--track", track, "--state", 3, "--mode", 1, "--keyrun", key, *extra, seconds=secs)


def find_key(kind):
    """First (track, key index) whose secret is of this kind, e.g. 'pier'."""
    for t in range(NTRACKS):
        for k, key in enumerate(dump(t)["keys"]):
            if key["kind"] == kind:
                return t, k
    raise RuntimeError("no secret of kind " + kind)


def flat(car, speed, script, seconds=5.0):
    """Handling run on the endless flat test plane, starting at `speed` m/s heading +Z."""
    return sim("--flat", "--state", 3, "--mode", 1, "--car", car, "--pos", 0, 0, 0, "--speed", speed, "--script", script, seconds=seconds)


def check(cond, what, value=None):
    if VERBOSE or not cond:
        print("      %s %s%s" % ("ok  " if cond else "FAIL", what, "" if value is None else "  [got %s]" % (value,)))
    if not cond:
        _current.append(what if value is None else "%s [got %s]" % (what, value))


def between(v, lo, hi, what):
    check(lo <= v <= hi, "%s in [%g, %g]" % (what, lo, hi), round(v, 3))


TESTS = []


def test(fn):
    TESTS.append(fn)
    return fn


# ----------------------------------------------------------------------------- boot / world
@test
def boot_reports_valid_state():
    for t in range(NTRACKS):
        d = sim("--track", t, "--state", 3, "--mode", 1, seconds=1)
        check(d["track"] == t, "track id echoed", d["track"])
        between(d["trackLen"], 2900, 3900, "track %d length (m): all tracks are 2.9 to 3.9 km" % t)
        check(d["dead"] == 0 and d["y"] > 1.0, "car spawns alive and on land", (d["dead"], d["y"]))


@test
def world_dump_has_secrets():
    kinds = set()
    for t in range(NTRACKS_KEYS):
        d = dump(t)
        check(len(d["keys"]) == 5, "track %d has 5 keys" % t, len(d["keys"]))
        check([k["kind"] for k in d["keys"]].count("garage") == 1, "track %d has one key inside a building" % t, [k["kind"] for k in d["keys"]])
        g = [k for k in d["keys"] if k["kind"] == "garage"][0]
        check(len(d["keyStreet"]) == 4 and 60 < math.hypot(g["x"] - g["startX"], g["z"] - g["startZ"]) < 140, "track %d: that building stands at the end of a backstreet" % t, d["keyStreet"])
        check(len(d["checkpoints"]) == 8, "track %d has 8 checkpoints" % t, len(d["checkpoints"]))
        check(d["onStreet"] == [], "track %d: no building stands on a backstreet (walls line up with the kerbs)" % t, d["onStreet"][:4])
        check(len(d["ramps"]) >= 1, "track %d has a ramp" % t, len(d["ramps"]))
        check(d["boxes"] > 150, "track %d has buildings" % t, d["boxes"])
        ta, tb = d["tunnel"][0], d["tunnel"][1]
        for ci, c in enumerate(d["checkpoints"]):   # (one in an undersea tunnel is under the sea, dry inside it)
            if ta <= ci * d["trackLen"] // 8 <= tb: continue
            check(c[1] >= 2.0, "checkpoint above water", c[1])
        for k in d["keys"]:
            kinds.add(k["kind"])
            check(k["startGround"] > 1.0, "track %d '%s' route starts on dry land" % (t, k["kind"]), k["startGround"])
            check(max(abs(k["x"]), abs(k["z"])) < 740, "track %d '%s' key is inside the world" % (t, k["kind"]), (k["x"], k["z"]))
    check(len(kinds) >= 6, "at least six different kinds of secret", sorted(kinds))


@test
def alternate_route():
    for t in range(NTRACKS):
        d = sim("--track", t, "--state", 3, "--mode", 1, seconds=0.5)
        sc = [[float(v) for v in s.split(",")] for s in d["shortcuts"].split(";") if s]
        check(len(sc) == (3 if t == 6 else 2), "track %d has %s shortcuts" % (t, "three" if t == 6 else "two"), d["shortcuts"])
        ta, tb = d["tunnel"][0], d["tunnel"][1]
        for a, b, L, blocked in sc:
            if ta >= 0 and a < ta and b > tb:   # the way over the water instead of under it: an alternative, not a shortcut
                check(150 < L < (b - a) * 1.25, "track %d: the surface route round the tunnel is a fair alternative (%d m against %d)" % (t, L, b - a), (a, b, L))
                continue
            check(150 < L < b - a, "track %d: a shortcut is shorter than the road it cuts (%d m against %d)" % (t, L, b - a), (a, b, L))
            check(blocked == 0, "track %d: no building stands on a shortcut" % t, blocked)
        check(all(p[1] + 30 < q[0] or q[1] + 30 < p[0] for i, p in enumerate(sc) for q in sc[i + 1:]), "track %d: they are on different parts of the lap" % t, sc)
    # driving down it: on the route, counted as the matching stretch of the loop, never 'wrong way'
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--pos", -428, -120, 3.14, "--speed", 25, seconds=2.5)
    check(d["onBranch"] >= 0 and d["branchA"] < d["loopPos"] < d["branchB"], "a car on the backstreet is placed between the fork and the rejoin", (d["onBranch"], d["loopPos"]))
    check(d["maxWrongT"] == 0 and d["dead"] == 0 and d["roadDist"] < 6.5, "driving down it is the right way and stays on the road", (d["maxWrongT"], d["dead"], d["roadDist"]))
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--pos", -428, -120, 0, "--speed", 25, seconds=2.5)
    check(d["maxWrongT"] > 1, "driving up it is the wrong way", d["maxWrongT"])
    # bots take it on some laps and still finish
    d = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", seconds=200)   # (a bot rocket can cost the autopilot the clock)
    between(d["aiBranch"], 8, 60, "bot trips down the shortcuts over three laps")
    check(d["lap"] >= 3, "the race still runs to the end", d["lap"])


@test
def shield_on_the_alternate_route():
    d = sim("--track", 1, "--state", 3, seconds=0.5)
    check(d["shieldT"] == 0 and d["shields"] == 0 and d["shieldsUp"] == 2, "two shields wait on the backstreet, none on the car", (d["shieldT"], d["shields"], d["shieldsUp"]))
    x, z = d["shieldX"], d["shieldZ"]
    d = sim("--track", 1, "--state", 3, "--pos", x, z, 3.14, seconds=3)
    check(d["onBranch"] >= 0, "the shield sits on the backstreet", (x, z, d["onBranch"]))
    check(d["shields"] == 1 and d["heldShields"] == 1 and d["shieldT"] == 0 and d["shieldsUp"] == 1, "2.9.8.3 driving through one: it's held (not up yet), and gone for everyone else", (d["shields"], d["heldShields"], d["shieldT"], d["shieldsUp"]))
    d = sim("--track", 1, "--state", 3, "--pos", x, z, 3.14, "--press", "1.5:X", seconds=3)
    check(d["heldShields"] == 0 and 10 < d["shieldT"] < 15, "X puts it up", (d["heldShields"], d["shieldT"]))
    t, k = find_key("courtyard")
    d = keyrun(t, k, "--gas", "--shield", seconds=10)
    check(d["wrecks"] == 0 and d["shieldSaves"] == 1 and d["shieldT"] == 0, "a flat-out crash breaks the shield instead of the car", (d["wrecks"], d["shieldSaves"], d["shieldT"]))
    d = sim("--seed", 5, "--track", 1, "--state", 3, "--auto", seconds=330)
    check(d["aiShields"] == 0, "the bots pick up no shields (2.9.9.3: they get a rocket a lap, and nothing else)", d["aiShields"])


@test
def bots_fire_rockets():
    # us just ahead of the grid, every bot holding one rocket (positions vary: who fires at whom is up to the bots)
    spots = ((-455, -245), (-440, -262), (-445, -255))
    bare = [sim("--seed", 5, "--track", 0, "--state", 3, "--botrockets", 1, "--carhp", 25, "--pos", x, z, 2.463, seconds=12) for x, z in spots]
    check(sum(d["rocketsAtMe"] for d in bare) >= 1 and sum(d["wrecks"] for d in bare) >= 1, "a bot with a rocket fires at us when we are just ahead", [(d["rocketsAtMe"], d["wrecks"]) for d in bare])
    shd = [sim("--seed", 5, "--track", 0, "--state", 3, "--botrockets", 1, "--carhp", 25, "--pos", x, z, 2.463, "--shield", seconds=12) for x, z in spots]
    check(sum(d["rocketsAtMe"] for d in shd) >= 1 and all(d["shieldSaves"] == min(d["rocketsAtMe"], 1) and d["wrecks"] <= d["rocketsAtMe"] - d["shieldSaves"] for d in shd), "a shield takes the first rocket (only the first)", [(d["rocketsAtMe"], d["shieldSaves"], d["wrecks"]) for d in shd])
    for t in range(NTRACKS):
        d = sim("--seed", 5, "--track", t, "--state", 3, "--auto", *(["--laps", 2] if t == 6 else []), seconds=330)   # (Twin Isles races twice the laps: two picked, four raced)
        between(d["aiRocketsFired"], 15, 50, "track %d: bots get one rocket a lap and fire it (one each, not a war)" % t)
        check(d["aiCrates"] <= 9 * (5 if t == 6 else 4), "track %d: at most one rocket a bot a lap" % t, d["aiCrates"])
        check(d["finished"] == 1, "track %d: the race still finishes" % t, d["finished"])


@test
def cars_bump_each_other():
    # just after the start, run into the back of the bot ahead, then clip one from the side
    d = sim("--seed", 5, "--track", 0, "--state", 3, "--nobotguns", "--pos", -501.1, -182.8, 2.698, "--speed", 25, seconds=2)
    check(d["bumps"] >= 1 and d["wrecks"] == 0 and d["vf"] < 15, "a rear-end knocks our speed off, and is no wreck", (d["bumps"], d["wrecks"], d["vf"]))
    between(d["maxWob"], 0.3, 6, "the bot we hit wobbles")
    d = sim("--seed", 5, "--track", 0, "--state", 3, "--nobotguns", "--pos", -500.0, -186.0, 2.40, "--speed", 25, seconds=2)
    check(d["bumps"] >= 1 and d["maxShove"] > 1 and d["wrecks"] == 0, "a hit from the side shoves the bot across the road", (d["bumps"], d["maxShove"], d["wrecks"]))


@test
def the_warden_walks_its_beat():
    for t in range(NTRACKS):
        a = sim("--track", t, "--state", 3, seconds=4)
        b = sim("--track", t, "--state", 3, seconds=20)
        check(b["mechs"] == (4 if t == 6 else 2), "track %d: %s Wardens" % (t, "four" if t == 6 else "two"), b["mechs"])
        moved = math.hypot(b["mech"][0] - a["mech"][0], b["mech"][2] - a["mech"][2])
        between(moved, 30, 75, "track %d: the first Warden walks (m in 16 s)" % t)
        check(min(b["routeClear"]) >= 7, "track %d: both routes go round the buildings (m to the nearest)" % t, b["routeClear"])
        check(b["mechFootErr"] < 0.05, "track %d: every foot on its spot on the ground (worst miss, m)" % t, b["mechFootErr"])
        check(b["mech"][1] >= -9.01 and b["stomps"] >= 6, "track %d: on the ground (or wading), its feet coming down" % t, (b["mech"][1], b["stomps"]))
    d = sim("--track", 1, "--state", 3, "--nomech", seconds=20)
    check(d["stomps"] == 0 and d["mechs"] == 0, "--nomech: no Wardens", (d["stomps"], d["mechs"]))


@test
def simulation_is_deterministic():
    a = sim("--track", 0, "--state", 3, "--auto", seconds=40)
    b = sim("--track", 0, "--state", 3, "--auto", seconds=40)
    check(a == b, "two identical runs give identical reports")


# ----------------------------------------------------------------------------- full races
def _race(track, car):
    d = sim("--track", track, "--car", car, "--state", 3, "--auto", "--nobotguns", seconds=330)   # driving only: bots hold fire
    name = "track %d %s" % (track, CARS[car])
    check(d["finished"] == 1, "%s: autopilot finishes 3 laps" % name, (d["lap"], d["raceT"], d["timeUp"]))
    check(d["sinks"] == 0, "%s: never drives into the water" % name, d["sinks"])
    check(d["wrecks"] <= 1, "%s: at most one wreck" % name, d["wrecks"])
    check(d["camOffAxis"] == 0, "%s: chase camera stays behind the car" % name, d["camOffAxis"])
    between(d["bestLap"], 52, 100, "%s: best lap (s)" % name)
    check(1 <= d["place"] <= 10, "%s: place is valid" % name, d["place"])
    return d


def _race_track(track, min_air):
    for car in range(3):
        d = _race(track, car)
        if car < 2 and not (track == 3 and car == 0):   # (2.9.9.3: no fling off a lip; the city's gentle bridges lift only the quicker car)
            check(d["maxAir"] > min_air, "track %d: %s gets air on the crests" % (track, CARS[car]), d["maxAir"])


@test
def race_hilltop_all_cars():
    _race_track(0, 1.2)


@test
def race_bayside_all_cars():
    _race_track(1, 0.9)


@test
def race_summit_all_cars():
    _race_track(2, 0.8)


@test
def race_midnight_all_cars():
    _race_track(3, 0.2)   # a flat city course: the only crests are the two bridges


@test
def grid_cars_hold_their_slots_through_the_countdown():
    d = sim("--track", 1, "--state", 3, "--countdown", seconds=2)
    check(d["intro"] > 0 and d["countdown"] == 3.6, "first the camera flies in from above the grid, and the countdown waits for it", (d["intro"], d["countdown"]))
    d = sim("--track", 1, "--state", 3, "--countdown", *_presses("RETURN"), seconds=2)
    check(d["intro"] == 0 and d["countdown"] < 3.6, "Enter skips the fly-in", (d["intro"], d["countdown"]))
    d = sim("--track", 1, "--state", 3, "--countdown", seconds=6.5)
    check(d["intro"] == 0 and d["countdown"] > 0 and d["raceT"] == 0, "then the countdown runs", (d["intro"], d["countdown"], d["raceT"]))
    check(d["gridDrift"] < 0.02, "no opponent has moved off its grid box", d["gridDrift"])
    check(d["dist"] < 0.5, "nor has the player", d["dist"])
    d = sim("--track", 1, "--state", 3, "--countdown", "--hold", "Left Shift", seconds=6.5)
    check(d["countdown"] > 0 and d["dist"] < 0.5 and d["nitro"] == 1, "holding nitro on the grid moves nothing and uses none", (d["countdown"], d["dist"], d["nitro"]))
    d = sim("--track", 1, "--state", 3, "--countdown", "--auto", seconds=12)
    check(d["countdown"] == 0 and d["dist"] > 50, "then the race starts", (d["countdown"], d["dist"]))


@test
def race_time_runs_out_when_parked():
    d = sim("--track", 0, "--state", 3, seconds=50)
    check(d["timeUp"] == 1 and d["finished"] == 0, "doing nothing ends in TIME UP", (d["timeUp"], d["finished"], d["timeLeft"]))


# ----------------------------------------------------------------------------- hidden keys
# Each secret registers its own scripted route in the level code, so these follow the layout when it changes.
@test
def keys_all_twenty_reachable():
    for t in range(NTRACKS):
        for k, key in enumerate(dump(t)["keys"]):
            d = keyrun(t, k)
            check(d["keys"] & (1 << k), "track %d key %d (%s) collected" % (t, k, key["kind"]), d["keys"])


@test
def keys_water_jump_works_in_every_car():
    t, k = find_key("waterjump")
    for car in range(3):
        d = keyrun(t, k, "--car", car)
        check(d["keys"] & (1 << k), "%s collects the mid-air key" % CARS[car], d["keys"])
        check(d["sinks"] == 0, "%s lands on the islet" % CARS[car], d["sinks"])
        check(d["maxAir"] > 0.8, "%s flies" % CARS[car], d["maxAir"])


# ----------------------------------------------------------------------------- hazards
@test
def hazard_wall_at_speed_wrecks_then_respawns():
    t, k = find_key("courtyard")
    d = keyrun(t, k, "--gas", seconds=10)
    check(d["wrecks"] == 1, "hitting the courtyard's back wall flat out wrecks the car", d["wrecks"])
    check(d["dead"] == 0, "car is back after the wreck", d["dead"])


@test
def hazard_deep_water_sinks_then_respawns():
    t, k = find_key("pier")
    d = keyrun(t, k, "--gas", seconds=8)   # (3.6.10.23 it floats first: a plunge off the pier dips it under, it bobs up and rides the swell)
    check(d["sinks"] == 0 and d["floatT"] > 1.0 and -1.2 < d["y"] < 0.3, "off the end of the pier the car floats on the sea", (d["sinks"], d["floatT"], d["y"]))
    d = keyrun(t, k, "--gas", seconds=13)
    check(d["sinks"] == 1 and 2.5 < d["floatT"] < 4.5, "it takes water and after about three seconds sinks", (d["sinks"], d["floatT"]))
    check(d["dead"] == 0 and d["y"] > 1.5, "car respawns on the road", (d["dead"], d["y"]))


# ----------------------------------------------------------------------------- handling (flat plane)
@test
def the_car_has_weight_and_its_tyres_have_a_voice():
    """3.6.10.66 (the user: make the car's feel and sound stand out): the body on springs dives on the brakes and rocks
    back as they come off; the handbrake eases on and lets go over a third of a second, so a drift can be held; the
    tyres roll with a sound for the ground (road, gravel, grass, sand or snow, water) and squeal in a skid, a tone."""
    d = flat(0, 35, "0:0,0,1,0;0.8:0,0,0,0", seconds=2.5)
    check(d["carBody"][0] < -0.08 and d["carBody"][1] > 0.004, "a dive on the brakes, and a rock back past level after (rad)", d["carBody"])
    h = flat(0, 25, "0:0.5,1,0,1;1:0.5,1,0,0", seconds=1.12)
    check(0.4 < h["carBody"][2] < 0.9, "the handbrake lets go over a third of a second, not at once", h["carBody"][2])
    check(h["tyreSnd"][2] > 0.5 and d["tyreSnd"][1] > 0.4 and d["tyreSnd"][0] == 0, "the road rolls loud at speed, and a slide squeals", (d["tyreSnd"], h["tyreSnd"]))
    import wave
    def bands(env):
        f = os.path.join(tempfile.gettempdir(), "fcf_tyre.wav"); subprocess.run([BIN, "--wav", f, "2"], env=dict(os.environ, **env), capture_output=True, timeout=60)
        w = wave.open(f); n = w.getnframes(); x = struct.unpack("<%dh" % (n * 2), w.readframes(n))[::2][n // 2:]
        rms = (sum(v * v for v in x) / len(x)) ** 0.5 / 32768
        low = sum(abs(x[i] + x[i - 1]) for i in range(1, len(x))) / max(1, sum(abs(x[i] - x[i - 1]) for i in range(1, len(x))))   # (high when the sound is low)
        return rms, low
    import struct
    road, grass, sand, water, sq = bands({"FCF_TYRE": "0"}), bands({"FCF_TYRE": "2"}), bands({"FCF_TYRE": "3"}), bands({"FCF_TYRE": "4"}), bands({"FCF_SQUEAL": "1"})
    check(all(b[0] > 0.01 for b in (road, grass, sand, water, sq)), "every ground rolls, and the squeal sounds", [round(b[0], 3) for b in (road, grass, sand, water, sq)])
    check(road[1] > grass[1] * 1.2 and road[1] > sand[1] * 1.5, "the road a low roar; grass and sand brighter", [round(b[1], 2) for b in (road, grass, sand, water)])


@test
def render_the_fog_has_banks_and_light_in_it():
    """3.6.10.66: on HIGH (the PC) the volumetric fog pass draws every frame (half size, from the depth: 24 steps through
    the haze and banks of fog drifting down the streets, the sun's shafts, the lamps at night); --novolfog turns it off
    (the surfaces light the air as before). Phones, the web and the 360 have fog that thins with height."""
    _shot("volfog_on", "--track", 2, "--state", 3, "--weather", 2, "--frames", 30); a = _shot.last[1]
    _shot("volfog_off", "--track", 2, "--state", 3, "--weather", 2, "--novolfog", "--frames", 30); b = _shot.last[1]
    check(a["volPassFrames"] >= 25 and b["volPassFrames"] == 0, "the pass draws (and not with --novolfog)", (a["volPassFrames"], b["volPassFrames"]))
    src = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check("FS_VOLFOG" in src and "float f = 1.0-exp(-fogDepth(" in src, "the pass, and fog by height everywhere", None)


@test
def render_vulkan_ray_tracing_alongside_the_frame():
    """5.2.0 (the user: "Run ray tracing alongside the rest of the frame"): in the Vulkan build the ray tracing goes on a
    compute queue of its own, recorded first (its instances gathered from the shadow pass's draws, not drawn), while the
    graphics queue draws the shadow maps, the cube map and the reflections; the main pass waits for it. FCF_VK_ASYNC=force
    splits the frame the same way on the one queue (this machine has no second): every scene the same, pixel for pixel,
    as the frame not split (FCF_VK_ASYNC=0), and no validation errors."""
    vk = os.path.join(ROOT, "fogcityfury-vk")
    if not os.path.exists(vk): return "SKIP: no fogcityfury-vk (make vulkan)"
    from PIL import Image
    for args in (["--track", "0", "--state", "3", "--skip", "300"], ["--track", "4", "--state", "3", "--night", "--skip", "300"], ["--br", "--brtrack", "0", "--skip", "2400"]):   # (on foot in a battle royale: the bodies, refitted each frame)
        px = {}
        for m in ("force", "0"):
            out = os.path.join(tempfile.gettempdir(), "fcf_async_%s.png" % m)
            p = subprocess.run([vk, "--nosave", "--shot", out, "--size", "640", "360", "--frames", "6", "--rt", "3"] + args, capture_output=True, text=True, timeout=600, cwd=ROOT, env=dict(os.environ, FCF_VK_ASYNC=m, FCF_VK_VALIDATE="1"))
            r = json.loads(p.stdout.strip().splitlines()[-1])
            if not r["rtAvail"]: return "SKIP: no Vulkan ray queries here"
            check(r["vkAsync"][1] >= 4 if m == "force" else r["vkAsync"][1] == 0, "FCF_VK_ASYNC=%s: split frames" % m, r["vkAsync"])
            errs = [l for l in p.stderr.splitlines() if "Validation Error" in l]
            check(not errs, "FCF_VK_ASYNC=%s: no validation errors" % m, errs[:2])
            px[m] = list(Image.open(out).convert("RGB").getdata())
        diff = sum(abs(a - b) for pa, pb in zip(px["force"], px["0"]) for a, b in zip(pa, pb)) / (len(px["0"]) * 3)
        check(diff < 0.05, "%s: the split frame draws the same picture" % " ".join(args), diff)


@test
def render_ray_traced_lighting():
    """3.6.10.73 (the user: ray-traced lighting with Vulkan). On a PC built with the Vulkan headers (-DFCF_RT), Vulkan is
    opened at run time beside OpenGL and shares images with it; the sun's rays and short occlusion rays are traced
    (ray queries) against the town from every pixel, and shadow() reads them. --rt picks the preset, --rtview 1 shows
    the sun's visibility. Where this machine has no Vulkan ray queries the game keeps the shadow map (rtAvail 0)."""
    src = open(os.path.join(ROOT, "src", "base", "shaders.h")).read(); rt = open(os.path.join(ROOT, "src", "base", "rt.h")).read()
    check("FCF_GLSL_RT_SHADOW" in src and "static const char* FS_GBUF" in src, "shadow() reads the traced light; the G-buffer shader")
    check("RT_UNIT_VIS = 8, RT_UNIT_POS = 4" in rt, "its units clear of the car paint (9) and the facades (10)")
    check("if(dot(n, uCamPos - vP) < 0.0) n = -n;" in src, "the road's normal faces up (it never had the sun)")
    _shot("rt_vis", "--track", 0, "--state", 3, "--noeyes", "--rt", 2, "--rtview", 1, "--frames", 4, dark_ok=True); a = _shot.last
    if not a[1]["rtAvail"]:
        print("    (no Vulkan ray queries here: the shadow map only)"); check(a[1]["rt"] == 0, "off where it can't run"); return
    check(a[1]["rt"] == 2 and a[1]["rtFrames"] >= 4, "traced every frame", (a[1]["rt"], a[1]["rtFrames"]))
    px = a[0]; n = len(px) // 3; dark = bright = 0
    for i in range(0, n, 7):
        b, g, r = px[i * 3], px[i * 3 + 1], px[i * 3 + 2]
        if r > 100 and b > 100 and g < 40: continue   # (magenta: the sky, nothing to shade)
        if r < 60 and g < 60 and b < 75: dark += 1   # (6.0 was 30: the lens and the haze lift a shadow a little)
        elif r > 180 and g > 180 and b > 180: bright += 1
    check(dark > n // 7 * 0.05 and bright > n // 7 * 0.1, "the sun's visibility: shadows and sunlit ground", (dark, bright, n // 7))
    _shot("rt_off", "--track", 0, "--state", 3, "--noeyes", "--rt", 0); check(_shot.last[1]["rt"] == 0 and _shot.last[1]["rtFrames"] == 0, "--rt 0: the shadow map")
    # 3.7 (the user: lamps, neon and headlights casting real shadows; light bouncing off surfaces). On Medium the lights
    # near you are traced (each pixel picks two, weighted by the light they would give, and sends a shadow ray to each) and
    # headlights() returns that; on High a bounce ray brings back the colour of what it meets, lit by the sun and sky
    src2 = open(os.path.join(ROOT, "src", "rt", "trace.comp")).read()
    check("vec3 traceLights(" in src2 and "vec3 traceBounce(" in src2 and "FCF_GLSL_RT_LIGHTS" in src, "lights and bounce traced; headlights() takes them")
    _shot("rt_night_off", "--track", 3, "--state", 3, "--noeyes", "--rt", 0, "--frames", 8); a0 = _shot.last
    _shot("rt_night_med", "--track", 3, "--state", 3, "--noeyes", "--rt", 2, "--frames", 8); a2 = _shot.last
    check(a2[1]["rtFeat"] & 3 == 1 and a2[1]["rtLights"] >= 8, "Medium at night: the lights near you traced", (a2[1]["rtFeat"], a2[1]["rtLights"]))
    n = min(len(a0[0]), len(a2[0])); moved = sum(1 for i in range(0, n - 2, 21) if max(abs(a0[0][i + k] - a2[0][i + k]) for k in range(3)) > 30) / (n / 21)
    check(moved > 0.01, "the neon and lamps light the street differently once their light is traced (share of the picture)", round(moved, 3))
    _shot("rt_day_high", "--track", 0, "--state", 3, "--noeyes", "--rt", 3, "--frames", 6); a3 = _shot.last
    check(a3[1]["rtFeat"] & 3 == 3 and a3[1]["rtLights"] == 0, "High by day: the bounce, and no lamps lit", (a3[1]["rtFeat"], a3[1]["rtLights"]))
    # 3.7.1 (the user: refraction through the water, traced; a line of sunlight across the grass; building shadows where no
    # building stands). Where there is a sea, Medium and High bend the camera's ray into the water and follow it (rtFeat 4);
    # the grass takes the traced light of the ground under it; rays pass a fallen building; and with tracing off a far
    # shadow map carries the shadows on where the near one ends
    vk = open(os.path.join(ROOT, "src", "base", "rt_vk.h")).read(); sc = open(os.path.join(ROOT, "src", "game", "scene.h")).read()
    check("vec4 traceRefr(" in src2 and "refract(I, vec3(0.0, 1.0, 0.0), 1.0 / 1.333)" in src2 and "uRtRefrOn" in src, "the ray bends into the water; the sea's shader takes what it met")
    check("bool hidden(vec3 p)" in src2 and "rt::setHide" in open(os.path.join(ROOT, "src", "game", "hud.h")).read(), "rays pass what stood on a fallen building's lot")
    check('pGrass.f1("uRtLoose", 2.5f)' in sc and "uRtLoose" in src, "the grass takes the ground's traced light")
    check("float shadowFar(" in src and "FCF_FAR_SHADOW" in open(os.path.join(ROOT, "src", "game", "state.h")).read(), "a far shadow map past the near one")
    check("it->second.as) { vkDeviceWaitIdle" in vk, "a mesh never traced (the grass's squares) does not stall the GPU when it is made again")
    sea = ("--track", 6, "--state", 3, "--mode", 1, "--detail", 1, "--noeyes", "--skip", 300, "--frames", 5, "--cam", 600, 12, 20, 590, -3, 64)
    _shot("rt_sea_off", *sea, "--rt", 0); s0 = _shot.last
    _shot("rt_sea_med", *sea, "--rt", 2); s2 = _shot.last
    check(s2[1]["rtFeat"] & 7 == 5 and s2[1]["rtRefr"] == 1 and s0[1]["rtRefr"] == 0, "Medium over the shallows: the sea drew the traced refraction", (s2[1]["rtFeat"], s2[1]["rtRefr"], s0[1]["rtRefr"]))
    n = min(len(s0[0]), len(s2[0])); blue = sum(1 for i in range(0, n - 2, 21) if s2[0][i] > s2[0][i + 2] + 15) / (n / 21)
    check(blue > 0.25, "and the sea is still sea (share of the picture bluer than red)", round(blue, 3))
    # 3.7.2 (the user's 3, 4 and 7): the sky's light knows what is overhead (feat 8: the occlusion ray looks 25-40 m); the
    # fog's light is traced (feat 16: buildings and cars cut shafts and shadows through it; FS_VOLFOG reads it); and on
    # Medium and High the sun's disc is wider, so a shadow is sharp where a thing meets the ground and softer further off
    check("float traceFog(" in src2 and "float hitT(" in src2 and "uRtFog" in src, "the fog's light and the sky's reach traced")
    check("0.010f, 1 | 4 | 8 | 16, 25" in vk and "0.010f, 3 | 4 | 8 | 16, 40" in vk, "Medium and High: sky light, fog light, a wider sun")
    check(s2[1]["rtFeat"] & 24 == 24, "Medium traces the sky's light and the fog's", s2[1]["rtFeat"])
    fg = ("--track", 3, "--state", 3, "--noeyes", "--weather", 3, "--frames", 6)
    _shot("rt_fog_off", *fg, "--rt", 0); f0 = _shot.last
    _shot("rt_fog_med", *fg, "--rt", 2); f2 = _shot.last
    check(f2[1]["rtFog"] == 1 and f0[1]["rtFog"] == 0, "night fog on Medium takes its light from the trace", (f2[1]["rtFog"], f0[1]["rtFog"]))
    n = min(len(f0[0]), len(f2[0])); moved = sum(1 for i in range(0, n - 2, 21) if max(abs(f0[0][i + k] - f2[0][i + k]) for k in range(3)) > 12) / (n / 21)
    check(moved > 0.01, "things in the way cut the lamps' glow in the fog (share of the picture changed)", round(moved, 3))


@test
def water_races_are_made_in_the_editor_with_channels_and_shoals():
    """3.6.10.66 (the user: how do I make a marine event; channels through land; sandbars): W in the editor makes the
    track a water race; on one, the ROAD tool's 9 and 0 widen or narrow the channel the course is dug into at a point;
    the SHOALS tool (F9) lays sandbars, reefs and rocks at a depth. A jetski scrapes and slows over shallows."""
    tmp = tempfile.mkdtemp()
    try:
        sim("--state", 2, "--tracksdir", tmp, "--ednew", "--edscript", "key w;tool 0;down -380 -60;up;key 0;key 0;key 0;tool 8;down 0 0;up;down 0 -650;up;key plus;key r;key 0;key rb;key period;wait", seconds=1)
        text = open(os.path.join(tmp, "my-track.fcft")).read() if os.path.exists(os.path.join(tmp, "my-track.fcft")) else ""
        lines = text.splitlines()
        check("water" in lines, "W made it a water race", text[-200:])
        check(any(l.startswith("channel 0") and "16.5" in l for l in lines), "the channel at the first point 33 m wide", [l for l in lines if l.startswith("channel")])
        sh = [l for l in lines if l.startswith("shoal")]
        check(len(sh) == 1 and "depth 0.4" in sh[0] and sh[0].rstrip().endswith("reef") and "width 12" in sh[0] and "length 50" in sh[0] and "angle 15" in sh[0], "one shoal (the click on land refused): shallower, a reef, wider, longer, turned", sh)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    tmp = tempfile.mkdtemp()   # (3.6.10.67 the user: W only panned the map. The script above calls the editor's keys directly; a real key went
    try:                       # through the menus' WASD-as-arrows first and became UP. --press takes the real way)
        sim("--state", 2, "--tracksdir", tmp, "--ednew", "--press", "0.5:W", "--edscript", "wait", seconds=1.5)
        p = os.path.join(tmp, "my-track.fcft"); check(os.path.exists(p) and "water" in open(p).read().splitlines(), "a real W key makes a water race", None)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    mm = open(os.path.join(ROOT, "tracks", "marine-mayhem.fcft")).read().splitlines()
    head = "\n".join(l for l in mm if l.split()[:1] and l.split()[0] in ("fcft", "name", "sub", "seed", "land", "sky", "sun", "night", "song", "weather", "waves", "water"))
    body = head + "\nroad    -200 -200  0 -260  200 -200  260 0  200 200  0 260  -200 200  -260 0\nisland  0 0 330\n"
    def tr(extra):
        p = os.path.join(tempfile.gettempdir(), "fcf_chan_%d.fcft" % (abs(hash(extra)) % 100000)); open(p, "w").write(body + extra); return p
    P = ("--groundat", 0, -242, "--groundat", 0, -228, "--groundat", 0, -380)
    a = sim("--trackfile", tr(""), "--state", 3, *P, seconds=0.1)["groundAt"]
    b = sim("--trackfile", tr("channel 0 34\nchannel 1 34\nchannel 2 34\n"), "--state", 3, *P, seconds=0.1)["groundAt"]
    c = sim("--trackfile", tr("shoal 0 -380 length 60 angle 90 width 12 depth 0.4 sandbar\n"), "--state", 3, *P, seconds=0.1)["groundAt"]
    check(a[1] > 1 and b[0] <= -2.5 and b[1] <= -2.5, "across an island the course is a channel; widened, the land beside it is dug out too", (a, b))
    check(a[2] < -3 and abs(c[2] + 0.4) < 0.05, "a sandbar raises the sea floor to 40 cm under the calm water", (a[2], c[2]))
    r = sim("--trackfile", tr("shoal -100 -230 length 30 angle 0 width 14 depth 0.3 sandbar\n"), "--state", 3, "--auto", seconds=25)
    check(r["skimT"] > 0.2, "racing over a shoal across the course, the jetski scrapes over it (s)", r["skimT"])


@test
def waves_die_away_over_a_shoal_and_behind_it():
    """3.6.10.68 (the user: once the rolling waves pass over a sandbar or rocks they need to reduce or go): the rolls (and
    the lake's swell) die in water under 1.6 m deep, and behind a shoal, the way they travel, the water is calm, the waves
    coming back over 250 m; the sea's long swell has its lee too (its way is fixed). The shader and the jetski's water the
    same sums (shaders.h shelter, game.cpp lakeCalm), for the four shoals nearest you."""
    mm = open(os.path.join(ROOT, "tracks", "marine-mayhem.fcft")).read().splitlines()
    head = "\n".join(l for l in mm if l.split()[:1] and l.split()[0] in ("fcft", "name", "sub", "seed", "land", "sky", "sun", "night", "song", "weather", "waves", "water"))
    p = os.path.join(tempfile.gettempdir(), "fcf_shoal_lee.fcft")
    open(p, "w").write(head + "\nroad    -200 -200  0 -260  200 -200  260 0  200 200  0 260  -200 200  -260 0\nisland  0 0 60\nshoal 0 -150 length 80 angle 90 width 10 depth 0.4 sandbar\n")
    P = []
    for x, z in ((0, -150), (0, -200), (0, -100), (130, -150), (-130, -150)): P += ["--groundat", x, z]
    d = sim("--trackfile", p, "--state", 3, "--auto", "--roll", 0, *P, seconds=30)
    kx, kz = d["rollDir"]; c = d["calmAt"]
    lee, up = (c[1][0], c[2][0]) if kz < 0 else (c[2][0], c[1][0])   # (the rolls going -z: the lee is at z -200)
    check(abs(kx) + abs(kz) > 0.01, "the rolls are running", d["rollDir"])
    check(c[0][0] < 0.1, "over the bar the rolls die (left of them)", c[0][0])
    check(lee < 0.35, "behind it, the way they travel, the water is calm", (lee, d["rollDir"]))
    check(c[3][1] < 0.7 and c[4][1] > 0.95, "the swell's lee on its far side (+x), none before it", (c[3][1], c[4][1]))


@test
def handling_straight_line_is_stable():
    tops = []
    for car in range(3):
        d = flat(car, 0, "0:0,1,0,0", seconds=25)
        tops.append(d["maxSpeed"])
        check(d["maxBeta"] < 0.01, "%s tracks straight" % CARS[car], d["maxBeta"])
        check(abs(d["heading"]) < 0.01, "%s holds heading" % CARS[car], d["heading"])
    between(tops[0], 56, 62, "stallion top speed (m/s)")
    between(tops[1], 64, 70, "katana top speed (m/s)")
    between(tops[2], 50, 56, "bruiser top speed (m/s)")


@test
def handling_understeers_at_the_limit():
    """Full lock at 160 km/h: the front tyres saturate first and the car pushes wide instead of spinning."""
    for car in range(3):
        d = flat(car, 45, "0:0,1,0,0;0.5:1,1,0,0")
        n = CARS[car]
        check(d["maxSlipF"] > 1.5, "%s front tyres go past peak slip" % n, d["maxSlipF"])
        check(d["maxSlipR"] < 1.1, "%s rear stays hooked up" % n, d["maxSlipR"])
        check(d["maxBeta"] < 0.2, "%s does not spin" % n, d["maxBeta"])
        between(d["vf"] * d["yawRate"], 19, 33, "%s lateral accel at the limit (m/s^2)" % n)


@test
def handling_is_not_on_rails():
    """Half lock still asks more than the front tyres have at speed; the car must slip, not follow the wheel."""
    for car in range(3):
        d = flat(car, 45, "0:0,1,0,0;0.5:0.5,1,0,0")
        check(d["maxSlipF"] > 1.05, "%s scrubs its front tyres at half lock" % CARS[car], d["maxSlipF"])
        check(d["maxBeta"] > 0.05, "%s carries a slip angle" % CARS[car], d["maxBeta"])


@test
def handling_handbrake_drifts_and_recovers():
    for car in range(3):
        d = flat(car, 35, "0:0,1,0,0;0.5:1,0.5,0,0;1.0:1,0,0,1;1.7:-0.5,1,0,0;2.6:0,1,0,0", seconds=4)
        n = CARS[car]
        check(d["maxBeta"] > 0.8, "%s swings well sideways on the handbrake" % n, d["maxBeta"])
        check(d["maxSlipR"] > 3, "%s rear tyres slide" % n, d["maxSlipR"])
        check(abs(d["yawRate"]) < 0.1 and d["vf"] > 20, "%s is straight and moving again afterwards" % n, (d["yawRate"], d["vf"]))


@test
def handling_brake_steer():
    """Braking into a corner must rotate the car (brake steer) without it becoming a spin."""
    k = flat(1, 45, "0:0,1,0,0;0.5:0.7,0,0.6,0", seconds=3)
    s = flat(0, 45, "0:0,1,0,0;0.5:0.7,0,0.6,0", seconds=3)
    b = flat(2, 45, "0:0,1,0,0;0.5:0.7,0,0.6,0", seconds=3)
    n = flat(0, 45, "0:0,1,0,0;0.5:0.7,0.3,0,0", seconds=3)
    check(s["maxSlipR"] > 1.5, "stallion's rear steps out under trail braking", s["maxSlipR"])
    between(s["maxBeta"], 0.25, 0.65, "stallion brake-steer angle: clearly rotated, still catchable (rad)")
    check(s["maxYawRate"] > n["maxYawRate"] * 1.3, "braking turns the stallion harder than steering alone", (s["maxYawRate"], n["maxYawRate"]))
    check(k["maxSlipR"] > s["maxSlipR"] + 0.5, "katana is looser than the stallion", (k["maxSlipR"], s["maxSlipR"]))
    check(k["maxBeta"] < 1.2, "katana does not go fully round", k["maxBeta"])
    check(b["maxBeta"] < 0.35, "bruiser stays tidy", b["maxBeta"])
    lift = flat(1, 40, "0:0.6,1,0,0;2:0.6,0,0,0", seconds=4)
    check(0.3 < lift["maxBeta"] < 1.2, "katana lift-off oversteer: sideways but not spun", lift["maxBeta"])


@test
def handling_brakes_are_progressive():
    """Brakes build over ~0.3 s and peak around 26 m/s^2: firm, not a wall."""
    early = flat(0, 50, "0:0,0,1,0", seconds=0.15)
    check(early["vf"] > 48.0, "almost no speed lost in the first 0.15 s", early["vf"])
    one = flat(0, 50, "0:0,0,1,0", seconds=1.0)
    between(50 - one["vf"], 17, 27, "speed shed in the first second (m/s)")
    stop = flat(0, 50, "0:0,0,1,0", seconds=2.4)
    check(stop["vf"] < 3, "stopped from 180 km/h within 2.4 s", stop["vf"])
    between(stop["dist"], 50, 75, "stopping distance from 180 km/h (m)")
    check(stop["maxBeta"] < 0.02, "stays straight under braking", stop["maxBeta"])


@test
def handling_power_slide_in_low_gear():
    """Rear-drive: flooring it at part lock in second gear breaks a loose car's rear, and the Stallion drives out (7.0.1, the
    user: "the new stallion car handling is terrible": it went 54 degrees sideways and stayed at 14 m/s)."""
    r = flat(3, 16, "0:0.6,1,0,0"); check(r["maxSlipR"] > 2 and r["maxBeta"] > 0.3, "ripdog spins up its rear tyres", (r["maxSlipR"], r["maxBeta"]))
    d = flat(0, 16, "0:0.6,1,0,0", seconds=3); check(d["maxBeta"] < 0.3 and d["vf"] > 36, "the stallion hooks up and goes", (d["maxBeta"], d["vf"]))
    f = flat(0, 14, "0:1,1,0,0", seconds=3); check(f["maxBeta"] < 0.4 and f["vf"] > 30, "on full lock too", (f["maxBeta"], f["vf"]))
    b = flat(2, 16, "0:0.6,1,0,0")
    check(b["maxSlipR"] < 1.2, "four-wheel-drive bruiser does not", b["maxSlipR"])


@test
def handling_left_right_symmetric():
    for car in range(3):
        l = flat(car, 40, "0:0,1,0,0;0.5:0.8,0.6,0,0", seconds=4)
        r = flat(car, 40, "0:0,1,0,0;0.5:-0.8,0.6,0,0", seconds=4)
        check(abs(l["heading"] + r["heading"]) < 0.02, "%s turns equally both ways" % CARS[car], (l["heading"], r["heading"]))
        check(l["heading"] > 0.5, "%s: positive steer turns towards +X (left)" % CARS[car], l["heading"])


@test
def handling_low_speed_and_reverse():
    d = flat(0, 5, "0:1,0.05,0,0", seconds=6)
    check(d["maxSlipR"] < 0.5, "no sliding at parking speed", d["maxSlipR"])
    check(d["heading"] > 2.0, "tight turning circle at parking speed", d["heading"])
    r = flat(0, 0, "0:0,0,1,0", seconds=3)
    check(r["vf"] < -6, "brake from rest selects reverse", r["vf"])


# ----------------------------------------------------------------------------- multiplayer
# Wire format, mirrored from src/engine/net.h. If these tests fail after a protocol change, update both and bump PROTO.
SERVER = os.path.join(ROOT, "fogcityfury-server")
NET_MAGIC, NET_PROTO = 0x59464346, 16   # (16: 6.5 bunkers on Bayside and Midnight; 15: 6.4 the hillside bunkers; 14: 6.2 longer rounds; 13: 6.1 the walk-in buildings)
HDR, CARSTATE, PSNAP = "<IHBB", "<10fBBBBHffBB", "<BB16s"
CS_SIZE, PS_SIZE = 56, 74   # CarState, PlayerSnap (bytes)
C_JOIN, C_STATE, C_LEAVE, C_FOOT, C_SDSETUP, S_WELCOME, S_SNAPSHOT, S_REJECT, S_SHOWDOWN = 1, 2, 3, 5, 6, 16, 17, 18, 20
LOBBY, COUNTDOWN, RACE, RESULTS, SHOWDOWN = 0, 1, 2, 3, 4
FOOTSTATE, SDDROP = "<6f8B5HH", "<3fBB"   # FootState (44 bytes), SdDrop (14 bytes)
SD_DRIVE, SD_PREP, SD_LIVE, SD_OVER = 0, 1, 2, 3
FF_ON, FF_ALIVE, FF_ARRIVED, NOBODY = 1, 2, 32, 255
F_READY, F_FINISHED, F_NITRO, F_RACING, F_BOT, F_HOST = 1, 8, 16, 32, 64, 128
C_BOTS = 7


def free_port():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


class Server:
    """Context manager: a dedicated server on a free port with short timers."""

    def __init__(self, *args):
        self.port = free_port()
        self.args = [SERVER, "--port", str(self.port)] + [str(a) for a in args]
        if "--bots" not in self.args:   # the tests count players: no computer-driven cars unless one asks for them
            self.args += ["--bots", "0"]
        if "--min-lap" not in self.args:   # the protocol tests report finishes within a second of the start
            self.args += ["--min-lap", "0"]

    def __enter__(self):
        self.proc = subprocess.Popen(self.args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        time.sleep(0.25)
        return self

    def __exit__(self, *exc):
        self.proc.terminate()
        self.log = self.proc.communicate(timeout=5)[0]


class FakeClient:
    """A protocol-level client: speaks the wire format directly, no game needed."""

    def __init__(self, port, name, proto=NET_PROTO):
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.addr, self.name, self.proto, self.id, self.seq = ("127.0.0.1", port), name, proto, 0xFF, 0

    def hdr(self, kind):
        return struct.pack(HDR, NET_MAGIC, self.proto, kind, self.id)

    def join(self):
        """Returns (packet type, payload after the header)."""
        self.sock.settimeout(1.0)
        self.sock.sendto(self.hdr(C_JOIN) + struct.pack("<16sBB", self.name.encode(), 1, 2), self.addr)
        kind = S_SNAPSHOT
        while kind == S_SNAPSHOT:   # snapshots may already be flowing if we joined before
            data, _ = self.sock.recvfrom(4096)
            kind = struct.unpack(HDR, data[:8])[2]
        if kind == S_WELCOME:
            self.id, self.track, self.laps, self.phase, self.weather = struct.unpack("<BBBBB", data[8:13])
        return kind, data[8:]

    def state(self, flags=0, lap=0, progress=0.0, x=0.0, hit=(0, 0)):
        self.seq += 1
        self.sock.sendto(self.hdr(C_STATE) + struct.pack("<I", self.seq) + struct.pack(CARSTATE, x, 1, 2, 0, 0, 0, 0, 0, 0, 0, 1, 2, flags, lap, 0, progress, 0.0, hit[0], hit[1]) + b"\0" * 4, self.addr)   # + the track we have, and padding

    def send_raw(self, data):
        self.sock.sendto(data, self.addr)

    def foot(self, pos=(0.0, 0.0, 0.0), hp=100, alive=True, killed_by=NOBODY, dealt=(0, 0, 0, 0, 0), claim=0, fire=0, arrived=True):
        """Report our fighter in the showdown (dealt: tenths of a health point, by slot)."""
        self.fseq = getattr(self, "fseq", 0) + 1
        fs = struct.pack(FOOTSTATE, pos[0], pos[1], pos[2], 0, 0, 0, max(0, min(255, int(hp))), 0, 0, FF_ON | (FF_ALIVE if alive else 0) | (FF_ARRIVED if arrived else 0), fire, NOBODY, killed_by, 0, dealt[0], dealt[1], dealt[2], dealt[3], dealt[4], claim)
        self.sock.sendto(self.hdr(C_FOOT) + struct.pack("<I", self.fseq) + fs, self.addr)

    def setup(self, drops, site=(0.0, 0.0, 0.0)):
        """The race winner chooses the place and lays out the pick-ups: a list of (x, y, z, kind)."""
        body = b"".join(struct.pack(SDDROP, x, y, z, kind, NOBODY) for x, y, z, kind in drops) + b"\0" * (14 * (12 - len(drops)))
        self.sock.sendto(self.hdr(C_SDSETUP) + struct.pack("<B3f", len(drops), *site) + body, self.addr)

    def showdown(self):
        """Newest showdown message (drains the socket), or None. Also remembers the newest snapshot's phase in self.phase_seen."""
        last = None
        self.sock.settimeout(0.3)
        try:
            while True:
                data, _ = self.sock.recvfrom(4096)
                kind = struct.unpack(HDR, data[:8])[2]
                if kind == S_SHOWDOWN:
                    last = data
                elif kind == S_SNAPSHOT:
                    self.phase_seen = data[12]
                self.sock.settimeout(0.0)
        except (socket.timeout, BlockingIOError):
            pass
        if last is None:
            return None
        tick, stage, stage_t, ring, sx, sy, sz, site_kind = struct.unpack("<IBfffffB", last[8:34])
        b = last[34:51]   # five fighters, five places, five kill counts, the winner, the number of pick-ups
        feet = [dict(zip(("x", "y", "z", "vx", "vz", "yaw", "hp", "armour", "gun", "flags", "fire", "target", "killedBy", "pad", "d0", "d1", "d2", "d3", "d4", "claim"), struct.unpack(FOOTSTATE, last[51 + k * 44:95 + k * 44]))) for k in range(5)]
        drops = [dict(zip(("x", "y", "z", "kind", "owner"), struct.unpack(SDDROP, last[271 + i * 14:285 + i * 14]))) for i in range(b[16])]
        return dict(stage=stage, stageT=stage_t, ring=ring, site=(sx, sy, sz), siteKind=site_kind, fighter=list(b[0:5]), place=list(b[5:10]), kills=list(b[10:15]), winner=b[15], feet=feet, drops=drops, size=len(last))

    def snapshot(self):
        """Newest snapshot the server has sent us (drains the socket), or None."""
        last = None
        self.sock.settimeout(0.4)
        try:
            while True:
                data, _ = self.sock.recvfrom(4096)
                if struct.unpack(HDR, data[:8])[2] == S_SNAPSHOT:
                    last = data
                self.sock.settimeout(0.0)
        except (socket.timeout, BlockingIOError):
            pass
        if last is None:
            return None
        tick, phase, track, laps, count, wx, phase_t = struct.unpack("<IBBBBBf", last[8:21])
        players = {}
        for k in range(count):
            o = 21 + k * PS_SIZE
            pid, place, name = struct.unpack(PSNAP, last[o:o + 18])
            cs = struct.unpack(CARSTATE, last[o + 18:o + PS_SIZE])
            players[name.split(b"\0")[0].decode()] = dict(id=pid, place=place, flags=cs[12], progress=cs[15], finishT=cs[16], x=cs[0], hitId=cs[17], hitSeq=cs[18])
        return dict(phase=phase, track=track, laps=laps, count=count, weather=wx, phaseT=phase_t, players=players, size=len(last))


def _keepalive(clients, seconds, **kw):
    t0 = time.time()
    while time.time() - t0 < seconds:
        for c in clients:
            c.state(**kw)
        time.sleep(0.04)


@test
def net_server_runs_a_full_race_cycle():
    with Server("--laps", 1, "--countdown", 0.4, "--results", 0.5, "--track", 2, "--weather", 3, "--no-showdown") as srv:
        a, b = FakeClient(srv.port, "ALICE"), FakeClient(srv.port, "BOB")
        check(a.join()[0] == S_WELCOME and b.join()[0] == S_WELCOME, "both clients are welcomed")
        check(a.id != b.id and a.id < 8 and b.id < 8, "distinct player ids", (a.id, b.id))
        check(a.track == 2 and a.laps == 1 and a.weather == 3, "welcome carries track, laps and weather", (a.track, a.laps, a.weather))
        a.state(); b.state()
        sn = a.snapshot()
        check(sn["phase"] == LOBBY and sn["count"] == 2 and set(sn["players"]) == {"ALICE", "BOB"}, "lobby lists both players", sn)
        check(sn["size"] == 21 + 2 * PS_SIZE, "snapshot is 21 + 74 bytes per player", sn["size"])
        a.state(flags=F_READY); b.state()
        time.sleep(0.1)
        check(a.snapshot()["phase"] == LOBBY, "race does not start until everyone is ready")
        b.state(flags=F_READY)
        time.sleep(0.1)
        sn = a.snapshot()
        check(sn["phase"] == COUNTDOWN and 0 < sn["phaseT"] <= 0.4, "all ready -> countdown", (sn["phase"], sn["phaseT"]))
        _keepalive([a], 0.7, progress=10)
        b.state(progress=25)
        time.sleep(0.1)
        sn = a.snapshot()
        check(sn["phase"] == RACE, "countdown -> race", sn["phase"])
        check(sn["players"]["BOB"]["place"] == 1 and sn["players"]["ALICE"]["place"] == 2, "places follow distance covered", sn["players"])
        check(all(p["flags"] & F_RACING for p in sn["players"].values()), "both are flagged as racing")
        check(sn["weather"] == 3, "the server's weather reaches the clients", sn["weather"])
        b.state(flags=F_NITRO, progress=26)
        time.sleep(0.1)
        check(a.snapshot()["players"]["BOB"]["flags"] & F_NITRO, "a player's nitro flag is relayed to the others")
        a.state(flags=F_FINISHED, lap=1, progress=9999)
        time.sleep(0.1)
        check(not (b.snapshot()["players"]["ALICE"]["flags"] & F_FINISHED), "a finish claim without the laps done is ignored")
        a.state(flags=F_FINISHED, lap=2, progress=3400)
        time.sleep(0.12)
        b.state(progress=3000)
        sn = b.snapshot()
        check(sn["phase"] == RACE and sn["players"]["ALICE"]["flags"] & F_FINISHED and sn["players"]["ALICE"]["place"] == 1, "first finisher takes first place, race continues", sn["players"])
        check(sn["players"]["ALICE"]["finishT"] > 0.5, "server stamps the finish time", sn["players"]["ALICE"]["finishT"])
        b.state(flags=F_FINISHED, lap=2, progress=3400)
        time.sleep(0.12)
        a.state()
        sn = a.snapshot()
        check(sn["phase"] == RESULTS and sn["players"]["BOB"]["place"] == 2, "everyone finished -> results", (sn["phase"], sn["players"]))
        _keepalive([a, b], 0.8)
        sn = a.snapshot()
        check(sn["phase"] == LOBBY and sn["track"] == 3, "results -> lobby on the next track", (sn["phase"], sn["track"]))
        check(not any(p["flags"] & (F_READY | F_RACING) for p in sn["players"].values()), "ready and racing flags are cleared for the new lobby")
    check("1. ALICE" in srv.log and "2. BOB" in srv.log, "server log has the results table")


@test
def net_server_rejects_bad_clients_and_drops_silent_ones():
    with Server("--timeout", 1.0, "--lobby", 0) as srv:
        old = FakeClient(srv.port, "OLD", proto=99)
        kind, payload = old.join()
        check(kind == S_REJECT and payload[0] == 2, "wrong protocol version is rejected with reason 2", (kind, payload[:1]))
        clients = [FakeClient(srv.port, "P%d" % i) for i in range(10)]
        check(all(c.join()[0] == S_WELCOME for c in clients), "ten players fit")
        extra = FakeClient(srv.port, "ELEVENTH")
        kind, payload = extra.join()
        check(kind == S_REJECT and payload[0] == 1, "the eleventh is rejected: server full", (kind, payload[:1]))
        again = clients[0].join()
        check(again[0] == S_WELCOME and clients[0].id == 0, "re-joining from the same address keeps the same slot", clients[0].id)
        clients[0].send_raw(b"garbage")
        clients[0].send_raw(struct.pack(HDR, 0x12345678, 1, C_STATE, 0) + b"\0" * (8 + CS_SIZE))
        clients[0].send_raw(clients[0].hdr(C_STATE) + struct.pack("<I", 10 ** 6) + struct.pack(CARSTATE, float("nan"), 1, 2, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0.0, 0.0, 0, 0) + b"\0" * 4)
        clients[0].state(x=42.0)
        time.sleep(0.1)
        sn = clients[0].snapshot()
        check(sn is not None and sn["count"] == 10, "garbage, bad magic and NaN packets do not disturb the server", sn and sn["count"])
        check(abs(sn["players"]["P0"]["x"] - 42.0) < 1e-3, "the NaN position was refused; the valid one stands", sn["players"]["P0"]["x"])
        clients[1].send_raw(clients[1].hdr(C_LEAVE))
        _keepalive(clients[:1], 1.6)
        sn = clients[0].snapshot()
        check(sn["count"] == 1, "one player left, eight went silent: only the active one remains", sn["count"])
    check(srv.proc.returncode in (0, -15), "server shuts down cleanly on SIGTERM", srv.proc.returncode)


@test
def net_two_game_clients_race_each_other():
    """Two real (headless) game clients on a real server for 13 s of wall-clock time."""
    with Server("--laps", 1, "--countdown", 1) as srv:
        def client(name, car, *extra):
            return subprocess.Popen([BIN, "--sim", "--raceguns", "--connect", "127.0.0.1:%d" % srv.port, "--name", name, "--ready", "--auto", "--car", str(car), "--seconds", "13"] + [str(x) for x in extra], stdout=subprocess.PIPE, text=True)
        # (2.9.9.12 a rocket locks on only ahead: both fire at 4 s, and the one behind finds the one in front)
        procs = [client("alice", 0, "--rockets", 2, "--fire", 4.0, "--carhp", 25), client("bob", 1, "--rockets", 2, "--fire", 4.0, "--carhp", 25)]   # (2.9.9.15 at 25%: one rocket wrecks)
        reports = [json.loads(p.communicate(timeout=60)[0].strip().splitlines()[-1]) for p in procs]
    for name, d in zip(("alice", "bob"), reports):
        check(d["net"] == 1 and d["netError"] == "", "%s stayed connected" % name, d["netError"])
        check(d["netPhase"] == RACE and d["netRace"] == 1 and d["state"] == 3, "%s is in the online race" % name, (d["netPhase"], d["netRace"], d["state"]))
        check(d["netMaxPlayers"] == 2, "%s sees two players" % name, d["netMaxPlayers"])
        check(d["dist"] > 150, "%s drove its own car" % name, d["dist"])   # less than a clean run: bob shoots alice at 4 s
        check(d["netRemoteMoved"] > 150, "%s saw the other car move" % name, d["netRemoteMoved"])
    places = (reports[0]["netPlaceFull"], reports[1]["netPlaceFull"])   # "Full": while both were still connected (one always exits a moment before the other)
    check(set(places) == {1, 2}, "the two clients agree on who is ahead", places)
    check(reports[0]["netId"] != reports[1]["netId"], "distinct ids")
    hits = (reports[0]["rocketHits"], reports[1]["rocketHits"])
    check(sum(hits) == 1, "one rocket found the other car (the one behind fired at the one ahead)", hits)
    sh, vi = (0, 1) if hits[0] == 1 else (1, 0)
    check(reports[vi]["wrecks"] >= 1 and reports[vi]["wrecksMade"] >= 1, "the hit car's own game blew it up and left the wreck", (reports[vi]["wrecks"], reports[vi]["wrecksMade"]))
    check(reports[sh]["wrecksMade"] >= 1, "the shooter sees that wreck too (a ghost, gone in 5 s)", reports[sh]["wrecksMade"])
    check("joined" in srv.log and "phase RACE" in srv.log, "server log shows the session")


@test
def net_server_sends_its_event_file():
    """2.3: a server with an event file for its track sends it (S_EVENTS, in pieces); the game puts it together and its
    race director plays it in the online race (here a message, a blast and a dolphin pod on Hilltop Heights)."""
    import tempfile
    d = tempfile.mkdtemp()
    open(os.path.join(d, "track0.fcfe"), "w").write('pod p1  -544 -311  r 40  n 2  k 1\nevent s1 say  text "FROM THE SERVER"  on time 2\n'
                                                     'event b1 blast  at -300 20 -260  k 1  on time 3\n')
    with Server("--laps", 1, "--countdown", 1, "--events", d) as srv:
        p = subprocess.Popen([BIN, "--sim", "--connect", "127.0.0.1:%d" % srv.port, "--name", "eve", "--ready", "--auto", "--seconds", "12"], stdout=subprocess.PIPE, text=True)
        r = json.loads(p.communicate(timeout=60)[0].strip().splitlines()[-1])
    check(r["netRace"] == 1 and r["netError"] == "", "in the online race", (r["netRace"], r["netError"]))
    check(r["netEventFiles"] >= 1 and r["eventsFrom"] == "server", "the game has the server's event file", (r["netEventFiles"], r["eventsFrom"]))
    check(r["eventsLoaded"] == 2 and r["events"] == 2 and r["pods"] == 1 and r["podDolphins"] == 2, "and plays it: both events, the pod", (r["eventsLoaded"], r["events"], r["pods"], r["podDolphins"]))
    check("events for track 0" in srv.log, "the server read it", srv.log[-300:])


@test
def a_battle_royale_lobby_joined_as_a_racing_one_takes_you_in():
    """5.1.6 (the user: "fix the BR lobbies jumping out back to the main screen straight away" / "it flashes the lobby
    screen then jumps back to the main menu"): a lobby picked from the
    server list before its answer has come is not known to be a battle royale, so the game joined it as a racing server
    and never got into a match. Now the first battle royale packet hands the join over to the battle royale's side:
    joined with --connect (the racing way), the game is in the lobby, then the match, on foot."""
    port = free_port()
    srv = subprocess.Popen([SERVER, "--royale", "--port", str(port), "--lobby", "4", "--seed", "7", "--quiet"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        time.sleep(0.25)
        p = subprocess.run([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % port, "--name", "eve", "--seconds", "14"], capture_output=True, text=True, timeout=120)
        r = json.loads(p.stdout.strip().splitlines()[-1])
    finally:
        srv.terminate(); srv.communicate(timeout=5)
    check(r["state"] == 3 and r["meOn"] == 1, "in the match, on foot", (r["state"], r["meOn"], r.get("netError")))
    # and joined the battle royale's way: the lobby stays up (it went back to the title at once: the racing side, off,
    # was taken for a dropped connection)
    srv = subprocess.Popen([SERVER, "--royale", "--port", str(port), "--lobby", "60", "--quiet"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        time.sleep(0.25)
        p = subprocess.run([BIN, "--sim", "--nosave", "--brconnect", "127.0.0.1:%d" % port, "--name", "eve", "--seconds", "6"], capture_output=True, text=True, timeout=120)
        r = json.loads(p.stdout.strip().splitlines()[-1])
    finally:
        srv.terminate(); srv.communicate(timeout=5)
    check(r["connected"] == 1 and r["screen"] == 7, "still in the lobby after 6 s", (r["connected"], r["screen"], r["netError"]))

@test
def dolphins_roam_the_sea_and_leap_where_told():
    """2.3 dolphin.h: a pod lives in its ring of sea all race, wandering, keeping to deep water and surfacing to breathe;
    a leap event takes the nearest one there (a small ring as it comes out, a splash as it goes back in). With no pod,
    one swims in for the leap. A leap on dry land is ignored."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("pod p1  -455 -530  r 55  n 3  k 1\nevent l1 dolphin  at -430 0 -540  to -400 0 -550  on time 2\n"
                       "event l2 dolphin  at -470 0 -515  to -500 0 -500  on time 9\n")
    d = sim("--track", 1, "--state", 3, "--events", f, seconds=25)
    check(d["pods"] == 1 and d["podDolphins"] == 3 and d["dolphinsNow"] == 3, "a pod of three, all still there", (d["pods"], d["podDolphins"], d["dolphinsNow"]))
    check(d["swum"] > 200 and d["dolphinMinDepth"] > 2.5, "they roam, in deep water", (d["swum"], d["dolphinMinDepth"]))
    check(d["podLeaps"] == 2 and d["leaps"] == 2 and d["dolphinSplashes"] == 2 and d["dolphinRings"] == 2, "two leaps by the pod: out with a ring, in with a splash", (d["podLeaps"], d["leaps"], d["dolphinSplashes"], d["dolphinRings"]))
    open(f, "w").write("event l1 dolphin  at -430 0 -540  to -400 0 -550  on time 1\nevent l2 dolphin  at -200 0 -118  to -190 0 -118  on time 1\n")
    e = sim("--track", 1, "--state", 3, "--events", f, seconds=18)
    check(e["leaps"] == 1 and e["podLeaps"] == 0 and e["dolphinsNow"] == 0, "no pod: one swims in, leaps and goes; the one on land never comes", (e["leaps"], e["podLeaps"], e["dolphinsNow"]))


@test
def weather_turns_in_a_race():
    """2.3: a weather event turns it (over its seconds, blending fog, light, grip and the sea); a track whose weather
    drifts turns it now and then by itself, telling you. Online the server's weather holds."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event w1 weather  wx storm  over 4  on time 2\n")
    d = sim("--track", 1, "--state", 3, "--weather", 0, "--wxscript", "--events", f, seconds=4)
    check(d["wxNow"] == 3 and 0.2 < d["wxMix"] < 0.8, "half way through turning to storm", (d["wxNow"], d["wxMix"]))
    d = sim("--track", 1, "--state", 3, "--weather", 0, "--wxscript", "--events", f, seconds=9)
    check(d["wxNow"] == 3 and d["wxMix"] == 1 and d["sea"] > 0.95, "a storm, and a rough sea", (d["wxNow"], d["wxMix"], d["sea"]))
    open(f, "w").write("drift 20\n")
    d = sim("--track", 1, "--state", 3, "--weather", 0, "--wxscript", "--events", f, seconds=70)
    check(d["drift"] == 20 and d["wxTurns"] >= 2, "drifting weather turns by itself", (d["drift"], d["wxTurns"]))
    # 3.7.3 (the user: four tracks rained whatever the weather was set to) outside a career race, a campaign event or
    # the editor's test drive, the weather you picked holds: no event, drift or starting sky of the file's turns it
    d = sim("--track", 1, "--state", 3, "--weather", 0, "--events", f, seconds=70)
    check(d["wxTurns"] == 0 and d["weather"] == 0, "a quick race keeps the weather picked: the file's drift does not turn it", (d["wxTurns"], d["weather"]))


@test
def mini_wardens_jetpack_off_a_roof():
    """2.3 jetdrop.h: a minis event puts mini Wardens on a roof; one by one they jetpack down to the roadside, and
    take a shot at you as you come by."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event m1 minis  at -147 30 -93  to -170 0 -110  k 3  on time 1\n")
    d = sim("--track", 0, "--state", 3, "--events", f, seconds=8)
    check(d["jetDrops"] == 3 and d["jetLanded"] == 3, "three came down", (d["jetDrops"], d["jetLanded"]))
    m = sim("--track", 3, "--state", 3, "--auto", "--nobotguns", seconds=110)
    check(m["jetDrops"] == 0, "2.9.1: a stock track drops none by itself (its events are the player's to make)", m["jetDrops"])


@test
def the_editor_makes_dolphins_minis_and_weather():
    """2.3 fcfedit: the DOLPHINS moment (click the sea for the pod, then each leap spot), MINI WARDENS (where cars set it
    off, the roof, where they land) and WEATHER CHANGE, saved and loaded back."""
    import tempfile
    tmp = tempfile.mkdtemp()
    script = ("moment 7; click -455 -530; click -430 -540; click -470 -515; enter; "
              "moment 8; lapstart; click -352 -151; click -396 -97; moment 9; lapstart; drift 90; save")
    subprocess.run([EDIT, "--sim", "--seconds", "0.1", "--evedit", "--track", "1", "--evscript", script], cwd=tmp, capture_output=True, timeout=120)
    f = os.path.join(tmp, "events", "track1.fcfe")
    check(os.path.exists(f), "saved")
    if not os.path.exists(f): return
    t = open(f).read()
    check(t.count("\npod ") == 2 and t.count(" dolphin ") == 2, "a pod and two leaps (with Bayside's own pod)", t[:300])
    check(" minis " in t and " weather " in t and "drift 90" in t, "the minis, the weather and the drift", t[:400])

@test
def aim_down_the_sights_and_drop_the_rooftop_snipers():
    """2.4: mini Wardens that stay on a roof ("stay") shoot you once you are on foot and in their sight; down the
    sights (--ads: aiming, firing) a shot goes to the middle of the view, up on to the roof, and brings them down."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event s1 minis  at -464 70 -193  to -480 9 -185  k 2  stay  on time 1\n")   # (3.6.10.70 the tall one in the row along the road)
    d = sim("--track", 0, "--state", 3, "--onfoot", "--events", f, seconds=25)
    check(d["meOn"] == 1 and d["jetNow"] == 2 and d["jetLanded"] == 0, "on foot; two snipers stay up", (d["meOn"], d["jetNow"], d["jetLanded"]))
    check(d["snipes"] >= 10 and 0 < d["snipeHits"] < d["snipes"] and d["meHp"] < 100, "they shoot at you, some hit", (d["snipes"], d["snipeHits"], d["meHp"]))
    a = sim("--track", 0, "--state", 3, "--onfoot", "--ads", "--aimmini", "--gun", 2, "--events", f, seconds=20)
    check(a["adsK"] > 0.95 and a["aimPt"][1] > 60, "down the sights, looking up at the roof", (a["adsK"], a["aimPt"]))
    check(a["jetDowned"] == 2 and a["jetNow"] == 0 and a["gibs"] == 2, "both brought down, in pieces", (a["jetDowned"], a["jetNow"], a["gibs"]))
    c = sim("--track", 0, "--state", 3, "--events", f, seconds=25)
    check(c["snipes"] == 0, "drivers they leave alone", c["snipes"])


@test
def ammo_and_medkits_lie_about_the_town():
    """2.4: about 30 pick-ups on every track, on the paths between buildings (not the road): boxes of rounds and
    medkits. Walk over a box of rounds and every gun you have gets a clip more."""
    for t in range(7):
        d = sim("--track", t, "--state", 3, seconds=0.3)
        check(d["townDrops"] >= 20, "track %d has its pick-ups" % t, d["townDrops"])
    d = sim("--track", 0, "--state", 3, seconds=0.3); x, z, kind = d["drop0"]
    check(kind == 9, "the first is a box of rounds", kind)   # (D_AMMO: NGUNS + 2; 9 since 2.9.9.29's sniper)
    far = sim("--track", 0, "--state", 3, "--keys", 6, "--press", "0.05:G", "--footat", x - 4.2, z, 0, seconds=2)
    on = sim("--track", 0, "--state", 3, "--keys", 6, "--press", "0.05:G", "--footat", x, z, 0, seconds=2)
    check(far["footPickups"] == 0 and on["footPickups"] == 1 and on["meAmmoTotal"] > far["meAmmoTotal"], "walk over it: more rounds", (far["meAmmoTotal"], on["meAmmoTotal"], on["footPickups"]))


@test
def a_shot_dolphin_laughs():
    """2.42: dolphins cannot be hurt; shot (or near a grenade) one laughs at you and comes up for a look."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("pod p1  -600 -200  r 25  n 2  k 1\n")
    d = sim("--track", 0, "--state", 3, "--pos", -560, -200, 4.2, "--onfoot", "--ads", "--aimdolphin", "--gun", 2, "--events", f, seconds=20)
    check(d["footShots"] > 10 and d["laughs"] > 5, "shot at, it laughs", (d["footShots"], d["laughs"]))
    check(d["dolphinsNow"] == 2, "and they are both still there", d["dolphinsNow"])

@test
def manic_is_a_time_trial():
    """2.5 MANIC (--mode 4): set laps against the clock, alone from the middle of the start line (2.6.1) with your best
    lap as a ghost; no rocket crates or shield pick-ups, nobody fires, no countdown clock; each lap timed; the best
    total kept per track and lap count, and the best lap's ghost per track."""
    import tempfile
    home = tempfile.mkdtemp(); env = dict(os.environ, HOME=home, XDG_DATA_HOME=home, APPDATA=home)
    def run():
        p = subprocess.run([BIN, "--sim", "--save", "--seconds", "200", "--track", "0", "--state", "3", "--mode", "4", "--laps", "2", "--auto"], capture_output=True, text=True, env=env, timeout=400)
        return json.loads(p.stdout.strip().splitlines()[-1])
    d = run()
    check(d["manic"] == 1 and d["raceLaps"] == 2 and d["finished"] == 1 and d["timeUp"] == 0, "two laps, finished, no clock ran out", (d["manic"], d["raceLaps"], d["finished"], d["timeUp"]))
    check(len(d["manicLaps"]) == 2 and abs(sum(d["manicLaps"]) - d["raceT"]) < 6, "each lap timed", (d["manicLaps"], d["raceT"]))
    check(d["bumps"] == 0 and d["wrecks"] == 0 and d["rocketsAtMe"] == 0, "no contact, nothing fired at you", (d["bumps"], d["wrecks"], d["rocketsAtMe"]))
    check(d["crateCount"] == 0 and d["shieldPUs"] == 0 and d["ammo"] == 0, "no rockets or shields on the track", (d["crateCount"], d["shieldPUs"], d["ammo"]))
    check(d["manicNew"] == 1, "the first run is a record", d["manicNew"])
    check(d["aiMoved"] < 1, "alone on the track: the field stays parked, out of sight", d["aiMoved"])
    check(d["ghostN"] > 400 and abs(d["ghostT"] - min(d["manicLaps"])) < 0.05, "the best lap becomes the ghost", (d["ghostN"], d["ghostT"], d["manicLaps"]))
    e = run()
    check(e["manicRecord"] > 0 and abs(e["manicRecord"] - d["raceT"]) < 0.05, "the record is kept for next time", (e["manicRecord"], d["raceT"]))
    check(e["ghostN"] > 400 and e["ghostT"] <= d["ghostT"] + 1e-3, "and the ghost: loaded, raced, kept if it is still the best", (e["ghostN"], e["ghostT"], d["ghostT"]))

@test
def headshots_numbers_bloom_and_recoil():
    """2.6: a round to the head does double (the rifle drops a rooftop sniper in one where the body takes two); each
    hit you land puts up a number; firing opens the crosshair (bloom) and the view climbs (recoil), both settling."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event s1 minis  at -464 70 -193  to -480 9 -185  k 2  stay  on time 1\n")   # (3.6.10.70 the tall one in the row along the road)
    body = sim("--track", 0, "--state", 3, "--onfoot", "--ads", "--aimmini", "--gun", 2, "--events", f, seconds=20)
    head = sim("--track", 0, "--state", 3, "--onfoot", "--ads", "--aimhead", "--gun", 2, "--events", f, seconds=20)
    # (2.9.9.30 the AK is automatic: its quick hits run together into fewer numbers, so it's the rounds it took that tell)
    check(body["jetDowned"] == 2 and body["headshots"] == 0 and body["dmgNums"] >= 2, "body shots: both down, numbers up", (body["jetDowned"], body["headshots"], body["dmgNums"]))
    check(head["jetDowned"] == 2 and head["headshots"] >= 2, "headshots: both down by the head", (head["jetDowned"], head["headshots"]))
    smg = sim("--track", 0, "--state", 3, "--onfoot", "--ads", "--aimat", -400, 30, -100, "--gun", 3, seconds=6)
    check(smg["meBloom"] > 0.3, "holding the SMG's trigger opens the crosshair", smg["meBloom"])

@test
def net_roam_server_shares_mini_wardens():
    """A --roam server: everyone free-roams the same city. The host's game runs the mini Wardens; a guest sees them,
    punches one out and gets its flowers."""
    with Server("--roam", "--track", 1) as srv:
        def client(name, secs, *extra):
            return subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", name, "--ready", "--seconds", str(secs)] + [str(x) for x in extra], stdout=subprocess.PIPE, text=True)
        host = client("host", 40, "--minisnow", "--minishold"); time.sleep(1.5); guest = client("guest", 36, "--outcar", "--footai")
        h, g = [json.loads(p.communicate(timeout=120)[0].strip().splitlines()[-1]) for p in (host, guest)]
    check(h["netPhase"] == 5 and g["netPhase"] == 5 and h["state"] == 3 and g["state"] == 3, "both are in online roam", (h["netPhase"], g["netPhase"]))
    check(h["miniSpawned"] == 1 and g["miniSpawned"] == 0, "only the host's game lands them", (h["miniSpawned"], g["miniSpawned"]))
    check(h["miniKilled"] == 1 and g["roamFlowers"] >= 2, "the guest's fists beat it, and the guest gets the flowers", (h["miniKilled"], g["roamFlowers"]))


@test
def net_race_shows_a_player_out_of_the_car():
    """3.6.10.13: in an online race (not only on a --roam server) a player who gets out of the car is passed on: the
    other game has them on foot."""
    with Server("--countdown", 1, "--track", 1) as srv:
        def client(name, secs, *extra):
            return subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", name, "--ready", "--seconds", str(secs)] + [str(x) for x in extra], stdout=subprocess.PIPE, text=True)
        walker = client("walker", 16, "--onfoot"); time.sleep(0.5); watcher = client("watcher", 14)
        w, o = [json.loads(p.communicate(timeout=120)[0].strip().splitlines()[-1]) for p in (walker, watcher)]
    check(w["netPhase"] == 2 and o["netPhase"] == 2, "both are in the online race", (w["netPhase"], o["netPhase"]))
    check(w["onFoot"] == 1, "one is out of the car", w["onFoot"])
    check(o["roamFeet"] == 1, "and the other's game has them on foot", o["roamFeet"])


@test
def space_track_is_a_slime_ring_round_a_planet():
    """The secret space track: a ring of see-through slime with a planet in the middle. The autopilot gets round it
    without falling off; a car put past the edge falls into space and is put back on the road."""
    d = sim("--space", "--state", 3, "--mode", 0, "--auto", seconds=40)
    check(d["space"] == 1 and d["slimeTris"] > 5000, "the slime road is built", (d["space"], d["slimeTris"]))
    check(d["spaceFalls"] == 0 and d["lap"] >= 1, "the autopilot drives it without falling off", (d["spaceFalls"], d["lap"]))
    off = sim("--space", "--state", 3, "--mode", 0, "--pos", 600, 0, 0, seconds=4)
    check(off["spaceFalls"] >= 1, "past the edge you fall off", off["spaceFalls"])


@test
def the_golden_ufo_leads_to_space():
    """Every track has a golden UFO in free roam. Parking under it starts a ten-second countdown, then the space race."""
    for t in range(7):
        d = sim("--track", t, "--state", 3, "--mode", 1, seconds=0.2)
        check(d["goldUfo"] == 1, "track %d has a golden UFO" % t, d["goldUfoAt"])
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--ufogo", seconds=16)
    check(d["spaceLaunches"] == 1 and d["space"] == 1 and d["state"] == 3, "parked under it: off to space", (d["spaceLaunches"], d["space"], d["state"]))
    r = sim("--track", 0, "--state", 3, "--mode", 0, "--ufogo", seconds=16)
    check(r["goldUfo"] == 1 and r["spaceLaunches"] == 0 and r["space"] == 0, "not in an ordinary race", (r["spaceLaunches"], r["space"]))


@test
def net_golden_ufo_takes_a_roam_server_to_space():
    """On a roam server, one player parks under the golden UFO: ten seconds later everyone is on the space track, and
    when they have all gone the server goes back to roaming its own track."""
    with Server("--roam", "--track", 0, "--countdown", 2, "--timeout", 3) as srv:
        def client(name, secs, *extra):
            return subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", name, "--ready", "--seconds", str(secs)] + [str(x) for x in extra], stdout=subprocess.PIPE, text=True)
        a = client("finder", 22, "--ufogo"); time.sleep(1.0); b = client("other", 20)
        fa, fb = [json.loads(p.communicate(timeout=120)[0].strip().splitlines()[-1]) for p in (a, b)]
        time.sleep(5)
    check(fa["space"] == 1 and fb["space"] == 1, "both are racing in space", (fa["space"], fb["space"]))
    check(fa["netPhase"] in (1, 2) and fb["netPhase"] in (1, 2), "in the race", (fa["netPhase"], fb["netPhase"]))
    check("found the golden UFO" in srv.log and "track 255 (SPACE RING)" in srv.log, "the server counted down and went to space", srv.log[-600:])
    check("phase ROAM  track 0" in srv.log.split("SPACE RING")[-1], "and back to roaming once they left", srv.log[-400:])


@test
def net_server_sends_custom_tracks():
    """A server with --tracks DIR: a game that has not got the track downloads it, builds it and races on it."""
    with Server("--tracks", os.path.join(ROOT, "tests", "tracks"), "--track", NTRACKS, "--laps", 1, "--countdown", 1) as srv:
        procs = [subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", n, "--ready", "--auto", "--seconds", "14"], stdout=subprocess.PIPE, text=True) for n in ("alice", "bob")]
        reports = [json.loads(p.communicate(timeout=60)[0].strip().splitlines()[-1]) for p in procs]
    for name, d in zip(("alice", "bob"), reports):
        check(d["netError"] == "" and d["netTrackId"] == NTRACKS, "%s is on the server's custom track" % name, (d["netError"], d["netTrackId"]))
        check(d["netPhase"] == RACE and d["state"] == 3 and d["trackLen"] > 500 and d["dist"] > 100, "%s built it and is racing on it" % name, (d["netPhase"], d["state"], d["trackLen"], d["dist"]))


@test
def net_player_shares_a_track_from_the_lobby():
    """SHARE TRACK in the lobby: one player sends a track of their own; the lobby votes on it (with a preview of its
    road). If more say yes than no, everyone races it and keeps it; afterwards the server goes back to its own track."""
    import tempfile, shutil
    mine, none = tempfile.mkdtemp(), tempfile.mkdtemp()
    shutil.copy(os.path.join(ROOT, "tests", "tracks", "test-loop.fcft"), mine)
    try:
        with Server("--laps", 1, "--countdown", 1, "--results", 1, "--no-showdown", "--lobby", 3) as srv:   # (--lobby: nobody alone can start a race before the other is in)
            def client(name, folder, secs, *extra):
                return subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", name, "--ready", "--auto", "--seconds", str(secs), "--tracksdir", folder] + list(extra), stdout=subprocess.PIPE, text=True)
            procs = [client("alice", mine, 130, "--share", "--sharewhen", "2"), client("bob", none, 130, "--vote", "yes")]
            a, b = [json.loads(p.communicate(timeout=260)[0].strip().splitlines()[-1]) for p in procs]
            time.sleep(2.5)   # (the server goes back to its own track a second after the results: let it, before it is stopped)
        kept = os.listdir(none)
    finally:
        shutil.rmtree(mine); shutil.rmtree(none)
    check(a["shared"] == 1 and "the lobby votes on it" in srv.log, "alice's game sent her track and the lobby voted on it", a["shared"])
    check("2 yes, 0 no: playing it" in srv.log and b["votesPassed"] == 1, "bob said yes: it passed", b["votesPassed"])
    check("phase RACE  track %d" % NTRACKS in srv.log, "and they raced it")
    # its own track: the one its lobby was on when the shared race began (a rotation race may have run before the
    # share landed, so it is not always track 0)
    import re
    race = srv.log.find("phase RACE  track %d" % NTRACKS); res = srv.log.find("RESULTS  track %d" % NTRACKS)
    own = [t for t in re.findall(r"phase LOBBY  track (\d+)", srv.log[:race]) if int(t) != NTRACKS] if race >= 0 else []
    back = re.search(r"phase LOBBY  track (\d+)", srv.log[res:]) if res >= 0 else None
    check(own and back and back.group(1) == own[-1], "afterwards the server went back to its own track", (own[-1:] if own else None, back.group(1) if back else None))
    check(b["kept"] == 1 and kept == ["my-track.fcft"], "bob kept the track in his tracks", (b["kept"], kept))

    mine, none = tempfile.mkdtemp(), tempfile.mkdtemp()
    shutil.copy(os.path.join(ROOT, "tests", "tracks", "test-loop.fcft"), mine)
    try:
        with Server("--countdown", 1) as srv:
            procs = [subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", n, "--auto", "--seconds", "10", "--tracksdir", f] + x, stdout=subprocess.PIPE, text=True)
                     for n, f, x in (("alice", mine, ["--share", "--sharewhen", "2"]), ("bob", none, ["--vote", "no"]))]   # (alice waits until bob is in the lobby)
            b = [json.loads(p.communicate(timeout=60)[0].strip().splitlines()[-1]) for p in procs][1]
    finally:
        shutil.rmtree(mine); shutil.rmtree(none)
    check("1 yes, 1 no: staying" in srv.log and b["votesPassed"] == 0 and b["netTrackId"] == 0, "a tie: the lobby stays on its track", (b["votesPassed"], b["netTrackId"]))

    with Server("--no-uploads") as srv:   # a server that does not take them
        c = FakeClient(srv.port, "mallory"); c.join(); body = open(os.path.join(ROOT, "tests", "tracks", "test-loop.fcft"), "rb").read()
        import zlib
        c.send_raw(c.hdr(11) + struct.pack("<BBBBHHI", 0, 0, 1, 0, len(body), len(body), zlib.crc32(body)) + body); time.sleep(0.4)
    check("shared a track" not in srv.log, "--no-uploads: the server ignores shared tracks")

@test
def net_server_holds_up_against_misbehaving_players():
    """Hardening: a flood of packets from one address is cut off, one IP can only fill so many slots, a finish that
    comes too soon is not believed, one address cannot share track after track, uploaded names are cleaned, and when the
    shared tracks fill up the oldest one not in use makes room."""
    import zlib
    with Server("--rate", 50) as srv:
        c = FakeClient(srv.port, "flood")
        q = struct.pack(HDR, NET_MAGIC, NET_PROTO, 4, 0xFF) + struct.pack("<I", 7) + b"\0" * 36
        for _ in range(600): c.send_raw(q)
        time.sleep(0.5); got = 0
        c.sock.settimeout(0.2)
        try:
            while True: c.sock.recvfrom(4096); got += 1
        except Exception: pass
    check(0 < got <= 130, "600 queries at once: only a burst's worth answered", got)
    with Server("--per-ip", 2) as srv:
        cs = [FakeClient(srv.port, "p%d" % k) for k in range(3)]
        kinds = [c.join()[0] for c in cs]
    check(kinds == [S_WELCOME, S_WELCOME, S_REJECT], "a third player from the same IP is turned away", kinds)
    with Server("--laps", 1, "--countdown", 0.3, "--min-lap", 30) as srv:
        a = FakeClient(srv.port, "SPEEDY"); a.join(); a.state(flags=F_READY); time.sleep(0.6)
        a.state(flags=F_FINISHED, lap=2, progress=3400); time.sleep(0.3)
        sn = a.snapshot()
    check(not (sn["players"]["SPEEDY"]["flags"] & F_FINISHED) and "not believed" in srv.log, "a finish a second after the start is not believed", sn["players"])
    def upload(c, body):
        c.send_raw(c.hdr(11) + struct.pack("<BBBBHHI", 0, 0, 1, 0, len(body), len(body), zlib.crc32(body)) + body); time.sleep(0.3)
    base = open(os.path.join(ROOT, "tests", "tracks", "test-loop.fcft"), "rb").read()
    variant = lambda k, name: base.replace(b"name    MY TRACK", b"name    " + name).replace(b"seed    100", b"seed    %d" % (200 + k))
    with Server() as srv:
        c = FakeClient(srv.port, "sharer"); c.join(); upload(c, variant(1, b"ONE")); upload(c, variant(2, b"TWO"))
    check(srv.log.count("shared a track") == 1 and "shared again too soon" in srv.log, "a second share from the same address straight after is ignored")
    with Server("--share-gap", 0, "--shared-max", 2) as srv:
        c = FakeClient(srv.port, "sharer"); c.join()
        for k, n in enumerate((b"FIRST", b"SECOND", b"BAD\x01NAME")): upload(c, variant(k, n))
    check(srv.log.count("shared a track") == 3 and "dropping the oldest shared track (FIRST)" in srv.log, "with two kept, the third pushes out the oldest", srv.log[-400:])
    check("track %d, BAD?NAME" % (NTRACKS + 0) in srv.log, "names from the file are cleaned (and the new one took the old one's place)", srv.log[-300:])



@test
def net_slow_track_build_is_not_a_timeout():
    """A game that takes seconds to build the track (the 360) tells the server first, and is not dropped meanwhile."""
    with Server("--timeout", 1.0, "--track", 2) as srv:
        p = subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", "slow", "--loadstall", "3", "--seconds", "8"], stdout=subprocess.PIPE, text=True)
        d = json.loads(p.communicate(timeout=60)[0].strip().splitlines()[-1])
    check(d["loadingNotices"] >= 1 and d["net"] == 1 and d["netError"] == "", "it said it was loading, took 3 s, and is still connected", (d["loadingNotices"], d["net"], d["netError"]))
    check("timed out" not in srv.log, "the server waited for it", srv.log[-300:])


@test
def net_server_list_shows_what_each_server_is_running():
    """The online screen asks every listed server what it is running, without joining, and joins the one picked."""
    dead = free_port()
    with Server("--track", 2, "--name", "Test Box") as srv:
        # the wire format: a 48-byte question, a 42-byte answer (shorter than the question, so no amplification)
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.settimeout(1.0)
        # UDP has no delivery guarantee and the server may still be starting, so resend the question until it answers
        query = struct.pack(HDR, NET_MAGIC, NET_PROTO, 4, 0xFF) + struct.pack("<I", 0xC0FFEE) + b"\0" * 36
        for attempt in range(10):
            s.sendto(query, ("127.0.0.1", srv.port))
            try:
                data, _ = s.recvfrom(256); break
            except socket.timeout:
                if attempt == 9: raise
        s.settimeout(3.0)
        magic, proto, kind, _id = struct.unpack(HDR, data[:8])
        nonce, track, laps, phase, wx, count, maxp, name = struct.unpack("<IBBBBBB24s", data[8:42])
        check(len(data) == 42 and kind == 19 and nonce == 0xC0FFEE, "the server answers a query and echoes the nonce", (len(data), kind, hex(nonce)))
        check((track, count, maxp, phase) == (2, 0, 10, LOBBY) and name.split(b"\0")[0] == b"TEST BOX", "with its track, players and name", (track, count, maxp, name))
        other = struct.pack(HDR, NET_MAGIC, 1, 4, 0xFF) + struct.pack("<I", 7) + b"\0" * 36
        for attempt in range(10):
            s.sendto(other, ("127.0.0.1", srv.port))
            try:
                data, _ = s.recvfrom(256); break
            except socket.timeout:
                if attempt == 9: raise
        check(struct.unpack(HDR, data[:8])[1:3] == (NET_PROTO, 19), "and answers other versions of the game too, saying which protocol it speaks", struct.unpack(HDR, data[:8]))
    check("joined" not in srv.log, "asking does not join the server", srv.log[-200:])
    with Server("--track", 2, "--name", "Test Box") as srv:   # the game's own list
        here = "127.0.0.1:%d" % srv.port
        d = sim("--server", here, "--server", "127.0.0.1:%d" % dead, "--press", "0.2:O", seconds=3)
        rows = [r.split("|") for r in d["servers"].split(";")]
        check(d["state"] == 6 and rows[0][:5] == [here, "2", "0", "2", "TEST BOX"], "the game lists the running server with its details", rows[0])
        check(rows[1][1] == "3", "and marks the dead one as not answering", rows[1])
        d = sim("--server", "127.0.0.1:%d" % dead, "--server", here, "--press", "0.2:O", "--press", "1.0:DOWN", "--press", "1.4:RETURN", seconds=3)
        check(d["net"] == 1 and d["state"] == 1, "picking the second row and pressing Enter joins that server", (d["net"], d["state"], d["netError"]))
    home = tempfile.mkdtemp(prefix="fcf_srv_")
    env = dict(os.environ, HOME=home, APPDATA=home)
    run = lambda *a: json.loads(subprocess.run([BIN, "--sim", "--save", "--seconds", "1.5"] + [str(x) for x in a], capture_output=True, text=True, timeout=60, env=env).stdout.strip().splitlines()[-1])
    d = run()
    LOBBIES = ["thadav.com:%d" % p for p in range(27015, 27023)]
    check([r.split("|")[0] for r in d["servers"].split(";")] == LOBBIES + ["127.0.0.1:27015"], "a fresh install lists the eight lobbies and this computer", d["servers"])
    run("--press", "0.2:O", "--press", "0.4:DOWN", "--press", "0.6:DELETE", "--press", "0.8:ESCAPE")
    d = run()
    check([r.split("|")[0] for r in d["servers"].split(";")] == [LOBBIES[0]] + LOBBIES[2:] + ["127.0.0.1:27015"], "removing a server is remembered", d["servers"])
    # 2.9.9.1 a list saved before the eight lobbies (no "lobbies" line) gets the ones it lacks, once
    cfg = os.path.join(home, ".fogcityfury.cfg"); t = open(cfg).read()
    t = re.sub(r"servers \d+\n(server .*\n)+", "servers 2\nserver thadav.com:27015\nserver 10.0.0.5:27015\n", t); t = re.sub(r"lobbies \d+\n", "", t); open(cfg, "w").write(t)
    d = run()
    check([r.split("|")[0] for r in d["servers"].split(";")] == ["thadav.com:27015", "10.0.0.5:27015"] + LOBBIES[1:], "an older list keeps its own and gains the other lobbies", d["servers"])


@test
def browser_players_reach_a_lobby_through_the_bridge():
    """2.9.9.2 fogcityfury-wsbridge: a WebSocket to /lobby/PORT is passed to that lobby's UDP port and back, so the
    web game's status query gets the lobby's answer; a port outside the lobbies is refused."""
    import base64
    bridge = os.path.join(ROOT, "fogcityfury-wsbridge")
    if not os.path.exists(bridge): subprocess.run(["make", "fogcityfury-wsbridge"], cwd=ROOT, capture_output=True)
    with Server("--name", "BRIDGE TEST") as srv:
        bp = free_port(); b = subprocess.Popen([bridge, "--listen", "127.0.0.1:%d" % bp, "--ports", "%d-%d" % (srv.port, srv.port)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        try:
            time.sleep(0.4)
            def ws(path):
                s = socket.create_connection(("127.0.0.1", bp), timeout=3); key = base64.b64encode(os.urandom(16)).decode()
                s.sendall(("GET %s HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n" % (path, key)).encode())
                head = b""
                while b"\r\n\r\n" not in head:
                    c = s.recv(1)
                    if not c: break
                    head += c
                return s, head.decode(errors="replace")
            s, head = ws("/lobby/%d" % srv.port)
            check(head.startswith("HTTP/1.1 101"), "the bridge takes the WebSocket for the lobby's port", head[:40])
            q = struct.pack("<IHBBI", 0x59464346, 11, 4, 0xFF, 4321) + bytes(36); mk = os.urandom(4)
            s.sendall(bytes([0x82, 0x80 | len(q)]) + mk + bytes(x ^ mk[i % 4] for i, x in enumerate(q)))
            d = s.recv(1024)
            check(len(d) >= 2 + 8 and d[0] == 0x82 and d[2 + 6] == 19 and struct.unpack("<I", d[2 + 8:2 + 12])[0] == 4321, "the lobby's answer comes back as a WebSocket message", d[:16].hex())
            check(b"BRIDGE TEST" in d, "with the lobby's name in it")
            s.close()
            s2, head2 = ws("/lobby/%d" % (srv.port + 1)); s2.close()
            check(head2.startswith("HTTP/1.1 404"), "a port that is not a lobby is refused", head2[:40])
        finally:
            b.terminate(); b.wait(timeout=5)


@test
def net_client_gives_up_when_there_is_no_server():
    d = sim("--connect", "127.0.0.1:%d" % free_port(), "--name", "lonely", seconds=7.2)
    check(d["net"] == 0 and d["netError"] == "NO RESPONSE FROM SERVER", "client reports that nothing answered", d["netError"])
    check(d["state"] == 6, "client stays on the join screen", d["state"])


# ----------------------------------------------------------------------------- bridges, rockets, wreckage, reset
@test
def bridges_on_the_figure_eight_tracks():
    want = {0: 1, 1: 0, 2: 0, 3: 2, 4: 0, 5: 0, 6: 0}
    for t in range(NTRACKS):
        d = dump(t)
        check(len(d["bridges"]) == want[t], "track %d has %d bridge(s)" % (t, want[t]), len(d["bridges"]))
        for b in d["bridges"]:
            between(b["deck"] - b["under"], 6.5, 8.5, "track %d: the deck clears the road underneath (m)" % t)
    for t in (0, 3):
        d = sim("--track", t, "--state", 3, "--auto", "--nobotguns", seconds=110)
        check(d["lap"] >= 2, "track %d: the autopilot laps it, over and under the bridge" % t, (d["lap"], d["raceT"]))
        between(d["maxDeck"], 6.5, 9.5, "track %d: the car was up on the deck (m above the ground)" % t)
        check(d["wrecks"] == 0 and d["sinks"] == 0, "track %d: nothing hit under or on the bridge" % t, (d["wrecks"], d["sinks"]))


@test
def rockets_lock_on_and_wreck_the_nearest_car():
    """2.9.9.15: a rocket takes 30% of a car's health; one that has 30 or less left is wrecked."""
    none = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", "--fire", 3.0, seconds=7)
    check(none["rocketsFired"] == 0, "no rockets, no shot", none["rocketsFired"])
    hurt = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", "--rockets", 1, "--fire", 3.0, seconds=6)
    check(hurt["rocketHits"] == 1 and hurt["rocketDmg"] == 30 and hurt["rocketWrecks"] == 0 and hurt["wrecksLeft"] == 0, "a rocket into a whole car takes 30%: hurt, not wrecked", (hurt["rocketHits"], hurt["rocketDmg"], hurt["rocketWrecks"], hurt["wrecksLeft"]))
    d = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", "--bothp", 25, "--cardmg", 0, "--rockets", 2, "--fire", 3.0, "--fire", 4.5, seconds=7.5)
    check(d["rocketsFired"] == 2 and d["rockets"] == 0, "two rockets, both fired", (d["rocketsFired"], d["rockets"]))
    check(d["rocketHits"] == 2, "both found a car", d["rocketHits"])
    check(d["rocketWrecks"] == 2 and d["wrecksLeft"] == 2 and d["debris"] >= 14, "on cars down to 25%, each hit wrecks one and leaves a shell and parts on the road", (d["wrecksLeft"], d["debris"]))
    check(d["wrecks"] == 0, "our own car is unharmed", d["wrecks"])
    check(d["place"] < none["place"], "wrecked opponents lose places", (d["place"], none["place"]))
    roam = sim("--track", 1, "--state", 3, "--mode", 1, "--rockets", 1, "--fire", 1.0, seconds=8)
    check(roam["rocketsFired"] == 1 and roam["rocketHits"] == 0 and roam["wrecksLeft"] == 0, "with nobody to lock on to, the rocket just flies off", (roam["rocketsFired"], roam["rocketHits"]))


@test
def rockets_come_from_pickups_two_at_a_time():
    crates = dump(1)["crates"]
    check(len(crates) == 12, "six pairs of crates round the lap", len(crates))
    here = ("--track", 1, "--state", 3, "--nobotguns", "--pos", crates[0]["x"], crates[0]["z"], 0)   # (bots fire a rocket every lap now: none at us here)
    d = sim(*here, seconds=2)
    check(d["pickups"] == 1 and d["rockets"] == 2, "driving into a crate gives two rockets", (d["pickups"], d["rockets"]))
    d = sim(*here, seconds=2.5)
    check(d["pickups"] == 1 and d["rockets"] == 2, "sitting on the crate gives nothing more for now: it is gone", (d["pickups"], d["rockets"]))
    d = sim(*here, seconds=4.5)
    check(d["pickups"] == 2 and d["rockets"] == 4, "2.9.9.15 three seconds later it is back: two more", (d["pickups"], d["rockets"]))
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--pos", crates[0]["x"], crates[0]["z"], 0, seconds=2)
    check(d["pickups"] == 1 and d["rockets"] == 2, "3.6.10.53 roaming too (2.9.8.3 had them for races only, and nothing in roam could bring the Sand Elemental down from the car)", (d["pickups"], d["rockets"]))
    for xp, cap in ((0, 5), (10, 6), (35, 8), (99, 10)):
        d = sim(*here, "--rockets", 12, "--xp", xp, seconds=1)
        check(d["rocketCap"] == cap and d["rockets"] == cap and d["pickups"] == 0, "2.9.8.3 level %d holds %d rockets; a full rack leaves the crate" % (xp // 10, cap), (d["rocketCap"], d["rockets"], d["pickups"]))
    d = sim(*here, "--rockets", 4, seconds=2)
    check(d["rockets"] == 5 and d["pickups"] == 1, "a crate tops you up to what you can hold", (d["rockets"], d["pickups"]))
    d = sim(*here, "--fire", 0.5, seconds=2)
    check(d["rocketsFired"] == 1 and d["rockets"] == 1, "one fired, one left", (d["rocketsFired"], d["rockets"]))
    race = sim("--track", 1, "--state", 3, "--auto", seconds=330)
    check(race["finished"] == 1 and 1 <= race["pickups"], "over a whole race the autopilot picks up crates", race["pickups"])


@test
def wreck_leaves_shell_and_parts_behind():
    t, k = find_key("courtyard")
    d = keyrun(t, k, "--gas", seconds=10)
    check(d["wrecks"] == 1 and d["wrecksLeft"] == 1, "one crash, one burnt-out shell", (d["wrecks"], d["wrecksLeft"]))
    between(d["debris"], 7, 11, "panels and wheels scattered")
    key = dump(t)["keys"][k]
    check(math.hypot(d["wreckX"] - key["x"], d["wreckZ"] - key["z"]) < 40, "the shell is where the car died, not where it respawned", (d["wreckX"], d["wreckZ"]))
    check(d["dead"] == 0, "the car itself is back", d["dead"])
    soon = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", "--bothp", 25, "--cardmg", 0, "--rockets", 1, "--fire", 3.0, seconds=6.5)
    later = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", "--bothp", 25, "--cardmg", 0, "--rockets", 1, "--fire", 3.0, seconds=16)
    check(soon["rocketHits"] == 1 and soon["wrecksLeft"] == 1, "a wreck is still there (a ghost) a few seconds after the hit", (soon["rocketHits"], soon["wrecksLeft"]))
    check(later["rocketHits"] == 1 and later["wrecksLeft"] == 0 and later["debris"] == 0, "within ten seconds the shell and its parts have faded away (2.9.9.3: five)", (later["wrecksLeft"], later["debris"]))


@test
def mp3_music_for_each_track():
    """2.9.9.5: music/<track>.mp3 plays over the built-in song (resampled, looped); a "music" line in the event file picks another."""
    import tempfile, shutil, wave, struct, math
    mp3 = os.path.join(ROOT, "tests", "data", "sine440.mp3")
    with tempfile.TemporaryDirectory() as d:
        w = os.path.join(d, "o.wav")
        subprocess.run([BIN, "--wav", w, "6"], check=True, timeout=60, env=dict(os.environ, FCF_MP3=mp3))
        f = wave.open(w); n = f.getnframes(); x = struct.unpack("<%dh" % (n * 2), f.readframes(n))
        def mag(at, hz):   # how much of hz in the left channel, 0.1 s from at
            seg = [x[i * 2] / 32768.0 for i in range(int(at * 44100), int(at * 44100) + 4410)]
            return math.hypot(sum(v * math.cos(2 * math.pi * hz * i / 44100) for i, v in enumerate(seg)), sum(v * math.sin(2 * math.pi * hz * i / 44100) for i, v in enumerate(seg))) / len(seg)
        check(mag(1.5, 440) > 5 * mag(1.5, 523), "the mp3's 440 Hz plays (48 kHz file, mixed at 44.1)", (mag(1.5, 440), mag(1.5, 523)))
        check(mag(4.5, 440) > 5 * mag(4.5, 523), "and loops past its 2 s end", (mag(4.5, 440), mag(4.5, 523)))
        os.mkdir(os.path.join(d, "music")); shutil.copy(mp3, os.path.join(d, "music", "track1.mp3")); shutil.copy(mp3, os.path.join(d, "music", "funky.mp3"))
        def run(*a):
            p = subprocess.run([BIN, "--sim", "--seconds", "3", "--track", "1", "--state", "3", "--auto"] + list(a), capture_output=True, text=True, timeout=120, cwd=d, env=dict(os.environ, FCF_MP3="1"))
            return json.loads(p.stdout.strip().splitlines()[-1])
        r = run(); check(r["mp3"] == "track1", "track 1 plays music/track1.mp3", (r["mp3"], r["mp3Want"]))
        r = run("--song", "funky"); check(r["mp3"] == "funky", "2.9.9.9 the AUDIO page's race song: music/funky.mp3 in every race", (r["mp3"], r["mp3Want"]))
        open(os.path.join(d, "ev.fcfe"), "w").write("music funky\n")
        r = run("--events", os.path.join(d, "ev.fcfe")); check(r["mp3"] == "funky", "a music line picks music/funky.mp3", (r["mp3"], r["mp3Want"]))
        r = subprocess.run([BIN, "--sim", "--seconds", "3", "--track", "2", "--state", "3", "--auto"], capture_output=True, text=True, timeout=120, cwd=d, env=dict(os.environ, FCF_MP3="1"))
        r = json.loads(r.stdout.strip().splitlines()[-1]); check(r["mp3"] == "" and r["mp3Want"] == "track2", "no track2.mp3: the built-in song", (r["mp3"], r["mp3Want"]))


@test
def radio_streams_in_the_races():
    """2.9.9.6: an internet radio station (ICY MP3 stream, a .pls, a redirect) plays in the races; the menus keep main.mp3."""
    mp3 = os.path.join(ROOT, "tests", "data", "sine440.mp3"); port = 27990
    srv = subprocess.Popen([sys.executable, os.path.join(ROOT, "tests", "fake_radio.py"), str(port), mp3], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        time.sleep(0.8)
        with tempfile.TemporaryDirectory() as d:
            for path in ("stream", "list.pls", "moved"):
                w = os.path.join(d, "r.wav")
                subprocess.run([BIN, "--radio", "http://127.0.0.1:%d/%s" % (port, path), "--wav", w, "5"], check=True, timeout=60)
                f = wave.open(w); n = f.getnframes(); x = struct.unpack("<%dh" % (n * 2), f.readframes(n))
                seg = [x[i * 2] / 32768.0 for i in range(int(3.5 * 44100), int(3.5 * 44100) + 4410)]
                mag = lambda hz: math.hypot(sum(v * math.cos(2 * math.pi * hz * i / 44100) for i, v in enumerate(seg)), sum(v * math.sin(2 * math.pi * hz * i / 44100) for i, v in enumerate(seg))) / len(seg)
                check(mag(440) > 5 * mag(523), "/%s: the station's 440 Hz plays over the song" % path, (mag(440), mag(523)))
            for path in ("hstream", "hlist.pls"):   # 2.9.9.7 through curl, as an https station is read
                w = os.path.join(d, "c.wav")
                subprocess.run([BIN, "--radio", "http://127.0.0.1:%d/%s" % (port, path), "--wav", w, "5"], check=True, timeout=60, env=dict(os.environ, FCF_CURL="1"))
                f = wave.open(w); n = f.getnframes(); x = struct.unpack("<%dh" % (n * 2), f.readframes(n))
                seg = [x[i * 2] / 32768.0 for i in range(int(3.5 * 44100), int(3.5 * 44100) + 4410)]
                mag = lambda hz: math.hypot(sum(v * math.cos(2 * math.pi * hz * i / 44100) for i, v in enumerate(seg)), sum(v * math.sin(2 * math.pi * hz * i / 44100) for i, v in enumerate(seg))) / len(seg)
                check(mag(440) > 5 * mag(523), "curl /%s: the station plays" % path, (mag(440), mag(523)))
            shutil.copytree(os.path.join(ROOT, "events"), os.path.join(d, "events"))
            os.mkdir(os.path.join(d, "music"))   # 2.9.9.7 the station's own playlist file in music/: a dead entry first, then the station
            open(os.path.join(d, "music", "radio.pls"), "w").write("[playlist]\nNumberOfEntries=2\nFile1=http://127.0.0.1:1/dead\nFile2=http://127.0.0.1:%d/stream\n" % port)
            p = subprocess.run([BIN, "--sim", "--seconds", "8", "--track", "1", "--state", "3", "--auto"], capture_output=True, text=True, timeout=120, cwd=d, env=dict(os.environ, FCF_MP3="1"))
            r = json.loads(p.stdout.strip().splitlines()[-1]); check(r["radio"] == "PLAYING", "music/radio.pls: its second entry plays when the first is dead", r["radio"])
            open(os.path.join(d, "music", "radio.pls"), "w").write("[playlist]\nFile1=http://127.0.0.1:%d/stream\nTitle1=Low (64kbps)\nFile2=http://127.0.0.1:%d/hstream\nTitle2=High 256kbps\nFile3=http://127.0.0.1:%d/stream\nTitle3=x 320kbps AAC\n" % (port, port, port))
            p = subprocess.run([BIN, "--sim", "--seconds", "5", "--track", "1", "--state", "3", "--auto"], capture_output=True, text=True, timeout=120, cwd=d, env=dict(os.environ, FCF_MP3="1"))
            r = json.loads(p.stdout.strip().splitlines()[-1]); check(r["radioUrl"].endswith("/hstream"), "2.9.9.9 a playlist: the highest bitrate first (not the AAC one)", r["radioUrl"])
            # 5.1.9 (the user: "doesnt play in BR"): a battle royale runs as a showdown, which kept its own song; and a
            # radio.txt saved by Notepad (a byte-order mark) after a blank line is still the station
            open(os.path.join(d, "music", "radio.txt"), "w", encoding="utf-8-sig").write("\n  http://127.0.0.1:%d/stream;\n" % port); os.remove(os.path.join(d, "music", "radio.pls"))
            p = subprocess.run([BIN, "--sim", "--seconds", "8", "--br", "--brtrack", "0"], capture_output=True, text=True, timeout=120, cwd=d, env=dict(os.environ, FCF_MP3="1"))
            r = json.loads(p.stdout.strip().splitlines()[-1]); check(r["radio"] == "PLAYING", "the radio plays in a battle royale, from a Notepad radio.txt", r["radio"])
            os.remove(os.path.join(d, "music", "radio.txt"))
            def run(*a):
                p = subprocess.run([BIN, "--radio", "http://127.0.0.1:%d/stream" % port, "--sim"] + [str(v) for v in a], capture_output=True, text=True, timeout=120, cwd=d, env=dict(os.environ, FCF_MP3="1"))
                return json.loads(p.stdout.strip().splitlines()[-1])
            r = run("--seconds", 4, "--track", 1, "--state", 3, "--auto"); check(r["radio"] == "PLAYING", "in a race the radio plays", r["radio"])
            r = run("--seconds", 2, "--state", 0); check(r["radio"] == "" and r["mp3Want"] == "main", "the title keeps its own music (main.mp3)", (r["radio"], r["mp3Want"]))
            p = subprocess.run([BIN, "--radio", "http://127.0.0.1:1/x", "--sim", "--seconds", "2", "--track", "1", "--state", "3", "--auto"], capture_output=True, text=True, timeout=120, cwd=d, env=dict(os.environ, FCF_MP3="1"))
            r = json.loads(p.stdout.strip().splitlines()[-1]); check(r["radio"].startswith("LOST"), "a dead station: said so (the https notice is web game only)", r["radio"])
    finally:
        srv.kill()


@test
def touch_nitro_accelerates_too():
    """2.9.9.10 Android: the NITRO button drives the car on its own (it holds the throttle too)."""
    d = sim("--touch", "--state", 3, "--track", 1, "--touchhold", "NITRO", seconds=6)
    check(d["dist"] > 60 and d["boosts"] >= 1, "holding only NITRO: the car goes, boosting", (d["dist"], d["boosts"]))


@test
def engines_sound_like_engines():
    """2.9.9.14 the synthesised engines: each car revs up (its note climbs), is quieter off the throttle, and in a race the
    nearest three other cars are heard as well as yours."""
    import tempfile, wave, struct
    import numpy as np
    with tempfile.TemporaryDirectory() as d:
        notes = []
        for car in range(5):
            w = os.path.join(d, "e.wav"); subprocess.run([BIN, "--wav", w, "8"], check=True, timeout=60, env=dict(os.environ, FCF_ENG=str(car)))
            f = wave.open(w); x = np.frombuffer(f.readframes(f.getnframes()), dtype=np.int16).reshape(-1, 2)[:, 0] / 32768.0
            def note(t):   # where the sound sits: the spectral centroid of 30-2000 Hz over 0.2 s (it climbs with the revs)
                seg = x[int(t * 44100):int(t * 44100) + 8820] * np.hanning(8820); sp = np.abs(np.fft.rfft(seg)); fr = np.fft.rfftfreq(8820, 1 / 44100)
                m = (fr > 30) & (fr < 2000); return float(np.sum(fr[m] * sp[m]) / np.sum(sp[m]))
            rms = lambda a, b: float(np.sqrt(np.mean(x[int(a * 44100):int(b * 44100)] ** 2)))
            lo, hi = note(0.6), note(5.4); notes.append((lo, hi))
            check(hi > lo * 1.15, "car %d: its note climbs as it revs" % car, (lo, hi))
            check(rms(5, 5.8) > 0.05 and rms(7.0, 7.8) < rms(5, 5.8), "car %d: loud on the throttle, quieter off it" % car, (rms(5, 5.8), rms(7.0, 7.8)))
            check(np.max(np.abs(x)) < 0.99, "car %d: never clips" % car, float(np.max(np.abs(x))))
        check(len(set(round(n[0], -1) for n in notes)) >= 3, "the cars don't all sound alike (their idle notes differ)", notes)
    r = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", seconds=4)
    check(r["engVoices"] == 4 and r["engRpm"] > 0.5, "on the grid: your engine and the three nearest others", (r["engVoices"], r["engRpm"]))


@test
def rockets_lock_ahead_and_prefer_minis():
    """2.9.9.12: a rocket locks on only to what is in front (the half ahead), and to a mini Warden there before any car."""
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--nobotguns", "--rockets", 2, seconds=6)
    check(d["rocketLock"] == 99, "a mini Warden in front: locked on to it", d["rocketLock"])
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--nobotguns", "--rockets", 2, "--fire", 6, seconds=12)
    check(d["miniKilled"] == 1, "and the rocket takes it down", d["miniKilled"])
    d = sim("--track", 1, "--state", 3, "--rockets", 2, "--pos", -449.8, -410.8, 2.056, seconds=1)
    check(d["rocketLock"] == -1, "ahead of every car, facing on: nothing to lock on to (they are all behind)", d["rocketLock"])
    d = sim("--track", 1, "--state", 3, "--rockets", 2, "--pos", -449.8, -410.8, -1.085, seconds=1)
    check(d["rocketLock"] >= 0, "turned round to face them: a car", d["rocketLock"])


@test
def the_game_has_no_editor():
    """2.9.9.12: the editors are fcfedit's alone; the game ignores the editor's flags and keys."""
    d = sim("--state", 2, "--track", 1, "--press", "0.3:F4", "--press", "0.5:F7", seconds=1)
    check(d["state"] == 2, "the game: F4 and F7 on the track screen open nothing", d["state"])
    p = subprocess.run([BIN, "--sim", "--seconds", "1", "--track", "1", "--evedit"], capture_output=True, text=True, timeout=60)
    r = json.loads(p.stdout.strip().splitlines()[-1]); check(r["state"] not in (9, 10), "the game: --evedit opens nothing", r["state"])


@test
def fcfedit_is_the_whole_editor():
    """2.9.9.9: fcfedit opens on the track screen (F4 track editor, F6 new, F7 events); F7 goes from either editor to the
    other; ESC leaves the event editor for the track screen; M in the track editor picks the track's mp3 from music/."""
    import tempfile, shutil
    with tempfile.TemporaryDirectory() as d:
        shutil.copytree(os.path.join(ROOT, "events"), os.path.join(d, "events")); os.mkdir(os.path.join(d, "music"))
        for n in ("aaa", "bbb"): shutil.copy(os.path.join(ROOT, "tests", "data", "sine440.mp3"), os.path.join(d, "music", n + ".mp3"))
        def run(binary, *a):
            p = subprocess.run([binary, "--sim", "--seconds", "1"] + [str(v) for v in a], capture_output=True, text=True, timeout=120, cwd=d)
            return json.loads(p.stdout.strip().splitlines()[-1])
        r = run(os.path.join(ROOT, "fcfedit")); check(r["state"] == 2, "fcfedit opens on the track screen, its hub", r["state"])
        r = run(EDIT, "--track", 1, "--edit", "--edscript", "key m; key f7"); check(r["state"] == 10, "track editor: F7 opens this track's events", r["state"])
        t = open(os.path.join(d, "events", "track1.fcfe")).read(); check("music aaa" in t, "track editor: M sets the track's music to the first mp3 in music/", t[-200:])
        r = run(EDIT, "--track", 1, "--evedit", "--evscript", "trackeditor"); check(r["state"] == 9, "event editor: F7 opens the track editor", r["state"])
        r = run(EDIT, "--track", 1, "--evedit", "--evscript", "back"); check(r["state"] == 2, "event editor: ESC goes back to the track screen", r["state"])


@test
def race_starts_in_the_files_weather():
    """2.9.9.4: a lap-1 weather event is the sky from the grid on (no snap at the green light); the lobby waits in it."""
    import tempfile, os
    with tempfile.TemporaryDirectory() as d:
        f = os.path.join(d, "track3.fcfe")
        open(f, "w").write("event sky weather  wx storm  over 0.5  laps 1  delay 0  times once  chance 100  by player  on lap\n"
                           "event later weather  wx clear  over 20  laps 2  delay 0  times once  chance 100  by player  on lap\n")
        for secs in (0.2, 6):
            r = sim("--track", 3, "--weather", 0, "--state", 3, "--auto", "--wxscript", "--events", f, seconds=secs)
            check(r["weather"] == 3 and r["wxMix"] >= 1, "%.1f s in: in the storm the file starts in, not turning to it" % secs, (r["weather"], r["wxMix"]))
        out = subprocess.run(["timeout", "3", SERVER, "--port", "27993", "--track", "3", "--weather", "0", "--events", d], capture_output=True, text=True).stdout
        check("phase LOBBY  track 3 (MIDNIGHT MILE)  weather 3" in out, "the lobby waits in the file's starting sky", out[-300:])


@test
def ai_speed_easy_medium_hard():
    """2.9.9.3: easy / medium / hard AI (hard: as they always drove)."""
    runs = {a: sim("--seed", 5, "--track", 0, "--state", 3, "--auto", "--ai", a, seconds=60) for a in (0, 1, 2)}
    old = sim("--seed", 5, "--track", 0, "--state", 3, "--auto", seconds=60)
    check(runs[2]["place"] == old["place"] and abs(runs[2]["dist"] - old["dist"]) < 1, "hard is the AI as before (and what the tests drive)", (runs[2]["place"], old["place"]))
    check(runs[0]["place"] <= runs[1]["place"] <= runs[2]["place"], "easier AI: we place as well or better", [runs[a]["place"] for a in (0, 1, 2)])
    check(runs[0]["place"] < runs[2]["place"], "easy is really easier than hard", (runs[0]["place"], runs[2]["place"]))


@test
def offroad_car_sits_on_the_ground_as_drawn():
    """Off the road the car must stand on the terrain mesh itself, not on a smoothed version of it."""
    t, k = find_key("summit")
    for car in (0, 2):
        d = keyrun(t, k, "--car", car)
        check(d["offroadT"] > 3, "%s spent the run off-road" % CARS[car], d["offroadT"])
        check(d["maxGap"] < 0.03, "%s: the ground it drives on is the ground that is drawn, to 3 cm" % CARS[car], d["maxGap"])


@test
def reset_puts_the_car_back_on_the_road():
    t, k = find_key("yard")
    key = dump(t)["keys"][k]
    pos = ("--pos", key["x"], key["z"], 0)
    lost = sim("--track", t, "--state", 3, "--mode", 1, *pos, seconds=3)
    check(lost["roadDist"] > 30 and lost["resets"] == 0, "the test starts well off the road", lost["roadDist"])
    d = sim("--track", t, "--state", 3, "--mode", 1, *pos, "--reset", 1.0, seconds=3)
    check(d["resets"] == 1, "reset happened", d["resets"])
    check(d["roadDist"] < 2 and d["dead"] == 0, "the car is back on the centre line", d["roadDist"])
    check(abs(d["vf"]) < 1, "and standing still", d["vf"])


@test
def net_rocket_hits_are_relayed():
    with Server("--countdown", 1) as srv:
        a, b = FakeClient(srv.port, "A"), FakeClient(srv.port, "B")
        a.join(); b.join()
        for _ in range(8):
            a.state(hit=(b.id, 7)); b.state(); time.sleep(0.05)
        sn = b.snapshot()
        check(sn is not None and sn["players"]["A"]["hitId"] == b.id and sn["players"]["A"]["hitSeq"] == 7, "B is told that A's rocket hit it", sn and sn["players"]["A"])
        check(sn["players"]["B"]["hitSeq"] == 0, "B itself has hit nobody", sn["players"]["B"]["hitSeq"])


def _race_to_the_line(clients):
    """Ready up, wait for the race, and return once it is on."""
    for _ in range(100):
        for c in clients:
            c.state(flags=F_READY)
        sn = clients[0].snapshot()
        if sn and sn["phase"] == RACE:
            return
    raise RuntimeError("the race never started")


@test
def net_showdown_server_runs_the_podium_fight():
    """Three protocol-level clients: the server picks the podium, takes the pick-ups from the winner, gives each to one claimer, and places the fallen."""
    with Server("--laps", 1, "--countdown", 0.3, "--results", 0.6) as srv:
        a, b, c = cl = [FakeClient(srv.port, n) for n in ("ALICE", "BOB", "CAROL")]
        for x in cl:
            x.join()
        _race_to_the_line(cl)
        for x in cl:   # they cross the line in this order
            x.state(flags=F_FINISHED, lap=2, progress=3400)
            time.sleep(0.12)
        dealt = [0, 0, 0, 0, 0]

        def tick(alive=(True, True, True), killed_by=NOBODY, claims=(0, 0, 0), arrived=(True, True, True)):
            for k, x in enumerate(cl):
                x.state(flags=F_FINISHED, lap=2, progress=3400)
                x.foot(pos=(10.0 * k, 1.0, 5.0), hp=100 if alive[k] else 0, alive=alive[k], killed_by=killed_by, dealt=dealt if k == 0 else (0, 0, 0, 0, 0), claim=claims[k], arrived=arrived[k])
            time.sleep(0.05)
            return a.showdown()

        def until(pred, limit, **kw):
            t0, m = time.time(), None
            while time.time() - t0 < limit:
                m = tick(**kw) or m
                if m and pred(m):
                    return m
            raise RuntimeError("timed out waiting on the showdown: %s" % (m and {k: m[k] for k in ("stage", "stageT", "place", "winner")}))

        m = until(lambda m: True, 2, arrived=(True, True, False))
        check(a.phase_seen == SHOWDOWN and m["fighter"] == [a.id, b.id, c.id, NOBODY, NOBODY] and m["stage"] == SD_DRIVE, "three finishers: the showdown, in finishing order (there is room for five)", (a.phase_seen, m["fighter"], m["stage"]))
        check(m["size"] == 439 and m["siteKind"] == 0, "the showdown message is 439 bytes; the place is not chosen yet", (m["size"], m["siteKind"]))
        b.setup([(9.0, 9.0, 9.0, 0)], site=(1.0, 1.0, 1.0))
        a.setup([(1.0, 2.0, 3.0, 1), (4.0, 5.0, 6.0, 4)], site=(70.0, 8.0, -90.0))
        m = until(lambda m: len(m["drops"]) > 0, 2, arrived=(True, True, False))
        check(len(m["drops"]) == 2 and abs(m["drops"][1]["x"] - 4.0) < 1e-4 and m["drops"][1]["kind"] == 4, "only the race winner lays out the pick-ups", m["drops"])
        check(m["siteKind"] == 2 and m["site"] == (70.0, 8.0, -90.0), "and chooses where the ring goes, anywhere on the map", (m["siteKind"], m["site"]))
        m = until(lambda m: m["drops"][0]["owner"] != NOBODY, 3, claims=(0, 1, 1), arrived=(True, True, False))
        check(m["drops"][0]["owner"] in (1, 2) and m["drops"][1]["owner"] == NOBODY, "two claim the same pick-up: one of them gets it", m["drops"])
        check(m["stage"] == SD_DRIVE, "the countdown waits while one car is still on its way", m["stage"])
        m = until(lambda m: m["stage"] == SD_PREP, 2)
        m = until(lambda m: m["drops"][0]["owner"] == NOBODY, 17)
        check(m["stage"] == SD_PREP, "all in: the countdown runs, and the pick-up that was taken is back before it ends", (m["stage"], m["stageT"]))
        m = until(lambda m: m["stage"] == SD_LIVE, 22)
        check(all(f["flags"] & FF_ALIVE for f in m["feet"][:3]) and abs(m["feet"][2]["x"] - 20.0) < 1e-3 and m["ring"] > 45, "the fight starts with everyone standing, their reports relayed", (m["feet"][2]["x"], m["ring"]))
        dealt[2] = 1000
        m = until(lambda m: m["place"][2] != 0, 3, alive=(True, True, False), killed_by=0)
        check(m["place"][:3] == [0, 0, 3] and m["kills"][0] == 1 and m["feet"][0]["d2"] == 1000 and m["stage"] == SD_LIVE, "first down is third, the kill is credited, and the damage report is relayed", (m["place"], m["kills"], m["feet"][0]["d2"]))
        m = until(lambda m: m["stage"] == SD_OVER, 3, alive=(True, False, False), killed_by=0)
        check(m["place"][:3] == [1, 2, 3] and m["winner"] == 0 and m["kills"][0] == 2, "last one standing wins", (m["place"], m["winner"], m["kills"]))
        until(lambda m: a.phase_seen == RESULTS, 9, alive=(True, False, False))
    check("showdown:" in srv.log and "1. ALICE" in srv.log and "2 down" in srv.log, "the server log has the showdown table", srv.log[-300:])


@test
def ring_goes_somewhere_new_each_race():
    spots = []
    for seed in (1, 2, 3):
        d = sim("--seed", seed, "--state", 3, "--mode", 2, "--sdnow", seconds=3)
        spots.append((d["shdSiteX"], d["shdSiteZ"]))
    gaps = [((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** 0.5 for i, a in enumerate(spots) for b in spots[i + 1:]]
    check(min(gaps) > 100, "three games, three different places for the ring", spots)


@test
def bots_drive_the_backstreets_to_an_off_road_ring():
    d = sim("--seed", 5, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--footai", "--keys", 5, seconds=120)
    feet = d["fighters"].split(";")
    check(d["shdOffRoad"] == 1, "the ring is off the road (the bots find a way in: straight, or along the backstreets)", (d["shdOffRoad"], d["shdPath"]))
    check(all(f.split("|")[0] == "1" for f in feet) and d["prepAt"] > 0, "all five get out of their cars at the ring", (feet, d["prepAt"]))


@test
def net_bots_fill_the_grid_and_the_host_reports_them():
    """Protocol level: the server adds four bots, names one player their host, and takes their cars only from that player."""
    with Server("--laps", 1, "--countdown", 0.5, "--bots", 4) as srv:
        a, b = FakeClient(srv.port, "ANNA"), FakeClient(srv.port, "BEN")
        a.join()
        b.join()
        sn = None
        for _ in range(60):
            a.state(flags=F_READY)
            b.state(flags=F_READY)
            sn = a.snapshot()
            if sn and sn["phase"] == RACE:
                break
        check(sn and sn["phase"] == RACE and sn["count"] == 6, "two people and four bots on the grid", sn and (sn["phase"], sn["count"]))
        bots = {n: p for n, p in sn["players"].items() if p["flags"] & F_BOT}
        check(sorted(bots) == ["KATO", "MOSS", "REYES", "VEGA"], "the four bots are flagged as such", sorted(bots))
        check(sn["players"]["ANNA"]["flags"] & F_HOST and not sn["players"]["BEN"]["flags"] & F_HOST, "the first player in is their host")
        bid = bots["VEGA"]["id"]

        def report(c, seq, x):
            cs = struct.pack(CARSTATE, x, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 123.0, 0, NOBODY, 0)
            c.sock.sendto(c.hdr(C_BOTS) + struct.pack("<IB", seq, 1) + bytes([bid]) + cs + bytes(3 * (1 + len(cs))), c.addr)

        report(b, 1, 666.0)
        report(a, 2, 42.0)
        for _ in range(10):
            a.state()
            b.state()
            sn = b.snapshot() or sn
        check(abs(sn["players"]["VEGA"]["x"] - 42.0) < 0.01 and abs(sn["players"]["VEGA"]["progress"] - 123.0) < 0.01, "the host's word on a bot is relayed; anybody else's is ignored", sn["players"]["VEGA"])


@test
def net_bots_race_and_fight_under_a_real_host():
    """A real (headless) game hosts the four bots: they finish behind it, drive to the ring, and one fighter is left standing."""
    with Server("--laps", 1, "--countdown", 0.5, "--results", 60, "--bots", 4, "--showdown-site", 0.3) as srv:
        p = subprocess.run([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", "hero", "--ready", "--sdnow", "--auto", "--footai", "--keys", "5", "--seconds", "170"], capture_output=True, text=True, timeout=260)
        d = json.loads(p.stdout.strip().splitlines()[-1])
    check(d["netBots"] == 4 and d["netShdCount"] == 1 and d["netSlot"] == 0, "the game hosted four bots and went into the showdown with them", (d["netBots"], d["netShdCount"], d["netSlot"]))
    for name in ("VEGA", "MOSS", "KATO", "REYES"):
        check("(%s) finished" % name in srv.log and name in srv.log.split("phase SHOWDOWN")[1], "%s finished the race and is in the showdown" % name)
    check("showdown: all in the ring" in srv.log and " takes it" in srv.log and "phase RESULTS" in srv.log, "five fighters reached the ring and the server saw it through to a winner", srv.log[-600:])
    downs = [x for x in srv.log.splitlines() if x.startswith("showdown:") and " is down" in x]
    check(len(downs) == 4, "four of the five went down", downs)


@test
def net_showdown_game_client_fights_a_remote_fighter():
    """A real (headless) game client, driven by the bot brain, against a protocol-level fighter that just stands there."""
    with Server("--laps", 1, "--countdown", 0.5, "--results", 60, "--showdown-site", 0.3) as srv:
        game = subprocess.Popen([BIN, "--sim", "--nosave", "--connect", "127.0.0.1:%d" % srv.port, "--name", "hero", "--ready", "--sdnow", "--auto", "--footai", "--keys", "5", "--seconds", "95"], stdout=subprocess.PIPE, text=True)
        f = FakeClient(srv.port, "DUMMY")
        f.join()
        t_in = time.time()   # (4.1 on the game loads for longer than it once did: not ready, so the race can't start, till it is in the lobby)
        while time.time() - t_in < 60:
            sn = f.snapshot()
            if sn and "HERO" in sn["players"]:
                break
            f.state(flags=0)
        hero_done = False
        t_race = time.time()
        while time.time() - t_race < 70:   # let the game cross the line first, then follow it over (4.4: by the clock, not a count of polls)
            f.state(flags=F_READY)
            sn = f.snapshot()
            if sn and sn["phase"] == RACE and "HERO" in sn["players"] and sn["players"]["HERO"]["flags"] & F_FINISHED:
                hero_done = True
                break
        check(hero_done, "the game finished its race")
        pos, hp, seen, m, took, max_hp_lost_in_prep = None, 100.0, 0, None, False, 0
        t0 = time.time()
        while time.time() - t0 < 88 and getattr(f, "phase_seen", RACE) != RESULTS:
            f.state(flags=F_FINISHED, lap=2, progress=3400)
            m = f.showdown() or m
            if not m:
                continue
            hero = m["feet"][0]
            if pos is None and hero["flags"] & FF_ON:   # the game is out of its car, in the ring: stand a few metres off
                pos = (hero["x"] + 7.0, hero["y"], hero["z"])
            if m["stage"] == SD_LIVE:
                hp -= ((hero["d1"] - seen) & 0xFFFF) / 10.0
            seen = hero["d1"]
            took = took or any(d["owner"] == 0 for d in m["drops"])
            if pos:
                f.foot(pos=pos, hp=hp, alive=hp > 0, killed_by=0 if hp <= 0 else NOBODY)
            else:   # still "driving": reported as in the ring, but not out of the car yet
                f.sock.sendto(f.hdr(C_FOOT) + struct.pack("<I", 1) + struct.pack(FOOTSTATE, 0, 0, 0, 0, 0, 0, 100, 0, 0, FF_ALIVE | FF_ARRIVED, 0, NOBODY, NOBODY, 0, 0, 0, 0, 0, 0, 0), f.addr)
        check(m is not None and m["fighter"][0] != f.id and m["fighter"][1] == f.id and m["fighter"][2] == NOBODY, "two finishers: a two-way showdown, the game in slot 0", m and m["fighter"])
        check(len(m["drops"]) == 12 and took, "the game laid out twelve pick-ups (2.9.9.29 with the sniper) and took at least one through the server", (len(m["drops"]), took))
        check(hp <= 0 and m["winner"] == 0 and m["place"][:2] == [1, 2] and m["kills"][0] == 1, "its shots brought the other fighter down and the server gave it the win", (hp, m["winner"], m["place"], m["kills"]))
        d = json.loads(game.communicate(timeout=60)[0].strip().splitlines()[-1])
    fs = fighters(d)
    check(d["netShdCount"] == 1 and d["netSlot"] == 0 and d["netError"] == "", "the game went through one showdown, connected throughout", (d["netShdCount"], d["netSlot"], d["netError"]))
    check(fs[0]["alive"] == 1 and fs[1]["on"] == 1 and fs[1]["alive"] == 0 and fs[0]["kills"] == 1 and d["footHits"] > 0, "on its side: the other fighter is down, and the kill is its own", (d["fighters"], d["footHits"]))
    check(d["state"] == 5 and d["netPhase"] == RESULTS, "and it ends on the online results", (d["state"], d["netPhase"]))


# ----------------------------------------------------------------------------- options: controls and video
def _home():
    home = tempfile.mkdtemp(prefix="fcf_cfg_")
    env = dict(os.environ, HOME=home, APPDATA=home)

    def run(*args, seconds=3):
        p = subprocess.run([binFor(args), "--sim", "--save", "--seconds", str(seconds)] + [str(a) for a in args], capture_output=True, text=True, timeout=60, env=env)
        return json.loads(p.stdout.strip().splitlines()[-1])
    return run


def _presses(*keys, start=0.2, step=0.1):
    out = []
    for i, k in enumerate(keys):
        out += ["--press", "%.2f:%s" % (start + i * step, k)]
    return out


@test
def options_video_settings_change_and_are_remembered():
    run = _home()
    d = run()
    check((d["aa"], d["af"], d["full"], d["resW"], d["resH"], d["vsync"]) == (4, 8, 0, 1280, 720, 1), "defaults: window 1280x720, 4x MSAA, 8x AF, vsync", (d["aa"], d["af"], d["full"], d["resW"], d["resH"], d["vsync"]))
    d = run(*_presses("F1"))
    check(d["state"] == 8 and d["optPage"] == 0, "F1 on the title screen opens the options at the controls page", (d["state"], d["optPage"]))
    # TAB to video; resolution two steps up; AA one step down; AF one step up; vsync off; leave
    d = run(*_presses("F1", "TAB", "DOWN", "RIGHT", "RIGHT", "DOWN", "LEFT", "DOWN", "RIGHT", "DOWN", "RIGHT", "ESCAPE"))
    want = (2, 16, 0, 1280, 960, 0)   # (4.5.1 two sizes up the longer list: 1280x800, 1280x960)
    check(d["state"] == 0, "Esc returns to the title screen", d["state"])
    check((d["aa"], d["af"], d["full"], d["resW"], d["resH"], d["vsync"]) == want, "the changes took effect", (d["aa"], d["af"], d["full"], d["resW"], d["resH"], d["vsync"]))
    d = run()
    check((d["aa"], d["af"], d["full"], d["resW"], d["resH"], d["vsync"]) == want, "and are still there next time", (d["aa"], d["af"], d["full"], d["resW"], d["resH"], d["vsync"]))
    d = run(*_presses("F1", "TAB", "RIGHT", "ESCAPE"))
    check(d["full"] == 1, "display toggles to full screen", d["full"])
    check(d["bright"] == 85, "brightness starts at 85%", d["bright"])
    d = run(*_presses("F1", "TAB", "UP", "UP", "UP", "UP", "UP", "UP", "UP", "UP", "UP", "UP", "LEFT", "LEFT", "ESCAPE"))   # (4.5.3 one more: CAMERA LENS is the last row)   # (3.6.10.73 one UP more: RAY TRACED LIGHTING is the last row now)   # (3.4: DETAIL; 3.6.10.56 MOTION BLUR and DEPTH OF FIELD after it, the last rows)
    check(d["bright"] == 75, "brightness: two steps down is 75%", d["bright"])
    d = run()
    check(d["bright"] == 75, "and it is remembered", d["bright"])
    check(d["fx"] == [100, 100, 100], "water rings, splash mist and grass start at 100%", d["fx"])
    d = run(*_presses("F1", "TAB", "UP", "UP", "UP", "UP", "UP", "UP", "UP", "LEFT", "LEFT", "UP", "RIGHT", "UP", "LEFT", "LEFT", "LEFT", "LEFT", "ESCAPE"))
    check(d["fx"] == [0, 125, 50], "grass two steps down, mist one up, rings off", d["fx"])
    d = run()
    check(d["fx"] == [0, 125, 50], "and they are remembered", d["fx"])
    check(d["draw"] == 100, "6.9.5 draw distance starts at 100%", d["draw"])
    d = run(*_presses("F1", "TAB", "UP", "RIGHT", "LEFT", "LEFT", "ESCAPE")); check(d["draw"] == 90 and run()["draw"] == 90, "100% is the most; two steps down is 90%, and it is remembered", d["draw"])
    d = run("--state", 3, "--mode", 1, *_presses("ESCAPE", "F1", "ESCAPE"))
    check(d["state"] == 4, "from the pause menu, options return to the pause menu", d["state"])
    check(d["detail"] == 1 and d["gunTexVerts"] > 3000, "3.4 DETAIL starts at HIGH on a desktop: the AK, sniper and grenade wear their textures", (d["detail"], d["gunTexVerts"]))
    d = run(*_presses("F1", "TAB", "UP", "UP", "UP", "UP", "UP", "UP", "RIGHT", "ESCAPE"))   # (4.5.3 one UP more: CAMERA LENS)
    check(d["detail"] == 0 and d["gunTexVerts"] == 0, "DETAIL to LEAN: the plain models (what the 360, phones and the web always use)", (d["detail"], d["gunTexVerts"]))
    d = run()
    check(d["detail"] == 0, "and it is remembered", d["detail"])
    check(run("--detail", 1)["detail"] == 1, "--detail 1 asks for HIGH whatever the file says", None)


@test
def options_controls_can_be_rebound():
    run = _home()
    drive = ("--track", 1, "--state", 3, "--mode", 1)
    check(run(*drive, "--hold", "Up")["dist"] > 10, "default: Up accelerates", None)
    check(run(*drive, "--hold", "V")["dist"] < 1, "default: V does nothing", None)
    d = run(*_presses("F1", "DOWN", "DOWN", "RETURN", "V", "ESCAPE"))     # third row is ACCELERATE, first slot
    binds = [tuple(int(v) for v in b.split(",")) for b in d["binds"].split(";")]
    check(len(binds) == 15 and binds[2] == (25, 26), "accelerate is now V, with W still as the second key", binds[2])
    check(run(*drive, "--hold", "V")["dist"] > 10, "V accelerates after rebinding (and after a restart)", None)
    check(run(*drive, "--hold", "Up")["dist"] < 1, "Up no longer does", None)
    check(run(*drive, "--hold", "W")["dist"] > 10, "the second key still works", None)
    d = run(*_presses("F1", "RETURN", "V", "ESCAPE"))                     # give V to STEER LEFT instead
    binds = [tuple(int(v) for v in b.split(",")) for b in d["binds"].split(";")]
    check(binds[0][0] == 25 and binds[2][0] == 0, "a key belongs to one action: it was taken away from accelerate", (binds[0], binds[2]))
    d = run(*_presses("F1", "RETURN", "ESCAPE", "ESCAPE"))
    check(d["state"] == 0 and d["binds"].startswith("25,"), "Esc cancels a pending change without binding Esc", d["binds"][:8])
    d = run("--state", 3, "--mode", 1, "--rockets", 1, *_presses("G"), seconds=2)
    check(d["rocketsFired"] == 0, "G is not a fire key by default", d["rocketsFired"])
    run(*_presses("F1", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "RETURN", "G", "ESCAPE"))
    d = run("--state", 3, "--mode", 1, "--rockets", 1, *_presses("G"), seconds=2)
    check(d["rocketsFired"] == 1, "after rebinding FIRE ROCKET to G, G fires", d["rocketsFired"])
    d = run(*_presses("F1", "F5", "ESCAPE"))
    check(d["binds"] == "80,4;79,7;82,26;81,22;44,0;225,229;9,8;21,42;6,0;10,0;20,0;21,0;27,0;29,0;25,0", "F5 restores the defaults (2.9.8.3 with X and Z for the shield / ghost; 3.6.10.25 V builds a ramp)", d["binds"])


@test
def f1_shows_every_control():
    """7.0.4 (the user: "I need an F1 controls menu"): F1 in a race, on foot and in the battle royale. Offline the game stands still for it."""
    play = ("--track", 0, "--state", 3, "--mode", 1)
    d = sim(*play, "--press", "1:F1", seconds=3); check(d["keycard"] == 1 and d["state"] != 3, "up in a race, and the game waits", (d["keycard"], d["state"]))
    e = sim(*play, "--press", "1:F1", "--press", "2:F1", seconds=3); check(e["keycard"] == 0 and e["state"] == 3, "F1 again: back in the game", (e["keycard"], e["state"]))
    e = sim(*play, "--press", "1:F1", "--press", "2:ESCAPE", seconds=3); check(e["keycard"] == 0 and e["state"] == 3, "and ESC", (e["keycard"], e["state"]))
    e = sim(*play, "--press", "1:F1", "--press", "2:RETURN", seconds=3); check(e["keycard"] == 0 and e["state"] == 8 and e["optPage"] == 0, "ENTER: to the page that changes the keys", (e["keycard"], e["state"], e["optPage"]))
    e = sim("--br", "--track", 0, "--press", "1:F1", seconds=3); check(e["state"] == 4, "in the battle royale, which waits as well", e["state"])
    e = sim("--state", 8, "--press", "1:F1", seconds=2); check(e["keycard"] == 1 and e["state"] == 8, "over the options", (e["keycard"], e["state"]))


@test
def stream_takes_the_other_ends_size():
    """7.0.5 --stream: what was typed, else what Sunshine was asked for, else 1080p at 60."""
    p = ("--track", 0, "--state", 3); names = ("SUNSHINE_CLIENT_WIDTH", "SUNSHINE_CLIENT_HEIGHT", "SUNSHINE_CLIENT_FPS")
    keep = {k: os.environ.pop(k, None) for k in names}
    try:
        check(sim(*p, seconds=0.5)["stream"][0] == 0, "off unless asked for")
        d = sim("--stream", *p, seconds=0.5); check(d["stream"] == [1, 1920, 1080, 60], "nothing said: 1080p at 60", d["stream"])
        os.environ.update(zip(names, ("1280", "720", "30")))
        d = sim("--stream", *p, seconds=0.5); check(d["stream"] == [1, 1280, 720, 30], "what Sunshine says", d["stream"])
        d = sim("--stream", "1600x900@60", *p, seconds=0.5); check(d["stream"] == [1, 1600, 900, 60], "typed goes first", d["stream"])
        d = sim("--stream", "@60", *p, seconds=0.5); check(d["stream"] == [1, 1280, 720, 60] and d["state"] == 3, "the speed alone", d["stream"])
    finally:
        for k, v in keep.items():
            os.environ.pop(k, None)
            if v is not None: os.environ[k] = v


# ----------------------------------------------------------------------------- touch screen
@test
def touch_buttons_drive_the_car_and_the_menus():
    d = sim("--state", 3, "--mode", 1, "--track", 1, seconds=1)
    check(d["touch"] == 0 and d["touchBtns"] == "", "no on-screen buttons unless the screen is touched", d["touchBtns"])
    d = sim("--touch", "--state", 3, "--mode", 1, "--track", 1, "--touchhold", "GAS", seconds=5)
    check({"GAS", "BRAKE", "NITRO", "DRIFT", "II"} <= set(d["touchBtns"].split(",")) and "<" not in d["touchBtns"] and "ROCKET" not in d["touchBtns"] and "WEAPON" not in d["touchBtns"], "the race screen has gas, brake, nitro and drift buttons (2.9.5 a steering stick, not < >); ROCKET only with rockets, no WEAPON in the car", d["touchBtns"])
    check(d["dist"] > 40, "a finger held on GAS drives the car", d["dist"])
    left = sim("--touch", "--state", 3, "--mode", 1, "--track", 1, "--touchhold", "GAS", "--touchsteer", -1, seconds=3)
    right = sim("--touch", "--state", 3, "--mode", 1, "--track", 1, "--touchhold", "GAS", "--touchsteer", 1, seconds=3)
    check(left["heading"] > 0.5 and right["heading"] < -0.5, "2.9.5 the steering stick: thumb left and right steer opposite ways", (left["heading"], right["heading"]))
    part = [sim("--touch", "--state", 3, "--mode", 1, "--track", 1, "--touchhold", "GAS", "--touchsteer", 0.3, "--steersens", s, seconds=3)["heading"] for s in (50, 100, 200)]
    check(part[0] > part[1] > part[2] and part[2] < right["heading"] + 0.5, "(3.6.10.70 three seconds: by four the circle reached the houses by the road) a third of the way: STEERING SENSITIVITY turns it less, more and nearly fully", part)
    b = sim("--touch", "--state", 3, "--mode", 1, "--track", 1, "--steerbuttons", "--touchhold", "GAS", "--touchhold", "<", seconds=4)
    check("<" in b["touchBtns"].split(",") and b["heading"] > 0.5, "TOUCH STEERING: BUTTONS brings back < and >", (b["touchBtns"], b["heading"]))
    o = sim("--touch", "--tap", "0.3:OPTIONS", "--tap", "0.6:VIDEO", "--tap", "0.9:STICKS", "--tap", "1.2:>", "--tap", "1.5:DOWN", "--tap", "1.8:DOWN", "--tap", "2.1:>", seconds=2.5)
    check(o["optPage"] == 2 and o["steerSens"] == 110 and o["touchSteer"] == 1, "the STICKS page, by tapping", (o["optPage"], o["steerSens"], o["touchSteer"]))
    d = sim("--touch", "--state", 3, "--mode", 1, "--track", 1, "--rockets", 1, "--tap", "0.5:ROCKET", "--tap", "1.0:II", seconds=2)
    check(d["rocketsFired"] == 1 and d["state"] == 4, "ROCKET fires and II pauses", (d["rocketsFired"], d["state"]))
    check(d["touchBtns"] == "RESUME,RESET,OPTIONS,QUIT", "the pause screen has its own buttons", d["touchBtns"])
    # (3.6.10.40 PLAY opens the campaign's map: GO starts its first event; FREE PLAY, its last row, the car and track screens)
    d = sim("--touch", "--tap", "0.3:PLAY", "--tap", "0.45:SKIP", "--tap", "0.6:GO", "--tap", "0.8:OK", seconds=1.7)   # (5.0 the story first: SKIP past it; 7.0.1 then the car)
    check(d["state"] == 3 and d["campAt"][2] == 0 and d["track"] == 0, "title and the campaign map by tapping: its first race", (d["state"], d["campAt"], d["track"]))
    d = sim("--touch", "--tap", "0.3:PLAY", "--tap", "0.4:SKIP", "--tap", "0.5:UP", "--tap", "0.7:GO", "--tap", "0.9:>", "--tap", "1.2:OK", "--tap", "1.5:>", "--tap", "1.8:START", seconds=2.8)
    check(d["state"] == 3 and d["car"] == 1 and d["track"] == 1, "title, free play, car select and track select can be worked by tapping alone", (d["state"], d["car"], d["track"]))
    d = sim("--touch", "--tap", "0.3:OPTIONS", "--tap", "0.6:VIDEO", "--tap", "0.9:DOWN", "--tap", "1.2:DOWN", "--tap", "1.5:<", seconds=2)
    check(d["state"] == 8 and d["aa"] == 2, "so can the options", (d["state"], d["aa"]))
    d = sim("--touch", "--state", 3, "--mode", 0, "--track", 0, "--faceai", "--tap", "0.2:OUT", "--touchhold", "FIRE", seconds=2)
    check(d["onFoot"] == 1 and set(d["touchBtns"].split(",")) == {"FIRE", "ROLL", "RUN", "GUN", "RELOAD", "CAR", "II", "JUMP", "CROUCH", "AIM", "NADE", "PUNCH"}, "OUT gets out of the car, and the buttons change to the fighter's (2.9.9.29 AIM and NADE; 5.2.1 PUNCH)", d["touchBtns"])
    check(d["footShots"] >= 3, "a thumb held on FIRE shoots", d["footShots"])
    out = sim("--touch", "--state", 3, "--mode", 1, "--track", 0, "--tap", "0.2:OUT", seconds=1)
    d = sim("--touch", "--state", 3, "--mode", 1, "--track", 0, "--tap", "0.2:OUT", "--stick", "0,1", seconds=3)
    check(math.hypot(d["walkX"] - out["walkX"], d["walkZ"] - out["walkZ"]) > 10, "the thumb-stick pushed forward runs", (d["walkX"], d["walkZ"]))
    d = sim("--touch", "--state", 3, "--mode", 1, "--track", 0, "--tap", "0.2:OUT", "--tap", "0.8:CAR", seconds=1.2)
    check(d["onFoot"] == 0 and "GAS" in d["touchBtns"].split(","), "CAR gets back in", (d["onFoot"], d["touchBtns"]))
    d = sim("--touch", *SHOW, seconds=prep_at() + 2)
    check(d["onFoot"] == 1 and set(d["touchBtns"].split(",")) == {"FIRE", "ROLL", "RUN", "GUN", "RELOAD", "II", "SKIP", "JUMP", "CROUCH", "AIM", "NADE", "PUNCH"}, "in the showdown there is no car to go back to", d["touchBtns"])


# ----------------------------------------------------------------------------- nitro
@test
def nitro_boosts_and_the_tank_runs_out():
    plain = flat(0, 0, "0:0,1,0,0", seconds=14)
    boost = flat(0, 0, "0:0,1,0,0,0;9:0,1,0,0,1", seconds=14)   # press it once the car is already flat out
    check(boost["maxSpeed"] > plain["maxSpeed"] + 8, "nitro lifts the top speed well clear of the normal one", (boost["maxSpeed"], plain["maxSpeed"]))
    between(boost["maxSpeed"] / plain["maxSpeed"], 1.15, 1.35, "top speed multiplier on nitro")
    quick = flat(0, 0, "0:0,1,0,0,1", seconds=3)
    check(quick["dist"] > flat(0, 0, "0:0,1,0,0", seconds=3)["dist"] * 1.6, "standing start is far quicker on nitro", quick["dist"])
    nogas = flat(0, 0, "0:0,0,0,0,1", seconds=3)
    check(nogas["vf"] > 25, "nitro drives the car with the throttle shut", nogas["vf"])
    held = flat(0, 20, "0:0,1,0,0,1", seconds=4)
    between(held["boostT"], 2.3, 2.9, "a full tank is about 2.5 s of boost")
    check(held["minNitro"] == 0.0 and held["boosts"] == 1, "the tank empties and it was one continuous burn", (held["minNitro"], held["boosts"]))


@test
def nitro_refills_in_ten_seconds():
    half = flat(0, 20, "0:0,1,0,0,1;3:0,1,0,0,0", seconds=8)
    between(half["nitro"], 0.45, 0.60, "5 s after running dry the tank is about half full")
    full = flat(0, 20, "0:0,1,0,0,1;3:0,1,0,0,0", seconds=13.2)
    check(full["nitro"] > 0.99, "10 s after running dry it is full again", full["nitro"])
    taps = flat(0, 20, "0:0,1,0,0,1;0.5:0,1,0,0,0;2:0,1,0,0,1;2.5:0,1,0,0,0", seconds=6)
    check(taps["boosts"] == 2 and 0.8 < taps["boostT"] < 1.3, "short taps use only what they burn", (taps["boosts"], taps["boostT"]))
    mash = flat(0, 20, "0:0,1,0,0,1;3:0,1,0,0,0;3.2:0,1,0,0,1", seconds=10)
    between(mash["boostT"], 2.3, 2.9, "holding the button on an empty tank does not fire again")
    check(mash["nitro"] > 0.6, "and the tank refills while the button is held", mash["nitro"])


# ----------------------------------------------------------------------------- weather
@test
def weather_changes_grip_and_braking():
    """Clear, rain, fog and storm are selectable per track; each still understeers first and stays catchable."""
    lat, stop = {}, {}
    for w in range(4):
        d = sim("--flat", "--weather", w, "--state", 3, "--mode", 1, "--car", 0, "--pos", 0, 0, 0, "--speed", 45, "--script", "0:0,1,0,0;0.5:1,1,0,0", seconds=5)
        check(d["weather"] == w, "weather %d is reported back" % w, d["weather"])
        check(d["maxSlipF"] > 1.5 and d["maxBeta"] < 0.3, "weather %d: still understeers at the limit, no spin" % w, (d["maxSlipF"], d["maxBeta"]))
        lat[w] = d["vf"] * d["yawRate"]
        stop[w] = sim("--flat", "--weather", w, "--state", 3, "--mode", 1, "--car", 0, "--pos", 0, 0, 0, "--speed", 50, "--script", "0:0,0,1,0", seconds=2.4)["dist"]
    check(lat[1] < lat[0] * 0.90, "rain costs grip", (lat[1], lat[0]))
    check(lat[3] < lat[1], "a storm costs more grip than rain", (lat[3], lat[1]))
    check(abs(lat[2] - lat[0]) < 2.0, "fog is a visibility problem, not a grip one", (lat[2], lat[0]))
    check(stop[1] > stop[0] + 2 and stop[3] > stop[1], "wet roads lengthen the braking distance", stop)


@test
def weather_races_finish_on_every_track():
    for w, track in ((1, 1), (2, 3), (3, 0)):
        d = sim("--track", track, "--car", 1, "--weather", w, "--state", 3, "--auto", "--nobotguns", seconds=330)
        name = "track %d in %s" % (track, ("clear", "rain", "fog", "storm")[w])
        check(d["finished"] == 1, "%s: the race finishes" % name, (d["lap"], d["timeUp"]))
        check(d["sinks"] == 0 and d["wrecks"] <= 1, "%s: the bot keeps it on the road" % name, (d["sinks"], d["wrecks"]))
    dry = sim("--track", 1, "--car", 1, "--weather", 0, "--state", 3, "--auto", "--nobotguns", seconds=330)
    wet = sim("--track", 1, "--car", 1, "--weather", 3, "--state", 3, "--auto", "--nobotguns", seconds=330)
    check(wet["bestLap"] > dry["bestLap"] * 1.03, "a storm lap is slower than a dry one", (wet["bestLap"], dry["bestLap"]))


@test
def weather_is_remembered_per_track():
    """The weather picked for a track is written to the save file and comes back next time."""
    home = tempfile.mkdtemp(prefix="fcf_save_")
    env = dict(os.environ, HOME=home, APPDATA=home)

    def run(*args):
        p = subprocess.run([BIN, "--sim", "--save", "--state", "3", "--seconds", "1"] + [str(a) for a in args], capture_output=True, text=True, timeout=60, env=env)
        return json.loads(p.stdout.strip().splitlines()[-1])

    run("--track", 2, "--weather", 3)
    run("--track", 1, "--weather", 1)
    check(run("--track", 2)["weather"] == 3, "track 2 remembers storm", run("--track", 2)["weather"])
    check(run("--track", 1)["weather"] == 1, "track 1 remembers rain", run("--track", 1)["weather"])
    check(run("--track", 0)["weather"] == 0, "a track that was never set stays clear", run("--track", 0)["weather"])
    save = os.path.join(home, ".fogcityfury.sav")
    check(os.path.exists(save) and open(save).read().startswith("v3"), "save file is version 3")
    shutil.rmtree(home, ignore_errors=True)


# ----------------------------------------------------------------------------- audio
@test
def audio_soundtrack_renders_sane():
    path = os.path.join(tempfile.gettempdir(), "fcf_test_music.wav")
    subprocess.run([BIN, "--wav", path, "12"], check=True, timeout=60)
    w = wave.open(path)
    check(w.getnchannels() == 2 and w.getframerate() == 44100, "stereo 44.1 kHz", (w.getnchannels(), w.getframerate()))
    n = w.getnframes()
    s = struct.unpack("<%dh" % (n * 2), w.readframes(n))
    L, R = s[0::2], s[1::2]
    peak = max(max(L), -min(L)) / 32768.0
    rms = math.sqrt(sum(x * x for x in L[::7]) / len(L[::7])) / 32768.0
    diff = sum(abs(a - b) for a, b in zip(L[::50], R[::50])) / len(L[::50]) / 32768.0
    between(peak, 0.3, 0.98, "peak level (no clipping)")
    between(rms, 0.08, 0.35, "RMS level")
    check(diff > 0.01, "left and right differ (the piano drifts across, the echo sits right)", round(diff, 4))
    # rhythm: energy per sixteenth note in the third bar must show strong and weak steps
    step = 44100 * 60.0 / 94 / 4
    e = [math.sqrt(sum(x * x for x in L[int((32 + i) * step):int((33 + i) * step):5])) for i in range(16)]
    check(max(e) > 1.25 * min(e), "sixteenth-note steps differ in energy (there is a rhythm)", round(max(e) / max(min(e), 1), 2))
    os.remove(path)


# ----------------------------------------------------------------------------- rendering (optional)
def _shot(name, *args, dark_ok=False, binary=None):
    out = os.path.join(tempfile.gettempdir(), "fcf_%s.bmp" % name)
    cmd = ["xvfb-run", "-a", "-s", "-screen 0 640x360x24", binary or BIN, "--nosave", "--shot", out, "--size", "640", "360", "--frames", "2"] + [str(a) for a in args]
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
    check(p.returncode == 0, "%s: renderer exits cleanly" % name, p.stderr[-300:])
    check("ERROR" not in p.stderr, "%s: no shader errors" % name, p.stderr[-300:])
    if not os.path.exists(out):
        check(False, "%s: screenshot written" % name)
        return
    data = open(out, "rb").read()[54:]
    os.remove(out)
    _shot.last = (data, json.loads(p.stdout.strip().splitlines()[-1]))
    px = data[::97]
    mean = sum(px) / len(px)
    var = sum((x - mean) ** 2 for x in px) / len(px)
    between(mean, 8 if dark_ok else 25, 215, "%s: image is neither black nor white (mean)" % name)
    check(var > 300, "%s: image has detail (variance)" % name, round(var))


def render_the_sea_ripples_are_simulated():
    """3.6.10.3: on HIGH with OpenGL 4.x the sea's ripples are simulated on the graphics card and the sea is tessellated.
    Something dropped in the water (--wsplash) changes the picture; on LEAN, with --nowsim and on --gl33 nothing is
    simulated and the game draws the sea as before."""
    def run(*args):
        out = os.path.join(tempfile.gettempdir(), "fcf_sea.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 320x180x24", BIN, "--nosave", "--shot", out, "--size", "320", "180", "--frames", "50",
                            "--track", "6", "--state", "3", "--mode", "1", "--cam", "712", "9", "694", "712", "0", "712"] + [str(a) for a in args], capture_output=True, text=True, timeout=600)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        rep = [l for l in p.stdout.splitlines() if l.startswith("{")]
        return p.stdout + p.stderr, data, json.loads(rep[-1]) if rep else {}
    o, a, da = run("--detail", 1, "--wsplash", 712, 712)
    if "gl: OpenGL 4." not in o: return "SKIP: no OpenGL 4.x here"
    check("ERROR" not in o, "the tessellation and compute shaders are accepted", o[-300:])
    check(da.get("wsimSteps", 0) >= 20 and da.get("wsimHits", 0) >= 1, "the simulation steps and takes the splash", (da.get("wsimSteps"), da.get("wsimHits")))
    _, b, db = run("--detail", 1)
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 25) / max(1, n / 3)
    check(n > 0 and diff > 0.004, "the splash is seen on the water (share of pixels changed)", round(diff, 5))
    # 3.6.10.13 refraction and fish: over the shallows off Twin Isles' town a shoal is drawn and the sea bed shows through;
    # with --norefr neither (the sea solid as before)
    def shallows(*args):
        out = os.path.join(tempfile.gettempdir(), "fcf_sea2.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 320x180x24", BIN, "--nosave", "--shot", out, "--size", "320", "180", "--skip", "300", "--frames", "4",
                            "--track", "6", "--state", "3", "--mode", "1", "--detail", "1", "--cam", "600", "12", "20", "590", "-3", "64"] + list(args), capture_output=True, text=True, timeout=600)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        rep = [l for l in p.stdout.splitlines() if l.startswith("{")]
        return data, json.loads(rep[-1]) if rep else {}
    ra, ja = shallows(); rb, jb = shallows("--norefr")
    check(ja.get("seaFish", 0) >= 1 and jb.get("seaFish", 0) == 0, "shoals in the shallows with refraction, none without", (ja.get("seaFish"), jb.get("seaFish")))
    n = min(len(ra), len(rb)); diff = sum(1 for i in range(0, n, 3) if abs(ra[i] - rb[i]) > 25 or abs(ra[i + 1] - rb[i + 1]) > 25) / max(1, n / 3)
    check(n > 0 and diff > 0.02, "the sea bed shows through the shallows (share of pixels changed)", round(diff, 4))
    blue = sum(1 for i in range(0, n, 3) if ra[i] > ra[i + 2] + 15) / max(1, n / 3)   # (BMP is B G R: bluer than red)
    check(blue > 0.3, "and the sea is still sea (share of pixels bluer than red)", round(blue, 3))
    # 3.6.10.20 the view from under the sea: with the camera below the surface the picture is the water's blue-green, the
    # game knows it is under; above the surface, and on LEAN, it is not
    def under(*args):
        out = os.path.join(tempfile.gettempdir(), "fcf_sea3.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 320x180x24", BIN, "--nosave", "--shot", out, "--size", "320", "180", "--skip", "300", "--frames", "4",
                            "--track", "6", "--state", "3", "--mode", "1", "--cam", "600", "-2.2", "30", "592", "-1.6", "60"] + list(args), capture_output=True, text=True, timeout=600)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        rep = [l for l in p.stdout.splitlines() if l.startswith("{")]
        return data, json.loads(rep[-1]) if rep else {}, p.stdout + p.stderr
    ru, ju, ou = under("--detail", "1"); _, jl, _ = under("--detail", "0")
    check(ju.get("underSea") == 1 and ja.get("underSea") == 0 and jl.get("underSea") == 0, "under the sea below the surface on HIGH; not above it, not on LEAN", (ju.get("underSea"), ja.get("underSea"), jl.get("underSea")))
    n = len(ru); teal = sum(1 for i in range(0, n, 3) if ru[i] > ru[i + 2] + 10 and ru[i + 1] > ru[i + 2]) / max(1, n / 3)
    check("ERROR" not in ou and n > 0 and teal > 0.6, "from below everything is the water's blue-green (share of pixels)", round(teal, 3))
    rl, _ = shallows("--detail", "0"); n = len(rl)   # (LEAN's sea too: a slip while writing this left every sea undrawn, and no test saw it)
    blue = sum(1 for i in range(0, n, 3) if rl[i] > rl[i + 2] + 15) / max(1, n / 3)
    check(n > 0 and blue > 0.3, "LEAN's sea is drawn (share of pixels bluer than red)", round(blue, 3))
    for args, what in ((("--detail", 0), "LEAN"), (("--detail", 1, "--nowsim"), "--nowsim"), (("--detail", 1, "--gl33"), "--gl33")):
        o, c, dc = run(*args)
        check(dc.get("wsimSteps", -1) == 0 and len(c) > 0 and "ERROR" not in o, "nothing simulated on %s, and the sea is drawn" % what, dc.get("wsimSteps"))


def render_high_detail_walls_are_brick_stone_concrete_and_steel():
    """3.6.10.21: on HIGH a building's walls show what they are made of (brick, cut stone, cast concrete or steel cladding,
    picked by the building's colour). Seen close, the wall has courses and joints that the plain wall (--nowalls) has not;
    LEAN draws the plain wall, the same with and without the flag."""
    def run(*args):
        out = os.path.join(tempfile.gettempdir(), "fcf_wall.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 960x540x24", BIN, "--nosave", "--shot", out, "--size", "960", "540", "--skip", "300", "--frames", "4",
                            "--track", "6", "--state", "3", "--mode", "1", "--weather", "0", "--cam", "432", "12.5", "164", "420", "14.5", "170"] + list(args), capture_output=True, text=True, timeout=600)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        return data, p.stdout + p.stderr
    hi, o = run("--detail", "1"); plain, _ = run("--detail", "1", "--nowalls")
    check("ERROR" not in o and len(hi) == 960 * 540 * 3 and len(plain) == len(hi), "the pictures are drawn", o[-300:])
    n = len(hi); ch = sum(1 for i in range(0, n, 3) if abs(hi[i + 1] - plain[i + 1]) > 10) / max(1, n / 3)
    check(ch > 0.015, "HIGH's wall has courses and joints the plain wall has not (share of pixels changed)", round(ch, 4))
    l0, _ = run("--detail", "0"); l1, _ = run("--detail", "0", "--nowalls")
    n = min(len(l0), len(l1)); diff = sum(1 for i in range(0, n, 3) if abs(l0[i + 1] - l1[i + 1]) > 12) / max(1, n / 3)
    check(n > 0 and diff < 0.002, "LEAN's wall is the plain one (share of pixels the flag changes)", round(diff, 5))

def render_high_reflections_show_the_world():
    """3.6.10.22: on HIGH with OpenGL 4.x the sea and the wet road mirror the world, not only the sky (the mirrored ray is
    walked through the picture already drawn). With --nossr they show the sky and the blurred cube as before; LEAN is
    the same with and without the flag."""
    def run(cam, *args):
        out = os.path.join(tempfile.gettempdir(), "fcf_ssr.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 480x270x24", BIN, "--nosave", "--shot", out, "--size", "480", "270", "--skip", "300", "--frames", "6",
                            "--track", "6", "--state", "3", "--mode", "1", "--cam"] + cam.split() + list(args), capture_output=True, text=True, timeout=600)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        return data, p.stdout + p.stderr
    def changed(a, b):
        n = min(len(a), len(b)); return sum(1 for i in range(0, n, 3) if abs(a[i + 1] - b[i + 1]) > 10) / max(1, n / 3) if n else 0
    road, sea = "497 11.2 158 515 12 165", "600 3 20 560 6 110"
    a, o = run(road, "--detail", "1", "--weather", "1")
    if "gl: OpenGL 4." not in o: return "SKIP: no OpenGL 4.x here"
    check("ERROR" not in o and len(a) == 480 * 270 * 3, "the wet road is drawn", o[-300:])
    b, _ = run(road, "--detail", "1", "--weather", "1", "--nossr"); d = changed(a, b)
    check(d > 0.02, "the wet road mirrors the world (share of pixels the reflections change)", round(d, 4))
    a, o = run(sea, "--detail", "1", "--weather", "0"); b, _ = run(sea, "--detail", "1", "--weather", "0", "--nossr"); d = changed(a, b)
    check("ERROR" not in o and d > 0.03, "the sea mirrors the town on its shore (share of pixels changed)", round(d, 4))
    a, _ = run(road, "--detail", "0", "--weather", "1"); b, _ = run(road, "--detail", "0", "--weather", "1", "--nossr"); d = changed(a, b)
    check(len(a) > 0 and d < 0.002, "LEAN is as it was (share of pixels the flag changes)", round(d, 5))
    a, o = run(road, "--detail", "1", "--weather", "1", "--gl33"); check("ERROR" not in o and len(a) > 0, "and OpenGL 3.3 draws without them", o[-200:])


def render_a_reload_is_seen():
    """3.6.10.24: the AK's, the Suomi's and the sniper rifle's magazines are their own pieces (on HIGH and LEAN), and a
    reload shows: held part way through one (--shotreload) the picture is not the one of the gun at rest."""
    def run(*args):
        out = os.path.join(tempfile.gettempdir(), "fcf_reload.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 320x300x24", BIN, "--nosave", "--shot", out, "--size", "320", "300", "--skip", "120", "--frames", "3", "--track", "1", "--state", "3", "--mode", "1",
                            "--onfoot", "--cam", "-513.4", "3.3", "-356.6", "-514.2", "3.15", "-354.9"] + list(args), capture_output=True, text=True, timeout=600)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        rep = [l for l in p.stdout.splitlines() if l.startswith("{")]
        return data, json.loads(rep[-1]) if rep else {}, p.stdout + p.stderr
    for det in ("1", "0"):
        rest, j, o = run("--detail", det, "--gun", "2")
        check("ERROR" not in o and j.get("magsApart") == 3, "detail %s: three guns' magazines are their own pieces" % det, j.get("magsApart"))
        for gun, u in (("2", "0.2"), ("2", "0.53"), ("1", "0.7"), ("4", "0.3")):
            base = rest if gun == "2" else run("--detail", det, "--gun", gun)[0]
            mid, _, o = run("--detail", det, "--gun", gun, "--shotreload", u); n = min(len(base), len(mid))
            ch = sum(1 for i in range(0, n, 3) if abs(base[i + 1] - mid[i + 1]) > 20) / max(1, n / 3)
            check("ERROR" not in o and n > 0 and ch > 0.004, "detail %s gun %s: %s of the way through its reload the arm and magazine have moved (share of pixels)" % (det, gun, u), round(ch, 4))


def render_high_car_bodies_are_tessellated():
    """3.6.10.24: on HIGH with OpenGL 4.x the cars near the camera go through the tessellator (their curved panels cut
    finer and pushed onto the curve). The picture differs a little from --nocartess, nothing errs; on LEAN, with
    --gl33 and with --nocartess no car is tessellated."""
    def run(*args):
        out = os.path.join(tempfile.gettempdir(), "fcf_ctess.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 480x270x24", BIN, "--nosave", "--shot", out, "--size", "480", "270", "--skip", "60", "--frames", "4",
                            "--track", "0", "--state", "3", "--mode", "1", "--car", "0", "--cam", "-464.9", "10.6", "-237.9", "-463.8", "10.4", "-235.4"] + list(args), capture_output=True, text=True, timeout=600)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        rep = [l for l in p.stdout.splitlines() if l.startswith("{")]
        return data, json.loads(rep[-1]) if rep else {}, p.stdout + p.stderr
    a, ja, o = run("--detail", "1")
    if "gl: OpenGL 4." not in o: return "SKIP: no OpenGL 4.x here"
    check("ERROR" not in o and ja.get("carTess", 0) >= 1, "the player's car goes through the tessellator on HIGH", (ja.get("carTess"), o[-200:]))
    b, jb, _ = run("--detail", "1", "--nocartess"); n = min(len(a), len(b))
    ch = sum(1 for i in range(0, n, 3) if abs(a[i + 1] - b[i + 1]) > 12) / max(1, n / 3)
    check(jb.get("carTess", -1) == 0 and n > 0 and 0.0005 < ch < 0.1, "with --nocartess it is not; the body's curves change a little, nothing else (share of pixels)", (jb.get("carTess"), round(ch, 4)))
    for args, what in ((("--detail", "0"), "LEAN"), (("--detail", "1", "--gl33"), "--gl33")):
        c, jc, oc = run(*args)
        check("ERROR" not in oc and len(c) > 0 and jc.get("carTess", -1) == 0, "no car tessellated on %s, and the car is drawn" % what, jc.get("carTess"))


def render_high_detail_cars_have_glass_lamps_and_round_tyres():
    """3.6.10.5: on HIGH the cars are built finer (the body three times finer from its curves, round-shouldered tyres
    with tread) and their lamps are glass lenses with reflectors drawn behind them. Close up, the car looks different on
    HIGH and LEAN; LEAN is drawn as it was (the shot is the same as before this release's change, a car near the lens)."""
    cam = ("--cam", -505.83, 10.29, -176.72, -505.12, 10.10, -174.38)   # (track 0's start: the player's car's nose, a headlight)
    _shot("cars_high", "--track", 0, "--state", 3, "--skip", 2, "--detail", 1, *cam); a = _shot.last[0]
    _shot("cars_lean", "--track", 0, "--state", 3, "--skip", 2, "--detail", 0, *cam); b = _shot.last[0]
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 40) / max(1, n / 3)
    check(diff < 0.01, "5.5.0 the built-in cars are made in Blender now (models/): their detail is the model's, the same on HIGH and LEAN (3.6.10.5's finer HIGH build was of the cars drawn in code)", round(diff, 4))


def render_opengl_4_draws_the_same_as_3_3():
    """3.6.10.2: the PC asks for OpenGL 4.6, then 4.5, then 3.3, and compiles its shaders for what it got. On 4.x the picture
    is the same as on the old 3.3 path (--gl33)."""
    def run(*args):
        out = os.path.join(tempfile.gettempdir(), "fcf_gl4.bmp")
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 640x360x24", BIN, "--nosave", "--shot", out, "--size", "640", "360", "--frames", "2",
                            "--track", "1", "--state", "3", "--skip", "60"] + list(args), capture_output=True, text=True, timeout=300)
        data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
        if os.path.exists(out): os.remove(out)
        return p.stdout + p.stderr, data
    o4, a = run(); o3, b = run("--gl33")
    check("gl: OpenGL 4." in o4, "OpenGL 4.x by default where the driver has it", [l for l in o4.splitlines() if l.startswith("gl:")])
    check("gl: OpenGL 3.3" in o3, "--gl33 gives the old path", [l for l in o3.splitlines() if l.startswith("gl:")])
    check("SHADER ERROR" not in o4 and "SHADER ERROR" not in o3, "no shader rejected")
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 40) / max(1, n / 3)
    check(n > 0 and diff < 0.002, "the same picture on both (share of pixels apart)", round(diff, 5))


def render_the_track_cache_keeps_reads_and_rebuilds():
    """3.6.9: the track cache. --cachefill builds and keeps each built-in track's preview and full map; a game started on
    a track then reads it from the drive, and it looks just as built; a damaged file is built again instead."""
    home = tempfile.mkdtemp(); old = os.environ.get("HOME"); os.environ["HOME"] = home
    try:
        def run(*args):
            out = os.path.join(tempfile.gettempdir(), "fcf_cache.bmp")
            p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 640x360x24", BIN, "--nosave", "--shot", out, "--size", "640", "360", "--frames", "2"] + [str(a) for a in args],
                               capture_output=True, text=True, timeout=600)
            data = open(out, "rb").read()[54:] if os.path.exists(out) else b""
            if os.path.exists(out): os.remove(out)
            p.stderr = p.stdout + p.stderr   # (xvfb-run sends the game's stderr to stdout)
            return p, data
        p, _ = run("--cachefill", "--skip", 10)
        kept = sorted(f for _, _, fs in os.walk(home) for f in fs if f.endswith(".trk"))
        check(len(kept) == 14 and p.stderr.count("built and kept") == 14, "each built-in track's preview and full map kept", (len(kept), p.stderr[-300:]))
        check(not any(f.endswith(".part") for _, _, fs in os.walk(home) for f in fs), "no half-written files left")
        shot = ("--track", 3, "--state", 3, "--skip", 30, "--loadlog")
        p, a = run("--trackcache", *shot)
        check("track 3 read from the drive at once" in p.stderr, "the race's track read from the drive", p.stderr[-400:])
        _, b = run(*shot)   # (built the usual way)
        n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 40) / max(1, n / 3)
        check(n > 0 and diff < 0.002, "it looks just as built (share of pixels apart)", round(diff, 5))
        f = os.path.join(home, "fcfcache", "stock", "track3-full.trk"); size = os.path.getsize(f)
        with open(f, "r+b") as h: h.truncate(size // 2)
        p, c = run("--trackcache", *shot)
        check("could not be read back: built instead" in p.stderr, "a damaged file is built again instead", p.stderr[-400:])
        n = min(len(c), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(c[i] - b[i]) > 40) / max(1, n / 3)
        check(n > 0 and diff < 0.002, "and the track is right", round(diff, 5))
        # 3.6.10.6 with every file there, a "build" for the cache builds nothing: it must never become the game's world (it
        # did, when its track was the one last looked at: an empty world swapped in; the 360's first cache run crashed).
        # The track select, back out to the car select (the cache is seen to there), wait, then look at the world
        p, _ = run("--trackcache", "--state", 2, "--press", "0.5:RIGHT", "--press", "3:ESCAPE", "--skip", 418)   # (3.6.10.25 simulated, not drawn: 420 drawn menu frames took 7 minutes on the software renderer)
        rep = [l for l in p.stderr.splitlines() if l.startswith("{")]; j = json.loads(rep[-1]) if rep else {}
        check(j.get("propTris", 0) > 1000 and j.get("track") == 1, "the world is still the track you looked at, whole", (j.get("track"), j.get("propTris"), j.get("state")))
        # 3.6.10.25 flicking: a preview read once is kept packed in memory, so going back to it reads nothing (drawn, small,
        # in real time: the background reads run on the clock; where the race ends up is render_the_track_select_...'s)
        p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 160x90x24", BIN, "--nosave", "--shot", os.path.join(tempfile.gettempdir(), "fcf_flick.bmp"), "--size", "160", "90",
                            "--trackcache", "--state", "2", "--loadlog", "--frames", "200", "--press", "0.3:RIGHT", "--press", "1.3:RIGHT", "--press", "2.3:LEFT"], capture_output=True, text=True, timeout=600)
        out = p.stdout + p.stderr; rep = [l for l in out.splitlines() if l.startswith("{")]; j = json.loads(rep[-1]) if rep else {}
        check(j.get("cacheRamHits", 0) >= 1 and "from memory" in out and j.get("track") == 1, "a preview flicked back to comes from memory, not the drive", (j.get("cacheRamHits"), j.get("cacheRamMB"), j.get("track"), [l[6:90] for l in out.splitlines() if "cache:" in l][-3:]))
        # a server's tracks: kept in remix by their contents, the least recently used dropped over the limit (here 1 MB
        # over the seven tracks: room for one file), and a new build of the game drops the old build's
        stock = sum(os.path.getsize(os.path.join(home, "fcfcache", "stock", f)) for f in os.listdir(os.path.join(home, "fcfcache", "stock")))
        budget = stock // (1 << 20) + 12
        remix = os.path.join(home, "fcfcache", "remix")
        for tf in ("tracks/dust-bowl.fcft", "tracks/frostbite.fcft"):
            p, _ = run("--cachefill", "--cachebudget", budget, "--trackfile", tf, "--fromserver", "--skip", 10)
        files = sorted(f for f in os.listdir(remix) if f.endswith(".trk"))
        index = open(os.path.join(remix, "index.txt")).read().split("\n")
        check(1 <= len(files) <= 2 and len([l for l in index if l and not l.startswith("build")]) == len(files), "over the limit the least recently used server files go (files, index)", (files, index))
        check("dropped the server track least recently used" in p.stderr, "and the log says so", p.stderr[-300:])
        with open(os.path.join(remix, "index.txt"), "w") as h: h.write("build an older one\n" + "\n".join(l for l in index if l and not l.startswith("build")) + "\n")
        run("--trackcache", "--skip", 10)
        check(not [f for f in os.listdir(remix) if f.endswith(".trk")], "a new build of the game drops the old build's server files", os.listdir(remix))
    finally:
        if old is None: os.environ.pop("HOME", None)
        else: os.environ["HOME"] = old


def render_skinned_on_the_gpu_matches_the_cpu():
    """2.9.9.29: someone on foot, bent on the graphics card, looks as they did bent on the CPU (a few edge pixels apart)."""
    args = ("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, "--cam", -512.9, 3.55, -355.0, -514.0, 3.0, -355.45, "--shotpose", 3, 0.4, "--skip", 120)
    _shot("skin_gpu", *args); a = _shot.last[0]
    _shot("skin_cpu", *(args + ("--cpuskin",))); b = _shot.last[0]
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 40) / (n / 3)
    check(diff < 0.01, "GPU and CPU skinning: the same picture (share of pixels apart)", round(diff, 4))


def render_title_and_race():
    _shot("title", "--state", 0, "--skip", 120)
    _shot("carsel", "--state", 1)
    _shot("race", "--state", 3, "--auto", "--skip", 400)
    _shot("race2", "--track", 1, "--car", 1, "--state", 3, "--auto", "--skip", 400)
    _shot("night", "--track", 3, "--car", 2, "--state", 3, "--auto", "--skip", 300, dark_ok=True)
    _shot("rain", "--track", 1, "--weather", 1, "--state", 3, "--auto", "--skip", 400)
    _shot("tracksel", "--state", 2, "--track", 2)
    _shot("options_controls", "--state", 8)
    _shot("options_video", "--state", 8, "--optpage", 1)
    _shot("touch_race", "--touch", "--state", 3, "--auto", "--skip", 200)
    _shot("touch_menu", "--touch", "--state", 2)
    _shot("foot_race", "--state", 3, "--press", "0.05:G", "--hold", "F", "--faceai", "--gun", 1, "--skip", 90)
    _shot("showdown_intro", "--state", 3, "--mode", 2, "--sdnow", "--skip", 170)
    _shot("showdown_fight", "--track", 1, "--state", 3, "--mode", 2, "--sdnow", "--footai", "--skip", 2300)
    _shot("showdown_night", "--track", 3, "--weather", 3, "--state", 3, "--mode", 2, "--sdnow", "--footai", "--skip", 2300, dark_ok=True)
    _shot("showdown_touch", "--touch", "--state", 3, "--mode", 2, "--sdnow", "--stick", "0.5,1", "--skip", 500)


def render_gles_build_draws_everything():
    """The OpenGL ES 3.0 build (what Android runs; `make gles`) renders the same screens without shader errors."""
    gles = os.path.join(ROOT, "fogcityfury-gles")
    if not os.path.exists(gles):
        check(False, "fogcityfury-gles is built (make gles)")
        return
    _shot("es_title", "--state", 0, "--skip", 120, binary=gles)
    _shot("es_race", "--state", 3, "--auto", "--skip", 300, binary=gles)
    _shot("es_storm_night", "--track", 3, "--weather", 3, "--state", 3, "--auto", "--skip", 300, dark_ok=True, binary=gles)
    _shot("es_wreck", "--track", 1, "--state", 3, "--auto", "--rockets", 2, "--fire", 3.0, "--skip", 300, binary=gles)
    _shot("es_showdown", "--track", 1, "--state", 3, "--mode", 2, "--sdnow", "--footai", "--skip", 2300, binary=gles)
    _shot("es_showdown_touch", "--touch", "--state", 3, "--mode", 2, "--sdnow", "--stick", "0.5,1", "--skip", 500, binary=gles)
    _shot("es_touch", "--touch", "--state", 3, "--auto", "--skip", 200, binary=gles)
    check(_shot.last[1]["hdr"] == 1 and _shot.last[1]["touch"] == 1, "half-float render targets in use, touch buttons on", (_shot.last[1]["hdr"], _shot.last[1]["touch"]))
    _shot("es_8bit", "--ldr", "--state", 3, "--auto", "--skip", 200, binary=gles)
    check(_shot.last[1]["hdr"] == 0, "and it still draws with the 8-bit fallback targets", _shot.last[1]["hdr"])


def render_video_settings_change_the_picture():
    """Anti-aliasing, anisotropic filtering and the render size each really change what is drawn."""
    def shot(name, *flags):
        _shot(name, "--track", 1, "--state", 3, "--mode", 1, "--skip", 30, "--noui", *flags)
        return _shot.last

    def differ(a, b):
        return sum(abs(x - y) for x, y in zip(a[::7], b[::7])) / (len(a) / 7)

    base, rep = shot("v_base", "--aa", 4, "--af", 16)
    check(rep["aa"] == 4 and rep["af"] == 16 and (rep["renderW"], rep["renderH"]) == (640, 360), "settings from the command line are reported", (rep["aa"], rep["af"], rep["renderW"], rep["renderH"]))
    same, _ = shot("v_same", "--aa", 4, "--af", 16)
    check(differ(base, same) < 0.01, "the same settings give the same picture", differ(base, same))
    noaa, rep = shot("v_noaa", "--aa", 0, "--af", 16)
    check(rep["aa"] == 0 and differ(base, noaa) > 0.05, "turning MSAA off changes the edges", differ(base, noaa))
    noaf, rep = shot("v_noaf", "--aa", 4, "--af", 1)
    if rep["maxAF"] > 1:
        check(differ(base, noaf) > 0.05, "turning anisotropic filtering off changes the road", differ(base, noaf))
    half, rep = shot("v_half", "--aa", 4, "--af", 16, "--renderh", 180)
    check((rep["renderW"], rep["renderH"]) == (320, 180), "the scene is drawn at the requested size", (rep["renderW"], rep["renderH"]))
    check(len(half) == len(base) and differ(base, half) > 0.5, "and scaled up to fill the same window", differ(base, half))


# ----------------------------------------------------------------------------- Windows build (optional)
def windows_build_matches_linux():
    """The cross-compiled .exe, run under Wine, must simulate exactly what the Linux build does, and talk to a Linux server."""
    exe = os.path.join(ROOT, "fogcityfury.exe")
    env = dict(os.environ, WINEDEBUG="-all")
    args = ["--sim", "--track", "2", "--car", "1", "--state", "3", "--auto", "--seconds", "60"]
    w = json.loads(subprocess.run(["wine", exe] + args, capture_output=True, text=True, timeout=300, env=env).stdout.strip().splitlines()[-1])
    l = json.loads(subprocess.run([BIN] + args, capture_output=True, text=True, timeout=120).stdout.strip().splitlines()[-1])
    # the maths libraries differ in the last bit, so allow rounding-level drift but nothing more
    worst = max((abs(w[k] - l[k]) / max(1.0, abs(l[k])), k) for k in l if isinstance(l[k], (int, float)))
    check(worst[0] < 0.01 and w["lap"] == l["lap"] and w["cp"] == l["cp"], "60 s autopilot run matches the Linux build to within rounding", worst)
    # the Windows client joins first; the server's long countdown lets the Linux client make the same grid
    with Server("--laps", 1, "--countdown", 9) as srv:
        addr = "127.0.0.1:%d" % srv.port
        win = subprocess.Popen(["wine", exe, "--sim", "--connect", addr, "--name", "windows", "--ready", "--auto", "--car", "1", "--seconds", "27"], stdout=subprocess.PIPE, text=True, env=env)
        time.sleep(4)
        lin = subprocess.Popen([BIN, "--sim", "--connect", addr, "--name", "linux", "--ready", "--auto", "--seconds", "19"], stdout=subprocess.PIPE, text=True)
        dw = json.loads(win.communicate(timeout=120)[0].strip().splitlines()[-1])
        dl = json.loads(lin.communicate(timeout=60)[0].strip().splitlines()[-1])
    check(dw["net"] == 1 and dw["netRace"] == 1 and dw["netMaxPlayers"] == 2, "Windows client races on a Linux server", (dw["net"], dw["netRace"], dw["netMaxPlayers"], dw["netError"]))
    check(dw["netRemoteMoved"] > 150, "Windows client sees the Linux player move", dw["netRemoteMoved"])
    check(dl["netRemoteMoved"] > 150, "Linux client sees the Windows player move", dl["netRemoteMoved"])

def render_high_detail_puts_textures_on_the_guns():
    """3.4: on HIGH the AK in your hands is drawn from its own textures (3.6.7: and the Makarov, the Suomi and the shotgun) (colour, normal, metal and roughness); on LEAN it is
    the plain model, and nothing else in the picture changes."""
    args = ("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, "--cam", -513.75, 3.5, -354.75, -514.45, 3.3, -355.3, "--skip", 120)
    _shot("detail_high", *(args + ("--detail", 1))); a, ja = _shot.last
    _shot("detail_lean", *(args + ("--detail", 0))); b, jb = _shot.last
    check(ja["gunTexMade"] >= 18 and jb["gunTexMade"] == 0, "HIGH makes the textures (three each for all six guns of the pack: 3.6.7); LEAN makes none", (ja["gunTexMade"], jb["gunTexMade"]))
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n - 2, 3) if max(abs(a[i] - b[i]), abs(a[i + 1] - b[i + 1]), abs(a[i + 2] - b[i + 2])) > 40) / (n / 3)   # (3.6.10.73 any channel: blue alone was barely over the floor, and the road lit by the sun at last tipped it under)
    between(diff, 0.002, 0.12, "the gun looks different, the rest of the picture does not (share of pixels apart)")
    for g, name in ((1, "Makarov"), (3, "Suomi"), (4, "shotgun")):   # (3.6.7 the other three in your hands)
        ga = args[:args.index("--gun") + 1] + (g,) + args[args.index("--gun") + 2:]
        _shot("detail_high_%d" % g, *(ga + ("--detail", 1))); a = _shot.last[0]
        _shot("detail_lean_%d" % g, *(ga + ("--detail", 0))); b = _shot.last[0]
        n = min(len(a), len(b)); diff = sum(1 for i in range(0, n - 2, 3) if max(abs(a[i] - b[i]), abs(a[i + 1] - b[i + 1]), abs(a[i + 2] - b[i + 2])) > 40) / (n / 3)   # (3.6.10.73 any channel: blue alone was barely over the floor, and the road lit by the sun at last tipped it under)
        between(diff, 0.002, 0.12, "the %s looks different on HIGH, the rest of the picture does not" % name)


def render_high_detail_fog_carries_light():
    """3.5: on HIGH the fog lies in the streets and the sun lights it (more where it is foggier; shadowed air stays dark);
    at night the headlights' cone lights the air. LEAN draws the fog as before."""
    sun = ("--cam", -512.04, 3.6, -354.36, -520.4, 4.7, -349.1)
    _shot("vol_fog_high", "--track", 1, "--weather", 2, "--state", 3, "--mode", 1, "--detail", 1, *sun, "--skip", 120); a, ja = _shot.last
    _shot("vol_fog_lean", "--track", 1, "--weather", 2, "--state", 3, "--mode", 1, "--detail", 0, *sun, "--skip", 120); b, jb = _shot.last
    check(ja["volFog"] == 1 and jb["volFog"] == 0, "HIGH lights the fog, LEAN doesn't", (ja["volFog"], jb["volFog"]))
    n = min(len(a), len(b)); m = lambda x: sum(x[i] for i in range(0, n, 3)) / (n / 3)
    check(m(a) > m(b) + 4, "looking into the sun through fog, HIGH is brighter: the sunlit air (mean brightness)", (round(m(a), 1), round(m(b), 1)))
    night = ("--track", 3, "--state", 3, "--mode", 1, "--skip", 120)
    _shot("vol_night_high", *night, "--detail", 1, dark_ok=True); c = _shot.last[0]
    _shot("vol_night_lean", *night, "--detail", 0, dark_ok=True); d = _shot.last[0]
    n = min(len(c), len(d)); diff = sum(1 for i in range(0, n, 3) if c[i] > d[i] + 6) / (n / 3)
    check(diff > 0.02, "at night the headlights light the air ahead on HIGH (share of pixels brighter)", round(diff, 4))


def render_high_detail_lights_the_night_town():
    """3.6 HIGH: at night the street lamps light the streets and the air under them, and leave long reflections on wet
    ground; the other cars' headlights light the road. By day, ambient occlusion darkens the feet of the walls."""
    al = lambda k: -660 + 27 * (k + 0.5)
    street = ("--track", 3, "--state", 3, "--mode", 1, "--cam", al(8) + 1, 10.2, al(20) - 20, al(8) + 1, 8.6, al(20) + 20, "--skip", 120)
    def pair(name, *args, dark=True):
        _shot(name + "_high", *args, "--detail", 1, dark_ok=dark); a = _shot.last[0]
        _shot(name + "_lean", *args, "--detail", 0, dark_ok=dark); b = _shot.last[0]
        n = min(len(a), len(b)); return a, b, n
    a, b, n = pair("night_street", *street, "--weather", 0)
    lit = sum(1 for i in range(0, n, 3) if a[i] > b[i] + 10) / (n / 3)
    check(lit > 0.03, "night: the lamps light the street and the air round them on HIGH (share of pixels brighter)", round(lit, 4))
    a2, b2, n2 = pair("wet_street", *street, "--weather", 1)
    hot = sum(1 for i in range(0, n2, 3) if a2[i] > 200) / (n2 / 3); hot0 = sum(1 for i in range(0, n2, 3) if b2[i] > 200) / (n2 / 3)
    check(hot > hot0 + 0.003, "night rain: the lamps' reflections streak the wet ground (share of bright pixels, HIGH vs LEAN)", (round(hot, 4), round(hot0, 4)))
    day = ("--track", 0, "--state", 3, "--mode", 1, "--weather", 0, "--cam", al(9) + 1, 12.5, al(10) - 15, al(9) + 1, 10, al(10) + 25, "--skip", 120)
    a3, b3, n3 = pair("ao_street", *day, dark=False)
    darker = sum(1 for i in range(0, n3, 3) if a3[i] + 6 < b3[i]) / (n3 / 3)
    check(darker > 0.01, "by day: ambient occlusion darkens the walls' feet and the pavement along them (share of pixels darker)", round(darker, 4))


def render_the_track_select_builds_in_the_background():
    """3.6.4: on the track select the track you rest on is built in the background as a preview (the whole map's plan,
    meshes only round the start line), so the menu never freezes; moving on stops it. Picking it starts the race on the
    preview and the full map comes in during the fly-in. Whatever the flicking, the race ends up on the track picked,
    and on its full map."""
    full = {t: sim("--track", t, seconds=0.05)["propTris"] for t in (1, 5)}
    for name, presses, want in (("rest", ("0.3:RIGHT", "3.0:RETURN"), 1),
                                ("flick", ("0.3:RIGHT", "0.5:RIGHT", "0.7:RIGHT", "0.9:RIGHT", "1.1:RIGHT", "1.3:LEFT", "4.0:RETURN"), 5),
                                ("at-once", ("0.3:RIGHT", "0.4:RETURN"), 1)):
        args = ["--state", 2]
        for p in presses: args += ["--press", p]
        _shot("bg_" + name, *args, "--skip", 30000, dark_ok=True); d = _shot.last[1]   # (4.4 a full town with its lobbies takes longer to build on the test machine's two cores)
        check(d["track"] == want and d["worldPreview"] == 0 and d["fullPending"] == 0 and d["propTris"] == full[want],
              "%s: the race is on track %d, on its full map (%d triangles, as built at once)" % (name, want, full[want]), (d["track"], d["worldPreview"], d["fullPending"], d["propTris"]))
        check(d["state"] in (3, 5) and d["raceT"] > 5, "%s: and the race went on (the fly-in waited for the map, then the countdown)" % name, (d["state"], d["raceT"]))



@test
def vk_shaders_cover_every_program():
    """5.1 the Vulkan renderer looks each program up by its key (docs/VULKAN.md 2): src/data/vk_shaders.h (`make vk-shaders`)
    has every program the GL build makes. Checked on one quick run (track 0, HIGH) of the GL build with the ray tracer
    (as the Vulkan build is: FS_COMMON, and so the keys, differ with FCF_RT), its programs dumped by FCF_DUMP_PROGS: the
    ray tracer's G-buffer program among them (made in a dump even where this machine cannot trace)."""
    hdr = os.path.join(ROOT, "src", "data", "vk_shaders.h")
    check(os.path.exists(hdr), "src/data/vk_shaders.h exists")
    if not os.path.exists(hdr): return
    keys = set(re.findall(r"\{ 0x([0-9a-f]{16})ull, \"", open(hdr).read()))
    check(len(keys) > 0, "it lists programs", len(keys))
    if not shutil.which("xvfb-run"): check(False, "xvfb-run is installed"); return
    m = subprocess.run(["make", "fogcityfury-glrt"], cwd=ROOT, capture_output=True, text=True)
    check(m.returncode == 0, "the GL build with the ray tracer builds (make fogcityfury-glrt)", m.stderr[-300:])
    if m.returncode: return
    d = tempfile.mkdtemp(); out = os.path.join(d, "s.bmp")
    p = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 320x180x24", os.path.join(ROOT, "fogcityfury-glrt"), "--nosave", "--shot", out, "--size", "320", "180",
                        "--frames", "2", "--track", "0", "--detail", "1", "--state", "3"], env=dict(os.environ, FCF_DUMP_PROGS=d), capture_output=True, text=True, timeout=600)
    check(p.returncode == 0, "the GL build ran", p.stderr[-300:])
    dumped = {}
    for f in glob.glob(os.path.join(d, "*.json")):
        j = json.load(open(f)); dumped[j["key"]] = j["name"]
    shutil.rmtree(d, ignore_errors=True)
    check(len(dumped) >= 15, "the run made the game's programs", sorted(dumped.values()))
    check("gbuf" in dumped.values(), "the ray tracer's G-buffer program among them", sorted(dumped.values()))
    missing = sorted("%s %s" % (n, k) for k, n in dumped.items() if k not in keys)
    check(not missing, "every program made is in vk_shaders.h (else: make vk-shaders)", missing)


def main():
    if not os.path.exists(BIN):
        print("binary not found - run `make` first")
        return 2
    tests = list(TESTS)
    if RENDER:
        if shutil.which("xvfb-run"):
            tests.append(render_title_and_race)
            tests.append(render_video_settings_change_the_picture)
            tests.append(render_gles_build_draws_everything)
            tests.append(render_skinned_on_the_gpu_matches_the_cpu)
            tests.append(render_high_detail_puts_textures_on_the_guns)
            tests.append(render_high_detail_fog_carries_light)
            tests.append(render_high_detail_lights_the_night_town)
            tests.append(render_the_track_select_builds_in_the_background)
            tests.append(render_the_track_cache_keeps_reads_and_rebuilds)
            tests.append(render_high_detail_cars_have_glass_lamps_and_round_tyres)
            tests.append(render_high_detail_walls_are_brick_stone_concrete_and_steel)
            tests.append(render_high_reflections_show_the_world)
            tests.append(render_a_reload_is_seen)
            tests.append(render_high_car_bodies_are_tessellated)
            tests.append(render_opengl_4_draws_the_same_as_3_3)
            tests.append(render_the_sea_ripples_are_simulated)
        else:
            results.append(("render_title_and_race", "SKIP", "xvfb-run not installed"))
    if WINDOWS:
        if shutil.which("wine") and os.path.exists(os.path.join(ROOT, "fogcityfury.exe")):
            tests.append(windows_build_matches_linux)
        else:
            results.append(("windows_build_matches_linux", "SKIP", "needs `make windows` and wine"))
    for fn in tests:
        if FILTERS and not any(f in fn.__name__ for f in FILTERS):
            continue
        _current.clear()
        if VERBOSE:
            print("  %s" % fn.__name__)
        try:
            fn()
            status = "FAIL" if _current else "PASS"
            detail = "; ".join(_current)
        except Exception as ex:  # a crash in the game or the harness is a failure too
            status, detail = "ERROR", repr(ex)[:300]
        results.append((fn.__name__, status, detail))
    width = max(len(r[0]) for r in results) if results else 10
    for name, status, detail in results:
        print("%-5s %-*s %s" % (status, width, name, detail))
    bad = sum(1 for r in results if r[1] in ("FAIL", "ERROR"))
    print("\n%d passed, %d failed, %d skipped" % (sum(1 for r in results if r[1] == "PASS"), bad, sum(1 for r in results if r[1] == "SKIP")))
    return 1 if bad else 0


# ----------------------------------------------------------------------------- on foot, guns, the showdown
# Test hooks: --faceai (step out facing the nearest racer), --gun N (holding that gun), --keys N (as if N keys were found),
# --sdnow / --sdplace N (as if you had just finished the race in that place), --sdsite U (the ring goes that far round the
# lap), --footai (a bot plays your fighter), --auto (the autopilot drives). Fighters report as on|alive|hp|gun|kills|place.
FOOT = ("--track", 0, "--state", 3, "--mode", 1, "--press", "0.05:G")
# the showdown: you have just won the race, the autopilot drives you to the ring (30% of the way round the lap), all guns unlocked
SHOW = ("--track", 0, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--sdsite", 0.3)


def fighters(d):
    return [dict(zip(("on", "alive", "hp", "gun", "kills", "place"), (int(v) for v in f.split("|")))) for f in d["fighters"].split(";")]


def prep_at():
    """When the showdown's countdown starts in the SHOW scenario (seconds into the run): all three cars are in the ring by then."""
    if "t" not in _prep:
        d = sim(*SHOW, seconds=60)
        check(d["shdPhase"] >= 2 and 5 < d["prepAt"] < 58, "everyone reaches the ring and the countdown starts", (d["shdPhase"], d["prepAt"]))
        _prep["t"] = d["prepAt"]
    return _prep["t"]


_prep = {}


@test
def foot_get_out_run_and_get_back_in():
    out = sim(*FOOT, seconds=1)
    check(out["onFoot"] == 1 and abs(out["vf"]) < 0.01, "G gets out of a stopped car, which stays put", (out["onFoot"], out["vf"]))
    run = sim(*FOOT, "--hold", "W", seconds=3)
    dist = math.hypot(run["walkX"] - out["walkX"], run["walkZ"] - out["walkZ"])
    between(run["walkSpeed"], 5.0, 5.4, "running speed (m/s)")
    between(dist, 12, 16.5, "distance run in three seconds (m)")
    fwd = (run["walkX"] - out["walkX"]) * math.sin(out["yaw"]) + (run["walkZ"] - out["walkZ"]) * math.cos(out["yaw"])
    check(fwd > 0.9 * dist, "forward is the way the camera looks: the way the car was pointing", (fwd, dist))
    back = sim(*FOOT, "--press", "0.5:G", seconds=1)
    check(back["onFoot"] == 0, "G beside the car gets back in", back["onFoot"])
    far = sim(*FOOT, "--hold", "W", "--press", "2.5:G", seconds=3)
    check(far["onFoot"] == 1, "but not from fifteen metres away", far["onFoot"])
    moving = sim("--track", 0, "--state", 3, "--mode", 1, "--hold", "W", "--press", "2:G", seconds=3)
    check(moving["onFoot"] == 0 and moving["vf"] > 10, "no jumping out of a moving car", (moving["onFoot"], moving["vf"]))


@test
def foot_running_is_relative_to_the_camera():
    out = sim(*FOOT, seconds=1)
    left = sim(*FOOT, "--hold", "A", seconds=2)
    side = (left["walkX"] - out["walkX"]) * -math.cos(out["yaw"]) + (left["walkZ"] - out["walkZ"]) * math.sin(out["yaw"])
    check(side < -1, "A runs to the left of where the camera looks", side)
    turn = (left["footYaw"] - out["footYaw"] + math.pi) % (2 * math.pi) - math.pi
    check(turn > 0.8, "and the camera swings left with it, the way A steers the car", turn)
    back = sim(*FOOT, "--hold", "S", seconds=2)
    fwd = (back["walkX"] - out["walkX"]) * math.sin(out["yaw"]) + (back["walkZ"] - out["walkZ"]) * math.cos(out["yaw"])
    check(fwd < -6, "S runs back towards the camera", fwd)
    car = sim(*FOOT, "--hold", "D", seconds=2)
    check(math.hypot(car["walkX"] - car["x"], car["walkZ"] - car["z"]) > 1.3, "the car is solid: running into it does not go through", (car["walkX"], car["walkZ"]))


@test
def foot_sprint_and_roll_cost_stamina():
    d = sim(*FOOT, "--hold", "W", "--hold", "Left Shift", seconds=3)
    between(d["walkSpeed"], 7.5, 8.0, "sprinting speed (m/s)")
    between(d["stamina"], 0.2, 0.5, "stamina left after three seconds of it")
    d = sim(*FOOT, "--hold", "W", "--hold", "Left Shift", seconds=5.2)
    check(d["stamina"] < 0.3 and d["walkSpeed"] < 5.5, "out of breath: back to a run until some of it recovers", (d["stamina"], d["walkSpeed"]))
    d = sim(*FOOT, "--hold", "W", "--hold", "Left Shift", seconds=6.6)
    check(d["walkSpeed"] > 7, "and then the sprint comes back", (d["stamina"], d["walkSpeed"]))
    d = sim(*FOOT, "--hold", "W", "--hold", "V", seconds=0.4)
    check(d["rolling"] == 1 and d["walkSpeed"] > 7, "V is a dodge roll, a burst of speed (2.8: Space jumps)", (d["rolling"], d["walkSpeed"]))
    between(d["stamina"], 0.7, 0.85, "a roll costs a quarter of the stamina")
    d = sim(*FOOT, "--hold", "W", "--hold", "V", seconds=1.5)
    check(d["rolling"] == 0, "one roll per press", d["rolling"])


# 2.8 moving: jump, crouch, slide, mantle, and the body that shows it
@test
def foot_jump_is_a_snappy_arc():
    d = sim(*FOOT, "--holdat", "1.0:Space", seconds=2.5)
    check(d["fJumps"] == 1 and d["fMantles"] == 0, "Space jumps (nothing in front to climb)", (d["fJumps"], d["fMantles"]))
    between(d["fPeak"], 1.15, 1.45, "jump height (m; 3.9.0 higher and floatier, the user's Narrow One)")
    between(d["fAirT"], 0.6, 0.8, "time in the air (s)")
    check(d["fLands"] == 1 and d["fAir"] == 0 and abs(d["walkY"] - d["fGround"]) < 0.05, "and lands back on the ground", (d["fLands"], d["walkY"], d["fGround"]))
    held = sim(*FOOT, "--hold", "Space", seconds=2.5)
    check(held["fJumps"] == 1, "one jump per press", held["fJumps"])
    still = sim(*FOOT, "--holdat", "1.0:Space", seconds=1.05)
    air = sim(*FOOT, "--holdat", "1.0:Space", "--holdat", "1.05:A:0.5", seconds=1.55)
    side = math.hypot(air["walkX"] - still["walkX"], air["walkZ"] - still["walkZ"])
    between(side, 1.0, 3.0, "3.9.0 real air control: steering mid-jump takes you a good way (m)")
    run = sim(*FOOT, "--hold", "W", "--holdat", "1.5:Space", seconds=1.75)
    check(run["fAir"] == 1 and run["walkSpeed"] > 4.5, "a running jump keeps its speed", (run["fAir"], run["walkSpeed"]))


@test
def foot_crouch_is_low_slow_and_steady():
    stand = sim(*FOOT, seconds=1.5)
    d = sim(*FOOT, "--hold", "C", seconds=1.5)
    check(d["fCrouchK"] > 0.95, "C crouches", d["fCrouchK"])
    check(d["fHeadY"] < stand["fHeadY"] - 0.35, "the head (the headshot) comes down with it", (stand["fHeadY"], d["fHeadY"]))
    d2 = sim(*FOOT, "--hold", "Left Ctrl", seconds=1.5)
    check(d2["fCrouchK"] > 0.95, "so does Ctrl", d2["fCrouchK"])
    walk = sim(*FOOT, "--hold", "C", "--hold", "W", seconds=2)
    between(walk["walkSpeed"], 2.2, 3.0, "crouched, you move slower (m/s)")
    up = sim(*FOOT, "--holdat", "0.5:C:1", seconds=2)
    check(up["fCrouchK"] < 0.05 and up["fHeadY"] > 1.7, "letting go stands you back up", (up["fCrouchK"], up["fHeadY"]))
    a = sim("--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--hold", "F", "--faceai", "--gun", 3, seconds=0.7)
    b = sim("--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--hold", "F", "--hold", "C", "--faceai", "--gun", 3, seconds=0.7)
    check(b["meBloom"] < a["meBloom"], "crouched, a burst opens the crosshair less", (a["meBloom"], b["meBloom"]))


@test
def foot_slide_from_a_sprint():
    d = sim(*FOOT, "--hold", "W", "--hold", "Left Shift", "--holdat", "2.0:C:2", seconds=3.5)
    check(d["fSlides"] == 1, "crouch while sprinting: a slide", d["fSlides"])
    between(d["fSlideT"], 0.7, 0.9, "it lasts about 0.8 s")
    between(d["fSlideDist"], 4.5, 6.5, "and carries you on (m)")
    check(d["fMinHead"] < 1.1, "low: under a standing head shot", d["fMinHead"])
    check(d["fCrouchK"] > 0.9 and d["walkSpeed"] < 3, "it ends in a crouch", (d["fCrouchK"], d["walkSpeed"]))
    walk = sim(*FOOT, "--hold", "W", "--holdat", "2.0:C:2", seconds=3.5)
    check(walk["fSlides"] == 0, "crouching from a run is just a crouch", walk["fSlides"])
    f = sim(*FOOT, "--hold", "W", "--hold", "Left Shift", "--holdat", "2.0:C:2", "--holdat", "2.15:F:0.5", seconds=2.7)
    check(f["fSlides"] == 1 and f["footShots"] >= 1, "you can shoot from a slide", (f["fSlides"], f["footShots"]))


@test
def foot_mantle_onto_a_car():
    # you get out on the car's left; D runs into its side, Space climbs onto it
    d = sim(*FOOT, "--holdat", "0.5:D:1.0", "--holdat", "1.0:Space", seconds=2.5)
    check(d["fMantles"] == 1 and d["fJumps"] == 0, "jumping at a car climbs it", (d["fMantles"], d["fJumps"]))
    between(d["fMantleRise"], 0.9, 1.45, "up onto its roof or bonnet (m)")
    between(d["walkY"] - d["y"], 0.9, 1.45, "and you stand up there")
    air = sim(*FOOT, "--holdat", "0.3:Space", "--holdat", "0.3:D:0.6", seconds=2.5)
    check(air["fMantles"] + air["fJumps"] >= 1 and air["walkY"] - air["y"] > 0.9, "a jump towards it from a step away gets up on it too", (air["fMantles"], air["fJumps"], air["walkY"] - air["y"]))


@test
def render_people_move_with_real_animation():
    """3.9.0 (the user: "i just feel like our movement is from 1998"; his Universal Animation Library, Quaternius, CC0):
    people on foot are one skinned mannequin moved by baked clips (anim_ual.h from tools/bake_anims.py): standing,
    walking, jogging and sprinting blended by speed in step with the stride, the arms reaching for the gun where the
    pose system holds it. --oldbody draws the old body. 3.9.2 drawn on the graphics card in two halves of ten bones each
    (the legs and hips; the chest, head and arms), so the 360 draws it too; backing away plays the run clips backwards."""
    u = open(os.path.join(ROOT, "src", "actors", "ualbody.h")).read()
    check("static void addDir(" in u and '"Jog_Bwd_Loop"' in u, "3.9.3 backing away and sideways: their own clips (the Pro pack's eight ways)")
    h = open(os.path.join(ROOT, "src", "data", "anim_ual.h")).read(1200)
    check("CC0" in h and "NJ = 23" in h, "the clips and the mannequin are baked in, CC0", h[:200])
    check(os.path.exists(os.path.join(ROOT, "tools", "bake_anims.py")), "the tool that bakes them")
    _shot("anim_run", "--track", 4, "--state", 3, "--onfoot", "--noeyes", "--hold", "UP", "--skip", 70)
    d = _shot.last[1]["ualBody"]
    check(d[0] > 0 and d[2] == 0, "the animated body drawn, every vertex sound", d)
    check(d[3] in (2, 3), "running: the jog or the sprint clip", d)
    check(d[5] > 0 and d[6] > 500 and d[7] > 5000, "3.9.2 bent on the graphics card in two halves of ten bones (the 360's way too)", d)
    _shot("anim_rifle", "--state", 3, "--press", "0.05:G", "--gun", 2, "--faceai", "--skip", 120)
    d = _shot.last[1]["ualBody"]
    check(d[0] > 0 and d[4] < 0.02, "a rifle in both hands: the right hand on its grip", d)
    # 3.9.3 (the user's Pro pack): aiming, the legs go the way you move on clips of their own: left, back, back-right
    import re
    names = re.findall(r'\{ "(\w+)", \d+, (?:true|false), ROT_', open(os.path.join(ROOT, "src", "data", "anim_ual.h")).read())
    for keys, want in ((("--holdat", "0.4:A:5"), "Jog_Left_Loop"), (("--holdat", "0.4:S:5"), "Jog_Bwd_Loop"), (("--holdat", "0.4:S:5", "--holdat", "0.4:D:5"), "Jog_Bwd_R_Loop")):
        _shot("anim_" + want, "--track", 4, "--state", 3, "--press", "0.05:G", "--gun", 1, "--aimhold", *keys, "--skip", 66, "--noui")
        d = _shot.last[1]["ualBody"]
        check(0 <= d[9] < len(names) and names[d[9]] == want, "aiming and moving that way: " + want, (d[9], names[d[9]] if 0 <= d[9] < len(names) else None))
    # 3.9.4 (the user: "when running he needs to hold the weapon in the right hand and when stopping grip it properly in 2
    # hands. also the shadow only shows the gun shadow"): running, the gun in the right hand alone; standing or aiming,
    # both hands on it where it sits (the right on the grip); with ray tracing the posed body is sent to the tracer
    _shot("anim_carry", "--track", 4, "--state", 3, "--press", "0.05:G", "--gun", 2, "--holdat", "0.3:W:5", "--skip", 90, "--noui")
    check(_shot.last[1]["ualBody"][10] > 0, "running: the rifle carried in the right hand", _shot.last[1]["ualBody"])
    _shot("anim_aim2", "--state", 3, "--press", "0.05:G", "--gun", 2, "--faceai", "--aimhold", "--skip", 120, "--noui")
    d = _shot.last[1]["ualBody"]
    check(d[10] == 0 and d[4] < 0.02, "aiming: both hands on the rifle, the right on its grip", d)
    _shot("anim_rt", "--track", 4, "--state", 3, "--press", "0.05:G", "--gun", 2, "--skip", 40, "--noui", "--rt", 3)
    if _shot.last[1].get("rtAvail"):
        check(_shot.last[1]["ualBody"][11] > 0, "ray traced: the body itself casts the shadow, not the gun alone", _shot.last[1]["ualBody"])
    _shot("anim_old", "--track", 4, "--state", 3, "--onfoot", "--noeyes", "--oldbody", "--skip", 30)
    check(_shot.last[1]["ualBody"][0] == 0, "--oldbody: the old body", _shot.last[1]["ualBody"])


@test
def on_foot_you_move_like_a_person():
    """3.6.10.64 (the user: the player feels super clanky): feet set on the ground under them, and footsteps that sound like
    the ground (made in gunsfx.h: hard, grass, sand or snow, water, a car's roof), dust off loose ground. 3.9.0 (the user:
    "our movement is from 1998", make it feel like Narrow One): at running speed in a tenth of a second, stopped as fast,
    a reversal straight back with no plant. --oldmove keeps the 3.6.10.64 run-up, stop, plant and arcing turn to compare."""
    d = sim(*FOOT, "--holdat", "0.8:W:2.0", seconds=4.5)
    t90, stop = d["footFeel"][0], d["footFeel"][1]
    between(t90, 0.03, 0.15, "at nine-tenths of running speed at once (s)")
    between(stop, 0.03, 0.15, "and stopped at once (s)")
    check(d["footSteps"][0] >= 5 and sum(d["footSteps"][1:]) == 0, "footsteps on the road: hard ground", d["footSteps"])
    r = sim(*FOOT, "--holdat", "0.8:W:2.0", "--holdat", "2.8:S:1.0", seconds=4.5)
    check(r["footFeel"][4] == 0, "turned right round at a run: straight back, no plant", r["footFeel"])
    o = sim(*FOOT, "--oldmove", "--holdat", "0.8:W:2.0", seconds=4.5)
    between(o["footFeel"][0], 0.18, 0.40, "--oldmove: the old run-up (s)")
    t = sim(*FOOT, "--oldmove", "--holdat", "0.8:W:3.0", "--holdat", "1.8:D:1.0", seconds=4.5)
    check(0.05 < t["footFeel"][2] <= 0.21 and t["footFeel"][5] > 0.2, "--oldmove: a turn at a run arcs round, the body leaning in", t["footFeel"])
    g = sim("--track", 1, "--state", 3, "--mode", 1, "--press", "0.05:G", "--holdat", "0.8:A:7", "--hold", "Left Shift", seconds=8)
    check(g["footSteps"][1] >= 2 and g["footDust"] >= 1, "off the road: grass underfoot, and a sprint kicks up a little dust", (g["footSteps"], g["footDust"]))
    check(g["footPlant"][0] > 20 and g["footPlant"][1] < 0.46, "the feet are set on the ground under them", g["footPlant"])
    dust = sim("--trackfile", os.path.join(ROOT, "tracks", "dust-bowl.fcft"), "--state", 3, "--mode", 1, "--press", "0.05:G", "--holdat", "0.8:A:7", "--hold", "Left Shift", seconds=8)
    check(dust["footSteps"][2] >= 2, "the desert is sand underfoot off the road", dust["footSteps"])
    c = sim(*FOOT, "--holdat", "0.5:D:1.0", "--holdat", "1.0:Space", "--holdat", "1.6:W:1.0", seconds=3)
    check(c["fMantles"] == 1 and c["footSteps"][4] >= 1, "up on a car: its roof rings underfoot", (c["fMantles"], c["footSteps"]))
    import tempfile, wave, struct
    w = tempfile.mkdtemp(); subprocess.run([BIN, "--gunsounds", w], capture_output=True, timeout=60)
    for n in ("hard", "grass", "sand", "water", "metal"):
        for v in ("", "2"):
            f = os.path.join(w, "step_%s%s.wav" % (n, v)); ok = os.path.exists(f)
            if ok: x = wave.open(f); ok = x.getnframes() > 1000 and max(abs(q) for q in struct.unpack("<%dh" % x.getnframes(), x.readframes(x.getnframes()))) > 8000
            check(ok, "a footstep on %s (%s), made and heard" % (n, v or "1"), None)


@test
def character_model_poses_are_sound():
    d = sim(*FOOT, seconds=0.5)
    check(d["poseParts"] == 6 and d["poseTris"] < 4000, "the body: six rigid parts, well inside the 360's budget", (d["poseParts"], d["poseTris"]))
    check(d["poseChecked"] >= 1000 and d["poseBad"] == 0, "every pose (each gun; stand, run, sprint, crouch, air, land, slide, mantle, roll, down, cheer, ADS) has sound numbers", (d["poseChecked"], d["poseBad"]))
    check(d["poseHandErr"] < 0.05, "the hands are on the gun in every two-handed pose (m)", d["poseHandErr"])
    # 3.6.10.24 a reload you can watch: the left hand's way from the fore-end to the magazine, the belt and back
    check(d["reloadPoses"] >= 300 and d["reloadReach"] < 0.09, "in every gun's reload (standing, crouched, running) the left hand reaches where it is going (m short at most)", (d["reloadPoses"], d["reloadReach"]))
    check(d["reloadBelt"] < 0.03 and d["reloadWell"] < 0.04, "it comes to the pouches on the belt, and to the magazine in the gun (m, the worst gun)", (d["reloadBelt"], d["reloadWell"]))
    check(d["poseLegTurn"] < 3.2, "2.9.9.26 no leg turned more than half round (a crouch swung one a whole turn)", d["poseLegTurn"])


@test
def guns_lock_on_and_hurt_the_racers():
    base = sim("--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--faceai", seconds=1.5)
    check(base["aiMinHp"] == 100.0 and base["footShots"] == 0 and base["lock"] == -1, "nothing is locked or hit before the trigger is pulled", (base["aiMinHp"], base["lock"]))
    for gun, name, shots in ((1, "pistol", 3), (2, "rifle", 2), (3, "SMG", 8), (4, "shotgun", 1), (5, "launcher", 1)):
        d = sim("--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--hold", "F", "--faceai", "--gun", gun, seconds=1.5)
        check(d["footShots"] >= shots, "%s: holding fire keeps shooting" % name, d["footShots"])
        check(d["aiMinHp"] < 100 or d["aiDead"] > 0, "%s: the racer it locked on to is hurt" % name, (d["aiMinHp"], d["aiDead"]))
    d = sim("--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--hold", "F", "--faceai", "--gun", 4, seconds=4)
    check(d["wrecks"] >= 1, "enough of it wrecks the car (2.9.2: it is back on the road, whole, soon after)", (d["aiDead"], d["wrecks"]))


@test
def reloads_take_their_time_and_refill_the_magazine():
    """2.7: each gun has a magazine. Run it dry and it clicks and reloads by itself, in the gun's own time (pistol 0.85 s,
    SMG 1.3 s), then fires on; R reloads a part-used one early; a shotgun loads shell by shell, and a shot cuts that short."""
    for gun, t, mag in ((1, 0.85, 12), (3, 1.30, 30)):
        d = sim("--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--hold", "F", "--faceai", "--gun", gun, seconds=9)
        check(d["dryClicks"] >= 1 and d["reloadsDone"] >= 1, "gun %d: emptied, it clicked and reloaded by itself" % gun, (d["dryClicks"], d["reloadsDone"]))
        between(d["reloadTook"], t, t + 0.05, "gun %d: the reload took its time" % gun)
        check(d["footShots"] > mag, "gun %d: and it fired on after it" % gun, d["footShots"])
    aim = ("--track", 0, "--state", 3, "--onfoot", "--ads", "--aimat", -400, 30, -100, "--gun", 2)
    d = sim(*aim, "--press", "1.5:R", seconds=3.4)
    check(d["reloadsDone"] == 1 and d["dryClicks"] == 0, "R reloads a rifle before it is empty", (d["reloadsDone"], d["dryClicks"]))
    between(d["reloadTook"], 1.6, 1.65, "a rifle's reload (2.9.9.30 the AK's, 1.6 s)")
    d = sim(*aim, seconds=1.0)
    check(d["meMag"] < 30, "firing takes rounds out of the AK's 30-round magazine", d["meMag"])
    full = sim(*aim, "--press", "1.5:R", seconds=3.4)
    check(full["meMag"] + full["meReserve"] == d["meMag"] + d["meReserve"] - (full["footShots"] - d["footShots"]), "a reload moves rounds from what you carry into the gun, none lost", (full["meMag"], full["meReserve"], d["meMag"], d["meReserve"]))
    d = sim("--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--hold", "F", "--faceai", "--gun", 4, seconds=9)
    check(d["dryClicks"] >= 1 and d["footShots"] > 6, "the shotgun: emptied, a shell goes in and the trigger fires it", (d["dryClicks"], d["footShots"]))


@test
def quick_swaps_and_the_last_weapon():
    """2.7: 1-5 pick a gun, Q goes back to the last; a swap takes a quarter of a second, and drops a reload under way."""
    d = sim("--track", 0, "--state", 3, "--onfoot", "--keys", 6, "--press", "1:3", seconds=2)
    check(d["gun"] == 3 and d["swapsDone"] == 1, "3 picks the SMG", (d["gun"], d["swapsDone"]))
    between(d["swapTook"], 0.25, 0.27, "the swap")
    first = sim("--track", 0, "--state", 3, "--onfoot", "--keys", 6, seconds=0.5)["gun"]
    d = sim("--track", 0, "--state", 3, "--onfoot", "--keys", 6, "--press", "1:3", "--press", "1.5:Q", seconds=2)
    check(d["gun"] == first and first != 3 and d["swapsDone"] == 2, "Q: straight back to the gun before", (first, d["gun"], d["swapsDone"]))
    d = sim("--track", 0, "--state", 3, "--onfoot", "--keys", 6, "--press", "1:1", seconds=2)
    check(d["gun"] == 1, "1 is the pistol", d["gun"])
    d = sim("--track", 0, "--state", 3, "--onfoot", "--ads", "--aimat", -400, 30, -100, "--gun", 3, "--keys", 6, "--press", "1.2:R", "--press", "1.5:1", seconds=3)
    check(d["meReloads"] == 1 and d["reloadsDone"] == 0 and d["gun"] == 1, "a swap cancels the reload", (d["meReloads"], d["reloadsDone"], d["gun"]))


@test
def rarity_tiers_on_the_guns_lying_about():
    """2.7: guns on the ground come common to legendary (grey, green, blue, purple, gold), a little better each tier.
    The roll is a hash of where they lie: the same every run for a seed, and the race is untouched."""
    spec = [r.split("|") for r in sim("--track", 0, "--state", 3, seconds=0.2)["rarSpec"].split(";")]
    check([r[0] for r in spec] == ["COMMON", "UNCOMMON", "RARE", "EPIC", "LEGENDARY"], "five tiers", [r[0] for r in spec])
    cols = [tuple(float(v) for v in r[1].split(",")) for r in spec]
    grey, green, blue, purple, gold = cols
    check(abs(grey[0] - grey[1]) < 0.05 and abs(grey[1] - grey[2]) < 0.05, "common is grey", grey)
    check(green[1] > green[0] + 0.3 and green[1] > green[2] + 0.3, "uncommon is green", green)
    check(blue[2] > blue[0] + 0.3 and blue[2] > blue[1], "rare is blue", blue)
    check(purple[0] > purple[1] + 0.2 and purple[2] > purple[1] + 0.2, "epic is purple", purple)
    check(gold[0] > 0.9 and gold[1] > 0.6 and gold[2] < 0.3, "legendary is gold", gold)
    dmg, spread, rel = [float(r[2]) for r in spec], [float(r[3]) for r in spec], [float(r[4]) for r in spec]
    check(dmg[0] == 1 and all(dmg[i] < dmg[i + 1] for i in range(4)) and dmg[4] <= 1.3, "each tier hits a little harder", dmg)
    check(all(spread[i] > spread[i + 1] for i in range(4)) and all(rel[i] > rel[i + 1] for i in range(4)), "and is steadier and quicker to reload", (spread, rel))
    a = sim(*SHOW, "--seed", 7, seconds=3); b = sim(*SHOW, "--seed", 7, seconds=3); c = sim(*SHOW, "--seed", 8, seconds=3)
    tiers = lambda d: [tuple(int(v) for v in x.split(":")) for x in d["dropRar"].split(";")]
    check(a["dropRar"] == b["dropRar"] and len(tiers(a)) == 12, "the same seed, the same tiers", (a["dropRar"], b["dropRar"]))
    check(all(r == 0 for k, r in tiers(a) if k >= 7), "medkits and armour have no tier", a["dropRar"])   # (3.6.10.70 7 and up: kind 6 is the sniper rifle since 2.9.9.29, and may have a tier; it had drawn none till now)
    check(a["x"] == b["x"] and a["z"] == b["z"], "and the same drive", (a["x"], b["x"]))
    allt = set()
    for t in range(4):
        d = sim("--track", t, "--state", 3, seconds=0.2)
        guns = [(k, r) for k, r in tiers(d) if k < 6]
        check(3 <= len(guns) <= 6 and len(tiers(d)) > 10, "track %d: ammunition and medkits, and (3.6.10.53) a few guns among them" % t, d["dropRar"])
    for sd in range(7, 15):
        allt |= {r for k, r in tiers(sim(*SHOW, "--seed", sd, seconds=0.5)) if k < 6}
    check(len(allt) >= 4, "the tiers turn up", sorted(allt))


@test
def bots_reload_too():
    """2.7: the computer's fighters use the same magazines: they reload when they run dry and top up when nobody is in sight."""
    d = sim(*SHOW, "--sdplace", 7, seconds=150)
    check(d["botReloads"] >= 2, "the bots reloaded", d["botReloads"])
    check(d["shdPhase"] >= 3, "and still fought it out", d["shdPhase"])


@test
def guns_need_keys():
    for keys, gun, name in ((0, 0, "fists"), (1, 1, "the pistol"), (2, 2, "the rifle"), (4, 4, "the shotgun"), (5, 5, "the launcher")):
        d = sim(*FOOT, "--keys", keys, seconds=1)
        check(d["gun"] == gun, "%d keys found: the best you carry is %s" % (keys, name), d["gun"])
    d = sim(*SHOW[:-4], "--keys", 1, "--sdsite", 0.3, "--footai", seconds=prep_at() + 19)
    check(d["shdPhase"] == 2 and all(f["gun"] <= 1 for f in fighters(d)), "one key: nobody can pick a gun up off the ground", d["fighters"])
    d = sim(*SHOW, "--footai", seconds=prep_at() + 19)
    check(max(f["gun"] for f in fighters(d)) >= 3, "five keys: the guns on the ground can be taken", d["fighters"])


@test
def showdown_is_for_the_top_three():
    d = sim(*SHOW, "--sdplace", 6, seconds=3)
    check(d["state"] == 3 and d["shdPhase"] == 1 and d["shdSpectate"] == 1 and d["onFoot"] == 0, "sixth place: no place in it, but you watch", (d["state"], d["shdPhase"], d["shdSpectate"]))
    for place, armour in ((1, 50), (2, 25), (3, 0), (5, 0)):
        d = sim(*SHOW, "--sdplace", place, seconds=3)
        check(d["shdPhase"] == 1 and d["onFoot"] == 0 and d["armour"][0] == armour, "place %d: off to the ring, with %d armour waiting" % (place, armour), (d["shdPhase"], d["armour"]))


@test
def showdown_without_you_is_fought_by_the_five_who_beat_you():
    d = sim(*SHOW, "--sdplace", 7, seconds=150)
    feet = [f.split("|") for f in d["fighters"].split(";")]
    check(d["shdSpectate"] == 1 and len(feet) == 5 and all(f[0] == "1" for f in feet), "seventh: five computer-driven fighters, and you watching", d["fighters"])
    check(d["shdPhase"] >= 3 and sum(f[1] == "1" for f in feet) < 5, "they fight it out among themselves", (d["shdPhase"], d["fighters"]))


@test
def showdown_drive_to_the_ring_then_countdown_then_fight():
    t = prep_at()
    d = sim(*SHOW, seconds=3)
    check(d["shdPhase"] == 1 and d["onFoot"] == 0 and d["drops"] == 12 and d["aiDead"] == 5, "over the line: still driving, the pick-ups are down, the five who missed the cut are gone", (d["shdPhase"], d["onFoot"], d["drops"], d["aiDead"]))
    start = (d["x"], d["z"])
    d = sim(*SHOW, "--hold", "F", "--faceai", seconds=t + 19)
    fs = fighters(d)
    check(d["shdPhase"] == 2 and all(f["on"] for f in fs) and math.hypot(d["x"] - start[0], d["z"] - start[1]) > 200, "all five have driven to the ring and are out of their cars", (d["shdPhase"], d["fighters"]))
    check(d["footShots"] == 0 and all(f["hp"] == 100 for f in fs), "the countdown: nobody can shoot yet, so nobody is hurt", (d["footShots"], d["fighters"]))
    check(sum(f["gun"] > 1 for f in fs[1:]) >= 1 and d["dropsBack"] >= 1, "the others have fetched guns, and what was taken has started to come back", (d["fighters"], d["dropsBack"]))
    between(d["shdRing"], 51.9, 52.1, "the ring waits at full size")
    d = sim(*SHOW, "--hold", "F", seconds=t + 20 + 6)
    check(d["shdPhase"] >= 3 and d["footShots"] > 0, "twenty seconds after the last car is in, the guns are live", (d["shdPhase"], d["footShots"]))
    other = sim("--track", 0, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--sdsite", 0.6, seconds=60)
    check(other["shdPhase"] >= 2 and math.hypot(other["x"] - d["x"], other["z"] - d["z"]) > 150, "another race, another place: the ring is somewhere else", (other["x"], other["z"], d["x"], d["z"]))


@test
def showdown_ring_burns_and_closes():
    t = prep_at()
    d = sim(*SHOW, "--hold", "S", seconds=t + 19)
    check(d["walkHp"] == 100, "running off during the countdown costs nothing", d["walkHp"])
    d = sim(*SHOW, "--hold", "S", "--press", "%.1f:R" % (t + 5), "--press", "%.1f:G" % (t + 6), seconds=t + 20 + 40)
    fs = fighters(d)
    check(fs[0]["alive"] == 0 and d["footShots"] == 0, "outside the ring you burn", d["fighters"])
    left = sum(f["alive"] for f in fs)
    check(d["shdRing"] < 50, "the ring closes with time", (d["shdRing"], left))
    check(d["onFoot"] == 1 and d["resets"] == 0, "and there is no resetting or driving out of it", (d["onFoot"], d["resets"]))


@test
def blood_and_the_grenade_launcher():
    t = prep_at()
    # (a player holding the trigger from where they got out hits only whoever strafes into their sights: a handful of
    # hits a round, and none in some rounds. So three rounds, and it is enough that their bullets land in one of them)
    runs = [sim(*SHOW, "--hold", "F", "--faceai", "--gun", 3, "--seed", sd, seconds=t + 20 + 5) for sd in (1, 2, 3)]
    check(sum(d["footHits"] for d in runs) > 0 and all(d["splats"] > 0 for d in runs), "bullets draw blood: it is left on the ground", [(d["footHits"], d["splats"]) for d in runs])
    d = sim(*SHOW, "--footai", "--gun", 5, seconds=t + 20 + 12)
    fs = fighters(d)
    check(d["gibs"] >= 1 and sum(1 for f in fs if not f["alive"]) >= d["gibs"], "a rocket landing beside someone kills them outright and leaves pieces", (d["gibs"], d["fighters"]))


@test
def a_quake_2_level_through_a_shop_portal():
    """3.9.9 (the user: "walk up to a shop and have a mini portal that takes you into a quake 2 single player level").
    A Quake 2 map read at run time from your own Quake 2 (never shipped): here a tiny one made from nothing by
    tools/make_q2_test.py, in a .pak as a real one is. Walked into through the first shop's door: you are at its start;
    its step walked up, its block jumped onto; the portal behind you brings you back to the shop."""
    import tempfile
    q = tempfile.mkdtemp(); subprocess.run([sys.executable, os.path.join(ROOT, "tools", "make_q2_test.py"), q], check=True, capture_output=True)
    Q = ("--q2", q, "--q2map", "test")
    s = sim("--track", 4, "--state", 3, seconds=0.1)["shopDoors"]
    d = sim("--track", 4, "--state", 3, "--press", "0.05:G", *Q, "--footat", s[3], s[5] - 2.0 * s[7], math.atan2(s[6], s[7]), "--holdat", "0.6:W:1.6", seconds=3.5)
    check(d["q2"][0] == 1 and d["q2"][1] >= 20 and d["q2"][3] == 2 and d["q2"][4] == 1 and d["q2"][6] == 1 and d["mePos"][1] < -1990,
          "into the shop's door: through its portal, into the level (loaded, faces, textures, in)", (d["q2"], d["mePos"]))
    run = lambda secs, *a: sim("--track", 0, "--state", 3, "--press", "0.05:G", *Q, "--q2go", *a, seconds=secs)
    d = run(1.6, "--holdat", "0.6:W:0.75")
    check(abs(d["mePos"][1] - (-2000 + 12 / 32)) < 0.05, "its step: walked up", d["mePos"])
    d = run(4, "--holdat", "0.6:W:1.4", "--holdat", "1.62:SPACE:0.15")
    check(abs(d["mePos"][1] - (-2000 + 36 / 32)) < 0.05, "its block: jumped onto", d["mePos"])
    d = run(3, "--holdat", "0.6:S:1.2")
    check(d["q2"][5] == 1 and d["q2"][6] == 0 and d["mePos"][1] > -100, "the portal behind you: back out at the shop", (d["q2"], d["mePos"]))
    # 3.9.10 (the user: "i dont want to hunt for it"): a column of light over the portal shop, from the start of the race; none
    # when there is no Quake 2 (no portal that goes nowhere)
    d = sim("--track", 0, "--state", 3, *Q, seconds=2); n = sim("--track", 0, "--state", 3, seconds=2)
    check(d["q2parts"][5] > 50 and n["q2parts"][5] == 0, "a beacon over the portal shop, only with a Quake 2", (d["q2parts"], n["q2parts"]))
    # 3.9.10 its moving parts and its water: a door rises as you come to it; a button opens the door it names; a locked
    # door stays shut; a lift carries you up; in its water you swim, rising with jump held
    at = lambda secs, x, z, yaw, *a: sim("--track", 0, "--state", 3, "--press", "0.05:G", *Q, "--q2at", x, z, yaw, *a, seconds=secs)
    d = at(3, -3, 0, -1.5708, "--holdat", "0.6:W:2.2")
    check(d["q2parts"][0] == 5 and d["q2parts"][1] >= 1 and d["mePos"][0] < -7, "a door: up as you come to it, and through", (d["q2parts"], d["mePos"]))
    d = at(4, 0, -9, 3.14159, "--holdat", "0.6:W:2")
    check(d["q2parts"][2] >= 1 and d["q2parts"][1] >= 1, "a button: walked into, it opens the door it names", d["q2parts"])
    d = at(4, 11.5, 0, 1.5708, "--holdat", "0.6:W:2")
    check(d["q2parts"][1] == 0 and d["mePos"][0] < 13.1, "a locked door: shut, and you stop at it", (d["q2parts"], d["mePos"]))
    d = at(5, -8.4, 8.4, 0)
    check(abs(d["mePos"][1] - (-2000 + 96 / 32)) < 0.1, "a lift: stood on, it carries you up", d["mePos"])
    # 3.9.15 (the user: "completely wrong textures": rainbow noise) a map never lit has no light lump; each face's light offset,
    # 0, then pointed at the file's start and its entity text was drawn as light. Now only light inside the lump is read
    src = open(os.path.join(ROOT, "src", "engine", "q2level.h")).read()
    check("<= L[7].len" in src and "vB > 0.0 && vB < 0.99" in src, "a map never lit: no light read from outside the light lump, evenly lit instead", "q2level.h")
    d = at(2, 10, 12, 0); dn = at(2.2, 10, 12, 0, "--holdat", "0.6:C:1.5"); up = at(3.4, 10, 12, 0, "--holdat", "0.6:C:1.5", "--holdat", "2.2:SPACE:1.2")
    check(d["q2parts"][3] == 1 and d["q2parts"][4] == 1 and dn["mePos"][1] < d["mePos"][1] - 0.25 and up["mePos"][1] > dn["mePos"][1] + 0.25,
          "its water: swimming, down with crouch, back up with jump", (d["q2parts"], d["mePos"], dn["mePos"], up["mePos"]))


@test
def rocks_are_solid_and_climbed():
    """3.9.8 (the user: "I want the player to traverse the world properly and jump up on rocks"). The rocks and the trees'
    trunks are solid on foot (the triangle collider, world.h ctFloor and ctPush): walking into a rock about a metre tall
    stops you at its side; a jump at it climbs onto it and you stand on top."""
    d = sim("--track", 0, "--state", 3, seconds=0.1); c = d["colTris"]
    check(c[0] > 5000 and c[3] - c[4] > 0.85, "the collider has the rocks and trunks, and a lone rock about a metre tall to climb", c)
    x, z, top, g = c[1], c[2], c[3], c[4]   # (colTris: triangles, the rock's x z, its top, the ground round it)
    walk = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", x - 4, z, 1.5708, "--holdat", "0.6:W:2.4", seconds=3.5)
    wx, wy, wz = walk["mePos"]
    check(wx < x and math.hypot(wx - x, wz - z) > 0.6 and wy < g + 0.3, "walked into it: stopped at its side, still on the ground", (walk["mePos"], x, z, g))
    up = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", x - 4, z, 1.5708, "--holdat", "0.6:W:0.9", "--holdat", "1.05:SPACE:0.15", seconds=3.5)
    ux, uy, uz = up["mePos"]
    check(uy > top - 0.45 and math.hypot(ux - x, uz - z) < 0.9, "a jump at it: up onto it, standing on top", (up["mePos"], x, z, top))


@test
def everything_solid_looking_is_solid():
    """3.9.12 (the user: collision everywhere). Every solid thing the world draws is solid on foot: the houses' pitched roofs,
    their steps and bays, lamp posts, sea walls, wreckage (the triangle collider takes the props' triangles; leaves and
    plants are walked through). --colprobe casts tens of thousands of level rays at knee and chest height round you on
    three tracks; none may pass through something drawn and solid-looking. A push in the fullest cell of the collider
    stays quick."""
    for t in (0, 3, 4):
        d = sim("--track", t, "--state", 3, "--colprobe", seconds=0.3); c = d["colProbe"]   # (rays, met something drawn, walked through, the fullest cell)
        check(c[0] > 30000 and c[1] > 1000 and c[2] == 0 and d["colTris"][0] > 150000, "track %d: nothing solid-looking walked through" % t, (c, d["colTris"][0]))


@test
def physics_objects_get_knocked_about():
    """3.9.13 (the user: physics objects). Bins, crates, cones and oil drums stand about the town (physobj.h: rigid boxes with
    mass and turn, on the ground and the collider's floors, asleep once settled). Driven into, each kind is thrown well
    clear and the car only slows a little; walked into on foot, it is shoved along and a cone, a bin or a drum goes over;
    left alone, nothing moves."""
    d = sim("--track", 0, "--state", 3, seconds=3); p = d["phys"]   # (how many, awake, moved, toppled, car hits, shoves, blasts, shots, the first's x y z, how far it went)
    check(p[0] > 100 and p[1] == 0 and p[2] == 0 and p[3] == 0, "placed round the town, standing still", p)
    for k in range(4):
        d = sim("--track", 0, "--state", 3, "--physat", -494.6, -196.3, k, "--holdat", "0.2:W:2.2", seconds=9); p = d["phys"]
        check(p[4] >= 1 and p[11] > 10 and p[1] == 0, "kind %d: driven into, thrown clear, and settled again" % k, p)
        d = sim("--track", 0, "--state", 3, "--physat", -482.0, -190.3, k, "--press", "0.05:G", "--footat", -486, -190.3, 1.5708, "--holdat", "0.6:W:2.5", seconds=4); p = d["phys"]
        check(p[5] >= 1 and p[11] > 1.5 and p[4] == 0, "kind %d: walked into, shoved along" % k, p)
    # 6.2 the towers' open floors are stocked with them, some stacked: they stand still, and when the lower one is shoved away the one on it comes down
    n, mv, x, y, z, _ = sim("--track", 0, "--state", 3, seconds=3)["towerStock"]; check(n > 40 and mv == 0, "crates and drums up the towers, standing still", (n, mv))
    t = None
    for dx, dz, yaw in ((-2.2, 0, 1.5708), (0, -2.2, 0), (2.2, 0, -1.5708), (0, 2.2, 3.1416)):   # (from whichever side is clear)
        t = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", x + dx, z + dz, yaw, "--footy", y - 0.4, "--holdat", "0.6:W:6", seconds=9)["towerStock"]
        if t[1] >= 2 and t[5] < -0.5: break
    check(t[1] >= 2 and t[5] < -0.5, "a stack shoved: both moved, and the top one came down", t)


@test
def four_jetski_tracks():
    """4.4 (the user's goal: "7 good car racing tracks, 4 good jetski tracks"). Marine Mayhem and three more, each its own
    kind of water: Storm Point (open sea, big swells round a headland, a storm), Coral Lagoon (a shallow lagoon: sandbars,
    reefs, islets) and Harbour Dash (after dark: canals dug through the city). Each about a jetski's minute and a half a
    lap; the autopilot finishes each race, nothing stuck on a jump's end."""
    for f, kind in (("storm-point", "storm"), ("coral-lagoon", "lagoon"), ("harbour-dash", "canals")):
        d = sim("--trackfile", os.path.join(ROOT, "tracks", f + ".fcft"), "--state", 3, "--auto", seconds=400)
        check(1300 < d["trackLen"] < 2000 and d["finished"] == 1 and d["seaJumps"][2] <= 1, "%s (%s): a jetski lap's length, raced to the finish" % (f, kind), (d["trackLen"], d["finished"], d["seaJumps"]))


@test
def jetski_jumps_stand_out_of_the_water_and_on_sand_bars():
    """4.2 (the user: "the jump wasnt working when placed on a sand bar ... they sit too low in the water and only the end tip
    is exposed"). On a water track every jump is the jetski's: its foot its depth under the calm water (or on the sand of a
    bar), its lip its full height above that. Marine Mayhem with twelve jumps on its line: each foot under the water, each
    lip out of it by the jump's height, and the autopilot flies off them; and jumps across the narrows' sand bar are the
    jetski's too (they were road ramps there, which a jetski never rides)."""
    import tempfile
    src = open(os.path.join(ROOT, "tracks", "marine-mayhem.fcft")).read()
    tmp = tempfile.mkdtemp()
    on = os.path.join(tmp, "mm-on.fcft"); open(on, "w").write(src + "".join("jump %.2f 0 length 14 height 3 depth 0.3\n" % f for f in (0.05, 0.2, 0.36, 0.52, 0.68, 0.84)))
    bar = os.path.join(tmp, "mm-bar.fcft"); open(bar, "w").write(src + "".join("jump 0.86 %d length 14 height 3 depth 0.3\n" % l for l in (26, 30, 34, -6, -10)))
    d = sim("--trackfile", on, "--state", 3, "--auto", seconds=60)
    r = d["seaRamps"]
    check(len(r) == 6 and all(abs(q[2] + 0.3) < 0.01 and abs(q[2] + q[3] - 2.7) < 0.01 for q in r), "each foot 0.3 m under the water, each lip 2.7 m out of it", r)
    check(d["seaJumps"][1] > 0 and d["jskiAirs"] >= 3 and d["seaJumps"][2] <= 1, "the autopilot rides up them and flies off (one clipped side at most: they stand out of the water now)", (d["seaJumps"], d["jskiAirs"]))
    b = sim("--trackfile", bar, "--state", 3, seconds=0.3)["seaRamps"]
    check(len(b) == 5 and any(q[4] > -0.6 for q in b), "jumps on the sand bar are the jetski's too", b)


@test
def every_building_has_a_ground_floor_to_walk_into():
    """4.4 (the user: "interiors for every building"). Every building that isn't a row of shops gets a ground floor you can
    walk into (world.h walkInsBuild): an office or a block of flats a lobby, a warehouse a hall, from the interiors made
    by tools/interiors/make_shops.py. A doorway is cut in its street face, its ground box is cut into walls round the
    room, and the room is lit, solid on foot and a zone (indoors to the shaders and the sound). Walk in through the door:
    you are inside, on its floor, and it sounds like a room."""
    d = sim("--track", 0, "--state", 3, seconds=0.2); w = d["walkIns"]
    check(w[0] + d["towers"][0] >= 60 and w[0] >= 1, "dozens of lobbies in town", (w, d["towers"]))
    check(d["indoorZones"] >= d["shopRooms"] + w[0] + w[1], "each a room to the shaders", (d["indoorZones"], d["shopRooms"], w))
    x, y, z, ix, iz = w[2:7]
    r = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", x - ix * 3, z - iz * 3, math.atan2(ix, iz), "--footy", y, "--holdat", "0.6:W:5", seconds=6)
    px, py, pz = r["mePos"]; inside = (px - x) * ix + (pz - z) * iz
    check(inside > 1.0 and abs(py - y) < 0.4, "walked in through its door: inside, on its floor", (r["mePos"], w))
    check(r["acoustics"][0] == 2, "and it sounds like a room", r["acoustics"])


@test
def render_lobbies_have_light_probes():
    """4.4 (the user: light probes, bounce on Medium and High). Each room near the camera has four probes (scene.h
    bakeProbes): what its lamps' light, bounced off its floor, walls and ceiling, looks like in six directions, and how
    much sky shows through its front. The shaders light the room's surfaces from them (the ray tracer's bounce, on
    High, takes over). Inside a lobby: probes made, some bounce in them, the picture lit."""
    d = sim("--track", 0, "--state", 3, seconds=0.2); x, y, z, ix, iz = d["walkIns"][2:7]
    cam = (x + ix * 0.8, y + 1.6, z + iz * 0.8, x + ix * 6, y + 1.0, z + iz * 6)
    _shot("lobby_probes", "--track", 0, "--state", 3, "--noui", "--qual", 2, "--frames", 8, "--cam", *cam); p = _shot.last[1]["probes"]
    check(p[0] >= 4 and p[1] > 0.01, "probes round the room, with the lamps' bounce in them", p)


@test
def sound_takes_on_the_place_you_are_in():
    """4.4 the sound engine: where you stand is sounded out with rays from your ear (foot.h acoustics) and the mixer's
    reverb and echo follow it (audio.h verb): a shop a short bright room, the undersea tunnel a long hall, a street between
    buildings a slap of echo, open ground dry. A shot from behind a building comes through quieter and muffled."""
    import wave, struct
    def tail(kind):
        f = os.path.join(tempfile.gettempdir(), "fcf_room%d.wav" % kind)
        subprocess.run([BIN, "--wav", f, "3"], env=dict(os.environ, FCF_ROOM=str(kind)), capture_output=True, timeout=60)
        w = wave.open(f); n = w.getnframes(); sr = w.getframerate(); d = struct.unpack("<%dh" % (n * 2), w.readframes(n))
        def rms(a, b): q = d[int(a * sr) * 2:int(b * sr) * 2]; return (sum(x * x for x in q) / max(1, len(q))) ** 0.5
        return rms(0.5, 0.53), rms(0.6, 0.9), rms(1.2, 1.8)
    o, r, t = tail(0), tail(2), tail(3)
    check(o[0] > 1000 and abs(o[0] - t[0]) < o[0] * 0.2, "the same click in each place", (o, r, t))
    check(t[1] > r[1] > o[1] * 3 and t[2] > 10 and r[2] < 5, "a tunnel rings on past a second, a room briefly, the open hardly at all", (o, r, t))
    at = lambda *a: sim("--track", a[0], "--state", 3, *a[1:], seconds=1)["acoustics"]
    street = at(0, "--press", "0.05:G", "--footat", 27.4, -467.85, 0)
    shop = at(0, "--press", "0.05:G", "--footat", -176.78, -382.70, 0, "--footy", 10.62)
    tube = at(4, "--mode", 1, "--press", "0.05:G", "--footat", -32, -467, 0, "--footy", -19)
    check(street[0] == 1 and street[4] > 0.1 and street[5] >= 4, "between buildings: a street that echoes", street)
    check(shop[0] == 2, "in a shop: a small room", shop)
    check(tube[0] == 3 and tube[2] > 1.2 and tube[7] == 1, "in the undersea tunnel: a long hall under a roof", tube)
    al = json.loads(subprocess.run([BIN, "--sim", "--track", "0", "--state", "3", "--seconds", "0.1"], capture_output=True, text=True, env=dict(os.environ, FCF_TOWERS_ALL="1")).stdout.strip().splitlines()[-1])["towersAll"]
    x, y, z, ix, iz, N, A, D = [t for t in al if t[5] >= 6][0][:8]; me = ("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", x - ix * 4, z - iz * 4, 0)   # (6.1 before a tall block: a shot from behind it, and one along its front)
    hid = sim(*me, "--sndat", x + ix * (D + 6), y + 1.5, z + iz * (D + 6), seconds=1)["sndOccluded"]
    seen = sim(*me, "--sndat", x - ix * 4 + iz * 9, y + 1.5, z - iz * 4 - ix * 9, seconds=1)["sndOccluded"]
    check(hid == 1 and seen == 0, "a shot behind the building muffled, one down the street not", (hid, seen))


@test
def quake2_monsters_items_and_single_player():
    """4.6 (the user: "load all the q2 objects and enemies in a single player mode"). q2mon.h reads a Quake 2 map's
    monsters, items and barrels with their .md2 models and .pcx skins (tools/make_q2_test.py makes a map and box models in
    those formats: the soldier is skipped there by its skill flag, as on medium). The monsters wake and fight you; yours
    kill them; items are picked up by walking over them; killed there, you come back at the level's start."""
    q = tempfile.mkdtemp(); subprocess.run([sys.executable, os.path.join(ROOT, "tools", "make_q2_test.py"), q], check=True, capture_output=True)
    Q = ("--q2", q, "--q2map", "fight")
    d = sim("--track", 0, "--state", 3, "--press", "0.05:G", *Q, "--q2go", seconds=12); m = d["q2mon"]   # (monsters, alive, after you, killed, items, taken, barrels, shots at you, hits, models, skins, tris, single player)
    check(m[0] == 2 and m[4] == 2 and m[6] == 1 and m[9] == 5, "two monsters (one left out on medium), two items, a barrel, five models read", m)
    check(m[2] >= 1 and m[7] >= 2 and m[8] >= 1, "they see you, fire at you and hit you", m)
    d = sim("--track", 0, "--state", 3, "--press", "0.05:G", *Q, "--q2at", -6, -3, -2.07, "--gun", 4, "--holdat", "1:F:8", seconds=10)
    check(d["q2mon"][3] >= 1, "your shotgun kills the soldier", d["q2mon"])
    d = sim("--track", 0, "--state", 3, "--press", "0.05:G", *Q, "--q2at", 2, -5, 0, seconds=2)
    check(d["q2mon"][5] == 1, "walked over, the shotgun is picked up", d["q2mon"])
    d = sim("--track", 0, "--state", 3, "--press", "0.05:G", *Q, "--q2go", seconds=30)   # (4.6.1 left standing there, you are killed: back at the level's start, still in it)
    check(d["q2mon"][12] >= 1 and d["q2"][6] == 1 and d["onFoot"] == 1, "killed in the level: back at its start, still in it", (d["q2mon"], d["q2"], d["onFoot"]))


@test
def enemies_find_their_way_up_and_down_ladders():
    """4.4 (enemy AI navigation). nav.h builds a Recast/Detour mesh from the town's real geometry (the ground, the
    buildings, the collider's triangles), with every ladder a two-way link onto its roof. A bot sent from the street to a
    roof climbs the ladder on its way; one sent from the roof to the street climbs down it."""
    L = sim("--track", 2, "--state", 3, seconds=0.2)["ladders"]; lx, lz = L[4], L[5]   # (6.1 the first ladder: the block that had the old one is a tower now, with stairs)
    d = sim("--track", 2, "--state", 3, "--navat", lx, lz, seconds=0.2); n = d["navTest"]   # (polys, ladder links, corners, ladder, end y, roof y, ms)
    check(n[0] > 200 and n[1] >= 1, "a mesh with ladders in it", n)
    check(n[3] >= 0 and abs(n[4] - n[5]) < 1.0, "the way to a roof goes by a ladder and ends on the roof", n)   # (5.2.1 1 m: the mesh's roof by its parapet, now a room stands on it)
    for down in (False, True):
        d = sim("--track", 2, "--state", 3, "--navat", lx, lz, "--navwalk", *(["down"] if down else []), seconds=40)
        w = d["navWalk"]
        check(w[0] == 1 and w[4] < 1.0 and d["botLadders"] >= 1, "the bot " + ("climbs down from the roof to the street" if down else "climbs from the street to the roof"), (w, d["botLadders"]))


@test
def interiors_are_fitted_into_the_shops():
    """4.0 (the user: high quality building interiors, glTF, our own look). The interiors built into the game (src/data/interior_data.h,
    from assets/interiors/*.glb made by tools/interiors) are read at start-up (gltf.h, interior.h): the sample grocer's
    textures go into the façades' array after the walls', its fittings are triangles. The town's builder fits it into
    every shop big enough: its shell's textures over the room, its fittings in place of the made ones, solid on foot."""
    d = sim("--track", 0, "--state", 3, seconds=0.2); i = d["interiors"]   # (read, failed, layers, triangles, shops fitted)
    check(i[0] >= 1 and i[1] == 0 and i[2] >= 8 and i[3] > 1000, "the sample interior read: its textures and fittings", i)
    check(i[4] >= 3 and d["shopRooms"] >= i[4], "fitted into the shops it fits", (i, d["shopRooms"]))
    # 4.0 indoors: every shop room is a room to the shaders (shaders.h indoorK: the sky only through its windows, its own
    # lamps, none of the outside's fog, the eye opened up inside); the 360's compiler is not given it (FCF_GLAPI)
    check(d["indoorZones"] >= d["shopRooms"] + d["walkIns"][0] + d["walkIns"][1] + d["towers"][0], "every shop room is indoors to the shaders (4.4 and every lobby and hall)", (d["indoorZones"], d["shopRooms"], d["walkIns"]))
    src = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check(src.count("#ifdef FCF_GLAPI") >= 6 and "float indoorK(vec3 p)" in src, "indoors: GL only, in the shared shader code", "shaders.h")
    # 4.1 at play, in a shop you can walk into: the stock room's door swings open as you come and you go through; the light
    # switch by the street door turns the room's lamps off; the stock (crates, drums) is placed as physics objects
    p = d["interiorPlay"]   # (doors, opened, switches, toggled, stock)
    check(p[0] >= 1 and p[2] >= 1 and p[4] >= 3 and p[1] == 0 and p[3] == 0, "doors, switches and stock made, shut and untouched", p)
    hx, hy, hz, ax, az, dw = d["interiorDoor"]; nx, nz = -az, ax; mx, mz = hx + ax * dw / 2, hz + az * dw / 2
    sx, sz = mx + nx * 1.7, mz + nz * 1.7   # (1.7 m in front of the door, on the shop side: the side the switch is on)
    sw = d["interiorSwitch"]
    if (sw[0] - mx) * nx + (sw[2] - mz) * nz < 0: sx, sz = mx - nx * 1.7, mz - nz * 1.7
    yaw = math.atan2(mx - sx, mz - sz)
    w = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", sx, sz, yaw, "--footy", hy, "--holdat", "0.6:W:3", seconds=4)
    side0 = (sx - mx) * nx + (sz - mz) * nz; side1 = (w["mePos"][0] - mx) * nx + (w["mePos"][2] - mz) * nz
    check(w["interiorPlay"][1] >= 1 and side0 * side1 < 0 and abs(w["mePos"][1] - hy) < 0.3, "the door opened and you went through it", (w["interiorPlay"], w["mePos"], d["interiorDoor"]))
    w = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", sw[0] - sw[3] * 0.4, sw[2] - sw[4] * 0.4, 0, "--footy", sw[1] - 1.25, seconds=1.5)   # (6.1 its own floor: the first door may be up a tower)
    check(w["interiorPlay"][3] >= 1, "the light switch, walked up to, flicked", (w["interiorPlay"], sw))
    x, y, z, ix, iz = d["interiorAt"]
    w = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", x + ix * 0.3, z + iz * 0.3, math.atan2(ix, iz), "--footy", y, "--holdat", "0.6:W:4", seconds=5)
    wx, wy, wz = w["mePos"]
    check(abs(wy - y) < 0.6 and math.hypot(wx - x, wz - z) < 8, "walked into it: stopped by its fittings, still inside, on its floor", (w["mePos"], d["interiorAt"]))


@test
def render_high_ray_tracing_keeps_its_history():
    """3.9.7 (the user: "high RT is still noisy ... cant be noisy"). Your body is posed and sent to the ray tracer every
    frame; each new mesh used to throw away the denoiser's history (a frame of raw noise), and building it fresh each
    frame stalled the GPU and rewrote every mesh's looks. Now it is refitted in place: forty frames on foot on High, the
    history kept but for the first frames, the body there for the rays."""
    _shot("rt_history", "--track", 0, "--state", 3, "--mode", 0, "--press", "0.05:G", "--rt", 3, "--frames", 40, "--noui")
    d = _shot.last[1]
    if not d.get("rtAvail"): print("      (no ray tracing here: not checked)"); return
    check(d["rtFrames"] >= 30 and d["rtResets"] <= 3 and d["ualBody"][11] > 0, "forty High frames on foot: the history kept, the body traced", (d["rtFrames"], d["rtResets"], d["ualBody"][11]))


@test
def the_rocket_launcher_fires_the_cars_rockets():
    """3.9.6 (the user: "change the grenade launcher to rocket launcher and share car rocket ammo"). The launcher fires a
    rocket, straight and fast, with the old round's blast; on foot it draws on the car's rockets: out of the car with
    three, it is in your hands; three fired on foot leave the car none."""
    f = open(os.path.join(ROOT, "src", "actors", "foot.h")).read(); g = open(os.path.join(ROOT, "src", "actors", "fighter.h")).read()
    check('{ "ROCKET",' in g and "to * ROCKET_V, ROCKET_LIFE" in f and "s.v.y -= 14.0f * dt" not in f, "a rocket, flying straight")
    d = sim("--track", 0, "--state", 3, "--mode", 0, "--rockets", 3, "--press", "0.05:G", "--faceai", seconds=1.5)
    check(d["gun"] == 5 and d["ammo"] == 3, "out of the car with three rockets: the launcher in your hands", (d["gun"], d["ammo"]))
    d = sim("--track", 0, "--state", 3, "--mode", 0, "--rockets", 3, "--press", "0.05:G", "--hold", "F", "--faceai", seconds=3)
    check(d["ammo"] == 0 and d["footShots"] >= 3 and (d["aiMinHp"] < 100 or d["aiDead"] > 0), "three fired on foot: the car has none left, and the racer is hit", (d["ammo"], d["footShots"], d["aiMinHp"]))


@test
def the_undersea_tunnels():
    for track in (4, 5):
        d = sim("--track", track, "--state", 3, "--mode", 1, seconds=0.5)
        ta, tb, ga, gb = d["tunnel"]
        check(0 < ta < ga < gb < tb, "track %d: a tunnel with a glass-roofed stretch in the middle" % track, d["tunnel"])
        check(d["tubeDirt"] == 0, "track %d: no ground pokes into the tube anywhere" % track, d["tubeDirt"])
        r = sim("--track", track, "--state", 3, "--auto", "--nobotguns", seconds=260)
        check(r["finished"] == 1 and r["sinks"] == 0 and r["wrecks"] == 0, "track %d: three laps through the tunnel: it is dry, nobody sinks, nothing to hit" % track, (r["finished"], r["sinks"], r["wrecks"]))
        check(r["aiBranch"] >= 10, "track %d: the bots split between the tunnel and the way over the top" % track, r["aiBranch"])
    for t in range(4):
        d = sim("--track", t, "--state", 3, "--mode", 1, seconds=0.5)
        check(d["tunnel"][0] == -1, "track %d has no tunnel" % t, d["tunnel"])


@test
def twin_isles_the_endurance_track():
    """Track 7: two islands, two undersea tunnels, three shortcuts (one a causeway between the islands), four Wardens,
    and twice the laps picked."""
    d = sim("--track", 6, "--state", 3, "--mode", 1, seconds=0.5)
    check(d["tunnels"] == 2, "two undersea tunnels", d["tunnels"])
    ta, tb, ga, gb = d["tunnel"]
    check(0 < ta < ga < gb < tb, "the first has a glass-roofed stretch", d["tunnel"])
    check(d["tubeDirt"] == 0, "no ground pokes into either tube", d["tubeDirt"])
    check(d["shortcuts"].count(";") == 2, "three shortcuts", d["shortcuts"])
    check(d["mechs"] == 4, "four Wardens", d["mechs"])
    r = sim("--track", 6, "--state", 3, "--auto", "--nobotguns", seconds=520)
    check(r["raceLaps"] == 6, "an endurance race: three laps picked, six raced", r["raceLaps"])
    check(r["finished"] == 1 and r["sinks"] == 0 and r["wrecks"] == 0, "six laps: it finishes, nobody sinks, nothing hit", (r["finished"], r["sinks"], r["wrecks"]))
    check(r["aiBranch"] >= 10, "the bots use the shortcuts and the causeway", r["aiBranch"])
    r = sim("--track", 6, "--state", 3, "--auto", "--nobotguns", "--weather", 3, "--laps", 1, seconds=200)
    check(r["finished"] == 1, "two laps in a storm finish in time (stuck behind a UFO wreck, the car comes back past it)", (r["finished"], r["timeLeft"]))


@test
def mini_wardens_in_free_roam():
    """Free roam: mini Wardens land near you (now and then, one to three at a time), jet at you, fight you hand to hand
    on foot and shoot at your car. Every weapon beats them (2.6.3); they leave flowers that add up to levels, each unlocking an
    attribute. Run one down and the flowers towards your next level are lost, and a Warden fires a rocket at you."""
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--minisnow", seconds=40)
    check(d["miniSpawned"] == 1 and d["minis"] == 1, "one lands near you", (d["miniSpawned"], d["minis"]))
    check(d["carHp"] < 90 and d["miniJets"] >= 1, "it jets in and shoots your parked car", (d["carHp"], d["miniJets"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--outcar", "--footai", "--gun", 2, seconds=20)
    check(d["miniKilled"] == 1 and d["minis"] == 0, "rifle rounds take it down (2.6.3: every weapon does)", (d["miniKilled"], d["minis"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--outcar", "--footai", "--objdone", seconds=45)   # (3.6.10.48 --objdone: the usual pace, not the objectives' hurry)
    check(d["miniKilled"] == 1 and d["roamFlowers"] >= 2 and d["footHp"] > 0, "your fists beat it, and you pick up its flowers", (d["miniKilled"], d["roamFlowers"], d["footHp"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--auto", "--flowers", 30, seconds=12)
    check(d["miniRams"] == 1 and d["miniKilled"] == 1, "driving into it takes it down", (d["miniRams"], d["miniKilled"]))
    check(d["roamFlowers"] == 25 and d["miniRockets"] == 1, "but the flowers towards the next level are gone, and a Warden fires on you", (d["roamFlowers"], d["miniRockets"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--flowers", 300, seconds=1)
    check(d["level"] == 8 and d["footMaxHp"] == 125, "300 flowers: every level, and 125 health on foot", (d["level"], d["footMaxHp"]))
    d = sim("--noeyes", "--track", 2, "--state", 3, "--mode", 1, "--auto", "--objdone", seconds=360)
    check(9 <= d["miniSpawned"] <= 24 and d["miniSpawned"] % 3 == 0, "they land on their own, in threes, every minute or so", d["miniSpawned"])
    d = sim("--noeyes", "--track", 1, "--state", 3, "--auto", "--minisnow", seconds=60)
    check(d["miniSpawned"] == 0, "never in a race", d["miniSpawned"])

@test
def the_editor_places_jumps_and_keys():
    """The editor's JUMPS and KEYS tools: a jump by the road and a key in the air past it, a key on the ground. Saved
    in the file; the key past the jump is reached off it; a race on the track still finishes (the bots go round)."""
    tmp = tempfile.mkdtemp()
    try:
        script = "tool 4;down 50 -345;up;key plus;key plus;wait;tool 5;down 88 -340;up;" + "key plus;" * 4 + "wait;down -390 -150;up;wait"
        d = sim("--state", 2, "--tracksdir", tmp, "--ednew", "--edscript", script, seconds=1)
        check(d["jumps"] == 1, "a jump on the track", d["jumps"])
        f = os.path.join(tmp, "my-track.fcft"); text = open(f).read()
        check(text.count("jump ") == 1 and text.count("key ") == 2 and "height 5" in text, "the file has the jump (5 m up) and both keys", text[-160:])
        r = sim("--trackfile", f, "--state", 3, "--mode", 1, "--keyrun", 0, seconds=30)
        check(r["keysGot"] & 1, "the key past the jump is reached off it", r["keysGot"])
        r = sim("--trackfile", f, "--state", 3, "--mode", 1, "--keyrun", 1, seconds=40)
        check(r["keysGot"] & 2, "the key by the road is reached too", r["keysGot"])
        r = sim("--trackfile", f, "--state", 3, "--auto", "--nobotguns", seconds=260)
        check(r["finished"] == 1 and r["wrecks"] == 0, "a race on it finishes, nothing hit", (r["finished"], r["wrecks"]))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def track_files_round_trip():
    """--exporttracks writes the six built-in tracks as .fcft files; loading one back builds the same road."""
    tmp = tempfile.mkdtemp()
    try:
        subprocess.run([BIN, "--exporttracks", tmp], check=True, timeout=30)
        for t in range(NTRACKS):
            a = sim("--track", t, "--state", 3, "--mode", 1, seconds=0.3)
            b = sim("--trackfile", os.path.join(tmp, "builtin-%d.fcft" % (t + 1)), "--state", 3, "--mode", 1, seconds=0.3)
            check(b["track"] == NTRACKS, "the file loads as a custom track, after the built-in ones", b["track"])
            check(a["trackLen"] == b["trackLen"] and a["tunnel"] == b["tunnel"] and a["shortcuts"] == b["shortcuts"], "track %d: same lap, tunnel and shortcuts from its file" % t, (a["trackLen"], b["trackLen"]))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def track_files_cannot_crash_the_game():
    """Hand-made files: nonsense numbers, too few points, a tunnel across the start line. Each is clamped or refused."""
    tmp = tempfile.mkdtemp()
    try:
        bad = os.path.join(tmp, "bad.fcft")
        open(bad, "w").write("fcft 1\nroad 0 0 1e30 nan 5 5 -9999 3 100 100 100 105 -300 -300 300 -300 300 300 -300 300\nhill nan nan nan nan\ntunnel 0.9 0.1\nbranch 0.5 0.5\nbranch 0.1 0.9\nsky top x y z\nrubbish 1 2 3\n")
        d = sim("--trackfile", bad, "--state", 3, "--auto", seconds=3)
        check(d["trackLen"] > 800, "a file full of nonsense still builds a track", d["trackLen"])
        few = os.path.join(tmp, "few.fcft")
        open(few, "w").write("fcft 1\nroad 0 0 100 100\n")
        p = subprocess.run([BIN, "--sim", "--seconds", "1", "--trackfile", few], capture_output=True, text=True, timeout=30)
        check(p.returncode != 0, "a file with no usable road is refused", p.returncode)
        import random
        for k in range(8):
            r = random.Random(k); n = r.randint(4, 14); R = r.uniform(240, 500)
            pts = [(R * r.uniform(0.3, 1.25) * math.cos(2 * math.pi * i / n), R * r.uniform(0.3, 1.25) * math.sin(2 * math.pi * i / n)) for i in range(n)]
            L = ["fcft 1", "name FUZZ %d" % k, "seed %d" % r.randint(0, 9000), "road " + " ".join("%.0f %.0f" % q for q in pts)]
            L += ["hill %.0f %.0f %.0f %.0f" % (r.uniform(-600, 600), r.uniform(-600, 600), r.uniform(-70, 90), r.uniform(20, 260)) for _ in range(r.randint(0, 8))]
            a = r.uniform(0, 0.9); L.append("tunnel %.3f %.3f depth %.0f" % (a, a + r.uniform(0.02, 0.6), r.uniform(5, 40)))
            a = r.uniform(0, 0.9); L.append("branch %.3f %.3f" % (a, a + r.uniform(0, 0.5)))
            f = os.path.join(tmp, "fuzz%d.fcft" % k); open(f, "w").write("\n".join(L) + "\n")
            d = sim("--trackfile", f, "--state", 3, "--auto", seconds=3)
            check(d["trackLen"] > 400, "random track %d builds and runs" % k, d["trackLen"])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def free_roam_builds_ramps_with_flowers():
    """3.6.10.25: in free roam BUILD RAMP (V) puts a ramp ahead for 12 flowers; held, a big jump for 30. Nothing is spent
    when it can't go there or you haven't the flowers; spending them never costs a level; driving over one is a jump."""
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--flowers", 50, "--holdat", "1.5:V:0.1", seconds=3)
    check(d["craftMade"] == 1 and d["craftPieces"] == 1 and d["roamFlowers"] == 38 and d["flowersEver"] == 50, "a tap: a ramp, 12 flowers spent, the 50 picked up still counted", (d["craftMade"], d["roamFlowers"], d["flowersEver"]))
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--flowers", 50, "--holdat", "1.5:V:0.8", seconds=3)
    check(d["craftMade"] == 1 and d["roamFlowers"] == 20, "held: a big jump, 30 spent", (d["craftMade"], d["roamFlowers"]))
    lv = sim("--track", 0, "--state", 3, "--mode", 1, "--flowers", 50, seconds=1)
    check(d["level"] == lv["level"] and lv["level"] >= 2, "and the level is what 50 flowers give (not 20)", (d["level"], lv["level"]))
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--flowers", 5, "--holdat", "1.5:V:0.1", seconds=3)
    check(d["craftMade"] == 0 and d["craftRefused"] == 1 and d["roamFlowers"] == 5, "5 flowers: refused, nothing spent", (d["craftMade"], d["craftRefused"], d["roamFlowers"]))
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--flowers", 50, "--holdat", "1.5:V:0.1", "--holdat", "2.2:V:0.1", seconds=3)
    check(d["craftMade"] == 1 and d["craftRefused"] == 1, "a second in the same place: refused", (d["craftMade"], d["craftRefused"]))
    a = sim("--track", 0, "--state", 3, "--mode", 1, "--gas", "--flowers", 50, "--holdat", "2.5:V:0.1", seconds=6)
    b = sim("--track", 0, "--state", 3, "--mode", 1, "--gas", "--flowers", 50, seconds=6)
    check(a["maxAir"] > 0.4 and b["maxAir"] < 0.1, "driving over it: airborne (s in the air, with and without)", (a["maxAir"], b["maxAir"]))
    d = sim("--track", 0, "--state", 3, "--mode", 0, "--flowers", 50, "--holdat", "4:V:0.1", seconds=6)
    check(d["craftMade"] == 0 and d["roamFlowers"] == 50, "not in a race", (d["craftMade"], d["roamFlowers"]))


@test
def houses_look_like_houses():
    """3.6.10.72 (the user: the breaks and badly lined-up textures spoil it). A Victorian house's walls are a home's
    (material 2.25): no shopfront on its ground floor, windows there too; its bay window its own colour (the shader
    picks a wall's finish from the colour, and the bay's was a shade off, so brick met plaster); a painted door in a
    white surround with a fanlight, up stone steps (it was a pale slab the steps' colour). Every window not in a
    shopfront has a frame and a sill, a house's its glazing bars; most houses are painted weatherboard."""
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read(); sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check("const float HOME = 2.25f;" in w and "eave, pc, HOME, slate, 3, true)" in w and "pc * 1.05f, 2, trim" not in w, "a house's walls and bay are a home's, the bay in the house's own colour")
    check("DOOR[(int)(br.f() * 5.99f)]" in w and "(the fanlight's glass)" in w, "a painted door in a surround")
    check("bool home = vMat > 2.15;" in sh and "if(vUV.y < 3.3 && !home){" in sh and "bool street = vUV.y < 3.3 && !home;" in sh, "no shopfront on a house")
    check("float frame = 0.0, sill = 0.0;" in sh and "kind == 4){   // 3.6.10.72 weatherboard" in sh, "window frames and sills; weatherboard")
    d = sim("--track", 0, "--state", 3, seconds=0.2)
    check(d["styled"][0] > 100, "Hilltop's houses are still built", d["styled"])


@test
def the_buildings_line_the_road():
    """3.6.10.70 (the user: the buildings should run along the road, not stand in a grid, and the paths should make
    sense and serve them). Along both sides of the road a row of buildings faces it, turned to its line, fronts on the
    promenade, a passage between each two; a service lane runs behind the row all along the road, and the grid's
    backstreets start behind that. Nothing stands on a backstreet or on the lane (world_dump_has_secrets checks that)."""
    for tr, least in ((0, 120), (1, 40), (3, 120)):
        d = sim("--track", tr, "--state", 3, seconds=0.2)
        check(d["frontRow"] >= least, "track %d: a row of buildings along the road" % tr, d["frontRow"])
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read()
    check("cityBuilding(p.x, p.z, p.hx, p.hz, p.ht, p.col, p.ct, p.uOff, outs[k], p.front, p.ang)" in w, "each built turned to the road")
    sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check("smoothstep(46.5, 47.5, vUV.y)" in sh and "abs(vUV.y - 44.0)" in sh, "the backstreets start behind the service lane, which follows the road")


@test
def no_nitro_flames_off_a_jetski():
    """3.8.6 (the user: "nitro flames are all wrong over water. could probably be taken off the jetski"). In a race on the
    water the cars are the skis' stand-ins: their nitro draws no jets of flame and throws no sparks or smoke. The
    boost's shove on the camera, its sound and the HUD stay."""
    sc = open(os.path.join(ROOT, "src", "game", "scene.h")).read(); up = open(os.path.join(ROOT, "src", "game", "update.h")).read()
    check("if (c.boost < 0.25f || c.dead || marine::on()) return;" in sc, "no jets drawn on a ski")
    check("if (!marine::on()) for (int w = -1; w <= 1; w += 2) {" in up and "r.car.boost < 0.25f || marine::on()" in up, "no flames thrown off yours or another player's")
    check("fovKick = std::max(fovKick, 7.5f * player.boost);" in up, "the boost's shove stays")


@test
def the_jetski_sits_in_the_water():
    # 3.6.10.69 (the user: the jetski needs to look slightly submerged, it looked above the water). Every ski and its
    # rider are drawn through jet::shownAt, offset from where the physics floats it, and less so up on the plane.
    # 3.8.6 the user's own tuning (their jetski.cfg, "check the ride height"): drawn 17 cm higher than it floats
    out = subprocess.run([BIN, "--jetcfg"], capture_output=True, text=True, timeout=30).stdout
    vals = dict(l.split(" = ") for l in out.splitlines() if " = " in l)
    sink, plane = float(vals["DRAW_SINK"]), float(vals["DRAW_SINK_PLANE"])
    check(-0.3 <= sink <= 0.0 and 0 < plane < 0.3, f"drawn {sink} m low (above, as the user tuned it), {plane} m less on the plane")
    doc = open(os.path.join(ROOT, "docs", "jetski.cfg")).read()
    check("DRAW_SINK =" in doc and "DRAW_SINK_PLANE =" in doc, "jetski.cfg documents both")
    for f in ("actors/jetski.h", "game/marine.h"):
        s = open(os.path.join(ROOT, "src", f)).read()
        check("translate(pos), rotY(yaw)" not in s and "translate(s.pos), rotY" not in s and "translate(s->pos), rotY" not in s,
              f"{f}: no ski or rider placed at its floating height")
        check(s.count("shownAt(") >= 3, f"{f}: drawn through shownAt")


@test
def a_phone_rides_the_jetski():
    """3.6.10.65 (the user: on Android the controls are all screwy on a jetski): sat on it, a phone had the on-foot buttons
    (RUN, JUMP, ROLL, a walking stick), none of which ride it. Now the car's: GAS, BRAKE, BOOST, the steering stick (pushed
    up it leans forward), GUN to draw it (then FIRE), and OFF."""
    J = ("--noeyes", "--touch", "--track", 1, "--state", 3, "--mode", 1, "--onjet")
    d = sim(*J, seconds=2)
    btns = d["touchBtns"].split(",")
    check(d["jskiRiding"] == 1 and all(b in btns for b in ("GAS", "BRAKE", "BOOST", "GUN", "OFF")) and not any(b in btns for b in ("RUN", "JUMP", "ROLL", "CROUCH")),
          "on the jetski: its own buttons, none of the on-foot ones", d["touchBtns"])
    g = sim(*J, "--touchhold", "GAS", seconds=8)
    check(g["jskiTravel"] > 60 and g["jskiTop"] > 12, "GAS rides it across the lake (m, m/s)", (g["jskiTravel"], g["jskiTop"]))
    t = sim(*J, "--touchhold", "GAS", "--touchsteer", 1, seconds=8)
    check(abs(math.remainder(t["jskiYaw"] - g["jskiYaw"], 2 * math.pi)) > 0.8, "and the steering stick turns it", (t["jskiYaw"], g["jskiYaw"]))
    b = sim(*J, "--touchhold", "BOOST", "--touchhold", "GAS", seconds=8)
    check(b["jskiTop"] > g["jskiTop"] + 1, "BOOST goes faster", (b["jskiTop"], g["jskiTop"]))


@test
def a_jetski_waits_on_bayside_breakers_lake():
    """3.6.10.25: in free roam on Bayside Breaker a jetski is moored at the edge of the lake; GET OUT / IN (G) near it puts
    you on it; the throttle takes it across the lake on the water's surface, and it stops at the shore. Out on the lake
    G is refused; near the shore it puts you on dry land. Not on other tracks, not in a race."""
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, seconds=1)
    x, y, z = d["jskiPos"]
    check(d["jskiHere"] == 1 and 150 < x < 260 and abs(y) < 1.0, "moored on the lake, at the water's edge, afloat", (d["jskiHere"], d["jskiPos"]))
    check(sim("--noeyes", "--track", 0, "--state", 3, "--mode", 1, seconds=1)["jskiHere"] == 0, "none on Hilltop Heights")
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--hold", "UP", seconds=8)
    check(d["jskiRiding"] == 1 and d["jskiTravel"] > 80 and d["jskiTop"] > 15 and abs(d["jskiPos"][1]) < 1.0 and d["dead"] == 0,
          "ridden: across the lake at speed, on the surface (m, m/s, height)", (d["jskiRiding"], d["jskiTravel"], d["jskiTop"], d["jskiPos"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--hold", "UP", seconds=25)
    check(d["jskiBeach"] >= 1 and d["jskiRiding"] == 1 and abs(d["jskiPos"][1]) < 1.0, "at the far shore it runs aground and stays on the water", (d["jskiBeach"], d["jskiPos"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--hold", "UP", "--press", "4:G", seconds=6)
    check(d["jskiRiding"] == 1, "out on the lake you can't step off", d["jskiRiding"])
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--press", "2:G", seconds=4)
    fy = float(d["fpos"].split(";")[0].split(",")[1])
    check(d["jskiRiding"] == 0 and d["meOn"] == 1 and fy > 0.2, "at its mooring: off, standing on dry land (height)", (d["jskiRiding"], d["meOn"], fy))
    # 3.6.10.33 the course is off for now: getting on is just a ride; 3.6.10.35 on the lake's roaming sets, as big as the
    # course's last laps had, there whether you ride or not, a new one every 25 to 50 s, the water never jumping
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", seconds=12)
    check(d["jcShown"] == 0 and d["jcCounts"] == 0 and d["lakeAmp"] > 0.05, "on the jetski: no course, the roaming sets (shown, countdowns, m)", (d["jcShown"], d["jcCounts"], d["lakeAmp"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, seconds=12)
    check(d["lakeAmp"] > 0.05, "roaming on foot: the sets are there too (m)", d["lakeAmp"])
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, seconds=150)
    check(d["lakeSets"] >= 4 and 0.05 < d["lakeAmp"] < 0.9, "they change as you roam (sets made, m now)", (d["lakeSets"], d["lakeAmp"]))
    # the buoy course (--jetcourse): there once you are on it, round the lake on the water; ridden round its line, three laps finish
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--jetcourse", seconds=2)
    check(d["jcShown"] == 1 and d["jcBuoys"] > 60 and 400 < d["jcLen"] < 3000 and d["jcRunning"] == 0, "on the jetski: a buoy course (buoys, m round), waiting at the line", (d["jcShown"], d["jcBuoys"], d["jcLen"]))
    # 3.6.10.26 the start: stopped behind the gate in the lane, facing it: 3, 2, 1, GO; away early: a false start
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--jetcourse", seconds=6)
    check(d["jcCounts"] == 0 and d["jcRunning"] == 0, "at the mooring (not in the lane): no countdown", (d["jcCounts"], d["jcRunning"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--jetgrid", seconds=6)
    check(d["jcCounts"] == 1 and d["jcRunning"] == 1 and d["jcFalse"] == 0, "on the grid, stopped: the countdown, then the race is on", (d["jcCounts"], d["jcRunning"], d["jcFalse"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--jetgrid", "--holdat", "1.5:UP:3", seconds=6)
    check(d["jcFalse"] == 1 and d["jcRunning"] == 0, "away during the countdown: a false start", (d["jcFalse"], d["jcRunning"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--jetgrid", "--jetauto", seconds=150)
    check(d["jcFinishes"] == 1 and d["jcLaps"] >= 3 and d["jcOuts"] == 0 and d["jskiBeach"] == 0 and 60 < d["jcBest"] < 200,
          "round its line: three laps and a time, never outside the buoys or aground (s)", (d["jcFinishes"], d["jcLaps"], d["jcOuts"], d["jskiBeach"], d["jcBest"]))
    check(d["lakeSets"] >= 4 and d["jskiAirs"] >= 1, "new waves each lap (sets of waves), and air off them", (d["lakeSets"], d["jskiAirs"], d["jskiMaxAir"]))
    check(d["jskiLean"] >= 0.85 and d["jskiLeanErr"] <= 0.07, "3.6.10.30 its roll is the lean the turn asks for, not the waves' (rad off on average)", (d["jskiLean"], d["jskiLeanErr"]))
    check(d["jskiLandings"] >= 10 and d["jskiClean"] >= 0.75 * d["jskiLandings"] and d["jskiWipeouts"] == 0,
          "3.6.10.32 setting up its landings with its weight, most are clean and none a wipeout (landings, clean, nose in, wipeouts)", (d["jskiLandings"], d["jskiClean"], d["jskiStuffs"], d["jskiWipeouts"]))
    check(d["jskiFollow"] >= 0.4, "3.6.10.28 at racing speed the hull's pitch follows the water's slope under it (0.16 before: rocking to its own beat)", d["jskiFollow"])
    setup = d["jskiClean"] / max(1, d["jskiLandings"])
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--jetgrid", "--jetauto", "--jetlean", 1, seconds=150)
    # (3.6.10.34 against setting them up: its own wake adds short hops, where the lean has no time to matter)
    check(d["jskiWipeouts"] >= 2 and d["jskiClean"] / max(1, d["jskiLandings"]) < setup - 0.1, "3.6.10.32 leaning forward in the air: nose in and wipeouts (landings, clean, nose in, wipeouts)", (d["jskiLandings"], d["jskiClean"], d["jskiStuffs"], d["jskiWipeouts"]))
    turn = {}
    for k in ("I", None, "K"):
        hold = ["--holdat", "1:W:12", "--holdat", "4:A:8"] + (["--holdat", "4:%s:8" % k] if k else [])
        turn[k] = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", *hold, seconds=12)
    check(turn["I"]["jskiYawMax"] > turn[None]["jskiYawMax"] * 1.15 > turn["K"]["jskiYawMax"] * 1.15 and turn["K"]["jskiTop"] > turn["I"]["jskiTop"] - 1.5,
          "3.6.10.32 leaning forward carves a tighter turn, back a wider one, no slower (rad/s; m/s; 3.6.10.38 on the calmer sets the speeds are close)", {k: (v["jskiYawMax"], v["jskiTop"]) for k, v in turn.items()})
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--jetgrid", "--jetauto", "--press", "20:G", seconds=24)
    check(d["jcShown"] == 1 or d["jskiRiding"] == 1, "out on the course G is refused (the course stays)", (d["jcShown"], d["jskiRiding"]))
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", "--press", "2:G", seconds=4)
    check(d["jcShown"] == 0, "off the jetski: the course is gone", d["jcShown"])
    # 3.6.10.27 your own licensed jetski: the zip you bought, put in a "models" folder in the game folder, read when the
    # game starts (a made-up one here, built like 3DLowPoly's: an .obj and a textures.zip inside, compressed); a broken
    # one, the game's own
    home = tempfile.mkdtemp(); old = os.environ.get("HOME"); os.environ["HOME"] = home
    try:
        import zipfile, zlib, struct, io
        mdir = os.path.join(home, ".fogcityfury", "models"); os.makedirs(mdir)
        def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
        rows = b"".join(b"\0" + bytes([200, 40, 40] * 4) for _ in range(4))
        png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 4, 4, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")
        def kit(face):
            tex = io.BytesIO(); zipfile.ZipFile(tex, "w", zipfile.ZIP_DEFLATED).writestr("FINAL_jetski_1001_BaseColor.png", png)
            objtext = "v 0 0 0\nv 1 0 0\nv 0 0.4 0\nv 1 0.4 0\nvt 0.5 0.5\nvn 0 1 0\n" + face
            out = io.BytesIO()
            with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
                z.writestr("Jet_Ski/Jet_Ski.obj", objtext * 1); z.writestr("Jet_Ski/textures.zip", tex.getvalue())
            return out.getvalue()
        open(os.path.join(mdir, "Jet Ski by 3DLowPoly.zip"), "wb").write(kit("f 1/1/1 2/1/1 3/1/1\nf 2/1/1 4/1/1 3/1/1\n"))
        d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, seconds=1)
        check(d["jskiLicensed"] == 1 and d["jskiBaked"] == 0 and d["jskiHere"] == 1, "the zip in a models folder: it is the jetski", (d["jskiLicensed"], d["jskiBaked"], d["jskiHere"]))
        # 3.6.10.32 the tuning file beside it, read as you get on: a setting it knows is used, others skipped
        open(os.path.join(mdir, "jetski.cfg"), "w").write("# notes\nMASS = 500   # heavier\nNOPE = 1\nK = abc\n\n")
        d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onjet", seconds=3)
        check(d["jskiCfg"] == 1 and d["jskiCfgSkipped"] == 2 and d["jskiRiding"] == 1, "jetski.cfg: one setting used, the two bad lines skipped", (d["jskiCfg"], d["jskiCfgSkipped"]))
        os.remove(os.path.join(mdir, "jetski.cfg"))
        open(os.path.join(mdir, "Jet Ski by 3DLowPoly.zip"), "wb").write(kit("f 1/1/1 2/1/1 9/1/1\n"))   # (a corner that isn't there)
        d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, seconds=1)
        check((d["jskiLicensed"] == 0 or d["jskiBaked"] == 1) and d["jskiHere"] == 1, "a broken one: not used (the game's own, or one built in), and no harm done", (d["jskiLicensed"], d["jskiBaked"], d["jskiHere"]))
    finally:
        if old is None: os.environ.pop("HOME", None)
        else: os.environ["HOME"] = old
        shutil.rmtree(home, ignore_errors=True)
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 0, "--onjet", seconds=3)
    check(d["jskiRiding"] == 0 and d["jskiRides"] == 0, "not in a race", (d["jskiRiding"], d["jskiRides"]))


@test
def a_gun_on_the_jetski():
    """3.6.10.33: on the jetski, Q (Y on a pad) draws whatever gun you have and puts it away. Out, it is held one-handed,
    the left hand on the bars, pointing where you aim to either side (not behind) and firing; down the sights both hands
    are on it, the bars let go, so it coasts. With no gun there is nothing to draw."""
    base = ("--track", 1, "--state", 3, "--mode", 1, "--onjet")
    d = sim(*base, "--keys", 20, "--press", "1:Q", seconds=3)
    check(d["jskiGunOut"] == 1 and d["jskiOneHand"] == 1 and d["jskiHandErr"] < 0.05, "Q: a gun out, in one hand, the hand on its grip (m off)", (d["jskiGunOut"], d["jskiOneHand"], d["jskiHandErr"]))
    d = sim(*base, "--keys", 20, "--press", "1:Q", "--press", "2.5:Q", seconds=4)
    check(d["jskiGunOut"] == 0 and d["jskiHolsters"] == 2, "Q again: put away", (d["jskiGunOut"], d["jskiHolsters"]))
    d = sim(*base, "--press", "1:Q", seconds=3)
    check(d["jskiGunOut"] == 0, "no gun yet: nothing to draw", d["jskiGunOut"])
    d = sim(*base, "--keys", 20, seconds=2); yaw = d["jskiYaw"]; x0, _, z0 = d["jskiPos"]
    for name, rel, shoots in (("ahead", 0.0, True), ("to the left", 1.2, True), ("to the right", -1.2, True), ("behind", 3.0, False)):
        x, z = x0 + 30 * math.sin(yaw + rel), z0 + 30 * math.cos(yaw + rel)
        d = sim(*base, "--keys", 20, "--press", "1:Q", "--holdat", "2:F:3", "--aimat", x, 1.5, z, seconds=5)
        if shoots:
            check(d["jskiGunShots"] >= 1 and abs(d["jskiAimRel"] - rel) < 0.15 and d["jskiHandErr"] < 0.05, "one-handed, aimed %s: it points there and fires (rad, shots, m)" % name, (d["jskiAimRel"], d["jskiGunShots"], d["jskiHandErr"]))
        else:
            check(d["jskiGunShots"] == 0, "aimed behind: no shot", d["jskiGunShots"])
    go = sim(*base, "--keys", 20, "--press", "1:Q", "--holdat", "1:UP:6", seconds=7)
    ads = sim(*base, "--keys", 20, "--press", "1:Q", "--holdat", "1:UP:6", "--ads", seconds=7)
    check(ads["adsK"] > 0.9 and ads["jskiOneHand"] == 0 and ads["jskiHandErr"] < 0.05, "down the sights: both hands on it", (ads["adsK"], ads["jskiOneHand"], ads["jskiHandErr"]))
    check(ads["jskiTop"] < 2 and go["jskiTop"] > 15, "down the sights the bars are let go: throttle held, it coasts (m/s, against without)", (ads["jskiTop"], go["jskiTop"]))


@test
def the_jetski_leaves_a_wake_it_can_feel():
    """3.6.10.34: the jetski's wake starts at its stern as it moves (game.cpp wake::, the same water on every machine),
    and the ski rides over wakes in the water: laid across its path, it rocks more crossing it than with the wake
    left out of what it feels (--nowakefeel); still, it leaves none."""
    base = ("--track", 1, "--state", 3, "--mode", 1, "--onjet")
    d = sim(*base, seconds=4)
    check(d["wakePts"] == 0, "sat still: no wake", d["wakePts"])
    d = sim(*base, "--holdat", "1:W:5", seconds=5)
    check(d["wakePts"] >= 15, "under way: a wake point every 0.2 s from the stern", d["wakePts"])
    p = sim(*base, seconds=2); yaw = p["jskiYaw"]; x, _, z = p["jskiPos"]
    fx, fz = math.sin(yaw), math.cos(yaw); cx, cz = x + fx * 45, z + fz * 45
    line = ("--wakeline", cx - fz * 25, cz + fx * 25, cx + fz * 25, cz - fx * 25)
    # (3.6.10.38 on a calm lake: the roaming sets now surge and lull, rocking it as much as the wake does)
    feel = sim(*base, "--calmlake", "--holdat", "1:W:8", *line, seconds=8)
    numb = sim(*base, "--calmlake", "--holdat", "1:W:8", *line, "--nowakefeel", seconds=8)
    check(feel["jskiWakeFelt"] > 0.1, "a wake across its path is under it (m)", feel["jskiWakeFelt"])
    check(feel["jskiWobble"] > numb["jskiWobble"] * 1.15, "crossing it, it rocks (rad turned through, against the wake not felt)", (feel["jskiWobble"], numb["jskiWobble"]))


@test
def marine_mayhem_is_a_jetski_race():
    """3.6.10.36: Marine Mayhem (tracks/marine-mayhem.fcft, bundled): a race on the water, round a bay and through the
    narrows between two islands, ten racers on jetskis. All its line is water; the race runs as any other (three laps,
    places); every ski rides the jetski's own physics (the others jump, land and wipe out like yours) and leaves its own
    wake; none is left stuck."""
    mm = os.path.join(ROOT, "tracks", "marine-mayhem.fcft")
    d = sim("--trackfile", mm, "--state", 3, "--auto", seconds=330)
    check(d["mmOn"] == 1 and 1300 < d["trackLen"] < 1700, "a water race, about a minute a lap (m)", (d["mmOn"], d["trackLen"]))
    check(d["mmDry"] == 0, "its line, and its edges, all water at least a metre deep", d["mmDry"])
    check(d["finished"] == 1 and d["lap"] >= 4 and 50 < d["bestLap"] < 95, "three laps raced, a lap about a minute (s)", (d["finished"], d["lap"], d["bestLap"]))
    a, l, c, w, mx, top = d["mmAi"]
    check(a >= 80 and c >= 0.5 * l and w < 40 and mx > 0.4, "(3.6.10.38 on sets half the size) the others ride the physics: jumps, landings mostly clean, a few wipeouts (airs, landings, clean, wipeouts, most air s)", (a, l, c, w, mx))
    check(20 < top < 33, "at a jetski's speed (m/s)", top)
    check(d["mmAiTrails"] == 9 and d["jskiAirs"] >= 10, "each of the others leaves its own wake; yours rides the swell", (d["mmAiTrails"], d["jskiAirs"]))
    check(d["mmRespawns"] <= 2, "none stuck on a shore or lost", d["mmRespawns"])
    check(d["lakeAmp"] > 0.05, "rolling sets over the course (m)", d["lakeAmp"])
    # 3.6.10.38 your car: on the menus, on the shore by the start (it was on the seabed under the grid); in the race,
    # parked there while you ride
    for st in (1, 2):
        d = sim("--trackfile", mm, "--state", st, seconds=1)
        check(d["mmPark"][0] == 1 and d["mmPark"][2] > 0.5 and d["carY"] > 0.5 and abs(d["carX"] - d["mmPark"][1]) < 0.5, "menu %d: your car on dry land by the water, not under it" % st, (d["mmPark"], d["carX"], d["carY"]))
    check(d["mmPark"][4] < 160, "near the start (m)", d["mmPark"][4])
    check(d["mmParkGap"] < 0.05 and d["mmMenuGap"] < 0.05, "3.6.10.39 all four wheels on the ground, in the race and on the menus (worst gap, m)", (d["mmParkGap"], d["mmMenuGap"]))
    # off the jetski at a shore, as on the lake (the race goes on), and back on from the water's edge; your rider not
    # drawn while you're off it
    d = sim("--trackfile", mm, "--state", 3, "--pos", 56, -250, 1.57, "--press", "6:G", seconds=8)
    fy = float(d["fpos"].split(";")[0].split(",")[1])
    check(d["onFoot"] == 1 and fy > 0.3 and d["mmOn"] == 1 and d["mmRiders"] == 9, "at the shore: off, standing on the beach; the others still riding", (d["onFoot"], fy, d["mmRiders"]))
    d = sim("--trackfile", mm, "--state", 3, "--pos", 56, -250, 1.57, "--press", "6:G", "--press", "9:G", seconds=11)
    check(d["onFoot"] == 0 and d["mmRiders"] == 10, "and back on", (d["onFoot"], d["mmRiders"]))
    d = sim("--trackfile", mm, "--state", 3, "--hold", "UP", "--press", "9:G", seconds=11)
    check(d["onFoot"] == 0, "out on the water you can't step off", d["onFoot"])
    # 3.6.10.44 roaming its track: off the ski at the shore, walk to your car, drive it; out, and back to the ski (left
    # floating where it was). In a race, only the ski
    road = ("--trackfile", mm, "--state", 3, "--mode", 1, "--pos", 56, -250, 1.57, "--press", "6:G", "--footto", 7, 70, -254)
    d = sim(*road, "--press", "8:G", "--hold", "8.2:UP", seconds=12)   # (UP from the start walked you away from the car before G)
    check(d["mmInCar"] == 1 and d["onFoot"] == 0 and abs(d["carX"] - d["mmSkiAt"][0]) + abs(d["carZ"] - d["mmSkiAt"][1]) > 15 and d["mmRiders"] == 0,
          "roaming: in your car, driving it away; the ski left behind, no one on it", (d["mmInCar"], d["carX"], d["carZ"], d["mmSkiAt"], d["mmRiders"]))
    d = sim(*road, "--press", "8:G", "--press", "10:G", "--footto", 11, 58, -250, "--press", "12:G", seconds=13)
    check(d["mmInCar"] == 0 and d["onFoot"] == 0 and d["mmRiders"] == 1, "out of it and back on the ski", (d["mmInCar"], d["onFoot"], d["mmRiders"]))
    d = sim("--trackfile", mm, "--state", 3, "--pos", 56, -250, 1.57, "--press", "6:G", "--footto", 7, 70, -254, "--press", "8:G", seconds=9)
    check(d["mmInCar"] == 0 and d["onFoot"] == 1, "in a race: the car stays parked", (d["mmInCar"], d["onFoot"]))
    # 3.6.10.52 driven into the sea: it sinks once and is back on the beach at its spot (it came back on the racing line,
    # which is the sea, and sank and blew up again and again)
    d = sim(*road, "--press", "8:G", "--holdat", "9:UP:5", seconds=40)
    check(d["sinks"] == 1 and d["mmInCar"] == 1 and d["carY"] > 0.5 and abs(d["carX"] - d["mmPark"][1]) < 3, "into the sea: once, then back on the beach (sinks, car x y, its spot)", (d["sinks"], d["carX"], d["carY"], d["mmPark"]))
    # roaming on after the race: the field goes, and their riders with it (they were left sat in the air)
    d = sim("--trackfile", mm, "--state", 3, "--auto", "--laps", 1, "--press", "95:RETURN", seconds=100)
    check(d["state"] == 3 and d["explore"] == 1 and d["mmOn"] == 1 and d["mmRiders"] == 1, "roam on: only you, still on your jetski", (d["state"], d["explore"], d["mmRiders"]))
    d = sim("--trackfile", mm, "--state", 3, seconds=330)
    check(d["finished"] == 0 or d["finalPlace"] >= 1, "(no autopilot: still a race)", d["finished"])


@test
def marine_mayhems_races_roll_and_air_pays_flowers():
    """3.6.10.51: on a water race the sea sends rolls across the racing line: sharp crests with flat water behind, slow
    or fast, one crest or two, with calm between. Landing a jetski after half a second or more of air earns flowers."""
    mm = os.path.join(ROOT, "tracks", "marine-mayhem.fcft")
    for k in range(4):
        d = sim("--trackfile", mm, "--state", 3, "--roll", k, seconds=12)
        n, kind, slow, fast, d2, d3 = d["rolls"]
        check(n >= 1 and kind == k and (fast if k & 2 else slow) > 0.3 and (slow if k & 2 else fast) == 0, "kind %d: a %s roll on its way" % (k, "fast" if k & 2 else "slow"), d["rolls"])
        check((d3 if k & 2 else d2) == (k & 1), "kind %d: %s" % (k, "two crests" if k & 1 else "one crest"), d["rolls"])
    d = sim("--trackfile", mm, "--state", 3, "--auto", seconds=90)
    check(d["rolls"][0] >= 3, "set after set over a race", d["rolls"])
    check(d["airFlowers"] >= 3 and d["flowersEver"] >= d["airFlowers"], "air off the rolls pays flowers, and they count towards your levels", (d["airFlowers"], d["flowersEver"]))
    d = sim("--trackfile", mm, "--state", 3, "--mode", 1, "--auto", seconds=40)
    check(d["rolls"][0] >= 1, "3.6.10.53 roaming rolls too (on the swell alone its jetski jump objective was out of reach)", d["rolls"])


@test
def the_sea_has_its_kinds_and_jumps_sit_under_it():
    """3.6.10.52: the editor's SEA tool lays stretches of sea of their own kind (calm, swell, slow rolls, fast rolls,
    mixed), and the rest of the sea has a kind too; a jump on a water track can stand in the sea at a depth, ridden up
    and launched off when the water bares it, skimmed over when the water covers it. A landing thuds the camera."""
    tmp = tempfile.mkdtemp()
    try:
        sim("--state", 2, "--tracksdir", tmp, "--ednew", "--edscript", "tool 7;down 0 0;up;down 0 -650;up;key plus;key plus;key r;wait", seconds=1)
        f = os.path.join(tmp, "my-track.fcft"); text = open(f).read() if os.path.exists(f) else ""
        sea = [l for l in text.splitlines() if l.startswith("sea")]
        check(len(sea) == 1 and "radius 80" in sea[0] and sea[0].rstrip().endswith("calm"), "one stretch in the file (the click on land refused), bigger, its kind changed (mixed, then calm)", sea)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    mm = open(os.path.join(ROOT, "tracks", "marine-mayhem.fcft")).read()
    def track(extra, calm=False):
        p = os.path.join(tempfile.gettempdir(), "fcf_sea_%d.fcft" % (abs(hash(extra + str(calm))) % 100000))
        open(p, "w").write((mm.replace("waves   0.8", "waves 0") if calm else mm) + extra + "\n"); return p
    # the kinds: the rest of the sea calm, one stretch of fast rolls: only fast sets come, aimed there
    d = sim("--trackfile", track("sea default calm\nsea 180 -50 radius 90 fast"), "--state", 3, seconds=14)
    check(d["seaKinds"][0] == 0 and d["seaKinds"][1] == 1, "the rest of the sea calm, one stretch", d["seaKinds"])
    check(d["rolls"][0] >= 1 and d["rolls"][1] >= 2 and d["rolls"][3] > 0.3 and d["rolls"][2] == 0, "fast rolls only", d["rolls"])
    d = sim("--trackfile", track("sea default calm"), "--state", 3, seconds=14)
    check(d["rolls"][0] == 0 and d["seaKinds"][2] == 0 and d["seaKinds"][3] == 0, "all calm: no rolls, no swell", (d["rolls"], d["seaKinds"]))
    d = sim("--trackfile", track("sea default swell"), "--state", 3, seconds=14)
    check(d["rolls"][0] == 0 and d["seaKinds"][2] > 0.05, "all swell: the demo's sets, no rolls", (d["rolls"], d["seaKinds"]))
    # a jump in the sea, ridden straight at on calm water: out of the water it throws you; deep under it, nothing
    at = ("--state", 3, "--calmlake", "--pos", 120, -44.6, 1.5708, "--hold", "UP")
    d = sim("--trackfile", track("jump 0.15 0 length 16 height 4 depth -0.3", True), *at, seconds=9)
    check(d["seaJumps"][0] == 1 and d["seaJumps"][1] > 0 and d["jskiMaxAir"] > 0.3, "lip out of the water: up it and into the air (s)", (d["seaJumps"], d["jskiMaxAir"]))
    check(d["camThuds"] >= 1, "and the camera thuds as it lands", d["camThuds"])
    d = sim("--trackfile", track("jump 0.15 0 length 16 height 1 depth 1.6", True), *at, seconds=9)   # (4.3: depth is the foot's; the lip is height over it)
    check(d["seaJumps"][1] == 0 and d["jskiMaxAir"] < 0.1, "lip well under: skimmed over", (d["seaJumps"], d["jskiMaxAir"]))
    # 3.8.6 (the user: "i can ride through the jumps") from its tall end it is a steel block: you run into it and stop
    d = sim("--trackfile", track("jump 0.15 0 length 16 height 4 depth -0.3 reverse", True), *at, seconds=9)
    check(d["seaJumps"][2] >= 1 and d["jskiMaxAir"] < 0.1 and d["jskiPos"][0] < 260, "a jump's end: stopped by it, not through it", (d["seaJumps"], d["jskiMaxAir"], d["jskiPos"]))
    # the swell bares a shallow one now and then: some runs at it fly, some skim
    hits = [sim("--trackfile", track("jump 0.15 0 length 16 height 1 depth 1.3"), "--state", 3, "--calmlake", "--pos", x0, -44.6, 1.5708, "--hold", "UP", seconds=12)["seaJumps"][1] > 0 for x0 in (60, 90, 120, 150)]
    check(any(hits) and not all(hits), "0.3 m under: the swell decides (runs that launched)", hits)
    # a car's landing thuds the camera too (it once came down a frame early and none of the landing ran)
    d = sim("--track", 0, "--state", 3, "--auto", seconds=150)
    check(d["camThuds"] >= 1 and d["bigAirs"] >= 1, "a car landing: the thud, and BIG AIR again", (d["camThuds"], d["bigAirs"]))


@test
def roam_has_weapons_and_a_giant_cactus_to_finish_dust_bowl():
    """3.6.10.53: roaming, every track has guns among its pick-ups and the rocket crates work, so every objective can be
    done; Wardens are announced and lit while the objectives want them. Dust Bowl's last objective is the Giant Cactus:
    it rises once the rest are done, fires spines, and falls to gunfire, rockets or blasts. Your own launcher and
    grenades hurt the Sand Elemental too."""
    for t in (0, 3):
        d = sim("--track", t, "--state", 3, "--mode", 1, seconds=0.3)
        check(d["townDrops"] >= 20 and d["townGuns"] >= 4, "track %d: guns among its pick-ups" % t, (d["townDrops"], d["townGuns"]))
    dust = os.path.join(ROOT, "tracks", "dust-bowl.fcft")
    d = sim("--trackfile", dust, "--state", 3, "--mode", 1, seconds=2)
    check(d["objKinds"][-1] == 9 and len(d["objKinds"]) == 4, "Dust Bowl: the Giant Cactus last", d["objKinds"])
    d = sim("--trackfile", dust, "--state", 3, "--mode", 1, seconds=40)
    check(d["cactus"][0] == 0, "not up while the rest are still to do", d["cactus"])
    d = sim("--trackfile", dust, "--state", 3, "--mode", 1, "--cactusnow", seconds=20)
    check(d["cactus"][0] == 2 and d["cactus"][3] >= 2 and d["cactus"][5] >= 1, "up: spine volleys, and they hit", d["cactus"])
    d = sim("--trackfile", dust, "--state", 3, "--mode", 1, "--cactusnow", "--onfoot", "--ads", "--aimcactus", "--gun", 6, "--keys", 6, seconds=40)
    check(d["cactus"][1] == 1 and d["cactus"][6] >= 5, "a sniper rifle brings it down", d["cactus"])
    f = []
    for t in range(5, 17): f += ["--fire", t]
    d = sim("--trackfile", dust, "--state", 3, "--mode", 1, "--cactusnow", "--rockets", 20, *f, seconds=20)
    check(d["cactus"][7] >= 3 and d["cactus"][2] < 1000, "rockets bite deep", d["cactus"])
    # Wardens: landing, announced and lit; the rocket crates out while roaming
    d = sim("--track", 0, "--state", 3, "--mode", 1, seconds=40)
    check(d["minis"] >= 1, "Hilltop: Wardens land while roaming", d["minis"])


@test
def every_city_has_its_eye():
    """3.6.10.55 (the user: each city needs an eye): the Eye comes up through any open ground on every track, sand,
    grass, snow, an empty lot, not just the desert's sand; never on the road, in the water, or in or on a building."""
    for t in (0, 1, 3, 6):
        d = sim("--track", t, "--state", 3, "--mode", 1, seconds=120)
        check(d["eyesMade"] >= 2, "track %d: Eyes come up while you roam" % t, d["eyesMade"])
    d = sim("--trackfile", os.path.join(ROOT, "tracks", "frostbite.fcft"), "--state", 3, "--mode", 1, seconds=120)
    check(d["eyesMade"] >= 2, "Frostbite: up through the snow", d["eyesMade"])


@test
def motion_blur_and_depth_of_field_are_settings_that_keep():
    """3.6.10.56: MOTION BLUR (off, low, high) and DEPTH OF FIELD (off, on) on the video page, saved with the rest. Motion
    blur is in the final pass on every platform (from the camera's turning alone where there's no depth copy: the 360,
    phones, the web); depth of field needs the PC's depth copy (OpenGL 4)."""
    d = sim("--track", 0, "--state", 3, seconds=0.2)
    check(d["camfx"] == [1, 1], "on by default: motion blur low, depth of field on", d["camfx"])
    d = sim("--track", 0, "--state", 3, "--mb", 2, 0, seconds=0.2)
    check(d["camfx"] == [2, 0], "--mb sets them", d["camfx"])
    run = _home()
    d = run(*_presses("F1", "TAB", "UP", "UP", "UP", "UP", "RIGHT", "UP", "LEFT", "ESCAPE"))   # (4.5.3 one UP more: CAMERA LENS)   # (the last two rows: MOTION BLUR up to HIGH; DEPTH OF FIELD can't change without OpenGL 4, as in these headless runs)
    check(d["camfx"] == [2, 1], "MOTION BLUR to HIGH on the video page; DEPTH OF FIELD stays (no OpenGL 4 here)", d["camfx"])
    d = run()
    check(d["camfx"] == [2, 1], "and remembered", d["camfx"])


@test
def render_the_facades_are_drawn_at_start():
    """3.6.10.57: the buildings' façade layers (facades.h: grime, graffiti, posters, shop signs and awnings, roller
    shutters, air conditioners, ivy, cracked plaster, drainpipes, window boxes, an old painted advert, rising damp), a
    texture array made at start-up and laid over the walls by the world's shader (PC, phones, web; not the 360)."""
    _shot("facades", "--track", 0, "--state", 3)
    if getattr(_shot, "last", None): check(_shot.last[1]["facadeLayers"] == 19, "twelve layers made, and (3.8.3, 3.8.4) the walls' seven textures", _shot.last[1]["facadeLayers"])


@test
def the_camera_has_its_moments():
    """3.6.10.60: a wreck near you (yours too) is seen from the side for a beat; a long jump eased back and up looking at
    the landing; a slide shown from its outside; a wall between camera and car pulled in front of. All camera: the race
    runs as before. (Headless runs don't draw, so the jump, slide and wall are seen in pictures; the wreck counts here.)"""
    t, k = find_key("courtyard")
    d = keyrun(t, k, "--gas", seconds=10)
    check(d["wrecks"] == 1 and d["camMoments"][0] == 1, "your wreck: the crash cam, once", (d["wrecks"], d["camMoments"]))
    d = sim("--seed", 5, "--track", 1, "--state", 3, "--auto", seconds=60)
    check(d["camMoments"][0] <= d["wrecks"] + 1, "no crash cam without a wreck", (d["camMoments"], d["wrecks"]))


@test
def the_text_is_rajdhani():
    """3.6.10.61 (the user: clean fonts, a bit edgy, instead of the old blocky text): every word the game draws is in
    Rajdhani Bold (SIL Open Font License, assets/fonts), from a distance-field atlas (tools/bake_font.py, font_sdf.h):
    letters their own widths now, sharp at any size, an outline and a soft shadow on every platform."""
    d = sim("--track", 0, "--state", 3, seconds=0.1)
    W, I, pad = d["fontW"]
    check(W > I * 1.8, "letters their own widths (WWW wider than III; the old font made them the same)", (W, I))
    check(14 < W < 30 and pad > 8, "a W about one and a half old letters wide (a real W is wide), controller buttons still inline", d["fontW"])
    hdr = open(os.path.join(ROOT, "src", "data", "font_sdf.h")).read(1000)
    check("Open Font License" in hdr and os.path.exists(os.path.join(ROOT, "assets", "fonts", "Rajdhani-OFL.txt")), "the font's licence travels with it", None)


@test
def the_buildings_have_architecture():
    """3.6.10.62 (the user: the buildings need to look a lot better architecturally, on the 360 and the PC): stone bases,
    a band over the shops, bands and corner pilasters on older blocks, cornices with a shadow line under them, mansard
    roofs with dormers, crowns on towers (pyramid, lantern and spire, stepped), fins and spandrels on glass, L-shaped
    flats. All geometry (world.h cityBuilding), so the 360 gets it too, thinner. The cost stays moderate: the city's
    building triangles before were 199036 / 121260 / 72780 on Hilltop, Bayside and Downtown."""
    for t, before in ((0, 199036), (1, 121260), (2, 72780)):
        n = sim("--track", t, "--state", 3, seconds=0.1)["bldTris"]
        check(before * 1.15 < n < before * 1.8, "track %d: the buildings have more to them, and not too much more" % t, (n, before))
    src = open(os.path.join(ROOT, "src", "engine", "world.h")).read()
    check(all(k in src for k in ("auto relief", "auto mansard", "auto crown", "auto glassSkin")), "the parts are there", None)
    led = src[src.index("auto ledge"):src.index("auto relief")]
    check(".box(" not in led and "top + 0.06f" not in src, "3.6.10.63 (the user: roof tops flickering on the 360): a ledge is a ring outside the wall, never a lid over the roof, and crowns sink into the roof instead of hovering over it", None)


@test
def bundled_tracks_reach_players_who_had_them_before():
    """3.6.10.36: a track that comes with a newer game reaches a player who had the older bundled ones (the old marker
    said all were in); one they delete stays deleted; a new player gets them all."""
    def run(home): subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 640x480x24", BIN, "--size", "320", "200", "--frames", "3", "--shot", os.path.join(home, "x.bmp")], env=dict(os.environ, HOME=home), capture_output=True, timeout=120)
    home = tempfile.mkdtemp(); tdir = os.path.join(home, ".fogcityfury", "tracks"); os.makedirs(tdir); open(os.path.join(tdir, ".bundled-2.9.9.21"), "w").close()
    run(home); have = sorted(f for f in os.listdir(tdir) if f.endswith(".fcft"))
    check(have == ["coral-lagoon.fcft", "harbour-dash.fcft", "marine-mayhem.fcft", "storm-point.fcft"], "a player from before: only the new ones put in (4.4: three more jetski tracks)", have)
    os.remove(os.path.join(tdir, "marine-mayhem.fcft")); run(home)
    check(not os.path.exists(os.path.join(tdir, "marine-mayhem.fcft")), "deleted: it stays deleted")
    home = tempfile.mkdtemp(); run(home); tdir = os.path.join(home, ".fogcityfury", "tracks")
    check(sorted(f for f in os.listdir(tdir) if f.endswith(".fcft")) == ["coral-lagoon.fcft", "dust-bowl.fcft", "frostbite.fcft", "harbour-dash.fcft", "marine-mayhem.fcft", "storm-point.fcft"], "a new player: all of them")


@test
def a_licensed_model_is_baked_not_shipped():
    """3.6.10.37: tools/bake_models.py turns a model zip you own into src/private/model_jetski.h, which git ignores and
    the game compiles in (never the web build). What it writes is the game's own triangles, scrambled: no OBJ, PNG or
    zip in it, the same triangles the game makes from the zip itself."""
    import zipfile, zlib, struct, io
    tmp = tempfile.mkdtemp()
    def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    rows = b"".join(b"\0" + bytes([30, 160, 220] * 4) for _ in range(4))
    pngb = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 4, 4, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")
    tex = io.BytesIO(); zipfile.ZipFile(tex, "w", zipfile.ZIP_DEFLATED).writestr("FINAL_jetski_1001_BaseColor.png", pngb)
    objtext = "v 0 0 0\nv 1 0 0\nv 0 0.4 0\nv 1 0.4 0\nv 0.5 0.6 0.2\nvt 0.5 0.5\nvn 0 1 0\nf 1/1/1 2/1/1 3/1/1\nf 2/1/1 4/1/1 3/1/1\nf 3/1/1 4/1/1 5/1/1\n"
    zp = os.path.join(tmp, "Jet Ski.zip")
    with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("Jet_Ski/Jet_Ski.obj", objtext); z.writestr("Jet_Ski/textures.zip", tex.getvalue())
    out = os.path.join(tmp, "model_jetski.h")
    r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "bake_models.py"), zp, out], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0 and os.path.exists(out), "baked", r.stdout + r.stderr)
    h = open(out).read()
    check("namespace baked_jetski" in h and "NV = 5, NI = 9" in h, "the game's triangles: 3 of them, 5 corners", h[:400])
    check("v 0 0 0" not in h and "PNG" not in h and "IHDR" not in h and "Jet_Ski" not in h, "nothing of the zip, the OBJ or the PNG in it")
    home = tempfile.mkdtemp(); old = os.environ.get("HOME"); os.environ["HOME"] = home
    try:
        md = os.path.join(home, ".fogcityfury", "models"); os.makedirs(md); shutil.copy(zp, md)
        d = sim("--track", 1, "--state", 3, "--mode", 1, seconds=1)
        check(d["jskiTris"] == 3 and d["jskiBaked"] == 0, "and the game makes the same 3 from the zip (triangles, built in)", (d["jskiTris"], d["jskiBaked"]))
    finally:
        if old is None: os.environ.pop("HOME", None)
        else: os.environ["HOME"] = old
    ign = open(os.path.join(ROOT, ".gitignore")).read()
    check("/src/private/" in ign, "git ignores src/private/")
    js = open(os.path.join(ROOT, "src", "actors", "jetski.h")).read()
    check('!defined(__EMSCRIPTEN__)' in js and '__has_include("../private/model_jetski.h")' in js, "the web build never takes it in")
    # (a build made with one: the model when there is no models folder)
    if os.path.exists(os.path.join(ROOT, "src", "private", "model_jetski.h")):
        d = sim("--track", 1, "--state", 3, "--mode", 1, seconds=1)
        check(d["jskiLicensed"] == 1 and d["jskiBaked"] == 1, "this build has one built in: used with no models folder", (d["jskiLicensed"], d["jskiBaked"]))


@test
def the_jetski_settings_file_is_documented():
    """3.6.10.32: docs/jetski.cfg (the file you copy beside your model to tune the jetski) has every setting the game
    has, at the value it is built with, so loading it changes nothing."""
    out = subprocess.run([BIN, "--jetcfg"], capture_output=True, text=True, timeout=30).stdout
    built = dict(l.split(" = ") for l in out.splitlines() if " = " in l)
    doc = {}
    for l in open(os.path.join(ROOT, "docs", "jetski.cfg")):
        l = l.split("#")[0].strip()
        if l: k, v = [x.strip() for x in l.split("=")]; doc[k] = v
    check(len(built) >= 40 and set(built) == set(doc), "every setting, and only those", (sorted(set(built) - set(doc)), sorted(set(doc) - set(built))))
    check(all(float(built[k]) == float(doc[k]) for k in built if k in doc), "at the built-in values", [k for k in built if k in doc and float(built[k]) != float(doc[k])])


@test
def the_editor_places_islets_with_a_sandbar():
    """3.6.10.23: the ISLETS tool. A click on land is refused; a click in the sea puts an islet there with a sandbar of
    shallow water from the nearest shore; + makes it bigger, R gives it a lighthouse. A key hidden on it is reached by
    driving along the bar, without sinking. The file says so and loads back."""
    tmp = tempfile.mkdtemp()
    try:
        d = sim("--state", 2, "--tracksdir", tmp, "--ednew", "--edscript", "tool 6;down 0 0;up;down 0 -650;up;key plus;key r;wait;tool 5;down 0 -650;up;wait", seconds=1)
        f = os.path.join(tmp, "my-track.fcft"); text = open(f).read() if os.path.exists(f) else ""
        isl = [l for l in text.splitlines() if l.startswith("islet")]
        check(len(isl) == 1 and "radius 15" in isl[0] and "lighthouse" in isl[0], "one islet in the file (the click on land refused), bigger, with a lighthouse", isl)
        r = sim("--trackfile", f, "--state", 3, "--mode", 1, "--keyrun", 0, seconds=30)
        check(r["keys"] & 1 and r["sinks"] == 0 and 1.5 < r["y"] < 4, "its key is reached over the sandbar: collected, not sunk, standing on the islet", (r["keys"], r["sinks"], r["y"]))
        open(f, "w").write(text.replace(isl[0], "islet 0 0 radius 1e9 lighthouse\nislet nan nan\n" + isl[0]))
        r = sim("--trackfile", f, "--state", 3, "--mode", 1, "--keyrun", 0, seconds=30)
        check(r["keys"] & 1 and r["sinks"] == 0, "an islet on land and one of rubbish numbers are left out; the real one still stands", (r["keys"], r["sinks"]))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def a_car_floats_before_it_sinks():
    """3.6.10.23: water physics. Deep water carries a car on the real surface for about three seconds (it does not
    sink at once); the shallows only drag at it."""
    t, k = find_key("pier")
    d = keyrun(t, k, "--gas", seconds=8.5)
    check(d["dead"] == 0 and d["sinks"] == 0 and d["floatT"] > 1.0, "off the pier: afloat, not sunk", (d["dead"], d["sinks"], d["floatT"]))
    t, k = find_key("island")
    d = keyrun(t, k)
    check(d["keys"] & (1 << k) and d["floatT"] < 0.3 and d["sinks"] == 0, "over a sandbar the car keeps its wheels on the bed", (d["keys"], d["floatT"], d["sinks"]))


@test
def the_editor_makes_a_track_you_can_race():
    """The editor, driven by its test script: a new track, a point moved, a point added, a lagoon dug, a tunnel under
    it, a shortcut. It saves the track as a file; the file loads; a race on it finishes, through the tunnel."""
    tmp = tempfile.mkdtemp()
    try:
        script = ("down -380 -60;move -420 -20;up;down 150 -345;move 160 -400;up;tool 1;down 420 -40;up;" + "key minus;" * 24 + "key rb;key rb;key rb;wait;"
                  "tool 2;down 330 -230;up;down 300 240;up;wait;tool 3;down -150 320;up;down -330 -265;up;down 0 362;up;down -330 110;up;wait")
        d = sim("--state", 2, "--tracksdir", tmp, "--ednew", "--edscript", script, seconds=1)
        check(d["track"] == NTRACKS, "the new track is added after the built-in ones", d["track"])
        ta, tb, ga, gb = d["tunnel"]
        check(0 < ta < ga < gb < tb, "its tunnel runs under the lagoon that was dug, glass in the middle", d["tunnel"])
        check(d["tubeDirt"] == 0, "no ground pokes into the tube", d["tubeDirt"])
        check(d["shortcuts"].count(";") == 0 and d["branchLen"] > 100, "one shortcut (the one across the start line was refused)", d["shortcuts"])
        f = os.path.join(tmp, "my-track.fcft")
        check(os.path.exists(f), "the track was saved as my-track.fcft")
        text = open(f).read()
        check("road" in text and "tunnel" in text and "branch" in text and text.count("hill") == 4, "the file has the road, four hills, the tunnel and the shortcut")
        u = sim("--state", 2, "--tracksdir", tmp, "--track", 0, "--edcopy", "--edscript", "down -460 -240;move -300 -200;up;wait;key z;wait", seconds=1)
        a = sim("--track", 0, "--state", 3, "--mode", 1, seconds=0.3)
        check(u["track"] == NTRACKS + 1 and u["trackLen"] == a["trackLen"], "SHIFT+F4 on a built-in track edits a copy; undo puts the moved point back", (u["track"], u["trackLen"], a["trackLen"]))
        b = sim("--track", 0, "--state", 3, "--mode", 1, seconds=0.3)
        check(b["trackLen"] == a["trackLen"], "the built-in track itself is untouched")
        r = sim("--trackfile", f, "--state", 3, "--auto", "--nobotguns", seconds=260)
        check(r["finished"] == 1 and r["sinks"] == 0 and r["wrecks"] == 0, "a three-lap race on it finishes: nobody sinks, nothing to hit", (r["finished"], r["sinks"], r["wrecks"]))
        r = sim("--trackfile", f, "--state", 3, "--auto", "--mode", 2, seconds=330)
        check(r["finished"] == 1, "a rampage race on it finishes too", r["finished"])
        t = sim("--trackfile", f, "--state", 2, "--edit", "--edscript", "key enter", "--auto", seconds=40)
        check(t["state"] == 3 and t["maxSpeed"] > 20, "Enter in the editor starts a test drive", (t["state"], round(t["maxSpeed"])))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def tall_grass_hides_you_crouching():
    """6.8 (the user, with a picture of a windy green hillside: "Could we do grass like this ?"): crouched in the tall grass you are hidden;
    standing, in short grass, or just after a shot you are not. The battle royale's bots go by it, and hide from each other by it."""
    def at(x, z, *a, **k): return _roam(0, "--footat", x, z, 0.6, *a, seconds=k.get("s", 4))[0]["meadow"]
    tall = at(-260, 40, "--holdat", "0.5:C:9"); check(tall[0] > 0.8 and tall[1] == 1, "crouched in the tall grass: hidden", tall)
    up = at(-260, 40); check(up[0] > 0.8 and up[1] == 0, "standing: seen", up)
    shot = at(-260, 40, "--con", "-god;give all", "--holdat", "0.5:C:9", "--holdat", "3:F:0.3"); check(shot[1] == 0, "a shot gives you away", shot)
    town = at(-300, -60, "--holdat", "0.5:C:9"); check(town[0] < 0.3 and town[1] == 0, "no hiding in the street", town)
    src = open(os.path.join(ROOT, "src/game/br.h")).read(); check("inGrass(o)" in src, "the bots' eyes go by it")


@test
def draw_distance_and_no_pop_in():
    """6.9.5 (the user: "popin with flowers etc is annoying. can we have a draw distance slider"): the slider takes everything further off or
    nearer, and nothing in the field has a hard edge: each blade, flower and fern grows. (--render: what is drawn at three settings.)"""
    sh = open(os.path.join(ROOT, "src/base/shaders.h")).read(); m = sh[sh.index("VS_MEADOW = "):sh.index("VS_TREE = ")]
    check("step(1.0 - inn" not in m and "smoothstep(17.0, 24.0, d)" not in m, "nothing in the meadow comes all at once, and no edge for the flowers at 24 m")
    sc = [l for l in m.splitlines() if "sc *=" in l or "float sc =" in l]; check(len(sc) >= 2 and not any("length(vec3" in l for l in sc) and "*lens*" in m, "the camera never lowers the grass: a blade at the lens only thins", len(sc))
    for f, n in (("game/meadow.h", 1), ("game/scene.h", 5), ("game/interior_play.h", 3), ("actors/physobj.h", 1), ("game/br.h", 1)):
        t = open(os.path.join(ROOT, "src", f)).read(); check(t.count("drawFar(") + t.count("drawK()") >= n, f + " goes by the slider")
    if RENDER:
        r = []
        for k in (25, 50, 100): _shot("draw%d" % k, "--track", 0, "--state", 3, "--mode", 1, "--seed", 1, "--skip", 20, "--cam", -200, 13.5, 340, -200, 9.5, 400, "--set", "opt_draw", k); r.append(_shot.last[1]["meadow"])
        check(r[0][3] < r[1][3] < r[2][3] and 0 < r[0][6] < r[1][6] < r[2][6], "more blades and flowers the further it is set", [(q[3], q[6]) for q in r])


@test
def no_grass_through_the_pavers():
    """6.9.3 (the user: "grass grows through pavers"): the paving runs 6.5 m out from a building (8.5 in town); no grass on any of it."""
    for t in (0, 3, 4, 5, 6):
        g = sim("--track", t, "--state", 3, "--mode", 1, seconds=0.1)["grassPaved"]; check(g[1] > 1000 and g[0] == 0, "track %d: none where the paving is" % t, g)


@test
def grass_grows_in_the_fields_only():
    """Open grassland has tufts of grass; the town, the road and its verge have none; --nograss turns it off."""
    field = sim("--track", 3, "--state", 3, "--mode", 1, "--pos", -420, -285, 0, seconds=1)
    off = sim("--track", 3, "--state", 3, "--mode", 1, "--pos", -420, -285, 0, "--nograss", seconds=1)
    flat_ = sim("--flat", "--state", 3, "--mode", 1, seconds=1)
    check(field["grassNear"] > 300, "tufts in the park", field["grassNear"])
    check(off["grassNear"] == 0 and flat_["grassNear"] == 0, "none with --nograss or on the test plane", (off["grassNear"], flat_["grassNear"]))


@test
def some_ufos_come_down_in_the_sea():
    """Each Warden has three UFOs. Now and then one that is shot down lands in the water with a splash and sinks
    (no wreck is left); the rest still leave wrecks on land."""
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--auto", seconds=240)
    check(d["ufoSplashes"] >= 1 and d["ufoWrecks"] >= 3, "splashes in the sea, wrecks on land", (d["ufoSplashes"], d["ufoWrecks"]))
    check(d["ripples"] >= d["ufoSplashes"], "each splash rings the water", (d["ripples"], d["ufoSplashes"]))


@test
def bundled_tracks_match():
    """2.9.9.21: the desert and ice tracks are baked into the game (src/data/tracks_bundled.h) and put into the player's
    own tracks folder the first time it runs; the copies must match tracks/. A game run with a fresh HOME gets them."""
    h = open(os.path.join(ROOT, "src", "data", "tracks_bundled.h")).read()
    for f in ("dust-bowl.fcft", "frostbite.fcft", "marine-mayhem.fcft", "storm-point.fcft", "coral-lagoon.fcft", "harbour-dash.fcft"):
        t = open(os.path.join(ROOT, "tracks", f)).read()
        check(('{ "%s", R"FCFT(' % f) + t + ')FCFT" }' in h, "%s baked in, the same as tracks/%s" % (f, f))
    home = tempfile.mkdtemp(); env = dict(os.environ, HOME=home)
    subprocess.run([BIN, "--sim", "--seconds", "0.1"], env=env, capture_output=True, timeout=60)
    check(not os.path.exists(os.path.join(home, ".fogcityfury", "tracks", "dust-bowl.fcft")), "a test run (--sim, no saving) leaves the folder alone")


@test
def people_on_foot_bend_like_skin():
    """2.9.9.22: the people on foot are one smooth body: arms and legs each one unbroken tube, weighted across the
    elbows, knees, shoulders, hips and neck, bent by the pose system's ten bones every frame (on the CPU; the 360 keeps
    the rigid parts). Every pose bends it without a broken vertex, and nothing strays far from its bone."""
    d = sim("--state", 3, "--track", 1, seconds=0.2)
    check(d["skinOn"] == 1 and 3000 < d["skinVerts"] < 8000 and d["skinBlend"] > 500, "one body, blended at the joints", (d["skinOn"], d["skinVerts"], d["skinBlend"]))
    check(d["skinRestErr"] < 1e-4, "standing, it's exactly the body as built", d["skinRestErr"])
    check(d["skinBad"] == 0 and 0.003 < d["skinStray"] < 0.12, "through every pose: nothing broken, and the joints bend (a few cm), not tear", (d["skinBad"], d["skinStray"]))
    n = sim("--state", 3, "--track", 1, "--noskin", seconds=0.2)
    check(n["skinOn"] == 0, "--noskin: the rigid parts", n["skinOn"])
    check(d["footCamSide"] > 0.3, "2.9.9.26 on foot the camera is over your right shoulder (you on the left of the screen)", d["footCamSide"])
    l = sim("--state", 3, "--track", 1, "--shoulder", 1, seconds=0.2)
    check(l["footCamSide"] < -0.3, "--shoulder 1 (the Options page): over your left (you on the right)", l["footCamSide"])
    check(d["gunModelTris"] > 8000, "2.9.9.25 the guns are the real models (CC0 pack), not boxes", d["gunModelTris"])


@test
def the_base_has_the_rifle_an_eye_and_guards():
    """6.5 (the user: "making the bunkers an area where you can get the sniper ... have warden minis in there as well ... Free roam needs
    the eyeball taken out and wardens spawning from it. The bunkers needs an eyeball that sees you and spawns warden minis"): no Eye on
    any island; in the base one hangs by the rifle, with four mini Wardens about. Left staring at you it sounds the alarm, and three
    more come; shot, it is blinded. The guards find you and hurt you, and never leave the base's floor."""
    for t in (2, 6): d = sim("--track", t, "--state", 3, "--mode", 1, "--onfoot", seconds=90); check(d["eyesMade"] == 0 or d["eye0"][1] < -1500, "no Eye on the island", (t, d["eyesMade"], d["eye0"]))
    at = {"FCF_DEEPAT": "36 -2598 -36 1.88"}
    a, _ = _roam(0, "--noui", "--minishold", seconds=20, env=at); g = a["guards"]
    check(a["eyesMade"] == 1 and a["eyesMarks"] >= 1 and a["eyesSent"] >= 2 and g[0] >= 6, "it sees you, and more come", (a["eyesMade"], a["eyesMarks"], a["eyesSent"], g))
    b, _ = _roam(0, "--minishold", "--eyeshots", 12, seconds=8, env=at); check(b["eyesBlinded"] == 1 and b["eyesMarks"] == 0, "shot, it is blinded first", (b["eyesBlinded"], b["eyesMarks"]))
    c, _ = _roam(0, "--seed", 2, seconds=9, env=at); check(c["guards"][3] >= 1 and c["meHp"] < 100, "the guards come for you", (c["guards"], c["meHp"]))


@test
def the_wardens_in_the_base_fight_as_a_squad():
    """6.7: they hear, look, keep your head down, go from cover to cover, come round and throw a grenade, with their chainguns; lost,
    they look for you and in the end go back to their rounds. A shot is heard through a wall and brings them; creeping is not."""
    at = {"FCF_DEEPAT": "36 -2598 -36 1.88"}; A = [_roam(0, "--seed", s, "--con", "-god", seconds=30, env=at)[0]["squad"] for s in (1, 2, 3)]; tot = [sum(q[i] for q in A) for i in range(len(A[0]))]
    check(tot[1] >= 1 and tot[2] >= 1 and tot[3] >= 1 and tot[4] >= 1 and tot[7] >= 6, "suppressed, in cover, round the side, a grenade, on the radio", A)
    b = _roam(0, "--seed", 1, seconds=20, env=at)[0]; check(b["guards"][3] >= 1, "their rounds find you", b["guards"])


@test
def bots_see_ahead_and_turn_to_what_they_hear():
    """6.7: in the battle royale a bot sees what is in front of it and hears guns and feet: it turns to them, now and then goes to see."""
    p = subprocess.run([BIN, "--sim", "--nosave", "--br", "--brtrack", "0", "--seed", "1", "--noui", "--seconds", "260"], capture_output=True, text=True, timeout=300, cwd=ROOT); q = json.loads([l for l in p.stdout.splitlines() if l.startswith('{"br"')][-1])["senses"]
    check(q[0] > 50 and q[2] >= 20 and q[3] >= 1, "noises made, turned to, gone to see", q)


@test
def the_dead_fall_limb_by_limb():
    """6.9 ragdolls: killed, a body is made from the pose it was in, falls, and lies on the ground: not under it, not over it, not standing."""
    at = ["--footat", -270, 30, 2.2]; env = {"FCF_DEBRIS": "1", "FCF_SLAY": "2 3 1"}
    a = _roam(0, *at, seconds=2.15, env=env)[0]["dolls"]; check(a[0] == 1 and a[1] == 1 and a[3] > 1.1, "one body, still upright as it is hit", a)
    b = _roam(0, *at, seconds=3.5, env=env)[0]["dolls"]; check(b[1] == 1 and b[3] < 0.9 and -0.02 < b[2] < 0.35, "down, on the ground", b)
    c = _roam(0, *at, seconds=3.5, env={"FCF_SLAY": "2 3 1"})[0]["dolls"]; check(c[0] == 0, "none without the physics: the old falls", c)


@test
def buildings_come_down_in_pieces_and_to_your_rockets():
    """6.9 (the user: "several rockets need to bring down buildings"): the fourth rocket brings a building down, three do not, a second
    lot does nothing more; its walls and floors fall in pieces, land, and lie in a heap that goes to sleep. A race is the same with it or without."""
    e = {"FCF_DEBRIS": "1", "FCF_FALL": "1"}; g = ("--mode", 1)
    def go(n, secs): return _roam(0, seconds=secs, env=dict(e, FCF_ROCKETS=str(n)))[0]
    a = go(3, 4); check(a["fallen"] == 0 and a["crumble"][0] == 0, "three rockets: it stands", (a["fallen"], a["crumble"]))
    w = go(4, 4.5); check(w["fallen"] == 0 and w["doomed"] == [1, 1], "6.9.6 the last one hit: a warning first (the user: \"Players need to be warned that collapse is imminent\")", w["doomed"]); b = go(6, 18); check(b["fallen"] == 1 and b["crumble"][0] == 1 and 120 <= b["crumble"][1] <= 460, "the fourth brings it down, in pieces", (b["fallen"], b["crumble"]))
    check(0.5 < b["crumble"][2] < 16 and b["crumble"][3] > -3, "a heap on the ground, nothing under it", b["crumble"])
    # 6.9.4 (the user: "buildings falling grind everything to a halt and it looks bad as its square pieces"): cracked into cells, worked out on a
    # thread and played back; its points streamed once a frame, never a new mesh; none of it in the everyday physics
    c = open(os.path.join(ROOT, "src", "game", "crumble.h")).read(); v = open(os.path.join(ROOT, "src", "platform", "gfx_vk.h")).read()
    check("SDL_CreateThread(worker" in c and "uPoseOn" in c and "crack(w, h, cells, r)" in c and "rigid::box(" not in c, "cracked, off the main thread, streamed")
    check("static void meshStream(" in v and "data(b, v, (size_t)nv * 48, true)" in v, "from the ring in Vulkan"); check(b["bits"][1] <= 5, "nothing of it left in the physics", b["bits"])


@test
def every_building_falls_as_what_it_is():
    """7.0.3 (the user: "all buildings need to collapse as their own building type"): a building without rooms is made once more from its own numbers
    and broken, never a plain block in its place; and each comes down as what it is made of: boards, sheets, blocks, bricks, glass."""
    for tr, kinds in ((0, (0, 1, 2, 3, 4)), (1, (5,)), (3, (3,))):
        for k in kinds:
            for bare in ("0", "1") if tr != 1 else ("1",):
                e = {"FCF_FALL": "1", "FCF_DEBRIS": "1", "FCF_FALLKIND": str(k), "FCF_FALLBARE": bare}
                d = _roam(tr, seconds=9, env=e)[0]
                if d["fallen"] == 0 and bare == "1": continue   # (none of that made without rooms there)
                check(d["fallen"] == 1 and d["fellReal"] == 1, "it broke up as itself", (tr, k, bare, d["fallen"], d["fellReal"], d["crumble"]))
                check(d["fellSunk"] <= 2, "and it did not go through the ground (one or two may lie against a kerb)", (tr, k, bare, d["fellSunk"], d["crumble"]))
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read(); check("void buildAgain(const Lot& l, BOut& bo) const { cityBuilding(l.px" in w, "from its own numbers")


@test
def the_xbox_360_is_gone():
    """6.9.9 (the user: "Is there anything to cleanup and optimise in the codebase?"): its back end, its tools and its switches in 56 files. What every
    other build compiles was the same text before and after, line numbers apart. And everybody credited is on the credits' screen."""
    left = [os.path.relpath(os.path.join(d, n), ROOT) for d, _, fs in os.walk(os.path.join(ROOT, "src")) for n in fs if n.endswith((".h", ".cpp")) and "FCF_GFX_XSDK" in open(os.path.join(d, n), errors="replace").read()]
    check(not left and not os.path.exists(os.path.join(ROOT, "xenon")), "no switch or tool of it left", left[:5])
    h = open(os.path.join(ROOT, "src/game/hud.h")).read(); check("column(CODE, (int)std::size(CODE)" in h and "column(ART, (int)std::size(ART)" in h, "the credits' screen shows all of its list")


@test
def ray_tracing_does_not_stop_the_card():
    """6.9.8 (the user, on low: "is there a way of improving RT?"): a mesh streamed in or out as you move neither stops the graphics card, nor sends
    every triangle's look again, nor throws the denoiser's history away; a tower that is down is not looked past by every ray; a body for the
    rays, a monster and an eye go into the memory they have."""
    r = open(os.path.join(ROOT, "src/base/rt_vk.h")).read(); up = r[r.index("static void onUpload("):r.index("static void onDraw(")]
    check("vkDeviceWaitIdle" not in up and "S.reset = true" not in up, "no stop and no lost history for a streamed mesh")
    check("if (looksUsed() && !S.matDirty)" in r and "freeBuf(b->in)" in r, "new looks go after the old; what a mesh was built from is let go")
    check("!isTower(k)" in open(os.path.join(ROOT, "src/game/collapse.h")).read(), "fallen towers are not on the rays' list")
    for f in ("actors/ualbody.h", "game/eyeball.h", "game/q2mon.h"): check("gfx::meshStream(" in open(os.path.join(ROOT, "src", f)).read(), f + ": into the memory it has")
    sp = open(os.path.join(ROOT, "src/data/rt_spirv.h")).read(); check("SPV_TRACE" in sp, "the shaders are there")


@test
def what_is_in_a_building_falls_with_it():
    """6.9.6 (the user: "boxes and barrels need to fall with the buildikng as well", "Can we efficiently bring down the building without switching
    to the curtains etc"): the crates and drums of a building, its doors and lifts, and in a battle royale its loot, are not left in the air; and it
    is the building's own mesh that breaks, sent once, moved by a small table."""
    e = {"FCF_DEBRIS": "1", "FCF_FALL": "1.5", "FCF_FALLFULL": "1"}
    d = _roam(0, seconds=14, env=e)[0]; q = d["fellStuff"]; check(d["fallen"] == 1 and q[0] >= 10, "a stocked building is down", q); check(q[4] >= 3, "some of it out in the street", q[4]); check(q[2] == 0, "no door left standing", q[2]); check(d["crumble"][1] >= 200, "in pieces", d["crumble"])
    q = _roam(0, seconds=14, env=dict(e, FCF_DEBRIS=""))[0]["fellStuff"]; check(q[0] >= 10 and q[1] == 0, "with no pieces to fall among they fall all the same", q)
    m = _roam(0, seconds=6, env={"FCF_FALL": "1", "FCF_FALLMANY": "40"})[0]; check(m["fallen"] == 40, "6.9.7 no limit of four (the user: \"It's a bit silly not being able to down buildings all of a sudden\")", m["fallen"])
    c = open(os.path.join(ROOT, "src/game/crumble.h")).read(); h = open(os.path.join(ROOT, "src/game/collapse.h")).read()
    check("S.all.upload(o.m)" in c and "gfx::RGBA32F, PW, 2" in c and "meshStream" not in c, "the pieces sent once, then only where they are"); check("crumbleOn(k) && !crumbleDrawn(k)" in h, "the building stands till its pieces take its place")


@test
def cases_and_dirt_land_and_lie_still():
    """6.7 (the user: "add physx or some other open source physics engine for bullet casings, and dirt etc", "if Jolt can do it, all good"):
    a rifle's cases fly out, meet a base's floor and lie on it (never through it), as do chips where the rounds land; a blast throws earth
    about, and it comes down on the ground; a race with it on is the race without it."""
    at = {"FCF_DEEPAT": "36 -2598 -36 1.88", "FCF_GUARDS": "0", "FCF_DEBRIS": "1"}
    d, _ = _roam(0, "--con", "-god;give all", "--press", "1.7:2", "--holdat", "2.0:F:2", seconds=9, env=at); b = d["bits"]; check(b[0] == 1 and b[3] >= 15 and b[1] >= 25, "cases and chips about", (b, d["struck"])); check(b[2] <= b[1] * 0.4, "most at rest", b); check(d["bitsLow"][0] > -2.2 and d["bitsLow"][2] <= 1, "on the floor (a chip may go into the wall it came from)", d["bitsLow"])
    e, _ = _roam(0, seconds=8, env={"FCF_BURST": "2", "FCF_DEBRIS": "1"}); check(e["bits"][4] >= 12 and e["struck"][0] >= 1, "earth thrown", (e["bits"], e["struck"])); check(e["bits"][1] >= e["bits"][4] * 0.7 and e["bitsLow"][2] <= 3, "and come down", (e["bits"], e["bitsLow"]))
    r = []
    for k in ("", "1"):
        os.environ["FCF_DEBRIS"] = k; r.append(sim("--track", 0, "--state", 3, "--auto", "--seed", 3, seconds=20)) if k else (os.environ.pop("FCF_DEBRIS"), r.append(sim("--track", 0, "--state", 3, "--auto", "--seed", 3, seconds=20)))
    os.environ.pop("FCF_DEBRIS", None); check((r[0]["x"], r[0]["z"]) == (r[1]["x"], r[1]["z"]), "the race the same", (r[0]["x"], r[1]["x"]))


@test
def numbers_are_tuned_by_file_console_and_code():
    """6.6 (the user: "Maybe a config file for the maps etc. Like to be able to tune things. Also cvars", "HJBGOD for God mode and
    HJBALLSTUFF For all items and god mode"): a config folder's files set the game's numbers and choose the maps, a mistake in one is
    said and passed over; --set and the console do the same; the codes are typed, one key after another."""
    B = {"FCF_DEEPSEE": "0"}; d, _ = _roam(0, seconds=6, env=B); check(d["guards"][0] == 4 and d["cheat"][0] == 0 and d["cheat"][6] == 0, "as it comes", (d["guards"], d["cheat"]))
    with tempfile.TemporaryDirectory() as t:
        open(os.path.join(t, "a.cfg"), "w").write("bunker_guards 7   // a remark\nnonsense 4\nfoot_run abc\n"); open(os.path.join(t, "maps.cfg"), "w").write("bunkers hilltop grind\n")
        e, err = _roam(0, "--config", t, seconds=6, env=B); check(e["guards"][0] == 7 and e["guards"][4] != d["guards"][4], "seven guards, on another map", (e["guards"], d["guards"])); check("nonsense" in err and "not a number: abc" in err, "its mistakes are said", err[-300:])
    f, _ = _roam(0, "--set", "bunker_guards", 9, seconds=6, env=B); check(f["guards"][0] == 9, "--set", f["guards"])
    c = sim("--track", 0, "--state", 3, "--mode", 1, "--onfoot", "--con", "-god;give all;foot_run 9", seconds=3)["cheat"]; check(c[0] == 1 and c[1] > 0 and c[3] == 20 and c[6] == 1, "the console", c)
    keys = lambda w: [x for k, ch in enumerate(w) for x in ("--press", "%.2f:%s" % (1 + k * 0.05, ch))]
    c = sim("--track", 0, "--state", 3, "--mode", 1, "--onfoot", *keys("HJBGOD"), seconds=3)["cheat"]; check(c[0] == 1 and c[1] == 0, "HJBGOD", c)
    c = sim("--track", 0, "--state", 3, "--mode", 1, "--onfoot", *keys("HJBALLSTUFF"), seconds=3)["cheat"]; check(c[0] == 1 and c[1] > 0 and c[4] == 100, "HJBALLSTUFF", c)


@test
def the_race_screens_have_three_modes_and_dry_cars():
    """6.6 (the user: "Get rid of the career mode and the "Champ" mode as it's not needed"): RACE, ROAM and MANIC, round and round."""
    seen = []
    for k in range(4): seen.append(sim("--state", 2, "--press", "0.2:DOWN", "--press", "0.3:DOWN", *[x for i in range(k) for x in ("--press", "%.1f:RIGHT" % (0.5 + i * 0.2))], seconds=2)["selMode"])
    check(seen == [0, 1, 4, 0], "race, roam, manic, race", seen)


@test
def a_key_found_in_the_battle_royale_opens_the_bunkers():
    """6.6 (the user: "the keys are useless now. maybe they can be found during BR for opening the bunkers. 3 bunkers per track. 1 key opens
    all"): locked without one; with one, all three; and the gauntlet's duels go on, in their own level, while you are down in another."""
    os.environ["FCF_BUNKER"] = "1 0"; b = _br("--br", "--brtrack", 0, "--seed", 5, "--hold", "1.5:W", seconds=60)["bunker"]; check(b[0] == 0 and b[1] == 0 and b[3] == 0 and b[5] == 24, "no key: shut; 24 crates have one", b)
    for i in range(3):
        os.environ["FCF_BUNKER"] = "%d 1" % i; d = _br("--br", "--brtrack", 0, "--seed", 5, "--hold", "1.5:W", seconds=150); b = d["bunker"]
        check(b[0] == 1 and b[1] == 1 and b[2] == i and b[3] == 1 and b[4] == 3 and d["bunkerAt"][1] < -2500, "bunker %d: down in it" % i, (b, d["bunkerAt"])); check(d["gauntlet"][2] >= 2 and d["gauntlet"][3] >= 1, "duels fought meanwhile", d["gauntlet"])
    del os.environ["FCF_BUNKER"]


@test
def duos_is_the_last_team_standing():
    """6.5 (the user: "Duos mode as well"): the battle royale in teams of two. Your partner stays by you, a whole match ends with one
    team, and both of a team have the one place."""
    for seed in (3, 4):
        d = sim("--duos", "--footai", "--brtrack", 0, "--seed", seed, seconds=1000); u = d["duos"]
        check(u[0] == 1 and u[1] == 1 and d["winner"] >= 0, "one team is left", (u, d["winner"])); check(u[2] > 0 and u[4] < 60, "your partner keeps by you", u)
        check(d["winner"] < 2 or d["myPlace"] == u[5] > 1, "a team has one place", (d["winner"], d["myPlace"], u))


@test
def the_drive_probe_writes_reads_and_replaces():
    """3.6.8: the drive probe (the track cache's first step) makes its folder in the save folder, writes 16 MB, reads it back
    with every byte right, and a file renamed over another replaces it. It leaves no files behind."""
    home = tempfile.mkdtemp()
    p = subprocess.run([BIN, "--driveprobe", "--sim", "--seconds", "1", "--track", "0"], capture_output=True, text=True, timeout=120, env=dict(os.environ, HOME=home))
    lines = [l for l in p.stderr.splitlines() if l.startswith("probe:")]
    check(any("folder made" in l for l in lines), "the cache folder is made", lines[:1])
    check(any("every byte right: yes" in l for l in lines), "16 MB written and read back intact", lines)
    check(any("rename over an existing file: yes" in l for l in lines), "a file renamed over another replaces it", lines)
    left = [f for _, _, fs in os.walk(home) for f in fs if f.startswith("probe")]
    check(not left, "nothing left behind", left)


@test
def the_world_is_the_same_on_any_number_of_threads():
    """3.1 and 3.2: the world is built on all the machine's cores (jobs.h) with wide maths (simd.h): the ground, the road
    stamped into it (four squares at a time), every building and tree (their random numbers drawn in order, their
    meshes made on the workers and joined in order), the lamps, the sea. Whatever the threads, and with the plain maths
    (--nosimd), it comes out the same bytes, by checksum: heights, the distance-to-road map, the terrain mesh, every
    prop mesh and collision box. On every kind of track, the desert and the ice included. (3.6.2: the props, the 360's
    layout and the sea were also checked byte for byte against the build before, with the 360's cell layout built on
    the PC.) The walking mesh (Recast, in 4 x 4 tiles on the workers) comes out the same on any number of threads too."""
    for tr in (0, 1, 6, os.path.join(ROOT, "tracks", "dust-bowl.fcft"), os.path.join(ROOT, "tracks", "frostbite.fcft")):
        trk = ("--trackfile", tr) if isinstance(tr, str) else ("--track", tr); tr = os.path.basename(tr) if isinstance(tr, str) else tr
        one = sim(*trk, "--threads", 1, "--nosimd", seconds=0.5)
        check(one["threads"] == 1 and one["jobRuns"] == 0, "track %s, --threads 1: no workers" % tr, (one["threads"], one["jobRuns"]))
        for args in (("--threads", 1), ("--threads", 4), ("--threads", 8), ("--threads", 3, "--nosimd")):
            d = sim(*trk, *args, seconds=0.5)
            check(d["worldSum"] == one["worldSum"] and d["worldSum"] != 0, "track %s %s: the same world" % (tr, " ".join(map(str, args))), (d["worldSum"], one["worldSum"]))
        many = sim(*trk, "--threads", 4, seconds=0.5)
        check(many["threads"] == 4 and many["jobRuns"] >= 3, "track %s, --threads 4: the build ran as jobs" % tr, (many["threads"], many["jobRuns"]))
    a = sim("--track", 1, "--state", 3, "--mode", 0, "--auto", "--threads", 1, "--nosimd", seconds=20)
    b = sim("--track", 1, "--state", 3, "--mode", 0, "--auto", "--threads", 4, seconds=20)
    ka = tuple(a[k] for k in ("x", "z", "dist", "heading", "maxSpeed")); kb = tuple(b[k] for k in ("x", "z", "dist", "heading", "maxSpeed"))
    check(ka == kb, "and a race on it runs the same", (ka, kb))
    walk = [sim("--track", 3, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--footai", "--threads", n, seconds=40) for n in (1, 2, 8)]
    kw = [(w["navOk"], w["navPolys"], w["walkX"], w["walkZ"], w["aiDead"], w["navQueries"]) for w in walk]
    check(kw[0][0] == 1 and kw[0][1] > 50 and kw[0] == kw[1] == kw[2], "the showdown's walking mesh, and the fight on foot, the same on 1, 2 and 8 threads", kw)


@test
def no_ai_rockets_in_free_roam():
    """2.9.9.31: in free roam the AI cars carry no rockets (bunched on the grid at the start, they fired at each other
    and the rockets flew on into empty buildings). In a race they still do, only with a clear line to the car."""
    d = sim("--track", 1, "--state", 3, "--mode", 1, seconds=20)
    check(d["aiRocketsFired"] == 0, "free roam: no AI rockets", d["aiRocketsFired"])
    r = sim("--track", 1, "--state", 3, "--mode", 0, "--auto", seconds=60)
    check(r["aiRocketsFired"] >= 3 and r["aiRocketHits"] >= 1, "a race: they still fire, and hit", (r["aiRocketsFired"], r["aiRocketHits"]))


@test
def everything_you_hear_is_a_recording():
    """6.9.2 (the user: "the sound effects across tbe board need work ... they sound synthesized again"): fifty groups of CC0
    recordings (sounds_world.h) for all that isn't a gun, 48 voices with the quietest giving way, and an effect still asked for
    by a tone's numbers finds a recording. Only a few real tones are left: the thunder, a dolphin, a laser's note, the logo."""
    import re, tempfile
    g = open(os.path.join(ROOT, "src", "engine", "gunsfx.h")).read(); w = open(os.path.join(ROOT, "src", "data", "sounds_world.h")).read(); ft = open(os.path.join(ROOT, "src", "actors", "foot.h")).read()
    n = int(re.search(r"COUNT = (\d+)", w).group(1)); check(n >= 130 and "NVO = 48" in g, "the recordings, and room to hear them", n)
    check("asRecorded(f, dur, type, slide, r)" in ft and "recTone(f, dur, vol, type, slide, delay)" in open(os.path.join(ROOT, "src", "engine", "audio.h")).read(), "tones find their recordings")
    p = subprocess.run([BIN, "--gunsounds", tempfile.mkdtemp()], capture_output=True, text=True, timeout=120)
    names = [l.split()[0] for l in p.stdout.splitlines()]; check(len(names) > n + 50 and "step_hard_1" in names and "brass_1" in names, "every one unpacks", len(names))
    quiet = [l for l in p.stdout.splitlines() if float(l.split()[-1]) < 0.2]; check(not quiet, "none silent", quiet[:5])


@test
def every_gun_has_its_own_sound():
    """2.9.9.30: each gun's shot is a real recording (Snake's Authentic Gun Sounds, in the game as 4-bit ADPCM): loud at
    once, then dying away; the sniper's rolls on longest, the SMG's is shortest. And each gun's reload and rack, the dry
    click, a grenade's pin. --gunsounds dir writes them out (as the game unpacks them) as WAVs to listen to."""
    import tempfile, wave, struct
    d = tempfile.mkdtemp(); p = subprocess.run([BIN, "--gunsounds", d], capture_output=True, text=True, timeout=60)
    check(p.returncode == 0, "--gunsounds runs", p.stderr[-200:])
    lens = {}
    for n in ("fists", "pistol", "rifle", "smg", "shotgun", "launcher", "sniper", "dry", "pin", "pistol_out", "pistol_in", "ak_out", "ak_in", "308_out", "308_in", "shell", "ak_rack", "pistol_rack", "pump", "bolt"):
        f = os.path.join(d, n + ".wav")
        if not os.path.exists(f): check(False, "%s.wav written" % n); continue
        w = wave.open(f); sr = w.getframerate(); x = struct.unpack("<%dh" % w.getnframes(), w.readframes(w.getnframes())); lens[n] = len(x) / sr
        pk = max(abs(v) for v in x) / 32000.0
        check(pk > 0.4, "%s: loud" % n, round(pk, 2))
        if n in ("pistol", "rifle", "smg", "shotgun", "sniper"):
            at = max(range(len(x)), key=lambda i: abs(x[i])) / sr
            q = len(x) // 10; head = sum(v * v for v in x[:q]) / q; tail = sum(v * v for v in x[-q:]) / q
            check(at < 0.03 and tail < head * 0.05, "%s: a shot's shape (loudest at once, then dying away)" % n, (round(at, 3), round(tail / max(head, 1), 4)))
    check(lens.get("sniper", 0) > lens.get("rifle", 9) > lens.get("smg", 9), "the sniper's rolls on longest, the SMG's is shortest", lens)


@test
def harbour_deep_is_off_the_track_screen():
    """2.9.9.30: Harbour Deep left the track screen (Dust Bowl, the desert, races its roads). It stays in the list,
    hidden as Space Ring is, so no other track moves: saved keys, laps and event files stay with their tracks."""
    d = sim("--track", 0, seconds=0.5)
    hid = d["hiddenTracks"].split(",")
    check("HARBOUR DEEP" in hid, "hidden: Harbour Deep", d["hiddenTracks"])
    check(not any(n in hid for n in ("LAGOON LOOP", "TWIN ISLES", "HILLTOP HEIGHTS")), "the others are all there", d["hiddenTracks"])


@test
def the_sniper_rifle():
    """2.9.9.29: a sniper rifle (the CC0 pack's), weapon 6: its own scope, twice the AK's power, a big round. Through it
    you can take a rooftop sniper off its roof from the street."""
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 6, "--ads", seconds=1.5)
    check(d["scopeK"] > 0.95, "down its sights: through its scope", d["scopeK"])
    check(d["poseHandErr"] < 0.05 and d["poseBad"] == 0, "both hands on it, in every pose", (d["poseHandErr"], d["poseBad"]))
    k = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--roofnow", "--gun", 6, "--ads", "--aimmini", *sum([["--fire", t] for t in (5, 7, 9, 11)], []), seconds=14)
    check(k["jetDowned"] == 1 and k["meHp"] > 0, "a rooftop sniper dropped from the street", (k["jetDowned"], k["meHp"]))


@test
def hand_grenades():
    """2.9.9.29: G (the D-pad's up) throws a grenade where you look. It bounces and goes off 2.4 s later with the
    launcher's blast. Free roam hands you two once you've a gun; you carry three at most."""
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--nade", 2, seconds=6)
    check(d["nadesThrown"] == 1 and d["nadeBooms"] == 1, "thrown, and it goes off", (d["nadesThrown"], d["nadeBooms"]))
    check(d["nadeBounces"] >= 1, "it bounces on the ground", d["nadeBounces"])
    e = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--keys", 9, seconds=2)
    check(e["meNades"] == 2, "free roam: two to start with", e["meNades"])
    n = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--keys", 0, seconds=2)
    check(n["meNades"] == 0, "none before your first gun", n["meNades"])


@test
def skinning_on_the_graphics_card():
    """2.9.9.29: bodies are bent on the graphics card (one mesh sent once, only the bones each frame): the people on
    foot, the Sand Elemental and now the polar bear, a skinned body of its own. --cpuskin is the old way."""
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", seconds=1)
    check(d["gpuSkin"] == 1, "on the graphics card by default", d["gpuSkin"])
    c = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--cpuskin", seconds=1)
    check(c["gpuSkin"] == 0, "--cpuskin: the old way", c["gpuSkin"])
    check(d["bearVerts"] > 1500, "the polar bear is one skinned body", d["bearVerts"])


@test
def free_roam_puts_snipers_on_the_roofs():
    """2.9.9.28: in free roam (offline, in town) a sniper or two turns up on a roof near you now and then: the first
    after about half a minute, then a minute or so apart, three at most. On foot, its red laser finds you before each
    shot. It leaves you alone in the car, and jets off after a minute of that."""
    d = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--onfoot", seconds=45)
    check(d["roofSnipers"] >= 1 and d["jetNow"] >= 1, "one turns up by itself within 45 s", (d["roofSnipers"], d["jetNow"]))
    check(d["lasers"] >= 1, "and paints you with its laser", d["lasers"])
    j = d["jetPos"]; m = d["mePos"]
    check(j[1] - m[1] > 6, "up on a roof", j[1] - m[1])
    c = sim("--noeyes", "--track", 1, "--state", 3, "--mode", 1, "--roofnow", seconds=66)   # (3.6.10.70 the next is due at 66.7 s, and now finds a roof that sees you)
    check(c["roofSnipers"] == 1 and c["jetNow"] == 0 and c["snipes"] == 0, "you in the car: no shots, and it leaves", (c["roofSnipers"], c["jetNow"], c["snipes"]))


@test
def on_foot_you_can_look_nearly_straight_up():
    """2.9.9.28: on foot you can look up to about 83 degrees (a stick could only look 9 degrees up before, a mouse 60).
    The camera moves out to the side as you look up, so it stays over the ground."""
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, "--aimat", -514, 200, -350, seconds=1.5)
    check(d["footPitch"] < -1.40, "looking almost straight up", d["footPitch"])
    check(d["footCamAbove"] > 0.3, "the camera stays above the ground", d["footCamAbove"])


@test
def the_ak_has_a_scope():
    """2.9.9.27: the AK wears a scope; aiming with it, you look through it from your eye (close in, a round view and a
    reticle). The other guns aim over the shoulder, as they did."""
    r = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, "--ads", seconds=1.5)
    check(r["scopeK"] > 0.95, "the AK, down the sights: through its scope", r["scopeK"])
    for g in (1, 3, 4):
        o = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", g, "--ads", seconds=1.5)
        check(o["scopeK"] == 0, "gun %d: over the shoulder" % g, o["scopeK"])
    n = sim("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, seconds=1.5)
    check(n["scopeK"] == 0, "the AK not raised: no scope", n["scopeK"])


@test
def the_sand_elemental():
    """2.9.9.20: on a desert track the Sand Elemental rises from the sand beside the road ahead, smashes ruins down and
    hurls boulders at you; rockets wear it down (eight bring it down) and it crumbles back into the sand. Small sand
    elementals are the desert's minis: they throw rocks that dent the car. None of it on other tracks."""
    f = os.path.join(ROOT, "tracks", "dust-bowl.fcft")
    d = sim("--trackfile", f, "--state", 3, "--auto", seconds=330)
    check(d["finished"] == 1 and d["elemRises"] >= 3, "it rises, again and again, and the race still finishes", (d["finished"], d["elemRises"]))
    check(d["elemPunches"] >= 1 and d["fallen"] >= 1 and d["elemThrows"] >= 1, "it smashes ruins and throws boulders", (d["elemPunches"], d["fallen"], d["elemThrows"]))
    check(d["bearsMade"] >= 5 and d["cubesThrown"] >= 8 and d["cubeHits"] <= d["cubesThrown"] * 0.6, "sand minis come out and throw rocks", (d["bearsMade"], d["cubesThrown"], d["cubeHits"]))
    k = sim("--trackfile", f, "--state", 3, "--auto", "--nobotguns", "--xp", 99, "--rockets", 10, *sum([["--fire", t] for t in range(19, 27)], []), seconds=32)
    check(k["elemDowned"] == 1, "rockets bring it down", (k["elemDowned"], k["elemHp"]))
    n = sim("--trackfile", os.path.join(ROOT, "tracks", "frostbite.fcft"), "--state", 3, "--auto", seconds=60)
    check(n["elemRises"] == 0, "no Sand Elemental on the ice", n["elemRises"])
    check(d["elemBodyVerts"] > 1500, "2.9.9.23 one skinned body of sand and rock", d["elemBodyVerts"])
    check(d["elemWaded"] > 2, "2.9.9.23 it wades through the sand to the ruins it smashes", d["elemWaded"])   # (3.6.10.70 the ruins stand in rows by the road now: a shorter wade to them)


@test
def the_ice_and_its_polar_bears():
    """2.9.9.19: a track file's "theme ice": snow, snowy pines, snow on the roofs, snow falling. Polar bears lumber out
    beside the road ahead of you and lob ice cubes where you'll be; a hit spins you out (not every throw lands). A
    rocket knocks a bear out. Frostbite, in tracks/, is one; the other tracks have none."""
    f = os.path.join(ROOT, "tracks", "frostbite.fcft")
    check("theme   ice" in open(f).read(), "Frostbite's file says it's ice")
    d = sim("--trackfile", f, "--state", 3, "--auto", seconds=330)
    check(d["icy"] == 1 and d["finished"] == 1, "an ice race finishes", (d["icy"], d["finished"]))
    check(d["bearsMade"] >= 5 and d["cubesThrown"] >= 10, "bears come out and throw", (d["bearsMade"], d["cubesThrown"]))
    check(1 <= d["cubeHits"] <= d["cubesThrown"] * 0.5, "some cubes spin you out, not most", (d["cubeHits"], d["cubesThrown"]))
    k = sim("--trackfile", f, "--state", 3, "--auto", "--nobotguns", "--rockets", 2, "--fire", 13.5, seconds=25)
    check(k["bearsMade"] == 1 and k["bearsDowned"] == 1, "a rocket knocks the bear out", (k["bearsMade"], k["bearsDowned"]))
    n = sim("--track", 1, "--state", 3, "--auto", seconds=60)
    check(n["icy"] == 0 and n["bearsMade"] == 0 and n["cubesThrown"] == 0, "the other tracks have no bears", (n["icy"], n["bearsMade"]))


@test
def the_desert_theme():
    """2.9.9.17: a track file's "theme desert": sand, no grass, cacti for trees (fewer of them), the town in ruins (low,
    broken off and burnt, no glass), and dust devils wandering the open sand. Dust Bowl, in tracks/, is one."""
    f = os.path.join(ROOT, "tracks", "dust-bowl.fcft")
    check("theme   desert" in open(f).read(), "Dust Bowl's file says it's a desert")
    d = sim("--trackfile", f, "--state", 3, seconds=20)
    check(d["desert"] == 1 and 200 < d["cacti"] < 1200, "sand and cacti", (d["desert"], d["grassTufts"], d["cacti"]))
    check(d["lots"] > 200 and d["buildingKinds"][0] == d["lots"] and sum(d["buildingKinds"]) == d["lots"], "every building a ruin", (d["lots"], d["buildingKinds"]))
    check(d["devilsMade"] >= 2 and d["devilsNow"] >= 1, "dust devils get up", (d["devilsMade"], d["devilsNow"]))
    r = sim("--trackfile", f, "--state", 3, "--auto", "--nobotguns", seconds=330)
    check(r["finished"] == 1, "a race on it finishes", (r["finished"], r["lap"]))
    n = sim("--track", 1, "--state", 3, seconds=3)
    check(n["desert"] == 0 and n["cacti"] == 0 and n["devilsMade"] == 0, "the other tracks as they were", (n["desert"], n["cacti"], n["devilsMade"]))


@test
def the_sea_has_real_waves():
    """2.9.9.16: four long swells (Gerstner: pointed crests, broad troughs) that grow the further out from land, out to
    2 km; bigger in a storm; each track its own size (Twin Isles, open sea all round, bigger), and a track file's
    "waves" line sets it."""
    c = sim("--track", 6, "--state", 3, "--weather", 0, seconds=0.5)
    st = sim("--track", 6, "--state", 3, "--weather", 3, seconds=0.5)
    t0 = sim("--track", 0, "--state", 3, "--weather", 0, seconds=0.5)
    check(abs(c["waves"] - 1.35) < 0.01 and abs(t0["waves"] - 1) < 0.01, "Twin Isles' swell is bigger than the usual", (c["waves"], t0["waves"]))
    check(st["swell"] > 2.5 * c["swell"] and c["swell"] > 0.9, "a storm's swell is far bigger than a clear day's (and a clear day's is a real one)", (c["swell"], st["swell"]))
    check(c["seaFar"] > 2.0 and 0.3 < c["seaShore"] < 1.6 and c["seaFar"] > 1.5 * c["seaShore"], "far out the swell is more than twice the size it is near the shore", (c["seaShore"], c["seaFar"]))
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "t.fcft")
    open(f, "w").write(open(os.path.join(ROOT, "tracks", "twin-isles-remix.fcft")).read() + "waves 2\n")
    w = sim("--trackfile", f, "--state", 3, "--weather", 0, seconds=0.5)
    check(abs(w["waves"] - 2) < 0.01, "a track file's waves line", w["waves"])


@test
def splashes_ring_the_water():
    """Something hitting the sea leaves spreading rings; nothing on dry land does."""
    sea = sim("--track", 0, "--state", 3, "--mode", 1, "--ripat", -700, 0, seconds=3)
    land = sim("--track", 0, "--state", 3, "--mode", 1, "--ripat", 0, 0, seconds=3)
    check(sea["ripples"] >= 3 and land["ripples"] == 0, "rings on the sea, none on land", (sea["ripples"], land["ripples"]))


@test
def custom_tracks_get_a_beach_and_the_editor_works_by_touch():
    """A track of your own has sand along its shore (the built-in ones keep theirs as drawn). In the editor a finger
    drags a point, two fingers pinch to zoom and pan the map, and a tap with the ROAD tool adds a point."""
    tmp = tempfile.mkdtemp()
    try:
        shutil.copy(os.path.join(ROOT, "tests", "tracks", "test-loop.fcft"), tmp)
        c = sim("--tracksdir", tmp, "--trackfile", os.path.join(tmp, "test-loop.fcft"), "--state", 3, "--mode", 1, seconds=1)
        b = sim("--track", 0, "--state", 3, "--mode", 1, seconds=1)
        check(c["beachLand"] > 50 and b["beachLand"] == 0, "sand along a custom track's shore only", (c["beachLand"], b["beachLand"]))
        e = sim("--tracksdir", tmp, "--trackfile", os.path.join(tmp, "test-loop.fcft"), "--state", 2, "--edit", "--edtouch", seconds=1)
        check(e["edTouch"].split(" ")[0] == "1,1,1,1", "drag, pinch, pan and tap all work", e["edTouch"])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def a_built_in_track_is_edited_in_place():
    """2.9.8.4 F4 on a built-in track edits the track itself, not a copy: it is saved as events/track0.fcft (beside the
    race files), the game reads it over the built-in shape at start, keeping the name; F8 puts the original back."""
    tmp = tempfile.mkdtemp()
    try:
        tr = os.path.join(tmp, "tracks"); os.mkdir(tr)
        def run(*args, seconds=1):
            p = subprocess.run([binFor(args), "--sim", "--seconds", str(seconds), "--tracksdir", tr] + [str(a) for a in args], cwd=tmp, capture_output=True, text=True, timeout=120)
            return json.loads(p.stdout.strip().splitlines()[-1])
        a = sim("--track", 0, "--state", 3, "--mode", 1, seconds=0.3)
        u = run("--state", 2, "--track", 0, "--edit", "--edscript", "down -460 -240;move -300 -200;up;wait;key f2;wait")
        f = os.path.join(tmp, "events", "track0.fcft")
        check(u["track"] == 0 and os.path.exists(f) and not os.listdir(tr), "the track itself was edited and saved as events/track0.fcft (no copy)", (u["track"], os.listdir(tr)))
        check("HILLTOP HEIGHTS" in open(f).read(), "the file keeps the track's own name")
        b = run("--track", 0, "--state", 3, "--mode", 1, seconds=0.3)
        check(b["trackLen"] == u["trackLen"] != a["trackLen"], "the game races the edited shape", (a["trackLen"], u["trackLen"], b["trackLen"]))
        c = sim("--track", 0, "--state", 3, "--mode", 1, seconds=0.3)
        check(c["trackLen"] == a["trackLen"], "elsewhere (no events/track0.fcft) the built-in track is as it was")
        r = run("--state", 2, "--track", 0, "--edit", "--edscript", "key f8;wait")
        check(r["trackLen"] == a["trackLen"] and not os.path.exists(f), "F8: the original is back and the file is gone", (r["trackLen"], os.path.exists(f)))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def pickups_come_out_on_their_lap_and_wardens_stand_aimed():
    """2.9.8.4 fcfedit: the track's own crates, shields and ghosts become placed ones (a click on one, or ADOPT), so they
    can be moved and deleted; + and - set the lap each comes out. A Warden with a misfire stands with its cannon on
    where that rocket goes from the start of the race, not swung round at the last moment."""
    tmp = tempfile.mkdtemp()
    try:
        subprocess.run([EDIT, "--sim", "--seconds", "0.1", "--evedit", "--track", "0", "--evscript", "adopt; pickuplap 0 3; pickuplap 1 2; warden 1 -134 -175; wmisfire 1; save"], cwd=tmp, capture_output=True, timeout=120)
        f = os.path.join(tmp, "events", "track0.fcfe"); t = open(f).read() if os.path.exists(f) else ""
        check(t.count("pickup rocket") == 12 and t.count("pickup shield") + t.count("pickup ghost") >= 2 and t.count("  lap 3") == 1 and t.count("  lap 2") == 1, "the track's own, as placed ones, two with a lap", t[:500])
        d = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=2)
        check(d["crateCount"] == 12 and d["cratesOut"] == 10 and d["cratesLate"] == 2, "at the start: ten crates out, two still to come", (d["crateCount"], d["cratesOut"], d["cratesLate"]))
        a0, err = d["mechAim"][0]
        check(a0 > 0.9 and 0 <= err < 0.35, "Warden 1 stands aimed at its misfire from the start", d["mechAim"])
        n = sim("--track", 0, "--state", 3, seconds=2)
        check(n["cratesLate"] == 0 and n["mechAim"][0][1] < 0, "without the file: every crate out, no misfire to aim at", (n["cratesLate"], n["mechAim"]))
        r = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=200)
        check(r["cratesLate"] == 0, "by the end every crate is out", r["cratesLate"])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def added_cars_list_matches_and_codes_unlock():
    """2.9.8.6 tools/blender/fcf_car.py: the list of added cars (src/actors/cars_extra.h, cars_extra_spec.inc) is what
    models/*/car.json says (the tool writes it again the same, no Blender needed for that), and the game counts them.
    Typing on the main menu that is not a code does nothing to the cars."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    before = [open(os.path.join(root, "src", "actors", f)).read() for f in ("cars_extra.h", "cars_extra_spec.inc")]
    r = subprocess.run([sys.executable, os.path.join(root, "tools", "blender", "fcf_car.py"), "--", "--registry"], capture_output=True, text=True, timeout=60)
    after = [open(os.path.join(root, "src", "actors", f)).read() for f in ("cars_extra.h", "cars_extra_spec.inc")]
    check(r.returncode == 0 and before == after, "the list of added cars is up to date with models/*/car.json", r.stdout + r.stderr)
    n = len([d for d in os.listdir(os.path.join(root, "models")) if os.path.isfile(os.path.join(root, "models", d, "car.json"))])
    d = sim("--state", 0, "--press", "1:x", "--press", "1.1:y", "--press", "1.2:z", seconds=1.5)
    check(len(d["carsOpen"]) == 5 + n and all(d["carsOpen"][:5]), "five built-in cars and the added ones", d["carsOpen"])


@test
def a_shortcut_can_be_a_tunnel():
    """The TUNNEL tool on a shortcut makes it dive under the sea (in the editor: on Twin Isles, the causeway between the
    islands). The file keeps it; a car takes it end to end, down in the tube and out the far side; right click undoes it."""
    tmp = tempfile.mkdtemp()
    try:
        d = sim("--state", 2, "--tracksdir", tmp, "--track", 6, "--edcopy", "--edscript", "tool 2;down 0 0;up;wait", seconds=1)
        check(d["tunnels"] == 3, "the causeway is now a third tunnel", d["tunnels"])
        files = [os.path.join(tmp, f) for f in os.listdir(tmp) if f.endswith(".fcft")]
        check(len(files) == 1 and "tunnel  shortcut 1  depth 19" in open(files[0]).read(), "the file says so", files)
        r = sim("--trackfile", files[0], "--state", 3, "--autocut", 1, "--nobotguns", "--laps", 1, seconds=200)
        check(r["autoCutRuns"] >= 1 and r["autoCutMinY"] < -15, "a car drives it end to end, down in the tube", (r["autoCutRuns"], r["autoCutMinY"]))
        check(r["finished"] == 1 and r["sinks"] == 0 and r["wrecks"] == 0, "and the race finishes: nobody sinks, nothing hit", (r["finished"], r["sinks"], r["wrecks"]))
        u = sim("--state", 2, "--tracksdir", tmp, "--trackfile", files[0], "--edit", "--edscript", "tool 2;rdown 0 0;up;wait", seconds=1)
        check(u["tunnels"] == 2, "right click: the causeway is back on the surface", u["tunnels"])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@test
def keys_jingle_faintly_nearby():
    """A key not yet found gives off a faint metal jingle within about 45 m; none from the start line."""
    far = sim("--track", 0, "--state", 3, "--mode", 1, seconds=6)
    near = sim("--track", 0, "--state", 3, "--mode", 1, "--pos", 0, 276, 0, seconds=6)   # 20 m short of the courtyard key
    check(far["keyJingles"] == 0 and near["keyJingles"] >= 3, "jingles near a key, silence far from them", (far["keyJingles"], near["keyJingles"]))


@test
def the_wardens_shoot_down_ufos_and_plant_flowers():
    for track in range(NTRACKS):
        d = sim("--track", track, "--state", 3, "--auto", "--nobotguns", seconds=200)
        check(d["ufoWrecks"] >= 3, "track %d: UFOs circle the Wardens and get shot down; the wrecks stay where they land" % track, d["ufoWrecks"])
        check(d["ufoOnRoad"] <= 4, "track %d: now and then one lands on the road (and burns out); never a pile-up" % track, d["ufoOnRoad"])   # (5.0 4: with the courses, more road to land on)
        check(d["flowers"] >= 3, "track %d: seeds fired into the grass grow into flowers" % track, d["flowers"])
        check(d["wrecks"] == 0 and d["lap"] >= 3, "track %d: the autopilot steers round the wrecks and the feet and keeps going" % track, (d["wrecks"], d["lap"]))
    a = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", seconds=90)
    b = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", seconds=90)
    check(a == b, "it all comes from the clock: two runs see the same UFOs fall in the same places and the same flowers")


@test
def the_wardens_minigun_tracks_and_fires_bursts():
    """Each kill is a burst from the six-barrel cannon (about 1.6 s at 22 rounds a second), and in the last moments
    before the hit the barrels point at the UFO (where it will be when the rounds arrive) to within a few degrees."""
    for t in (0, 3, 6):
        d = sim("--track", t, "--state", 3, "--mode", 0, "--auto", seconds=120)
        check(d["ufoWrecks"] >= 3 and d["cannonRounds"] >= 30 * d["ufoWrecks"], "track %d: bursts, not single shots" % t, (d["ufoWrecks"], d["cannonRounds"]))
        check(d["cannonAimErr"] < 6, "track %d: on target when it counts" % t, d["cannonAimErr"])
        check(d["mechFootErr"] < 0.05, "track %d: the feet still land where they should" % t, d["mechFootErr"])

@test
def the_stock_tracks_carry_no_scripted_events():
    """2.9.1: the seven stock tracks come with no trigger lines and no scripted events: those are the player's to make in
    fcfedit. Their dolphin pods and Warden posts stay. The files are built into the game too (src/data/events_builtin.h, for
    the 360 and Android), and that copy is up to date."""
    for t in range(7):
        e = sim("--track", t, "--state", 3, seconds=1)
        check(e["eventsLoaded"] == 0 and e["eventLines"] == 0, "track %d: no lines, no events" % t, (e["eventsLoaded"], e["eventLines"]))
    d = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", seconds=150)
    check(d["events"] == 0 and d["fallen"] == 0 and d["wrecks"] == 0 and d["lap"] >= 2, "a race on its own: nothing scripted happens, and it runs clean", (d["events"], d["fallen"], d["wrecks"], d["lap"]))
    sys.path.insert(0, os.path.join(ROOT, "tools")); import embed_events
    check(embed_events.build() == open(os.path.join(ROOT, "src", "data", "events_builtin.h")).read(), "src/data/events_builtin.h matches events/ (run tools/embed_events.py)")


@test
def buildings_come_down():
    """collapse.h: an event's cue, or a rocket aimed at a building with "fells", brings it down (a building at most
    once; four a race, as the shaders take four). A rocket can leave a Warden's cannon ("from"). The space track has
    no town to bring down."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    def run(body, track=0, secs=6):
        open(f, "w").write(body); return sim("--track", track, "--state", 3, "--events", f, seconds=secs)
    # (3.6.10.70 the buildings face the road now: the one at -147 -93 stands at -144 -110)
    d = run("event c1 collapse at -144 0 -110 on time 1\nevent c2 collapse at -144 0 -110 on time 2\n")
    check(d["lots"] > 100 and d["fallen"] == 1, "a building comes down on its cue, and only once", (d["lots"], d["fallen"]))
    d = run("event r rocket at -200 30 -150 to -144 21 -110 fells on time 1\n")
    check(d["fallen"] == 1, "a rocket aimed at it with fells brings it down", d["fallen"])
    d = run("event r rocket at -200 30 -150 to -144 21 -110 on time 1\n")
    check(d["fallen"] == 0, "without fells it only blows up", d["fallen"])
    d = run("event r rocket to -144 21 -110 fells from nearest on time 1\n", secs=8)
    check(d["fallen"] == 1, "a rocket from the nearest Warden's cannon brings it down", d["fallen"])
    # 3.6.10.71 (the user: a falling building dragged its neighbours' corners to the ground). Lots turn with their
    # buildings, and the shaders flatten only inside the turned lot (1 m to the sides, where the next stands 2 m off)
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read(); c = open(os.path.join(ROOT, "src", "game", "collapse.h")).read(); sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check("l.ang += ang" in w and "l.hx = ax * hx" not in w, "a lot turns with its building (not the square round it)")
    check("float hideAt(vec3 p, vec4 b, float gy, float a)" in sh and "uHideA" in c and "l.hx + 1.0f" in c, "the flattening is turned with the lot and stops 1 m to its sides")
    d = run("".join("event c%d collapse at %d 0 %d on time 1\n" % (i, x, z) for i, (x, z) in enumerate([(-144, -110), (-129, -39), (-12, 69), (-129, 15), (-110, -39), (-12, -66), (-129, 42)])))   # (3.6.10.71 buildings that stand there now)
    check(d["fallen"] == 4, "four a race at most", d["fallen"])
    open(f, "w").write("event c collapse at 0 0 0 on time 1\n"); e = sim("--space", "--state", 3, "--events", f, seconds=6)
    check(e["lots"] == 0 and e["fallen"] == 0, "the space track has no town to bring down", (e["lots"], e["fallen"]))

@test
def bots_fight_minis_and_raise_shields():
    """2.9.9.15: a bot with its rocket goes for a mini Warden ahead of it before any car (and a big Warden close ahead
    when there's nothing else, though nothing brings one down); each bot has a shield a lap and gets it up against about
    half the rockets that come for it."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event m1 minis at -400 40 -290 to -412 0 -297 k 3 on time 0.5\n")   # (just ahead of the grid)
    d = sim("--seed", 5, "--track", 0, "--state", 3, "--auto", "--events", f, seconds=25)
    check(d["aiAtMinis"] >= 1 and d["aiMiniKills"] >= 1, "bots fire at the minis, and bring them down", (d["aiAtMinis"], d["aiMiniKills"]))
    open(f, "w").write("event m1 minis at -360 40 -300 to -351 0 -321 k 1 on time 0.5\n")   # (down on the racing line)
    r = sim("--seed", 5, "--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=12)
    check(r["jetLanded"] == 1 and r["jetRunOver"] + r["jetRunOverAI"] == 1 and r["jetDowned"] == 1, "a mini on the road in a race gets run down", (r["jetLanded"], r["jetRunOver"], r["jetRunOverAI"], r["jetDowned"]))
    s = sim("--track", 1, "--state", 3, "--auto", "--rockets", 5, *sum([["--fire", t] for t in (3.0, 6.0, 9.0, 12.0, 15.0)], []), seconds=18)
    check(s["aiShieldsUp"] >= 1 and s["aiShieldSaves"] >= 1, "bots raise shields against our rockets, and they work", (s["aiShieldsUp"], s["aiShieldSaves"], s["rocketHits"]))
    check(s["rocketHits"] >= 1, "but not every time", s["rocketHits"])
    n = sim("--track", 1, "--state", 3, "--auto", "--nobotguns", "--rockets", 5, *sum([["--fire", t] for t in (3.0, 6.0, 9.0, 12.0, 15.0)], []), seconds=18)
    check(n["aiShieldsUp"] == 0, "--nobotguns: no bot shields either", n["aiShieldsUp"])


@test
def wardens_shoot_buildings_after_a_misfire():
    """2.9.9.15: once a Warden has misfired it fires at a building near it every 20 to 40 s, its cannon on it first;
    the rocket brings the building down while there's a collapse to spare (one kept for the file), then only blasts it.
    A Warden that never misfires never does."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event r rocket to -144 21 -110 fells from nearest on time 1\n")
    d = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=100)
    check(d["wardenShots"] >= 2, "after its misfire it keeps shooting at buildings", d["wardenShots"])
    check(1 <= d["wardenFells"] <= 2 and d["fallen"] == 1 + d["wardenFells"], "they come down, but one collapse is kept back", (d["wardenFells"], d["fallen"]))
    e = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=100)
    check((e["wardenShots"], e["fallen"]) == (d["wardenShots"], d["fallen"]), "the same on every run", ((d["wardenShots"], d["fallen"]), (e["wardenShots"], e["fallen"])))
    n = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", seconds=100)
    check(n["wardenShots"] == 0, "no misfire, no shots", n["wardenShots"])


@test
def the_event_editor_saves_files_the_game_races():
    """fcfedit (here --evedit, scripted): a line, a rocket set off by it, a blast chained after the rocket, a message on
    lap 2, a shake at 5 s, and a blast with no chance. Saved, the file reads back and a race fires exactly the four that
    can happen, the same way twice; the editor's preview races the events before they are saved."""
    import tempfile
    tmp = tempfile.mkdtemp()
    script = ("line gate1 -143.7 -108.2 -125.5 -165.4; event rocket -175 30 -175; set on gate1; set to -70 14 -95; "
              "event blast -70 14 -95; set on after rocket1; set k 1.4; event say -120 3 -200; set text \"LAP TWO\"; set on lap; set laps 2; "
              "event shake 0 0 0; set on time 5; event blast -134 13 -137; set on gate1; set chance 0; set times always; set by any; save")
    subprocess.run([EDIT, "--sim", "--seconds", "0.1", "--evedit", "--track", "1", "--evscript", script], cwd=tmp, capture_output=True, timeout=120)
    f = os.path.join(tmp, "events", "track1.fcfe")
    check(os.path.exists(f), "the editor saved events/track1.fcfe")
    if not os.path.exists(f): return
    txt = open(f).read()
    check(txt.count("\nline ") == 1 and txt.count("\nevent ") == 5, "one line and five events in the file", (txt.count("\nline "), txt.count("\nevent ")))
    check("on after rocket1" in txt and "laps 2" in txt and "chance 0" in txt and 'text "LAP TWO"' in txt, "with their settings")
    runs = [sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=230) for _ in range(2)]
    check(runs[0]["eventsLoaded"] == 5 and runs[0]["events"] >= 4, "a race fires the ones that can happen", (runs[0]["eventsLoaded"], runs[0]["events"]))
    check(runs[0] == runs[1], "the same way twice")
    p = subprocess.run([EDIT, "--sim", "--seconds", "60", "--auto", "--evedit", "--track", "0", "--evscript", "event shake 0 0 0; set on time 3; preview"],
                       cwd=tmp, capture_output=True, text=True, timeout=200)
    pv = json.loads(p.stdout.strip().splitlines()[-1])
    check(pv["events"] >= 1, "the editor's preview races the unsaved events", pv["events"])
    w = os.path.join(tmp, "w.fcfe"); open(w, "w").write("warden 1  -460 -200\nwarden 2  -134 -175\n")
    d = sim("--track", 0, "--state", 3, "--events", w, seconds=0.1)
    dist = lambda m, x, z: math.hypot(m[0] - x, m[2] - z)
    check(dist(d["mech"], -460, -200) < 25 and dist(d["mech2"], -134, -175) < 25, "Wardens 1 and 2 start walking where the file puts them", (d["mech"][:3], d["mech2"]))

@test
def a_warden_misfire_is_one_click_in_the_editor():
    """2.29.2: a Warden's + MISFIRE makes its own trigger line (~70 m before it), the rocket it fires and the words after
    it; a NEW MOMENT chains click by click (here an explosion at the start of a lap). Saved and raced, they all go off."""
    import tempfile
    tmp = tempfile.mkdtemp()
    script = "warden 3 -134 -175; wmisfire 3; moment 2; lapstart; click -70 -95; save"
    subprocess.run([EDIT, "--sim", "--seconds", "0.1", "--evedit", "--track", "0", "--evscript", script], cwd=tmp, capture_output=True, timeout=120)
    f = os.path.join(tmp, "events", "track0.fcfe")
    check(os.path.exists(f), "the editor saved events/track0.fcfe")
    if not os.path.exists(f): return
    txt = open(f).read()
    check("line warden3 " in txt and "from warden3" in txt and "on warden3" in txt and "on after misfire1" in txt, "Warden 3's misfire: its line, its rocket, its words", txt[:400])
    check(txt.count("\nline ") == 1 and txt.count("\nevent ") == 3, "one line (Warden 3's) and three events", (txt.count("\nline "), txt.count("\nevent ")))
    r = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=120)
    check(r["eventsLoaded"] == 3 and r["events"] >= 3, "a race sets them off", (r["eventsLoaded"], r["events"]))

@test
def the_ronin_120_comes_from_blender_and_races():
    """The Ronin 120 is the first car made in Blender and brought in through the conduit (tools/blender/fcf_model.py,
    src/data/model_ronin.h): within the triangle budget, with its baked shading, and it drives a full race like the others."""
    import re
    h = open(os.path.join(ROOT, "src", "data", "model_ronin.h")).read()
    n = {k: int(v) for k, v in re.findall(r"(BODY_NV|BODY_NI|WHEEL_NV|WHEEL_NI|AO_N) = (\d+)", h)}
    check(n["BODY_NI"] % 3 == 0 and 5000 < n["BODY_NI"] // 3 <= 40000, "body within the PC budget (40k triangles)", n["BODY_NI"] // 3)
    check(n["WHEEL_NI"] // 3 <= 4000, "a light wheel", n["WHEEL_NI"] // 3)
    ao = [int(x) for x in re.search(r"AO\[\] = \{\n(.*?) \};", h, re.S).group(1).replace("\n", "").split(",")]
    check(len(ao) == n["AO_N"] ** 2 and min(ao) < 80 and sum(ao) / len(ao) > 100, "baked shading: dark arches, a mostly light body", (len(ao), min(ao), sum(ao) // len(ao)))
    _race(0, 4)

@test
def no_code_is_swallowed_by_a_comment():
    """3.6.10.20: twice a note written at the end of a statement took the rest of the line with it (calls that set shader
    values, silently gone; once every sea undrawn, once every picture without its brightness and shadows). No line of the
    sources may have calls after a comment has begun: `...);   // (note) p.f1("uHDR", hdr); ...`."""
    import glob, re
    bad = []
    for f in sorted(glob.glob(os.path.join(ROOT, "src", "*", "*.h")) + glob.glob(os.path.join(ROOT, "src", "*.cpp"))):
        for k, l in enumerate(open(f, errors="replace"), 1):
            i = l.find("//")
            if i < 0 or not l[:i].strip(): continue
            c = l[i:]
            if re.search(r'\)\s+\w[\w.:]*\.\w+\(.*\);\s*$', c) or re.search(r'\)\s+(p|pw|P)\.\w+\("u\w+"', c): bad.append("%s:%d" % (os.path.basename(f), k))
            # 3.6.10.66 also an if, a for, a return, or a plain call after a note's closing bracket (the landing's rumble and a sea
            # jump's clearing had gone that way, unseen since 3.6.10.52)
            elif re.search(r'\)\s+(if \(|for \(|while \(|return\b[^.]*;|[A-Za-z_][\w:]*\([^()]*(\([^()]*\))?[^()]*\);)\s*$', c): bad.append("%s:%d" % (os.path.basename(f), k))
            # 3.6.10.70 and assignments: a note at the end of `continue; Eye e;` took the new eyeball's whole set-up with it
            elif re.search(r'\)\s+[A-Za-z_][\w.]*\s*[-+*/]?=\s*[^;=]+;.*;\s*$', c): bad.append("%s:%d" % (os.path.basename(f), k))
            # 3.9.1 and a compound one: `(3.9.0 it keeps up with you) pv.x += ...;` took the camera's follow with it (the user: it moved in chunks)
    check(not bad, "no calls inside a trailing comment", bad[:5])


@test
def the_town_has_all_kinds_of_buildings():
    """Every lot that had a building still has one, the same size: only the look changed. A city track has every kind
    (plain, stepped, podium, glass, round, flats, warehouse), and the props stay within budget. (3.6.10.49 Midnight
    Mile is all art deco now: Harbour Deep's town keeps the usual kinds.)"""
    d = sim("--track", 4, "--state", 3, seconds=0.1)
    check(all(k > 0 for k in d["buildingKinds"][:6]), "towers, podiums, glass, round, flats and plain blocks", d["buildingKinds"])
    n = 0
    for t in range(NTRACKS):
        e = sim("--track", t, "--state", 3, seconds=0.1); n += e["buildingKinds"][6]
        check(e["propTris"] - e["propPc"] < 400000 and e["propTris"] < 520000, "track %d: props within budget (the 360's: without the PC's shopfronts and real windows)" % t, (e["propTris"], e["propPc"]))
    check(n > 0, "warehouses by the water somewhere", n)

@test
def shops_have_real_rooms_behind_their_windows():
    """3.7.3 (the user: build the real interior). On a PC, the street walls of town buildings on level ground open where
    the shader drew the shop windows: real openings, each with its reveal and a pane of glass (material 7, drawn
    see-through), and shops behind two or three bays wide (a grocer, a cafe, a clothes shop), lit, that the ray tracer
    sees. In their own mesh, so the props' budget (the 360's) is untouched; kept in the track cache with the neon."""
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read(); sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read(); tc = open(os.path.join(ROOT, "src", "engine", "trackcache.h")).read()
    check("void shopFront(" in w and "bo.glass.quad(" in w and "skip |= 1u << i" in w, "the shopfront is opened and the shops built behind it")
    check("} else if(m==7){" in sh and "vMat > 3.05 && vMat < 3.2" in sh, "the glass and the rooms have their own shading")
    check("&w.shopIn, &w.shopGlass" in tc and "a.vec(w.neon)" in tc, "the shops and the neon are kept in the track cache")
    d = sim("--track", 4, "--state", 3, seconds=0.1)
    check(d["shopRooms"] >= 20 and 0 < d["shopTris"] < 400000, "Harbour Deep's town has shops, within their own budget (4.4 the lobbies' rooms are drawn with them)", (d["shopRooms"], d["shopTris"]))
    check(d["shopSpot"][3] ** 2 + d["shopSpot"][4] ** 2 > 0.9, "a shop window faces out to the street", d["shopSpot"])
    e = sim("--track", 0, "--state", 3, seconds=0.1)
    check(e["propTris"] - e["propPc"] < 400000, "Hilltop's props still within the 360's budget with its shopfronts opened", (e["propTris"], e["propPc"]))



@test
def windows_you_cannot_get_behind_are_dressed():
    """6.9.2 (the user: "the windows that dont have floors behind them need floors cause the fake depth texture looks shit - it
    needs a better texture in place of the windows or window bars on buildings you cant get into"). No box rooms behind the
    panes of a building you can't enter (3.8.2's, REAL_FLOORS), and none made up by the shader: blinds, curtains, nets and
    shades, and on the street roller shutters or steel bars, flat behind the glass and the same from any distance. And the
    roofs and parapets of the buildings you can enter are lit as out of doors: 9.502, not 9.505 (towerOutside)."""
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read(); sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read(); sc = open(os.path.join(ROOT, "src", "game", "scene.h")).read()
    check("REAL_FLOORS = 0;" in w, "no box rooms")
    check("float cloth = 0.0, bars = 0.0;" in sh and "vec3 d = normalize(vec3((f.x - 0.5)*cell.x" not in sh, "the panes are dressed, no made-up room")
    check(sc.count("World::towerOutside(") == 2 and "fract((vMat - 9.5)*100.0) > 0.35" in sh, "roofs told from rooms")
    check("for(int i = 0; i < 16; i++){ if(i >= uDarkN) break;" in sh, "a room is lit as one at any distance")


@test
def render_walls_have_real_textures():
    """3.8.3 (the user: "actually having textures and walls in the buildings"). On a PC the walls' brick, stone, concrete,
    steel and weatherboard are textures drawn once at the start (facades.h buildWalls: colour, and height for the
    light to fall across), tiling in the wall's own metres and mipmapped, in place of the pattern the shader worked out
    pixel by pixel. --nowalltex draws the old way, to compare: the two pictures differ on the walls."""
    f = open(os.path.join(ROOT, "src", "base", "facades.h")).read(); sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check("static void buildWalls(" in f and "WALL0 = N" in f, "the walls' textures are drawn")
    check("if(uWallTex > 0.5){" in sh and "textureGrad(uFacade, vec3(tu, L), gx, gy)" in sh, "the shader reads them")
    _shot("walltex_on", "--track", 4, "--state", 3, "--noeyes", "--rt", 0, "--cam", 512, 10.0, -247, 521, 11.5, -252); a = _shot.last[0]
    _shot("walltex_off", "--track", 4, "--state", 3, "--noeyes", "--rt", 0, "--nowalltex", "--cam", 512, 10.0, -247, 521, 11.5, -252); b = _shot.last[0]
    check(_shot.last[1]["facadeLayers"] == 19, "nineteen layers", _shot.last[1]["facadeLayers"])
    if a is not b:
        diff = sum(1 for p, q in zip(a, b) if abs(p - q) > 12)
        check(diff > 2000, "the textured walls look different from the old pattern", diff)


@test
def shops_can_be_walked_into():
    """3.8.5 (the user: walk-in interiors). On a PC a building with shops on one face has a door in each shop (1.1 m:
    a person, not a car) and collision boxes made around them: the glass and the wall either side of the doors, the
    bays at the ends, over the shops, behind them, the walls between shops, counters and gondolas. Along the first
    door's middle, from 1.5 m out to 2 m in, nothing is solid at 1 m up; its glass is."""
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read()
    check("auto doorAt = [&]" in w and "cbox(0, L, t1, depth, y0, top)" in w, "the shops have doors and their boxes")
    d = sim("--track", 4, "--state", 3, seconds=0.1)
    check(d["shopDoors"][0] >= 10, "Harbour Deep's shops have doors", d["shopDoors"])
    check(d["shopDoors"][1] == 0, "the way in through the first door is clear", d["shopDoors"])
    check(d["shopDoors"][2] == 1, "the glass beside it is solid", d["shopDoors"])



@test
def render_phones_have_the_shops_too():
    """3.8.5 (the user: "phones and 360 too"). The OpenGL ES build (Android; the web) builds the shops, their doors and
    one real floor of windows, lighter: the rooms in the façade's squares, drawn near you in the chunked world, the
    goods on the shelves as one block each, the sills on the street faces' lowest floors. The 360 keeps none (its
    props' budget). Looking into a shop on Bayside it draws the room, not the street behind it."""
    gles = os.path.join(ROOT, "fogcityfury-gles")
    if not os.path.exists(gles):
        check(False, "fogcityfury-gles is built (make gles)")
        return
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read(); sc = open(os.path.join(ROOT, "src", "game", "scene.h")).read()
    check("static constexpr bool LITE = true;" in w and "MB& room = LITE ? bo.fac : bo.shop;" in w, "the phones' shops are lighter")
    check("W.shopIn.draw(); drawFacade(cam, envPass ? 90.0f : 150.0f);" in sc, "and drawn in the chunked world")
    p = subprocess.run([gles, "--sim", "--seconds", "0.1", "--track", "1", "--state", "3"], capture_output=True, text=True, timeout=120)
    d = json.loads(p.stdout.strip().splitlines()[-1])
    check(d["shopRooms"] >= 20 and d["shopDoors"][0] >= 5 and d["shopDoors"][1] == 0, "Bayside has shops and doors on a phone", (d["shopRooms"], d["shopDoors"][:3]))
    check(0 < d["facade"][0] < 400000, "the phone's façades and rooms are light", d["facade"])
    _shot("es_shop", "--track", 1, "--state", 3, "--noeyes", "--cam", -93, 8.6, -539, -89.7, 8.0, -546, binary=gles)


@test
def ladders_and_rooftop_boardwalks():
    """3.9.4 (the user: "where are the building internals, ladders, sky boardwalks"). A third of the town's buildings have a
    ladder up a wall onto a lane or yard; walk into it at its foot and push at the wall to climb (the Pro pack's climbing
    clips), and at the top you haul yourself over onto the roof. Boardwalks with rails join neighbouring roofs of like
    height across the gap between them, solid to walk on."""
    d = sim("--track", 4, "--state", 3, seconds=0.1)
    L = d["ladders"]
    check(L[0] >= 15 and L[1] >= 4, "Harbour Deep has ladders and boardwalks", L[:2])   # (5.2.1 a boardwalk only with a ladder up to it and a room at its end: fewer, all of them reached)
    check(abs(L[14] - L[12]) < 0.1, "a boardwalk's deck is solid underfoot", (L[12], L[14]))
    x, z, nx, nz = L[4], L[5], L[7], L[8]
    sx, sz = x + nx * 1.1, z + nz * 1.1
    yaw = math.atan2(-nx, -nz)
    up = sim("--track", 4, "--state", 3, "--press", "0.05:G", "--footat", sx, sz, yaw, "--holdat", "0.6:W:1.6", seconds=2.4)
    check(up["ladders"][10] == 0 and up["walkY"] > L[6] + 1.5, "pushing at the wall at its foot: on it and climbing", (up["ladders"][10], up["walkY"], L[6]))
    ht = L[9] - L[6]; climb = ht / 2.5 + 3   # (5.2.1 the first ladder may be up a tall building now: time to climb it)
    top = sim("--track", 4, "--state", 3, "--press", "0.05:G", "--footat", sx, sz, yaw, "--holdat", "0.6:W:%.1f" % climb, seconds=climb + 1)
    check(top["ladders"][2] >= 1, "at the top: hauled over onto the roof", top["ladders"])
    # 3.9.5 and down: off the roof's edge at its top, facing out, onto it, down it and off at its foot
    L = sim("--track", 2, "--state", 3, seconds=0.1)["ladders"]; x, z, nx, nz = L[4], L[5], L[7], L[8]; climb = (L[9] - L[6]) / 2.5 + 3   # (6.1 one with a clear roof: Harbour Deep's first has a tank at its top now)
    down = sim("--track", 2, "--state", 3, "--press", "0.05:G", "--footat", x - nx * 1.6, z - nz * 1.6, math.atan2(nx, nz), "--footy", L[9], "--holdat", "0.6:W:%.1f" % ((L[9] - L[6]) / 2.6 - 0.2), seconds=climb + 0.5)   # (6.9.8 no longer than the ladder takes: three seconds more walked you off down the hill from its foot, and failed for it) (5.2.1 --footy: on its roof, wherever the first ladder is now)
    check(down["ladders"][3] > 3 and abs(down["walkY"] - L[6]) < 0.6, "from the roof: down the ladder to its foot (m climbed, y)", (down["ladders"][3], down["walkY"], L[6]))


@test
def rooftop_routes_lead_to_rooms_with_power_ups():
    """5.2.1 (the user: "The ladders and boardwalks actually need to make sense and lead to rooms with extra power ups").
    Every ladder is a route to a room on a roof: up it to a room on its own roof, or up it, across a boardwalk, to a room
    on the far roof. No boardwalk without a ladder up to it, none on a pitched roof, a crown or among the tanks. In the
    battle royale each room has a stash: a supply drop's loot and more (a second gun, armour, a medkit)."""
    for t in (4, 0, 2):
        d = sim("--track", t, "--state", 3, seconds=0.1); L, R = d["ladders"], d["roofRooms"]
        check(R[0] == L[0] and R[0] >= 1, "track %d: a room for every ladder" % t, (L[:2], R[:2]))
        check(L[1] <= L[0], "track %d: no more boardwalks than ladders" % t, L[:2])
    b = _br("--br", "--brtrack", 0, seconds=4)
    check(b["roofStash"][0] >= 1, "the battle royale: a stash in every room", b["roofStash"])
    w = open(os.path.join(ROOT, "src", "game", "br.h")).read()
    check("if (c.tier == 2) { kinds.push_back(D_ARMOUR); kinds.push_back(D_MED);" in w, "a stash holds more than a supply drop")


@test
def a_quick_punch_with_any_gun():
    """5.2.1 (the user: "the player model has no punch mechanic"): Q (PUNCH on a touch screen) throws a punch with
    whatever gun is in hand: the gun lowered, a jab or a cross (the body plays the Universal Animation Library's
    Punch_Jab and Punch_Cross on its upper half), the gun back up after. Bots right on someone punch too."""
    d = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--gun", 1, "--hold", "1.0:Q", seconds=2)
    check(d["melee"][0] == 1 and d["melee"][1] >= 1 and d["melee"][2] == 1, "Q with the pistol: one punch thrown, the pistol still the gun", d["melee"])
    u = open(os.path.join(ROOT, "src", "actors", "ualbody.h")).read()
    check('clipIdx("Punch_Jab")' in u and 'clipIdx("Punch_Cross")' in u and "blendUpper(o, p" in u, "the body throws it")


@test
def swim_in_the_sea_cut_the_canopy_and_shoot_from_the_air():
    """5.2.2 (the user: "you can swim in guantlet maps but not normal city. Also need to be able to shoot from the air. I
    want the parachute able to be cut and redeployable. the discarded chute needs to untether and then have a TV static
    replace the yellow and white texture and fade off digitally, pressing space gives you a fresh chute"). Off a beach
    and out past chest deep you swim (it used to stop you at a metre). In the battle royale: space under the canopy
    cuts it away (it drifts off without its lines, turns to static, goes out in blocks), space again opens a fresh one;
    a gun fires falling and under the canopy. A bot stuck on a roof goes over the edge on a canopy."""
    b = sim("--track", 0, "--state", 3, seconds=0.1)["seaSwim"]
    d = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", b[2], b[3], b[4], "--holdat", "0.6:W:10", seconds=12)["seaSwim"]
    check(d[0] > 60 and d[1] == 1 and -1.6 < d[5] < 0.2, "walked off the beach: swimming at the surface", d)
    c = _br("--br", "--brtrack", 0, "--gun", 2, "--holdat", "18:SPACE:0.2", "--holdat", "21:SPACE:0.2", "--holdat", "22:F:1.5", "--holdat", "24:SPACE:0.2", "--holdat", "26:SPACE:0.2", seconds=30)["chute"]
    check(c[0] == 1 and c[1] == 1, "the canopy cut away and a fresh one opened", c)
    check(c[2] >= 5, "a rifle fired under the canopy", c)
    br = open(os.path.join(ROOT, "src", "game", "br.h")).read()
    check("CUT_FREE" in br and "chuteCanopy" in br and "blocks of six go out together" in br, "the cut canopy: untethered, static, out in blocks")
    w = _br("--br", "--brtrack", 4, "--seed", 1, "--brplayers", 25, seconds=300)   # (5.4.2 fifty bots: this counts, as it did, with 24)
    check(w["botWedged"][0] <= 30 and w["chute"][4] + w["botStairs"][0] >= 1, "bots on roofs come down: over the edge on a canopy, or by a tower's stairs", (w["botWedged"][0], w["chute"], w["botStairs"]))


@test
def bots_take_cover_and_play_domination_as_a_team():
    """5.2.3 (the user: "The AI needs to be smarter"): hit and hurt, or reloading with a foe near, a bot runs for a spot
    out of its foe's sight and crouches there till it has reloaded or got its breath; hurt and outgunned it breaks off
    sooner (40 health, not 30); an armed bot near a roof's stash climbs to it by the ladders it knows. In domination
    each side gives its bots roles every second: defenders for the flags it holds (two where the other side is at
    one), the rest at the other side's weakest flag, a third at the next."""
    d = _br("--br", "--brtrack", 0, "--seed", 1, seconds=300)
    check(d["smarts"][0] >= 5, "bots ran to cover in a match", d["smarts"])
    m = _br("--dom", "--brtrack", 0, seconds=300)
    check(m["smarts"][1] >= 1 and m["smarts"][2] >= 2, "domination: defenders and attackers given out", m["smarts"])


@test
def every_town_has_buildings_you_can_walk_all_the_way_up():
    """6.1 (the user: "i expect all buildings apart from water towers etc to be traversable"; "We need to get clever about culling
    and maybe streaming"; "the editor has to show which buildings are usable"): the plain blocks and the flats of a town are
    built with real floors, a lobby, stairs and a lift; only those near the camera are made to be seen (scene.h tws), the
    others a shell; what is solid is found by floor and square (towers.h hulls), so a town of them costs no more."""
    for tr, least in ((0, 50), (1, 120), (2, 110), (5, 140)):
        d = sim("--track", tr, "--state", 3, "--mode", 1, seconds=0.5); n, x, y, z, ix, iz, N, A, D = d["towers"]; check(n >= least and d["towerFloors"] > 2 * n and d["boxes"] < 6000, "island %d: walk-in blocks" % tr, (d["towers"], d["towerFloors"], d["boxes"]))
        r = sim("--track", tr, "--state", 3, "--mode", 1, "--onfoot", "--footat", "%.2f" % (x - ix * 4), "%.2f" % (z - iz * 4), "%.3f" % math.atan2(ix, iz), "--hold", "0.5:W", seconds=3); p = r["mePos"]
        check((p[0] - x) * ix + (p[2] - z) * iz > 3 and abs(p[1] - y) < 0.1, "island %d: up its steps and in at the door" % tr, (p, d["towers"]))
    src = open(os.path.join(ROOT, "src", "tools", "editor.h")).read(); check('"EVERY FLOOR"' in src and "drawUses(Wd)" in src, "the editor marks them")


@test
def the_loot_is_in_the_buildings():
    """6.1 (the user: "move the loot boxes there, 1 or 2 per building. have some buildings dark inside for BR so that you need the
    IR goggles to find the loot"): every ground floor that can be walked into has a crate or two in it and none stand beside the
    walls; about a third have no power; the bots go in by the doors and open them, and are not stuck for it."""
    for tr in (0, 1):
        d = _br("--br", "--brtrack", tr, "--seed", 1, seconds=90); n, laid, dark, opened, ways, total = d["rooms"]
        check(n > 100 and laid <= 2 * n and laid >= min(200, n * 0.9), "one or two to a building, as many as can be numbered", d["rooms"]); check(0.2 * n < dark < 0.5 * n, "about a third are dark", d["rooms"])
        check(opened >= 20 and d["armed"] >= 12 and d["botWedged"][0] < 12, "the bots go in for them", (d["rooms"], d["armed"], d["botWedged"][:6]))
        x, y, z, dx, dy, dz, ix, iz = d["darkCrate"]; deep = (x - dx) * ix + (z - dz) * iz; check(1.5 < deep < 20 and abs(y - dy) < 0.3, "inside, on the floor", d["darkCrate"])


@test
def bots_use_the_stairs_and_the_right_gun():
    """6.1 ("do 1 and 2. BR needs balancing"): the bots go up and down the towers' stairs, open crates up there and lie on roofs;
    they fight with the gun for the distance; the fog takes few of them (tests/br_balance.py measures whole matches)."""
    climbs = loot = fog = 0
    for tr, seed in ((0, 1), (1, 2), (3, 1)):
        d = _br("--br", "--brtrack", tr, "--seed", seed, seconds=420); climbs += d["botStairs"][0]; loot += d["botStairs"][1]; fog += d["fogDeaths"]
        check(d["rooms"][5] <= 384, "no more crates than can be numbered online", d["rooms"])
    check(climbs > 150 and loot >= 9, "up and down the stairs, and crates opened up there", (climbs, loot)); check(fog <= 18, "few left to the fog (you among them: nobody is playing)", fog)
    src = open(os.path.join(ROOT, "src", "game", "br.h")).read(); check("static int gunFor(const Fighter& f, float d)" in src and "gunFor(f, see ? td : 28)" in src, "the gun goes by the distance")


@test
def battle_royale_guns_do_sixty_percent():
    """7.0.2 (the user: "bring the weapon damage down to 60%"): every gun in the battle royale, whoever holds it, the
    launcher's splash and the Warden snipers too; not fists, and nothing outside it."""
    f = open(os.path.join(ROOT, "src", "actors", "foot.h")).read(); w = open(os.path.join(ROOT, "src", "game", "brwardens.h")).read()
    check('cv::f("br_damage", 0.6f' in f and "(g == G_FISTS ? 1.0f : BR_DMG) : 1.0f; }" in f and "br::on ? 1.3f * BR_DMG : 1.0f" in f and "DMG * BR_DMG" in w, "one number for them all")
    down = lambda k: sum(sim("--br", "--brtrack", 0, "--seed", s, "--set", "br_damage", k, seconds=200)["alive"] for s in (1, 2, 3))
    a, b = down("0.6"), down("1.5"); check(a > b, "and more are left standing with less", (a, b))


@test
def bots_find_their_way_and_go_through_windows():
    """7.0.1 (the user: "they still get confused and jiggle around on the spot", "they need to know how to smash windows ang get
    into places"): brway.h finds a way over what is really there; glass across it is broken, a sill climbed; no search takes long."""
    d = json.loads(subprocess.run([BIN, "--sim", "--nosave", "--br", "--brtrack", "0", "--seed", "1", "--seconds", "300"], capture_output=True, text=True, timeout=300, cwd=ROOT).stdout.strip().splitlines()[-1]); w = d["ways"]
    check(w[0] > 3000 and w[1] < w[0] * 0.08, "ways found, few with none", w); check(w[4] >= 30 and w[5] >= 20, "windows gone through, sills climbed", w); check(d["cratesOpened"] >= 90, "and what was inside got at", d["cratesOpened"])
    b = open(os.path.join(ROOT, "src", "game", "br.h")).read(); check("if (WAYS && well && j == K && fabsf(y - j * F) < 0.4f) well = false;" in b, "not turned back at the foot of the stairs")


@test
def a_campaign_race_asks_which_car():
    """7.0.1 (the user: "cant select cars on races"): a race picked on the map goes to the car screen first, then starts."""
    c = open(os.path.join(ROOT, "src", "game", "campaign.h")).read(); i = open(os.path.join(ROOT, "src", "game", "input.h")).read()
    check("if (water(sel)) start(sel, row); else pickCar(sel, row);" in c and "camp::start(camp::pickD, camp::pickE);" in i, "the map, the car, the race")


@test
def bots_arm_up_then_carry_out_a_battle_plan():
    """7.0 (the user: "the AI needs to be more devicive with there battle plan. they need to weapon up and then plan to snipe
    you and other players"): a battle royale bot arms up first, then picks a plan (snipe, hunt, ambush, bring a building down,
    take position) and keeps to it; marks go down by them; you are a mark like any other once your shots give you away."""
    run = lambda *a: json.loads(subprocess.run([BIN, "--sim", "--nosave", "--br", *a], capture_output=True, text=True, timeout=300, cwd=ROOT).stdout.strip().splitlines()[-1])
    d = run("--seconds", "520", "--brtrack", "0", "--seed", "1"); n, k, w = d["plans"], d["planKills"], d["planWho"]
    check(w[4] >= 35 and 40 < w[5] < 200, "most of them arm up, in a minute or three", w)
    check(n[1] >= 8 and n[2] >= 8 and n[5] >= 5, "then they snipe, hunt and take position", n); check(k[1] + k[2] >= 3, "and get who they went after", k)
    off = run("--seconds", "200", "--brtrack", "0", "--seed", "1", "--set", "bot_plans", "0"); check(sum(off["plans"]) == 0, "off, no plans", off["plans"])
    you = run("--seconds", "300", "--brtrack", "0", "--seed", "1", "--gun", "2", "--brnearveh", "3", "--holdat", "70:F:230"); check(you["planWho"][0] >= 1, "shoot, and somebody comes for you", you["planWho"])


@test
def the_bots_cars_ride_on_springs():
    """7.0 (the user: "the car suspension and angle appear stiff when bots are driving"): a battle royale car lies to the
    ground, leans in a bend, dives on its brakes and steers its front wheels (they were drawn dead level)."""
    b = sim("--br", "--brtrack", 0, seconds=240)["carBody"]   # (the most, with a bot in it: pitch, roll, lean, squat, steer)
    check(0.1 < b[0] < 1.2 and 0.1 < b[1] < 1.2, "it lies to the slope", b); check(0.04 < b[2] <= 0.2 and 0.02 < b[3] <= 0.13 and b[4] > 0.2, "leans, dives and steers", b)


@test
def a_suppressor_sits_on_the_barrel():
    """7.0 (the user: "the supressor isnt attached properly on some guns"): it was placed by the height of the sight, so it
    floated over the AK's barrel and clean off the sniper rifle's, whose model also pointed 10.7 degrees up."""
    k = open(os.path.join(ROOT, "src", "actors", "kit.h")).read(); f = open(os.path.join(ROOT, "src", "actors", "foot.h")).read()
    check("translate(gunBore[g] - V3(0, 0, 0.022f))" in k and "gunSightY" not in k.split("suppM.draw")[0].splitlines()[-1], "it goes by the barrel's end, not the sight")
    check("noteBore(G_SNIPER, m)" in f and "snipLevel(m); noteScope(G_SNIPER" in f and "if (g == G_SNIPER) snipLevel(mg);" in f, "the sniper rifle lies level, its magazine with it")


@test
def patient_bots_snipe_from_hiding():
    """6.1 (the user: "the bots need to camp and hide when sniping, not all the time but have it as a skill"): with the sniper
    rifle a bot now and then, by its patience, makes for a spot with cover close by and a long view, waits there, shoots from
    it, and moves off when it is found or has shot a few times. Never more than a quarter of those left at once."""
    out = subprocess.run([BIN, "--sim", "--nosave", "--seconds", "240", "--br", "--brtrack", "0", "--seed", "2"], capture_output=True, text=True, timeout=300, cwd=ROOT, env=dict(os.environ, FCF_SNIPERS="1"))   # (everyone given the rifle: who finds one is the loot's luck)
    c = json.loads(out.stdout.strip().splitlines()[-1])["camps"]   # (nests taken, shots from them, left for being found, seconds in them)
    check(c[0] >= 12 and c[1] >= 12 and c[2] >= 3, "nests taken, shot from, and left when found", c)
    check(c[3] < 0.25 * 240 * 50, "and not all the time", c)
    src = open(os.path.join(ROOT, "src", "game", "br.h")).read(); check("std::max(1, left / 4)" in src and "IDEAL[NGUNS] = { 1.0f, 14, 26, 11, 6, 20, 48 }" in src, "a quarter at the most, and the rifle keeps its distance")


@test
def proper_swimming():
    """5.4.0 (the user: "The players need proper swimming mechanics"; surface swimming, diving, climbing out, bots swim
    too, guns put away). Off a beach you float at the surface, head out, with strokes (a crawl sprinting); crouch dives,
    and under the water you run out of breath (22 s) and then it hurts till you come up; let go and you float back up.
    A pier's swim ladder takes you from the water onto its deck. In the battle royale a bot out at sea swims for the
    shore, and an armed one goes into the water after someone swimming out of its reach."""
    b = sim("--track", 0, "--state", 3, seconds=0.1)["seaSwim"]
    base = ("--track", 0, "--state", 3, "--press", "0.05:G", "--footat", b[2], b[3], b[4])
    d = sim(*base, "--holdat", "0.6:W:10", seconds=12)
    s = d["swim"]; check(s[9] == 1 and s[10] == 0 and s[0] >= 5 and -1.8 < d["mePos"][1] < 0.0, "swimming at the surface, stroking", (s, d["mePos"]))
    d = sim(*base, "--holdat", "0.6:W:8", "--holdat", "8:C:3", seconds=14); s = d["swim"]
    check(s[1] == 1 and s[6] > 2.0 and s[8] < 1.0 and s[2] == 0 and s[11] == 100, "crouch dives: under, deeper, breath going, not hurt yet", s)
    up = sim(*base, "--holdat", "0.6:W:8", "--holdat", "8:C:3", seconds=26)["swim"]
    check(up[10] == 0 and up[8] > s[8], "let go, you float back up and get your breath", up)
    d = sim(*base, "--holdat", "0.6:W:8", "--holdat", "8:C:40", seconds=45)["swim"]
    check(d[2] >= 3 and d[11] < 100 and d[7] > 20, "held under: out of breath, then it hurts", d)
    lad = json.loads(subprocess.run([BIN, "--sim", "--seconds", "0.1", "--raceguns", "--track", "1", "--state", "3"], capture_output=True, text=True, timeout=180, env=dict(os.environ, FCF_COAST="1")).stdout.strip().splitlines()[-1])["swimLadders"]
    check(lad[0] == 2, "a swim ladder down each side of the pier", lad)
    x, z, nx, nz = lad[1] + lad[3] * 6, lad[2] + lad[4] * 6, lad[3], lad[4]
    d = sim("--track", 1, "--state", 3, "--press", "0.05:G", "--footat", round(x, 2), round(z, 2), round(math.atan2(-nx, -nz), 4), "--holdat", "0.6:W:4", seconds=6)
    check(d["mePos"][1] > 2.4 and d["swim"][9] == 0, "swum to it and up onto the deck", d["mePos"])
    src = open(os.path.join(ROOT, "src", "actors", "foot.h")).read()
    check("if (f.meleeT > 0 || f.swim) return G_FISTS;" in src and "&& f.meleeT <= 0 && !f.swim;" in src, "the gun put away in the water: no shots, no sights")
    out = subprocess.run([BIN, "--sim", "--nosave", "--seconds", "150", "--br", "--brtrack", "0", "--seed", "1", "--brplayers", "25"], capture_output=True, text=True, timeout=300, cwd=ROOT, env=dict(os.environ, FCF_SWIMTEST="2"))
    t = json.loads(out.stdout.strip().splitlines()[-1])["swimTest"]
    check(t[0] == 2 and t[2] > 120 and t[3] == 0 and t[4] > 0.3 and t[5] == 1, "a bot out at sea swims back to land", t)
    out = subprocess.run([BIN, "--sim", "--nosave", "--seconds", "150", "--br", "--brtrack", "0", "--seed", "1", "--brplayers", "25"], capture_output=True, text=True, timeout=300, cwd=ROOT, env=dict(os.environ, FCF_SWIMTEST="1"))
    t = json.loads(out.stdout.strip().splitlines()[-1])["swimTest"]
    check(t[0] == 1 and t[2] > 120 and t[1] < 5, "an armed bot swims out after you", t)


@test
def bots_drive_round_things_and_no_stash_floats():
    """5.4.1 (the user: "bots also need to drive better, lol"; 53 of 60 drives ended stuck against something, 7 got
    there). A driving bot picks its heading a few times a second from what is clear ahead (the car's own collision test,
    a little wider), the way to its goal and the roads; it slows to stop short of what is ahead and for sharp turns,
    turns only as it rolls, and backs out of a dead end before it gives up. And (the user: "there are also floating
    supply drop boxes all through the sky") the rooms on the roofs went with the rest of a world when another was built:
    kept, the battle royale put its roof stashes in the sky over the last world's buildings."""
    d = _br("--br", "--brtrack", 2, "--seed", 2, seconds=300)
    v = d["botDrive"]; check(d["botDrives"] >= 5 and v[3] >= 5 and v[2] * 2 <= v[3] and d["botDriven"] > 2000, "bots drive there, seldom stuck", (d["botDrives"], d["botDriven"], v))
    for a in (("--track", 1, "--br", "--brtrack", 2), ("--track", 0, "--br", "--brtrack", 4)):
        r = _br(*a, seconds=2)["roofStash"]
        check(r[0] >= 1 and r[2] == 0, "every roof stash on a floor (after %s)" % (a,), r)


@test
def fifty_bots_and_cars_left_anyhow():
    """5.4.2 (the user: "increase bots to 50 as well. other vehicles need to be sporadically placed around the map, not
    parked neatly. they are also reacting to the main playeres breaking and acceleration again"; "i want them randomly
    in the fields etc"). 51 in the plane; the gauntlet's queue holds six bots at most, so a match still ends in about
    seven and a half minutes; the bots' ways (nav.h) and climbing kept for all 50. Twenty cars, most out in the fields, at
    any angle. A parked car drawn from a copy of yours no longer keeps your squat (the nose dipping under brakes)."""
    d = _br("--br", "--brtrack", 0, seconds=2)
    v = d["vehSpread"]; check(d["players"] == 51 and d["vehCars"] == 20 and v[0] >= 10 and v[1] >= 12, "51 places; twenty cars, most well off the road, at odd angles", (d["players"], d["vehCars"], v))
    d = _br("--br", "--brtrack", 0, seconds=750)   # (longer rounds since 6.2, eleven minutes and a half on average)
    check(d["jumped"] == 51 and d["alive"] == 1, "a match with fifty bots is over in twelve and a half minutes", (d["jumped"], d["alive"], d.get("matchT")))
    src = open(os.path.join(ROOT, "src", "game", "scene.h")).read()
    check("pc.heave = pc.droop = pc.squat = pc.ride = 0;" in src, "the parked cars keep none of your car's squat")
    nv = open(os.path.join(ROOT, "src", "actors", "nav.h")).read(); ft = open(os.path.join(ROOT, "src", "actors", "foot.h")).read()
    check("NWALK = 64" in nv and "navWantLad[NSLOT]" in ft, "a way and a ladder for every bot")


@test
def parts_points_and_a_faster_field_later_on():
    """5.5.0 (the user: "I want a points system with engine upgrades, turbo, tyres, engine etc and the AI racers tuned so
    that the later levels are harder and you need to have unlocked the parts to be competitive"). Points from campaign
    and career races; the garage (the campaign map's row under the events) fits engine, turbo, tyres, gearbox and weight
    in four stages each; the field's pace climbs from 0.93 in the first district to 1.05 at the finale. The autopilot
    with every part beats its stock self by a tenth of a lap, and at the finale only the parts put it in the field."""
    d = sim("--campdone", "7,7,7,7,7,7", "--camp", 6, 0, seconds=2); u = d["upg"]
    check(abs(u[4] - 1.05) < 0.002, "the finale's field: 1.05", u)
    d = sim("--camp", 0, 0, seconds=2); check(abs(d["upg"][4] - 0.93) < 0.002, "the first district's: 0.93", d["upg"])
    d = sim("--track", 0, "--state", 3, seconds=2); check(abs(d["upg"][4] - 1.0) < 0.002, "a free race as it was", d["upg"])
    st = sim("--campdone", "7,7,7,7,7,7", "--camp", 6, 0, "--auto", "--stock", seconds=500)
    up = sim("--campdone", "7,7,7,7,7,7", "--camp", 6, 0, "--auto", "--upg", 4, seconds=500)
    check(st["state"] == 5 and up["state"] == 5 and up["raceT"] < st["raceT"] * 0.93, "every part: a good bit quicker", (st["raceT"], up["raceT"]))
    check(up["finalPlace"] + 3 <= st["finalPlace"], "at the finale the parts are what put you in the race", (st["finalPlace"], up["finalPlace"]))
    check(up["upg"][1] > st["upg"][1] > 0, "points for it, more for a better place", (st["upg"], up["upg"]))
    d = sim("--points", 500, "--state", 12, "--press", "0.3:DOWN", "--press", "0.4:DOWN", "--press", "0.5:DOWN", "--press", "0.6:RETURN", "--press", "0.8:RETURN", "--press", "1.0:DOWN", "--press", "1.1:RETURN", seconds=2)
    u = d["upg"]; check(u[6] == 1 and u[3] == 2 and u[0] == 500 - 100 - 100 and u[5] == 2, "the garage: two parts fitted, points spent", u)
    src = open(os.path.join(ROOT, "src", "actors", "model.h")).read()
    check("type == 0 ? &STALLION : type == 1 ? &KATANA : type == 2 ? &BRUISER : type == 3 ? &RIPDOG" in src, "the four built-in cars made in Blender")


@test
def render_walls_carry_photographed_brick_and_concrete():
    """5.5.1 (the user: "What can we do with building textures"; the user sent CC0 scans: ambientCG Bricks074, Poly Haven
    concrete_layers). tools/walltex.py turns them into src/data/walltex_data.h (JPEGs, decoded at start with stb_image into a
    1024 x 1024 texture array); on a PC on HIGH a brick or concrete wall takes the photograph's detail (its variation,
    mortar and stains, its normal map, its roughness) on the building's own colour. --nowallphoto draws the old way."""
    cam = ("--track", 6, "--state", 3, "--mode", 1, "--weather", 0, "--noeyes", "--rt", 0, "--skip", 300, "--cam", 432, 12.5, 164, 420, 14.5, 170)
    _shot("wallphoto_on", *cam); a, ra = _shot.last[0], _shot.last[1]
    check(ra["wallPhoto"][0] >= 2 and ra["wallPhoto"][1] < 2000, "the materials decoded at start, quickly", ra["wallPhoto"])
    _shot("wallphoto_off", *cam, "--nowallphoto"); b = _shot.last[0]
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 12) / max(1, n / 3)
    check(diff > 0.02, "the photographed walls are not the drawn ones (share of pixels apart)", round(diff, 4))
    src = open(os.path.join(ROOT, "src", "data", "walltex_data.h")).read()
    check('{ "brick",' in src and '{ "concrete",' in src, "brick and concrete compiled in")


@test
def render_walls_carry_stone_plaster_steel_and_board_scans():
    """5.5.2 (the user's Poly Haven scans: stone_brick_wall_001, large_sandstone_blocks, plastered_wall, beige_wall_001,
    rusty_metal_03, wood_peeling_paint_weathered). Every wall kind has a photograph now; a kind given two has the
    second as its alternate, picked building by building (stone: two; concrete: cast or plastered; a house: boards or
    render). The rusty sheet and the peeling paint are bare surfaces, laid over the drawn ribs and laps (Mat::over,
    their size sent negative) rather than in place of them. The houses on Hilltop Heights change with them."""
    al = json.loads(subprocess.run([BIN, "--sim", "--track", "0", "--state", "3", "--seconds", "0.1"], capture_output=True, text=True, env=dict(os.environ, FCF_TOWERS_ALL="1")).stdout.strip().splitlines()[-1])["towersAll"]
    hx, hy, hz, ix, iz, N, A, D = [t for t in al if t[8] == 4][1][:8]   # (6.1 the first row of painted houses, its side wall close up)
    cam = ("--track", 0, "--state", 3, "--mode", 1, "--weather", 0, "--noeyes", "--rt", 0, "--skip", 300, "--cam", round(hx - ix * 9 + iz * 4, 2), round(hy + 3, 2), round(hz - iz * 9 - ix * 4, 2), round(hx + iz * 2, 2), round(hy + 5, 2), round(hz - ix * 2, 2))
    _shot("wallscan_house", *cam); a, ra = _shot.last[0], _shot.last[1]; w = ra["wallPhoto"]
    check(w[0] == 8 and min(w[2:7]) >= 0, "eight materials, one for every kind", w)
    check(w[8] >= 0 and w[9] >= 0 and w[11] >= 0 and w[7] < 0 and w[10] < 0, "alternates for stone, concrete and houses", w)
    _shot("wallscan_house_off", *cam, "--nowallphoto"); b = _shot.last[0]
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 10) / max(1, n / 3)
    check(diff > 0.004, "the houses' boards carry the scan (share of pixels apart)", round(diff, 4))
    src = open(os.path.join(ROOT, "src", "data", "walltex_data.h")).read()
    for k, o in (("stone", 0), ("steel", 1), ("board", 1), ("board", 0), ("concrete", 0)):
        check('{ "%s", ' % k in src and re.search(r'\{ "%s", [0-9.]+f, %d,' % (k, o), src), "%s (over the pattern: %d)" % (k, o))
    sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check("uPhotoAlt" in sh and "g*over" in sh, "the shader picks the alternate and keeps the drawn relief under a bare surface")


@test
def every_cars_wheels_turn_true():
    """5.5.3 (the user: "the wheels on the new car are on crooked and wobbling as you drive along"): the Stallion's .blend
    had its front wheels steered 15 degrees, and fcf_car.py kept the front right one as it was, so the game spun a
    toed-in wheel about X. The importer now straightens a wheel onto its axle (the way it is thinnest) and measures
    it by its height. Every car's wheel: as tall as it is long, its axle on X."""
    import glob as _g
    for f in sorted(_g.glob(os.path.join(ROOT, "src", "data", "model_*.h"))):
        s = open(f).read(); m = re.search(r"WHEEL_V\[\]\s*=\s*\{([^}]*)\}", s)
        if not m: continue
        v = [float(x) for x in m.group(1).replace("f", "").split(",") if x.strip()]; ys, zs = v[1::12], v[2::12]
        ry, rz = (max(ys) - min(ys)) / 2, (max(zs) - min(zs)) / 2
        check(abs(ry - rz) < 0.01 * max(ry, rz), "%s: its wheel round about its axle" % os.path.basename(f), (round(ry, 3), round(rz, 3)))
    src = open(os.path.join(ROOT, "tools", "blender", "fcf_car.py")).read()
    check("def axle(o):" in src and "(b.z - a.z) / 2" in src, "the importer straightens a wheel posed steered")


@test
def every_bot_has_the_new_body_and_tubes_stay_tubes():
    """5.5.4 (the user: "why are some of the bots the old model"): the animated body had 32 slots, for 25 in a match;
    since 5.4.2 (you and 50 bots) bots 32 on, and the jetski riders after them, fell back to the old body. Now a slot
    for every fighter and rider. And (the user: "the tubing on the bruiser doesnt need to baloon out") carkit.py's
    cylinders have flat ends: smooth all over, the tessellation near the camera blew the tubes up."""
    ua = open(os.path.join(ROOT, "src", "actors", "ualbody.h")).read(); fi = open(os.path.join(ROOT, "src", "actors", "fighter.h")).read(); ma = open(os.path.join(ROOT, "src", "game", "marine.h")).read()
    check("SLOTS = NSLOT + 4 + NAI + 1;" in ua and "NSLOT + 4 + k" in ma, "a slot for every fighter and every rider")
    # (the user: "you cant pass over the water tunnels with the jetski"): the tube's strip is dry for the cars inside it, and
    # it was dry for the jetski too, a wall across the water. Now its floor there is the tube's roof
    for t in (4, 5, 6):
        d = sim("--track", t, "--state", 3, seconds=0.1); n, w = d["skiOverTube"]
        check(n > 500 and w > n * 0.6, "track %d: the jetski rides over the tunnel where the sea is over it" % t, (n, w))
    kit = open(os.path.join(ROOT, "models", "carkit.py")).read()
    check("not (kind == 'cylinder' and len(p.vertices) > 4)" in kit, "a cylinder's ends flat")


@test
def heads_come_off_and_the_fallen_fall():
    """5.6.0 (the user: "fallen bots players need to fall over and have a death sequence. headshots need to the head to
    sometimes blow off onto the ground, explode away and the bot fall to its knees and then fall completely down. The
    explosions need to be a misture of meat chunks, electric sparks and little cogs"). A killing headshot (--killhead:
    yours, with the sniper, at the nearest) takes the head: it flies, the neck bursts into meat, cogs and sparks. Downed
    in the battle royale, a fighter lies where it fell for a moment, still counted, before the gauntlet takes it."""
    d = sim("--br", "--brplayers", 25, "--killhead", 125, seconds=126); g = d["gore"]
    check(g[4] == 1 and g[0] >= 1, "the head came off, and burst", g)
    check(g[1] >= 5 and g[2] >= 4 and g[3] >= 30, "meat, cogs and sparks", g[:4])
    check(g[5] >= 14, "the pieces lie about, the head among them (a head's burst: 14 at least; a grenade's, earlier, may have gone)", g[5])
    e = sim("--br", "--brplayers", 25, "--killhead", 125, seconds=124); check(d["alive"] >= e["alive"] - 1, "still in the match while it lies there", (e["alive"], d["alive"]))
    br = open(os.path.join(ROOT, "src", "game", "br.h")).read(); check("takeAt[v] = matchT + FALL_SHOW" in br and "takeFallen();" in br, "the gauntlet takes the fallen after they have fallen")
    f = open(os.path.join(ROOT, "src", "actors", "foot.h")).read(); check("gore::rr(0, 1) < ch" in f and "seed * 1664525u" in open(os.path.join(ROOT, "src", "actors", "gore.h")).read(), "which headshots take the head: gore's own numbers, the game's left alone")


@test
def render_a_glass_chest_and_a_heart_that_races():
    """5.6.0 (the user: "i want the chest to be transparent and beating heart. the heart needs to represent how active in
    combat the character has been"; a picture of a red mannequin with a clear chest and a heart in it). The torso, waist
    to collar, is glass, drawn after the solid scene; inside it a heart, its vessels, a steel spine and two cogs. The
    heart beats at 56 a minute calm and up to 170 in a fight (shots, hits and kills; it ebbs), glowing as it beats; it
    stops once the body has fallen. A headless body kneels, then falls (--shotpose 12)."""
    B = ("--track", 4, "--state", 3, "--onfoot", "--noeyes", "--weather", 0, "--rt", 0, "--skip", 70, "--cam", -461.5, 10.0, -71.45, -461.6, 9.97, -70.53)
    _shot("glass_calm", *B, "--shotpose", 0, 0.5, "--shotcombat", 0); a, ra = _shot.last; g = ra["gore"]
    check(g[5] > 300 and g[6] >= 1 and g[7] >= 1, "the glass chest drawn, a heart in it", g)
    _shot("glass_solid", *B, "--shotpose", 0, 0.5, "--noglass"); b, rb = _shot.last
    check(rb["gore"][5] == 0 and rb["gore"][6] == 0, "--noglass: solid", rb["gore"])
    n = min(len(a), len(b)); diff = sum(1 for i in range(0, n, 3) if abs(a[i] - b[i]) > 12) / max(1, n / 3)
    check(diff > 0.01, "you see into the chest (share of pixels apart)", round(diff, 4))
    _shot("glass_race", *B, "--shotpose", 0, 0.5, "--shotcombat", 1); check(_shot.last[1]["gore"][10] > 160, "in a fight it races", _shot.last[1]["gore"][10])
    _shot("headless", *B, "--shotpose", 12, 0.6); h = _shot.last[1]["gore"]; check(h[8] >= 1 and h[9] >= 1, "headless, it kneels and falls", h)


@test
def armour_helmet_flak_pants_and_boots():
    """5.6.1 (the user: "Need armour pickups: Flak Jacket, boots, kevlar pants, helmet"). Four pieces in the battle
    royale's loot and crates and dropped by the downed: the flak jacket (the armour there was: 70% of a body hit), a
    helmet (most of a headshot, and the head stays on: shot through, it is knocked off), kevlar pants (a quarter off a
    body hit), boots (quicker, and the shallows slow you less). Each worn piece is the body's own skin pushed out and bent
    with it; the HUD shows which you have."""
    d = sim("--br", "--brplayers", 25, "--gear", "--killhead", 125, seconds=126); a, g = d["armour"], d["gore"]
    check(a[0] == 50 and a[1] == 100 and a[2] == 100 and a[3] == 1, "--gear: all four on you", a)
    check(a[4] >= 1 and a[5] >= 1 and g[4] == 0, "a headshot on a helmet: it takes the blow, is knocked off, the head stays on", (a, g[4]))
    br = open(os.path.join(ROOT, "src", "game", "br.h")).read(); sd = open(os.path.join(ROOT, "src", "game", "showdown.h")).read()
    check("D_HELMET, D_BOOTS, D_PANTS" in sd and "LOOT[n % 9]" in br and "kinds.push_back(D_HELMET)" in br, "the pieces are loot, and the downed drop what they wore")
    B = ("--track", 4, "--state", 3, "--onfoot", "--noeyes", "--weather", 0, "--rt", 0, "--skip", 70, "--shotpose", 0, 0.5, "--cam", -461.5, 10.0, -72.6, -461.6, 9.5, -70.53)
    if RENDER:
        _shot("armour_on", *B, "--gear"); on = _shot.last[1]["armour"][6]; _shot("armour_off", *B); off = _shot.last[1]["armour"][6]
        check(on >= 4 and off == 0, "worn, drawn on the body", (on, off))


@test
def gunfire_on_the_map_a_compass_scopes_and_an_airstrike():
    """5.7.0 (the user: "gunfire needs to show play position on the map briefly and there needs to be a compass ... weapon
    attachments ... holographic scopes, IR scopes ... call in an airstrike after 5 kills"). A shot marks the map for three
    seconds (not a suppressed one); a compass strip under the fog clock, gunfire ticked on it; a holo sight (a little closer)
    and an IR scope (closer again, and the world in heat: the bodies white hot); a suppressor (quiet, and no mark); every
    fifth kill in a row an airstrike (B): red smoke where you aim, then a jet and seven bombs along the line."""
    d = sim("--br", "--brplayers", 25, "--optic", 2, "--supp", "--strike", 125, seconds=134); k = d["kit"]
    check(k[10] == 6, "--optic 2 --supp: the IR scope and the suppressor on you", k)
    check(k[2] == 1 and k[3] == 7, "an airstrike called: seven bombs", k)
    check(k[4] >= 5, "gunfire marked on the map", k)
    check(k[8] + k[9] >= 5 and k[9] > 0, "only gunfire within 60 m of you shows (some was further off, and left off)", k)
    ft = open(os.path.join(ROOT, "src", "actors", "foot.h")).read(); br = open(os.path.join(ROOT, "src", "game", "br.h")).read(); sd = open(os.path.join(ROOT, "src", "game", "showdown.h")).read()
    check("suppressed(f) ||" in ft and "% 5 == 0" in ft and "PING_HEARD = 60" in ft and br.count("!pingHeard(q.p)") == 2, "a suppressed gun leaves no mark; every fifth kill in a row earns a strike")
    check("n % 25 == 12 ? D_HOLO : n % 10 == 9" in br and "u < 0.79f" in br, "the holo rare on the ground and in one crate in twenty (5.8.3 the suppressor and IR scope come on better guns instead)")
    # 5.7.1 (the user: "needs to be able to be attached and removed"): what you pick up goes in your bag; (6.2.2 U and J are gone); the bag stays, and the fallen drop all of it
    d = sim("--br", "--brplayers", 25, "--optic", 2, "--supp", seconds=70); k = d["kit"]
    check(k[10] == 6, "both in the bag (6.2.2 no keys for them: a suppressor is simply on)", k)
    check("5.7.0 (the user: \"there needs to be a compass\")" in br, "the compass strip")
    sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read()
    check(sh.index("// @scope-end") < sh.index("if(uThermal > 0.001)"), "5.7.1 the heat last, after the scope (which took the picture afresh and lost it)")
    if RENDER:
        B = ("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, "--cam", -512.9, 3.55, -355.0, -514.0, 3.0, -355.45, "--shotpose", 3, 0.4, "--skip", 120)
        _shot("heat_off", *B); a = _shot.last[0]; _shot("heat_on", *B, "--heat"); b = _shot.last[0]
        def centre(img):   # (the mean of the middle of the 640 x 360 picture, where the body stands)
            px = [img[(y * 640 + x) * 3:(y * 640 + x) * 3 + 3] for y in range(108, 252, 4) for x in range(192, 384, 4)]
            return sum(sum(p) / 3 for p in px) / len(px)
        la, lb = centre(a), centre(b)
        check(lb > la + 25, "in heat the body is white hot", (round(la), round(lb)))
        _shot("ir_scope", "--track", 4, "--state", 3, "--onfoot", "--noeyes", "--weather", 0, "--rt", 0, "--skip", 90, "--gun", 3, "--ads", "--optic", 2)
        check(_shot.last[1]["kit"][7] > 0, "aiming with the IR scope turns the heat on", _shot.last[1]["kit"])
        _shot("ir_rifle_scope", "--track", 4, "--state", 3, "--onfoot", "--noeyes", "--weather", 0, "--rt", 0, "--skip", 90, "--gun", 2, "--ads", "--optic", 2); px = _shot.last[0]
        b = sum(px[0::3][::53]) / len(px[0::3][::53]); g = sum(px[1::3][::53]) / len(px[1::3][::53])
        check(b > g + 15, "the rifle's own scope up: still in heat (cold blue), not the daylight picture", (round(b), round(g)))


@test
def grind_built_in_heat_in_the_scope_a_holo_at_your_eye_and_night_in_the_battle_royale():
    """5.7.2. Grind, the user's own gauntlet map ("its a map i made"), is built into the game (tools/embed_map.py ->
    src/data/grind_bsp.h), GPL-3.0 with it, so every build has a gauntlet without a Quake 2. The IR scope's heat only inside
    the scope's circle (the user: "only want the purple and heat in the scope"), the bodies white hot only there. The
    holographic sight held up to your eye, drawn in 3D from the camera as in the user's picture (not a flat drawing),
    its glass tinted amber. A battle royale match is at night one time in four, and offline the weather turns as it goes."""
    tmp = tempfile.mkdtemp(); b = os.path.join(tmp, os.path.basename(BIN)); shutil.copy(BIN, b)
    p = subprocess.run([b, "--sim", "--nosave", "--seconds", "90", "--br", "--brtrack", "0", "--gauntlet", "1", "--seed", "5"], capture_output=True, text=True, timeout=400, cwd=tmp)
    g = json.loads(p.stdout.strip().splitlines()[-1])["gauntlet"]; shutil.rmtree(tmp, ignore_errors=True)
    check(g[0] == 1 and g[1] == 3 and g[2] >= 1, "no gauntlet folder: Grind, amap3 and spirit2dm1 (6.5), built in, and duels on them", g)
    gi = open(os.path.join(ROOT, ".gitignore")).read()
    check(_gauntlet_maps() >= 2 and gi.count("!/gauntlet/grind.bsp") == 1 and gi.count("!/gauntlet/amap3.bsp") == 1, "gauntlet/grind.bsp and gauntlet/amap3.bsp are in the repository")
    cr = open(os.path.join(ROOT, "CREDITS.md")).read()
    check("Grind" in cr and "headshot" in cr, "Grind credited to headshot")
    d = sim("--br", "--brplayers", 25, "--brnight", 1, seconds=330); s = d["brSky"]
    check(s[0] == 1 and s[2] >= 1, "--brnight 1: a night match, the weather turned", s)
    br = open(os.path.join(ROOT, "src", "game", "br.h")).read()
    check("static void stop() { skyBack();" in br and "h % 4 != 0" in br, "5.8.3 three matches in four at night; the island's own sky given back after")
    if RENDER:
        B = ("--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, "--cam", -512.9, 3.55, -355.0, -514.0, 3.0, -355.45, "--shotpose", 3, 0.4, "--skip", 120)
        _shot("heat_ring", *B, "--heatring", 0.2); px = _shot.last[0]
        def mean(x0, x1, y0, y1):   # (the BMP's rows from the bottom: y here from the top)
            v = [px[((359 - y) * 640 + x) * 3:((359 - y) * 640 + x) * 3 + 3] for y in range(y0, y1, 3) for x in range(x0, x1, 3)]
            return [sum(c[k] for c in v) / len(v) for k in (2, 1, 0)]   # (r, g, b)
        out, inn = mean(20, 140, 120, 300), mean(300, 340, 160, 200)
        check(out[2] < out[1] + 25, "outside the circle: the daylight picture", [round(x) for x in out])
        _shot("holo_eye", "--track", 4, "--state", 3, "--onfoot", "--noeyes", "--weather", 0, "--rt", 0, "--skip", 90, "--gun", 3, "--ads", "--optic", 1)
        check(_shot.last[1]["holoView"] > 0, "the holo drawn at your eye", _shot.last[1]["holoView"])


@test
def ir_goggles_throw_a_cone_of_heat_and_glow():
    """5.8.0 (the user: "a pair of glasses you pick up and you can enable a cone out to the world of infrared sight, just
    like the headlights in midnight ... but it's IR ... All in third person view. The glasses glow when used"). IR goggles
    (loot, bag 8, L on and off): a cone from your eyes the way you look, the world in heat inside it (FS_POST from the
    depth), the fighters in it white hot; worn on the head, the lenses glowing red while on; bots wear theirs on at night."""
    d = sim("--br", "--brplayers", 25, "--goggles", "--press", "60:H", seconds=70); g = d["goggles"]
    check(g[0] == 1 and g[1] == 0, "--goggles worn, H took them off (still carried)", g)
    br = open(os.path.join(ROOT, "src", "game", "br.h")).read(); sd = open(os.path.join(ROOT, "src", "game", "showdown.h")).read(); kt = open(os.path.join(ROOT, "src", "actors", "kit.h")).read()
    check("n % 10 == 9 || (night && n % 50 == 31) ? D_GOGGLES" in br and "if (f.bag & 8) kinds.push_back(D_GOGGLES);" in br, "ten goggles on the ground (6.1 dark buildings), more at night; the fallen drop theirs")
    check("D_GOGGLES ? !(f.bag & 8)" in sd and "f.goggles = night;" in kt, "taken once; bots wear theirs on at night")
    if RENDER:
        V = ("--track", 4, "--state", 3, "--onfoot", "--noeyes", "--weather", 0, "--rt", 0, "--skip", 90, "--gun", 3)
        def bluer(px):   # (the road ahead of you, in the cone: blue over green)
            v = [px[((359 - y) * 640 + x) * 3:((359 - y) * 640 + x) * 3 + 3] for y in range(120, 200, 3) for x in range(250, 330, 3)]
            return sum(c[0] - c[1] for c in v) / len(v)
        _shot("goggles_off", *V); a = bluer(_shot.last[0])
        _shot("goggles_on", *V, "--goggles"); b = bluer(_shot.last[0]); gg = _shot.last[1]["goggles"]
        check(b > a + 30, "on: the road ahead in heat", (round(a), round(b)))
        check(gg[2] > 0 and gg[3] > 0, "the cone showed and the goggles were drawn", gg)


@test
def heat_views_read_temperature_not_light():
    """5.8.1 (the user: "Should the effect be light dependant?"; no, as a real infrared camera). While the IR scope or
    goggles are on, every solid thing writes its temperature into the scene's alpha (FS_COMMON finish; blending leaves the
    alpha alone, gfx::keepAlpha) and FS_POST shades from that (heatAt): the living white hot, the dead cooling, cars as warm
    as they've been driven, wrecks cooling, earth cooler and tarmac warmer, lamps and flame hot, sky and sea cold."""
    sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read(); kt = open(os.path.join(ROOT, "src", "actors", "kit.h")).read()
    check("a = 0.9 + 0.09*clamp(uTemp + gHeat, 0.0, 1.0);" in sh and sh.count("heatAt(") >= 3, "temperatures in the alpha, read by both heat views")
    check("dot(c, vec3(0.3, 0.59, 0.11)), t = clamp(0.8*pow(" not in sh, "no heat from how bright the picture is")
    for f in ("gfx_gl.h", "gfx_vk.h"):
        g = open(os.path.join(ROOT, "src", "platform", f)).read()
        check("keepAlpha" in g and ("GL_ZERO, GL_ONE" in g or "VK_BLEND_FACTOR_ZERO" in g), f + ": blending can leave the alpha")
    check("expf(-a / 35.0f)" in kt and "expf(-age / 45.0f)" in kt, "the fallen and the wrecks cool")
    if RENDER:
        _shot("heat_body", "--track", 1, "--state", 3, "--mode", 1, "--onfoot", "--gun", 2, "--cam", -512.9, 3.55, -355.0, -514.0, 3.0, -355.45, "--shotpose", 3, 0.4, "--skip", 120, "--heat"); px = _shot.last[0]
        def mean(x0, x1, y0, y1):
            v = [px[((359 - y) * 640 + x) * 3:((359 - y) * 640 + x) * 3 + 3] for y in range(y0, y1, 3) for x in range(x0, x1, 3)]
            return sum(sum(c) / 3 for c in v) / len(v)
        body, sky = mean(170, 240, 200, 260), mean(200, 440, 2, 14)   # (the crouched body's middle; the top edge of the sky)
        check(body > 190, "the fighter white hot", round(body))
        check(sky < 45, "the sky cold", round(sky))


@test
def the_gauntlet_closes_at_the_second_to_last_phase():
    """5.8.1 (the user: "gauntlet has to close on second to last phase"). When the zone's second-to-last phase begins, the
    gauntlet shuts: nobody new goes in (downed after that, out), those still waiting their turn are out, and a duel already
    on finishes, its winner still dropped back."""
    for seed in (6, 7, 8, 9):   # (6.9.2 a match that lasts so long: some are over before that phase, now that rockets fell buildings)
        d = sim("--br", "--brplayers", 51, "--seed", seed, seconds=760); g = d["gauntletShut"]
        if g[0]: break
    check(g[0] == 1 and g[1] == 5, "closed when the phase before the last began", g)
    check(d["gauntletQ"][0] == 0, "nobody left waiting a turn", d["gauntletQ"])
    gt = open(os.path.join(ROOT, "src", "game", "gauntlet.h")).read()
    check("br::phase >= br::NPHASE - 2" in gt and "if (closed) { refused++; return false; }" in gt, "the downed are out once it's shut")


@test
def attachments_on_better_guns_ledges_in_the_gauntlet_night_and_recorded_sounds():
    """5.8.3. The suppressor and IR scope come on the better guns you find, not as pickups (the user: "make the supressor
    and ir sight come on the higher grade weapons"): rare and better suppressed, heat in a scope from the goggles alone (6.2.1). The
    gauntlet's bots take ways down off ledges, hop kerbs, get guns they can walk to, and give up a goal they can't reach
    (the user: "allow bots to jump from ledges in gauntlet"; on their own map they "dont know where to go"). Night three
    matches in four, mostly wet weather, the rings a fifth longer. The goggles' cone rounded at its end. The winner's feet
    planted while they dance. And the recorded sounds the user sent (CC0): the guns' shots, explosions, punches, glass,
    a squelch, sparks, a charge and a heal."""
    ft = open(os.path.join(ROOT, "src", "actors", "foot.h")).read(); br = open(os.path.join(ROOT, "src", "game", "br.h")).read(); gt = open(os.path.join(ROOT, "src", "game", "gauntlet.h")).read()
    sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read(); nv = open(os.path.join(ROOT, "src", "actors", "nav.h")).read()
    check("f.rar[f.gun] >= R_RARE" in ft and "(f.bag & 8) && hasScope(f, f.gun)" in ft and "R_LEGEND && me.optic" not in ft and "D_SUPP" not in br.split("static void layLoot")[1].split("\n}")[0], "the suppressor on rare guns, heat in the scopes only with the goggles (6.2.1), neither lying about")
    check("if (f.cheer > 0.02f) { in = FootIn();" in ft, "no moving while the winner dances")
    check("(float)(h % 100) < BR_NIGHT" in br and '"br_night", 75' in br and "u < 0.15f ? W_CLEAR" in br and "{ 210, 80, 560, 1 }" in br, "night three in four, clear one in seven, the rings longer")
    check("reach = uIRApex.w*(0.22 + 0.78*(1.0 - rel*rel))" in sh, "the goggles' cone rounded at its end")
    check("Q2_DROP + out.drops" in nv and "kerbHops++" in gt and "givenUp++" in gt and "nav::reachQ2(spawns[s0], spots[i])" in gt, "ways down off ledges, kerbs hopped, guns where they can be got to, goals given up")
    d = sim("--br", "--brtrack", 0, "--gauntlet", 2, "--gauntletmap", 0, "--seed", 5, seconds=120); n = d["gauntletNav"]
    check(n[6] > 10, "Grind has ways down off its ledges", n)
    p = subprocess.run([BIN, "--gunsounds", tempfile.mkdtemp()], capture_output=True, text=True, timeout=120)
    got = {l.split()[0]: float(l.split()[-1]) for l in p.stdout.splitlines() if " peak " in l}
    for k in ("boom_big", "boom", "punch", "glass", "squelch", "sparks", "charge", "heal"): check(got.get(k, 0) > 0.3, "the recorded " + k, got.get(k))
    check(got.get("shotgun", 0) > 0.5 and got.get("sniper", 0) > 0.5, "the guns' shots", (got.get("shotgun"), got.get("sniper")))


@test
def android_runs_vulkan_where_the_phone_can():
    """5.3.0 (the user: "and the android Vulkan"): the APK carries the game twice, libmain.so (OpenGL ES 3.0) and
    libmain_vk.so (the Vulkan renderer), and a little libvkprobe.so. The activity asks the probe for a Vulkan 1.3
    device with push descriptors and a swapchain, and loads the Vulkan game only then; a Vulkan game that has not drawn
    five seconds (vk_trying still there next launch) sends the phone to OpenGL ES for good (vk_off), as does a use_gles
    file. On Android the Vulkan surface goes with the background and is made again, and SUBOPTIMAL (a turned screen)
    does not remake the swapchain every frame."""
    mk = open(os.path.join(ROOT, "android", "app", "jni", "src", "Android.mk")).read()
    check("LOCAL_MODULE := main_vk" in mk and "-DFCF_GFX_VK" in mk and "LOCAL_MODULE := main\n" in mk, "both games built")
    pr = open(os.path.join(ROOT, "android", "app", "jni", "vkprobe", "vkprobe.c")).read()
    check("VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME" in pr and "VK_API_VERSION_1_3" in pr and "Java_com_fogcityfury_game_FogCityFuryActivity_vulkanUsable" in pr, "the probe asks what platform_vk.h needs")
    ja = open(os.path.join(ROOT, "android", "app", "src", "main", "java", "com", "fogcityfury", "game", "FogCityFuryActivity.java")).read()
    check('"main_vk" : "main"' in ja and "vk_trying" in ja and "vk_off" in ja and "use_gles" in ja and "if (vulkan == null)" in ja, "the activity picks once, and falls back")
    pv = open(os.path.join(ROOT, "src", "platform", "platform_vk.h")).read(); gm = open(os.path.join(ROOT, "src", "game.cpp")).read()
    check("static void loseSurface()" in pv and "static void regainSurface()" in pv and "vkp::loseSurface()" in gm and "/vk_trying" in gm, "the surface across the background; the trial marker cleared")
    # 5.3.2 (the user's phone: "program world (key 839cb15d66921326) is not in vk_shaders.h"): the prebuilt shaders are found
    # by their text, so the Android Vulkan game makes the same text as the desktop one: FCF_RT and the HIGH code in. And
    # a vk_off left by an older build is cleared when the app is updated
    check("-DFCF_GFX_VK -DFCF_RT" in mk and "(defined(__ANDROID__) && !defined(FCF_GFX_VK))" in open(os.path.join(ROOT, "src", "base", "shaders.h")).read(), "Android's Vulkan shaders are the desktop ones")
    pre = {}
    for d in ([], ["-D__ANDROID__", "-DFCF_MOBILE=1"]):   # (5.8.5 as base.h makes it on Android: FCF_MOBILE too, which 5.3.2 missed)
        p = subprocess.run(["g++", "-std=c++17", "-E", "-P", "-DFCF_GFX_VK", "-DFCF_RT"] + d + ["-Isrc", os.path.join(ROOT, "src", "base", "shaders.h")], capture_output=True, text=True, cwd=ROOT)
        pre[bool(d)] = p.stdout
    check(pre[True] and pre[True] == pre[False], "the shader text is the same on Android", (len(pre[True]), len(pre[False])))
    # 5.8.5 (the user: "5.8.4 has shader missing android"): base.h defines FCF_MOBILE on Android, and that took the HIGH
    # code out of the Vulkan game's shaders; and the phones' lean car program (no textures) was not one the desktop makes.
    # Every program's key differed from vk_shaders.h, so the Vulkan game stopped at once and the phone went to OpenGL ES
    check("#ifdef __ANDROID__\n#define FCF_MOBILE 1" in open(os.path.join(ROOT, "src", "base", "base.h")).read() and "#if defined(FCF_TEX_LEAN) && !defined(FCF_GFX_VK)" in gm, "the Android Vulkan game makes the desktop's car program")
    check("off.lastModified() < installed" in ja, "an update gets a fresh Vulkan try")


@test
def town_ground_is_laid_from_the_buildings():
    """3.9.5 (the user: "the terrain looks like different types overlapping due to moving buildings around. we need to
    clearly have placed the different areas, road, brick, path, grass"). The town's ground is laid from where the
    buildings really stand: the AO map's b holds the apron round each footprint (every tier but the 360), and the shader
    lays tarmac, kerb, footpath and grass from it, without the random cobble and worn patches. And the stone base round
    the older buildings leaves the shop faces out: it ran across their doors (the user: "doorways on buildings that have
    a texture running through them")."""
    sh = open(os.path.join(ROOT, "src", "base", "shaders.h")).read(); sc = open(os.path.join(ROOT, "src", "game", "scene.h")).read(); w = open(os.path.join(ROOT, "src", "engine", "world.h")).read()
    check("uniform float uGroundOn;" in sh and "texture(uAO, (vP.xz + 768.0)/1536.0).b" in sh and "vec3 lawn" in sh, "the ground shader lays the town from the apron map")
    check("cmask" not in sh and "fbm(vP.xz*0.23 + 7.0)" not in sh, "no random cobbles or worn patches in the streets")
    check("t[k * 4 + 2] = apr[k];" in sc and "if (aoGen != want && !g_noGL)" in sc, "the apron map is made on every tier")
    check("stoneBase * 0.8f, bo.shopFaces)" in w, "the base course leaves the shop faces out")


@test
def shops_in_every_district():
    """3.8.1 (the user: shops in every district). The art deco towers (Midnight Mile) open their shops as the plain blocks
    do (windowedBox), and the docks' warehouses and the desert's pueblos open their street face onto shops with a plain
    wall round them (shopBox, shopFront with its wall's material), on level ground or a gentle slope."""
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read()
    check("auto shopBox = [&]" in w and "shopFront(bo, a, b, V3(x, 0, z), 0, du, vs, ref, y0, b1, gy, wc, deep, sr, wm, b1)" in w, "the styled buildings open shops")
    d = sim("--track", 3, "--state", 3, seconds=0.1)
    check(d["shopRooms"] >= 150, "Midnight Mile's art deco towers have shops", d["shopRooms"])
    e = sim("--trackfile", os.path.join(ROOT, "tracks", "dust-bowl.fcft"), "--state", 3, seconds=0.1)
    check(e["shopRooms"] >= 15, "the desert's pueblos have shops", e["shopRooms"])


@test
def town_windows_have_modelled_sills_heads_and_frames():
    """3.8.0 (the user: proper buildings). On a PC, every window the shader paints on a town block's wall above the shop
    row gets a real sill, a head and the sides of its frame, standing off the wall on the same 3.4 m by 3.3 m grid, so
    they line up with the glass. A mesh of their own in 96 m squares, only the near ones drawn; in the track cache."""
    w = open(os.path.join(ROOT, "src", "engine", "world.h")).read(); tc = open(os.path.join(ROOT, "src", "engine", "trackcache.h")).read()
    check("void facadeFace(" in w and "facadeFace(bo.fac" in w, "the façade is built on each windowed face")
    check("&w.facade" in tc and "a.vec(w.facCells)" in tc, "and kept in the track cache")
    d = sim("--track", 4, "--state", 3, seconds=0.1)
    tris, cells, drawn = d["facade"]
    check(tris > 100000 and cells > 10, "Harbour Deep's town has its façades, in squares", (tris, cells))



@test
def render_town_windows_drawn_near_you():
    """3.8.0 the façades' squares near the camera are drawn, not the whole town's."""
    _shot("facade_near", "--track", 4, "--state", 3, "--noeyes"); d = _shot.last[1]
    check(0 < d["facade"][2] < d["facade"][0], "only the squares near you are drawn", d["facade"])


@test
def the_wardens_feet_are_solid():
    # a Warden standing on the road at Hilltop's sample 400; we drive at its left foot at 30 m/s
    hit = sim("--track", 0, "--state", 3, "--mode", 1, "--nobotguns", "--mechat", -163, -174.2, 0.609, "--pos", -200.7, -219.8, 0.609, "--speed", 30, seconds=2.5)
    miss = sim("--track", 0, "--state", 3, "--mode", 1, "--nobotguns", "--nomech", "--pos", -200.7, -219.8, 0.609, "--speed", 30, seconds=2.5)
    check(hit["vf"] < 5 and miss["vf"] > 20, "a foot stops a car dead, the way a wall does (no Warden: it drives on)", (hit["vf"], miss["vf"]))


@test
def showdown_bots_always_make_it_back_into_the_ring():
    # the ring never closes faster than you can run (it used to slam in once two were left), and a bot never wanders
    # somewhere it can't climb back out of: on every track, with the ring off the road and on it, nobody burns
    for track in range(NTRACKS):
        for site in (None, 0.1, 0.55):
            a = ["--track", track, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--sdplace", 7] + (["--sdsite", site] if site is not None else [])
            d = sim(*a, seconds=200)
            check(d["ringDeaths"] == 0 and d["shdResult"] == 1, "track %d, ring %s: no bot burns, and it reaches its results" % (track, "off the road" if site is None else "at %.2f" % site), (d["ringDeaths"], d["fighters"]))


@test
def showdown_bots_drive_the_shortest_way_into_the_ring():
    # every track, the ring off the road and on it near and far: the five find their own way in (round water, down the
    # alleys) long before the drive times out, and the Wardens' clock keeps going while they do
    for track in range(NTRACKS):
        for site in (None, 0.1, 0.55):
            a = ["--track", track, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--sdplace", 7] + (["--sdsite", site] if site is not None else [])
            d = sim(*a, seconds=88)
            check(d["driveLate"] == 0 and 0 < d["driveTook"] < 85, "track %d, ring %s: all five drove into the ring" % (track, "off the road" if site is None else "at %.2f" % site), (d["driveTook"], d["driveLate"]))
            if site == 0.55:   # 2.7.2: half a lap away, they take the road (it is quicker) and leave it only for short cuts
                check(d["driveRoadT"] > 2 * d["driveOffT"], "track %d: a far ring is reached mostly by road" % track, (d["driveRoadT"], d["driveOffT"]))
    a = sim("--track", 3, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--sdplace", 7, seconds=4)
    b = sim("--track", 3, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--sdplace", 7, seconds=8)
    check(b["mechT"] - a["mechT"] > 3.5, "the Wardens and UFOs keep moving through the showdown", (a["mechT"], b["mechT"]))


@test
def the_throttle_is_a_pedal():
    """2.7.1: an analog trigger held part way holds a lower speed; all the way is full speed, as before."""
    full = sim("--track", 1, "--state", 3, "--hold", "W", seconds=14)
    half = sim("--track", 1, "--state", 3, "--hold", "W", "--pedal", 0.5, seconds=14)
    check(half["maxSpeed"] < full["maxSpeed"] * 0.8 and half["maxSpeed"] > full["maxSpeed"] * 0.4, "half a pull: a good deal slower, still moving well", (half["maxSpeed"], full["maxSpeed"]))


@test
def strafing_is_a_pure_sidestep_when_something_else_looks():
    """2.8: with the mouse (or a pad's right stick) to look, sideways only sidesteps and he faces where you look, so
    you can circle someone. With keys alone the view still swings round as you sidestep, as before."""
    keys = sim("--track", 0, "--state", 3, "--onfoot", "--hold", "D", seconds=3)   # (3.6.10.64 at 3 s: by 6 s it had swung right round, back to where it began)
    look = sim("--track", 0, "--state", 3, "--onfoot", "--hold", "D", "--mouselook", seconds=6)
    still = sim("--track", 0, "--state", 3, "--onfoot", "--mouselook", seconds=6)
    swing = abs(math.remainder(keys["footYaw"] - still["footYaw"], 2 * math.pi))
    check(keys["strafeOnly"] == 0 and swing > 0.5, "keys alone: the view swings round", (keys["footYaw"], still["footYaw"]))
    check(look["strafeOnly"] == 1 and abs(look["footYaw"] - still["footYaw"]) < 0.01, "mouse look: the view holds while he sidesteps", (look["footYaw"], still["footYaw"]))
    check(abs(look["meYaw"] - look["footYaw"]) < 0.15, "and he faces where you look", (look["meYaw"], look["footYaw"]))


@test
def computer_drivers_steer_and_overtake():
    """2.9.1: the 2.8 drivers, with three things added: across the road they steer (the nose points the way the car is
    going, and the sideways speed builds and eases off), they go round a slower car on one side and stay on it, and
    with no room they sit behind it instead of driving into it."""
    passes = 0
    for track in range(NTRACKS):
        d = sim("--track", track, "--state", 3, "--auto", "--nobotguns", seconds=70)
        check(d["aiDead"] <= d["aiDmgWrecks"] <= 1 and d["aiHeadErr"] < 0.012, "track %d: all ten racing, noses pointing the way they move" % track, (d["aiDead"], d["aiHeadErr"]))
        passes += d["aiPasses"]
    check(passes > 40, "they overtake", passes)


@test
def touch_on_foot_crosshair_and_weapon_menu():
    """2.9.1 Android on foot: a finger on the open right of the screen is the crosshair and the trigger; the GUN button
    shows the gun in hand, and a tap opens a menu of the guns you have; DUCK is called CROUCH."""
    no = sim("--touch", "--state", 3, "--mode", 1, "--track", 0, "--tap", "0.2:OUT", seconds=3)
    yes = sim("--touch", "--state", 3, "--mode", 1, "--track", 0, "--tap", "0.2:OUT", "--touchaim", "900,300", seconds=3)
    check(no["footShots"] == 0 and yes["footShots"] > 0, "a finger held on the screen fires", (no["footShots"], yes["footShots"]))
    check(abs(yes["meYaw"] - no["meYaw"]) > 0.2, "and he turns to where it is", (no["meYaw"], yes["meYaw"]))
    m = sim("--touch", "--state", 3, "--mode", 1, "--track", 0, "--keys", 5, "--tap", "0.2:OUT", "--tap", "0.8:GUN", seconds=1.2)
    b = m["touchBtns"].split(",")
    check("SHOTGUN" in b and "RIFLE" in b and "FIRE" not in b, "a tap on GUN opens the weapon menu (and only that)", m["touchBtns"])
    p = sim("--touch", "--state", 3, "--mode", 1, "--track", 0, "--keys", 5, "--tap", "0.2:OUT", "--tap", "0.8:GUN", "--tap", "1.2:SHOTGUN", seconds=2)
    check(p["gun"] == 4 and "CROUCH" in p["touchBtns"] and "SHOTGUN" not in p["touchBtns"].split(","), "picking one takes it up and closes the menu", (p["gun"], p["touchBtns"]))


@test
def the_racers_cars_take_damage_and_get_knocked_off():
    """2.9.2: the computer drivers' cars wear down as yours does (knocks, bursts beside them, crashes), show their health
    over the car, and are wrecked at none, back on the road whole after the usual wait. A hurt car is no slower. A hard
    side knock puts one off the road for a few seconds; a nudge does not."""
    bump = ("--seed", 5, "--track", 0, "--state", 3, "--nobotguns", "--pos", -501.1, -182.8, 2.698, "--speed", 25)
    d = sim(*bump, seconds=2)
    check(d["aiDmgTaken"] > 5 and d["aiMinHp"] < 100, "a rear-end hurts the car in front too", (d["aiDmgTaken"], d["aiMinHp"]))
    off = sum(sim("--track", 3, "--state", 3, "--auto", "--nobotguns", "--knock", "%d,12" % k, seconds=14)["aiOffT"] > 1 for k in range(9))
    nudge = sum(sim("--track", 3, "--state", 3, "--auto", "--nobotguns", "--knock", "%d,3" % k, seconds=14)["aiOffT"] for k in range(4))
    check(off >= 3 and nudge == 0, "a hard side knock puts them off the road (from the outside of the road); a nudge never", (off, nudge))
    for seed in (1, 2, 3):   # (2.9.4: three races, not one: the cars do knock each other about, and 2.9.3's one race happened to be clean)
        calm = sim("--seed", seed, "--track", 1, "--state", 3, "--auto", "--nobotguns", seconds=150)
        check(calm["aiOffT"] < 25 and calm["aiDmgWrecks"] == 0 and calm["wrecks"] == 0, "a race without guns: off the road only briefly after a hard knock, nobody wrecked", (seed, calm["aiOffT"], calm["aiDmgWrecks"], calm["wrecks"]))
    m = sim("--track", 1, "--state", 3, "--mode", 4, "--auto", seconds=20)
    check(m["aiDmgTaken"] == 0, "not in MANIC", m["aiDmgTaken"])


@test
def the_campaign_takes_fog_city_back():
    """3.6.10.40 (campaign.h): ENTER on the title opens the district map. Six districts, each three events opened in
    turn (5.0: three races, on the road, the gravel and the rally courses), then the
    finale on the Space Ring once all six are taken. The results, or quitting from the pause menu, go back to the map;
    its last row is FREE PLAY, the old menus."""
    d = sim("--state", 0, "--press", "0.5:RETURN", seconds=1.5)
    check(d["state"] == 12 and d["campOn"] == 1 and d["campAt"][0] == 0, "ENTER on the title: the map, at the first district", (d["state"], d["campAt"]))
    check(all(t >= 0 for t in d["campTracks"][:6]), "every district's track is there (the bundled ones from the game itself, with no tracks folder)", d["campTracks"])
    d = sim("--state", 12, "--press", "0.5:RIGHT", "--press", "0.7:RIGHT", seconds=1)
    check(d["campAt"][0] == 0, "the others locked: the map stays on the first", d["campAt"])
    d = sim("--state", 12, "--press", "0.5:UP", "--press", "0.8:RETURN", seconds=1.2)
    check(d["state"] == 1 and d["campOn"] == 0, "its last row, FREE PLAY: the car screen, as before", (d["state"], d["campOn"]))
    d = sim("--camp", 0, 1, seconds=1)
    check(d["state"] != 3 and d["campAt"][2] == -1, "an event not yet open doesn't start", (d["state"], d["campAt"]))
    d = sim("--campdone", "1", "--camp", 0, 1, seconds=2)
    check(d["state"] == 3 and d["explore"] == 0 and d["courses"][1] == 1, "5.0 the second: a race on the gravel course", (d["state"], d["courses"]))
    d = sim("--campdone", "3", "--camp", 0, 2, seconds=2)
    check(d["state"] == 3 and d["courses"][1] == 2, "the third: the rally circuit", (d["state"], d["courses"]))
    d = sim("--seed", 1, "--ai", 0, "--campdone", "7", "--camp", 1, 0, "--auto", "--noraceguns", seconds=260)   # (5.1.7 races have rockets again: this is about the campaign marking it done, not surviving them)
    check(d["state"] == 5 and 1 <= d["finalPlace"] <= 3 and d["campDone"][1] == 1 and d["campEvents"] == 1, "a race in the top three: done", (d["finalPlace"], d["campDone"]))
    d = sim("--seed", 1, "--ai", 0, "--botpace", 1.25, "--camp", 0, 0, "--auto", seconds=260)   # (5.5.0 the first district is a little slower now: faster bots, for a low finish)
    check(d["state"] == 5 and d["finalPlace"] > 3 and d["campDone"][0] == 0, "lower down: not done, try again", (d["finalPlace"], d["campDone"]))
    d = sim("--seed", 1, "--ai", 0, "--botpace", 0.5, "--campdone", "3", "--camp", 0, 2, "--auto", "--press", "299:RETURN", seconds=300)
    check(d["campDone"][0] == 7 and d["state"] == 12, "the rally won: the district taken, the map again", (d["campDone"], d["state"]))
    d = sim("--campdone", "7,7,7,7,7,7,0", "--state", 12, seconds=1)
    check(d["campAt"][0] == 6, "all six taken: the finale open, and picked", d["campAt"])
    d = sim("--campdone", "7,7,7,7,7,7,0", "--camp", 6, 0, seconds=3)
    check(d["state"] == 3 and d["campAt"][2] == 6 and d["space"] == 1, "the finale: a race on the Space Ring", (d["state"], d["campAt"], d.get("space")))
    d = sim("--campdone", "7,7,7,7,7,3,0", "--camp", 6, 0, seconds=2)
    check(d["state"] != 3, "(not before)", d["state"])


@test
def every_island_has_three_courses():
    """5.0 (world.h crs, genCourses, setCourse): each land track has its road and two more loops on the same island, gravel
    (kind 1) then a rally circuit (kind 2) with jump ramps on it. --course N races it: the loop is that course's, the
    race is run and finished on it. Roaming, the main road. The water track has only its own."""
    for t in (0, 1, 2, 3, 4):
        d = sim("--nosave", "--track", t, "--state", 3, "--mode", 1, seconds=0.2); c = d["courses"]
        check(c[0] == 3 and c[1] == 0 and c[2] == 1 and c[4] == 2 and c[3] >= 700 and c[5] >= 700, "track %d: the road, gravel and a rally circuit; roaming on the road" % t, c)
    main = sim("--nosave", "--track", 0, "--state", 3, "--mode", 1, seconds=0.2)["courses"]
    d = sim("--nosave", "--track", 0, "--state", 3, "--mode", 0, "--course", 2, "--auto", "--laps", 1, seconds=200); c = d["courses"]
    check(c[1] == 2 and d["state"] == 5 and d["finalPlace"] >= 1, "the rally circuit raced to the finish", (c, d["state"], d["finalPlace"]))
    check(c[5] != main[5] or c[3] != main[3], "its samples are the loop while it is raced", (c, main))
    d = sim("--nosave", "--track", 0, "--state", 3, "--mode", 0, "--course", 1, "--auto", "--laps", 1, seconds=200)
    check(d["courses"][1] == 1 and d["state"] == 5, "the gravel course raced to the finish", (d["courses"], d["state"]))
    w = dump(0); check(len(w["crs"]) == 2 and w["crs"][0][0] == 1 and w["crs"][1][0] == 2, "the dump has both", [c[0] for c in w["crs"]])


@test
def races_have_no_guns():
    """5.0 (combat.h raceGuns): a race has no rocket crates, no shields, and nobody fires; free roam keeps its crates;
    --raceguns is the old combat race (the tests of the rockets and shields use it)."""
    d = sim("--nosave", "--noraceguns", "--track", 0, "--state", 3, "--mode", 0, "--auto", seconds=60)
    check(d["crateCount"] == 0 and d["ammo"] == 0 and d["rocketsFired"] == 0, "a race: no crates, no rockets", (d["crateCount"], d["ammo"], d["rocketsFired"]))
    d = sim("--nosave", "--noraceguns", "--track", 0, "--state", 3, "--mode", 1, seconds=1)
    check(d["crateCount"] > 0, "free roam: its crates", d["crateCount"])
    d = sim("--nosave", "--raceguns", "--track", 0, "--state", 3, "--mode", 0, seconds=1)
    check(d["crateCount"] > 0, "--raceguns: crates on the track", d["crateCount"])


@test
def the_gauntlet_lays_four_guns_and_two_medkits():
    """5.8.4 (the user: "need 2 more guns and some health in the gauntlet"): each duel lays four guns, no two of a kind,
    each with its rounds, and two medkits; a bot that is hurt and armed goes for a medkit it can walk to."""
    d = sim("--br", "--brtrack", 0, "--gauntlet", 2, "--gauntletmap", 0, "--seed", 5, seconds=4)
    check(d["gauntlet"][6] >= 0 and d["gauntletLaid"] == [4, 2, 4], "four guns of four kinds and two medkits at the start of the duel", d["gauntletLaid"])
    src = open(os.path.join(ROOT, "src", "game", "gauntlet.h")).read()
    check("d.kind != D_MED" in src and "f.hp < 50" in src, "a hurt bot looks for a medkit")


@test
def the_gauntlet_maps_have_textures_of_their_own_and_a_builder():
    """5.8.5 (the user: "Can you create some textures for the bsps"; "Can i have an offline builder so that i can
    texturize built bsps"): src/engine/q2tex.h draws a material for every texture Grind and amap3 name, each tiling
    seamlessly; fcf_texturize lists a map's textures, renames them to our materials and exports them as .tga."""
    import struct, tempfile
    r = subprocess.run(["make", "-s", "fcf_texturize"], cwd=ROOT, capture_output=True, text=True)
    check(r.returncode == 0, "the builder builds", r.stderr[-400:])
    tool = os.path.join(ROOT, "fcf_texturize")
    for m in ("grind.bsp", "amap3.bsp"):
        out = subprocess.run([tool, os.path.join(ROOT, "gauntlet", m), "--list"], capture_output=True, text=True).stdout
        rows = [l for l in out.splitlines()[1:] if l.strip()]
        check(rows and not any("stand-in" in l for l in rows), m + ": every texture drawn as ours", [l for l in rows if "stand-in" in l])
    with tempfile.TemporaryDirectory() as td:
        src = os.path.join(ROOT, "gauntlet", "amap3.bsp"); dst = os.path.join(td, "a.bsp")
        out = subprocess.run([tool, src, "--set", "mapgen/wood*=mine08", "--set", "e1u1/ceil1_4=grate", "-o", dst, "--export", td], capture_output=True, text=True).stdout
        a, b = open(src, "rb").read(), open(dst, "rb").read()
        off, ln = struct.unpack_from("<ii", b, 8 + 5 * 8)
        names = {b[off + i * 76 + 40: off + i * 76 + 72].split(b"\0")[0].decode() for i in range(ln // 76)}
        check(len(a) == len(b) and "fcf/mine08" in names and "fcf/grate" in names and not any(n.startswith("mapgen/wood") for n in names), "renamed in place, nothing else touched", sorted(names))
        check(sum(x != y for x, y in zip(a, b)) < 32 * (ln // 76), "only the names change")
        tgas = [os.path.join(dp, f) for dp, _, fs in os.walk(os.path.join(td, "textures")) for f in fs if f.endswith(".tga")]
        check(len(tgas) >= 8, "the textures exported as .tga", len(tgas))
        worst = 0
        for t in tgas:   # seamless: the wrap from the last column to the first no rougher than the steps within it
            px = open(t, "rb").read()[18:]; W = 128
            col = lambda x: [sum(px[(y * W + x) * 4: (y * W + x) * 4 + 3]) for y in range(W)]
            row = lambda y: [sum(px[(y * W + x) * 4: (y * W + x) * 4 + 3]) for x in range(W)]
            step = lambda p, q: sum(abs(i - j) for i, j in zip(p, q)) / W
            inner = (step(col(63), col(64)) + step(row(63), row(64)) + 1) / 2
            worst = max(worst, step(col(127), col(0)) / inner, step(row(127), row(0)) / inner)
        check(worst < 4, "every texture tiles without a seam", round(worst, 2))
    src = open(os.path.join(ROOT, "src", "engine", "q2level.h")).read()
    check('q2tex::make(t.name, dst, TW, ww)' in src, "the game draws them")


@test
def render_the_map_painter_paints_what_is_clicked():
    """5.8.6 (the user, of fcf_texturize: "thats not really how i want to work"; then: point and click on the map, on
    Debian): fcf_texpaint opens a built map in 3D. A click takes a whole wall, a swatch goes on it, a right-click paints,
    undo and redo go back and forth; saving writes map_tex.bsp with only the texture names and the faces' choice of
    them changed, and never the map that was opened."""
    import struct, tempfile, shutil
    r = subprocess.run(["make", "-s", "fcf_texpaint"], cwd=ROOT, capture_output=True, text=True)
    check(r.returncode == 0, "the painter builds", r.stderr[-400:])
    tool = os.path.join(ROOT, "fcf_texpaint")
    with tempfile.TemporaryDirectory() as td:
        a = os.path.join(td, "m.bsp"); shutil.copy(os.path.join(ROOT, "gauntlet", "amap3.bsp"), a); was = open(a, "rb").read()
        go = lambda f, steps: [l for l in subprocess.run([tool, f, "--size", "1280", "720", "--do", steps], capture_output=True, text=True, timeout=240).stdout.splitlines() if l.startswith("faces")]
        o = go(a, "click 550 330;info;over fcf/mine13;info;sw fcf/brick;info;at 550 330;info;rclick 800 300;key Escape;press 5;at 800 300;info;press 6;at 800 300;info;press 4;info")
        check(len(o) == 7 and "selected 9 " in o[0] and "dirty 0" in o[1] and "dirty 1" in o[2], "a click takes the whole wall; looking at a swatch changes nothing; clicking it does", o)
        check("hover fcf/brick" in o[3] and "hover mapgen/wood08" in o[4] and "hover fcf/brick" in o[5] and "dirty 0" in o[6], "painted, undone, redone, saved", o)
        b = open(os.path.join(td, "m_tex.bsp"), "rb").read(); lump = lambda d, i: d[struct.unpack_from("<i", d, 8 + i * 8)[0]:][:struct.unpack_from("<i", d, 12 + i * 8)[0]]
        check(open(a, "rb").read() == was and [i for i in range(19) if lump(was, i) != lump(b, i)] == [5, 6], "the original untouched; only texture names and faces differ")
        fa, fb = lump(was, 6), lump(b, 6); ta, tb = lump(was, 5), lump(b, 5)
        diff = [i for i in range(len(fa) // 20) if fa[i * 20: i * 20 + 20] != fb[i * 20: i * 20 + 20]]
        ti = lambda f, i: struct.unpack_from("<h", f, i * 20 + 10)[0]
        check(len(diff) >= 9 and all(tb[ti(fb, i) * 76: ti(fb, i) * 76 + 32] == ta[ti(fa, i) * 76: ti(fa, i) * 76 + 32] and tb[ti(fb, i) * 76 + 40:].startswith(b"fcf/brick\0") for i in diff), "each painted face keeps its mapping (so its baked light) and has the new name", len(diff))
        o = go(os.path.join(td, "m_tex.bsp"), "at 800 300;info;click 550 330;sw fcf/window1;press 3;info;press 12;info")
        check("hover fcf/brick" in o[0] and "modal 1" in o[1] and "modal 0" in o[2] and "open 1" in o[2], "opens again as painted; asks before leaving unsaved changes", o)


@test
def render_the_map_painter_curves_corners_and_lines_textures_up():
    """5.8.7 (the user: "could fcf_texpaint also round brushes as well, like corners in rooms"; "the textures need to aligh
    properly from one surface to the next"; "I want editorial control over this as well"): corners, inside and outside,
    rounded one at a time and shaped, or all at once; textures carried on over the edges; the edits kept beside the map as
    edits; the light where it was, and the faces the game reads whole."""
    import struct, tempfile, shutil
    r = subprocess.run(["make", "-s", "fcf_texpaint"], cwd=ROOT, capture_output=True, text=True); check(r.returncode == 0, "the painter builds", r.stderr[-400:])
    tool = os.path.join(ROOT, "fcf_texpaint")
    with tempfile.TemporaryDirectory() as td:
        a = os.path.join(td, "m.bsp"); shutil.copy(os.path.join(ROOT, "gauntlet", "amap3.bsp"), a); was = open(a, "rb").read()
        go = lambda f, steps: [l for l in subprocess.run([tool, f, "--size", "1280", "720", "--do", steps], capture_output=True, text=True, timeout=240).stdout.splitlines() if l.startswith("faces")]
        n = lambda l, k: int(l.split(" " + k + " ")[1].split()[0])
        at = "cam 988.6 1536.6 181 -2.2 -0.05;press 15;"   # an outside corner of the main room
        o = go(a, at + "click 464 330;info;press 18 0 4;info;press 18 1 1;info;press 18 3 0;info;key ctrl+z;info")
        check(n(o[0], "rounds") == 1 and n(o[0], "selected") >= 8 and n(o[2], "selected") == n(o[0], "selected") + 1 and n(o[3], "rounds") == 0 and n(o[4], "rounds") == 1, "a corner rounded, sized, smoothed, squared and undone", o)
        o = go(a, "press 19 all;info;press 15;press 17 1;info;press 4;info"); check(n(o[0], "undo") == 1 and n(o[1], "rounds") > 80 and "dirty 0" in o[2], "the whole map lined up and rounded, and saved", o)
        dst = os.path.join(td, "m_tex.bsp"); b = open(dst, "rb").read(); L = lambda d, i: d[struct.unpack_from("<i", d, 8 + i * 8)[0]:][:struct.unpack_from("<i", d, 12 + i * 8)[0]]
        F, E, SE, Vx, T, P, Lt, Mo = L(b, 6), L(b, 11), L(b, 12), L(b, 2), L(b, 5), L(b, 1), L(b, 7), L(b, 13); bad = lit = 0; nf = len(F) // 20
        for i in range(nf):
            pn, side, fe, ne, ti = struct.unpack_from("<HHiHH", F, i * 20); lofs = struct.unpack_from("<i", F, i * 20 + 16)[0]
            if ne < 3: continue
            pts = []
            for k in range(ne):
                e = struct.unpack_from("<i", SE, (fe + k) * 4)[0]; v = struct.unpack_from("<HH", E, abs(e) * 4)[1 if e < 0 else 0]; pts.append(struct.unpack_from("<3f", Vx, v * 12))
            pl = struct.unpack_from("<4f", P, pn * 20); bad += any(abs(sum(x * y for x, y in zip(q, pl)) - pl[3]) > 0.2 for q in pts)
            tv = struct.unpack_from("<8fi", T, ti * 76)
            if lofs >= 0 and not tv[8] & 12:
                lit += 1; ex = []
                for k in (0, 4):
                    s2 = [q[0] * tv[k] + q[1] * tv[k + 1] + q[2] * tv[k + 2] + tv[k + 3] for q in pts]; ex.append(-(-max(s2) // 16) - min(s2) // 16 + 1)
                bad += lofs + ex[0] * ex[1] * 3 > len(Lt)
        mods = [struct.unpack_from("<ii", Mo, k * 48 + 40) for k in range(len(Mo) // 48)]
        check(bad == 0 and lit > 3000 and mods[0][1] > 3500 and sum(m[1] for m in mods) == nf and all(x[0] + x[1] == y[0] for x, y in zip(mods, mods[1:])), "every face flat on its plane, lit from inside the light, and each model's faces its own", (bad, lit, nf, mods[:3]))
        check(open(a, "rb").read() == was, "the original untouched")
        o = go(dst, "info;press 5;info"); check(n(o[0], "rounds") > 80 and "dirty 0" in o[0] and n(o[1], "rounds") == 0, "opened again: the edits are edits still, and undo is the plain map", o)


@test
def the_gauntlet_map_is_yours_to_set():
    """5.8.7 (the user: "i want to set the gauntlet map"): a row on the battle royale's menu, random or one of the maps."""
    menu = lambda *k: sim("--state", 0, *_presses("RIGHT", "RETURN", "DOWN", "DOWN", "DOWN", "DOWN", *k), seconds=3)["gauntletMap"]
    check(menu()[0] == "RANDOM" and menu("RIGHT")[:2] == ["GRIND", 0] and menu("RIGHT", "RIGHT")[:2] == ["AMAP3", 1] and menu("RIGHT", "LEFT")[0] == "RANDOM", "random, then each map, and back", (menu(), menu("RIGHT"), menu("RIGHT", "RIGHT")))
    d = sim("--state", 0, *_presses("RIGHT", "RETURN", "DOWN", "DOWN", "DOWN", "DOWN", "RIGHT", "RIGHT", "UP", "UP", "UP", "UP", "RETURN"), seconds=6)
    check(d["gauntletMap"][0] == "AMAP3" and d["gauntletMap"][2] == 1, "the match is on the map set", d["gauntletMap"])


@test
def the_gauntlet_menu_lists_every_map():
    """6.0 (the user: "there are embedded gauntlets and loose gauntlets. i need the menu to list all"): the built-in maps, then
    every loose one: from the gauntlet folder where the game is run, the one beside your tracks, and duel maps beside the
    game. A loose map with a built-in one's name is its own entry (the row used to stick there)."""
    run = tempfile.mkdtemp(); home = tempfile.mkdtemp(); g = os.path.join(run, "gauntlet"); h = os.path.join(home, ".fogcityfury", "gauntlet"); os.makedirs(g); os.makedirs(h)
    a = open(os.path.join(ROOT, "gauntlet", "amap3.bsp"), "rb").read(); w = lambda d, n, x: open(os.path.join(d, n), "wb").write(x)
    w(g, "zeta.bsp", a + b"1"); w(g, "amap3.bsp", a + b"2"); w(g, "copy.bsp", a); w(h, "beta.bsp", a + b"3"); w(h, "ZETA.BSP", a + b"4"); w(run, "loose.bsp", a + b"5"); w(run, "level.bsp", b"no starts")
    def menu(*k):
        p = subprocess.run([BIN, "--sim", "--nosave", "--seconds", "4", "--state", "0"] + _presses("RIGHT", "RETURN", "DOWN", "DOWN", "DOWN", "DOWN", *k), capture_output=True, text=True, cwd=run, env=dict(os.environ, HOME=home))
        return json.loads(p.stdout.strip().splitlines()[-1])["gauntletMap"][0]
    want = ["RANDOM", "GRIND", "AMAP3 (BUILT IN)", "SPIRIT2DM1", "AMAP3 (YOURS)", "BETA", "LOOSE", "ZETA", "RANDOM"]
    got = [menu(*(["RIGHT"] * n)) for n in range(9)]; check(got == want, "left and right go through them all, and round", got)
    got = [menu("RETURN", *(["DOWN"] * n), "RETURN") for n in range(9)]; check(got == want, "the list sets each one", got)
    check(menu("RIGHT", "RETURN", "DOWN", "ESCAPE") == "GRIND", "ESC leaves it as it was", menu("RIGHT", "RETURN", "DOWN", "ESCAPE"))


def _br(*args, seconds=60, env=None):
    p = subprocess.run([BIN, "--sim", "--nosave", "--seconds", str(seconds)] + [str(a) for a in args], capture_output=True, text=True, timeout=300, cwd=ROOT, env=dict(os.environ, **(env or {})))
    return json.loads(p.stdout.strip().splitlines()[-1])


@test
def the_on_foot_camera_stays_out_of_walls():
    """5.1.8 (the user: "camera going behind walls in gauntlet and main level"): a bot plays you round the island and
    round each Quake 2 map, the camera placed every frame (FCF_CAMTEST: in a sim too); never a frame with the eye behind
    something seen from your head (it was 373 of 10536 on the island, 52 of 7200 on the first gauntlet map)"""
    env = dict(os.environ, FCF_CAMTEST="1")
    def run(*a, seconds):
        p = subprocess.run([BIN, "--sim", "--nosave", "--seconds", str(seconds), "--br", "--brtrack", "0", "--footai"] + [str(x) for x in a], capture_output=True, text=True, timeout=300, cwd=ROOT, env=env)
        return json.loads(p.stdout.strip().splitlines()[-1])["camBlk"]
    c = run("--seed", 3, seconds=200)
    check(c[0] > 5000 and c[1] == 0, "the island: the camera never behind a wall", c)
    for m in range(4):
        c = run("--gauntlet", 1, "--gauntletmap", m, "--seed", 5, seconds=90)
        check(c[0] > 2000 and c[1] == 0, "gauntlet map %d: the camera never behind a wall" % m, c)


@test
def the_battle_royale_plays_out():
    """5.0 (br.h, from Pub Dick's BG): 25 in the plane (5.4.2: 51), everyone jumps, loot, the fog, and it ends with one standing.
    The shops hold rounds; bots take cars and drive them."""
    d = _br("--br", "--brtrack", 0, seconds=30)
    check(d["players"] == 51 and d["shopAmmo"] >= 1 and d["lootLaid"] > 50 and d["vehCars"] == 20, "51 places (5.4.2: 50 bots), loot laid, rounds in the shops, twenty cars about", (d["players"], d["shopAmmo"], d["lootLaid"]))
    d = _br("--br", "--brtrack", 0, seconds=505)   # (5.8.3 the rings a fifth longer: the seven minutes this was, a fifth more)
    check(d["jumped"] == 51 and d["alive"] <= 10, "everyone out of the plane; five in six down by eight and a half minutes (6.2 longer rounds; 5.4.2 the gauntlet queue capped at six bots; 5.8.3 the rings a fifth longer)", (d["jumped"], d["alive"]))
    check(d["botDrives"] >= 1, "bots took cars", d["botDrives"])
    check(d["botDriven"] > 100, "5.0.5 (the user: \"Bots just sit in cars and don't drive\"): and drove them, metres driven", d["botDriven"])


@test
def domination_is_two_sides_and_three_flags():
    """5.0 (br.h mode 1): two sides, three flags taken by standing at them, a point a second each, back on a canopy when
    downed; the first side to 300 (and ahead) wins."""
    d = _br("--dom", "--brtrack", 0, seconds=120)
    check(d["mode"] == 1 and d["domCaps"] >= 2 and sum(d["domScore"]) > 20, "flags taken and points scored", (d["domCaps"], d["domScore"]))
    d = _br("--dom", "--brtrack", 0, seconds=2400)
    check(d["domWinner"] in (0, 1) and max(d["domScore"]) >= 300 and d["domBacks"] >= 5, "a side wins at 300; the downed came back", (d["domWinner"], d["domScore"], d["domBacks"]))


@test
def the_gauntlet_gives_a_way_back():
    """5.0 (gauntlet.h): with a Quake 2 deathmatch map in gauntlet/ (none are in the repository: skipped without), the
    first downing is not the end: a 1v1 in the map, and the winner back over the island on a canopy."""
    gd = os.path.join(ROOT, "gauntlet")
    if not os.path.isdir(gd) or not [f for f in os.listdir(gd) if f.lower().endswith(".bsp")]: return "SKIP: no maps in gauntlet/"
    d = _br("--br", "--brtrack", 0, "--gauntlet", 2, seconds=3); g = d["gauntlet"]
    check(g[0] == 1 and g[2] == 1 and g[6] >= 0 and g[7] >= 0 and g[8] == 1, "you and a bot straight in: a duel, you in it", g)
    d = _br("--br", "--brtrack", 0, "--gauntlet", 2, seconds=150); g = d["gauntlet"]
    check(g[3] + g[4] >= 1, "the duel ends: one back in (or timed out); 5.0.2 the next two from the queue may be at it now", g)
    d = _br("--br", "--brtrack", 0, seconds=420); g = d["gauntlet"]
    check(g[2] >= 2 and g[3] >= 1, "in a match: duels fought, winners back in", g)


@test
def race_barriers_keep_the_track_the_track():
    """5.0.2 (the user: "there needs to be a barrier like this in the races so the track is the track", "widish from the
    track so that its not too confined"): on every course of an island, full throttle and a hard swerve either way, and
    the car is held about 12 m from the route (the fence a clean line 3.5 m past the kerb: "following the sausage curb
    ... 1.5m or 2 cars widths parallel to the edge"), never out across the fields. Free roam has none."""
    for c in (0, 1, 2):
        for k in ("LEFT", "RIGHT"):
            d = sim("--track", 0, "--state", 3, "--course", c, "--hold", "0.2:UP", "--hold", "9:" + k, seconds=19); b = d["barriers"]   # (boards, solid lengths, furthest from the route, where first past 23 m x, z, sample)
            check(b[0] > 250 and b[1] > 200, "course %d: a fence both sides" % c, b)
            check(b[2] < 17, "course %d, swerving %s: held by it" % (c, k.lower()), b)
    d = sim("--track", 0, "--state", 3, "--mode", 1, seconds=2); check(d["explore"] == 1 and d["barriers"][0] == 0, "free roam: no fences", (d["explore"], d["barriers"]))


@test
def the_gauntlet_is_a_queue():
    """5.0.2 (the user: "each player needs to queue in the gauntlet until they get a turn with their opponent. 2 finish,
    1 deploy, 1 dead. next 2 get a turn"): downed with a duel on, you queue; when it ends the next two go in. Nobody is
    turned away, and nobody is left standing under the island."""
    gd = os.path.join(ROOT, "gauntlet")
    if not os.path.isdir(gd) or not [f for f in os.listdir(gd) if f.lower().endswith(".bsp")]: return "SKIP: no maps in gauntlet/"
    d = _br("--br", "--brtrack", 0, seconds=420); g, q = d["gauntlet"], d["gauntletQ"]   # (queue now, its longest, duels from it)
    check(q[1] >= 3, "more than one waiting at once: a queue", q)
    check(q[2] >= 4 and g[2] == q[2] and g[3] >= 4, "duel after duel from the queue, a winner back in from each", (g, q))
    check(g[9] == 0, "nobody stuck under the island", g)


@test
def bots_spread_out_and_arm_before_they_fight():
    """5.0.2 (the user: "they need to spread out over the map so they dont all kill each other by punching in the first
    30 seconds"): the bots land far apart, bare fists don't pick fights, and most are still standing a minute in."""
    d = _br("--br", "--brtrack", 1, seconds=60); sp = d["botSpread"]   # (mean metres to the nearest other's landing, downed by fists, downed early, steps fled)
    check(sp[0] > 38, "landed far apart", sp)   # (51 of them since 5.4.2, on the same ground: 40 to 73 m by the seed, 92 m with 25)
    check(sp[1] <= 2 and d["alive"] >= 45, "no punch-ups: almost everyone still in it after a minute", (sp, d["alive"]))
    check(d["armed"] >= 15, "and armed by then", d["armed"])


def _gauntlet_maps():
    """5.7.2 how many maps the gauntlet has: Grind built in, and the other maps in gauntlet/ (a copy of Grind there is the same map)."""
    gd = os.path.join(ROOT, "gauntlet"); built = [open(os.path.join(gd, m), "rb").read() for m in ("grind.bsp", "amap3.bsp", "spirit2dm1.bsp")]   # (5.8.4 amap3, 6.5 spirit2dm1 built in too)
    return 2 + len([f for f in os.listdir(gd) if f.lower().endswith(".bsp") and open(os.path.join(gd, f), "rb").read() not in built])


def _roam(track, *args, seconds=5, env=None):
    p = subprocess.run([BIN, "--sim", "--nosave", "--track", str(track), "--state", "3", "--mode", "1", "--press", "0.05:G", "--seconds", str(seconds)] + [str(a) for a in args], capture_output=True, text=True, timeout=300, cwd=ROOT, env=dict(os.environ, **(env or {})))
    return json.loads(p.stdout.strip().splitlines()[-1]), p.stderr


@test
def a_door_in_the_hillside_leads_into_a_bsp_and_out():
    """6.4 (the user: "a blending of both BSP and our world", "I thought the door opens into THE BSP", "Cant the bsp be aligned
    or drawn on a different orientation"): every bunker's door, on every island with a hill for one, walked into: you are in the
    level, 2 km down, turned to its walls; and from inside, out again on to the hillside, at the bunker's own angle."""
    # 6.6 (the user: "I don't see why we can't have 3 bsps in 2026?", "I think an elevator down to the bigger BSP makes more sense"): three
    # bunkers an island, each with a level of its own; amap3 through the door, the others by a lift
    for t in range(7):
        d, _ = _roam(t, seconds=1); check(d["deep"][0] == 3, "island %d has three bunkers" % t, d["deep"]); down = set()
        for i, w in enumerate(d["deepAt"]):
            sx, sz = math.sin(w[3]), math.cos(w[3]); r, _ = _roam(t, "--footat", w[0] + sx * 10, w[2] + sz * 10, w[3] + math.pi, "--hold", "1.5:W", seconds=9)
            check(r["deep"][1] == 3 and r["deep"][2] == 1 and r["deep"][3] == 1 and abs(r["mePos"][1] - r["deepAt"][i][5]) < 12, "island %d door %d: in" % (t, i), (r["deep"], r["mePos"], r["deepAt"][i])); down.add(round(r["mePos"][1] / 600)); check(r["lifts"][0] == 2, "two of the three by lift", r["lifts"])
            o, _ = _roam(t, "--hold", "1.3:W", seconds=9, env={"FCF_DEEPSEE": "-1", "FCF_DEEPWAY": str(i)})
            check(o["deep"][3] == 0 and math.hypot(o["mePos"][0] - w[0], o["mePos"][2] - w[2]) < 40, "island %d door %d: and out on the hill" % (t, i), (o["deep"], o["mePos"], w))
        check(len(down) == 3, "a level each", down)


@test
def nothing_on_the_island_reaches_you_in_the_base():
    """6.4.1 (the user: "There are invisible wardens that attack"): a mini Warden on the grass over the base had punched you 2 km
    below it (a punch looked at the map, not the height). Dead down there, you had come back in the middle of the island. And the
    base takes your own map: base/base.bsp, or one for an island; one with no wall for the door, the built-in one instead."""
    for t, st in ((0, 0), (5, 3), (5, 6)):
        r, _ = _roam(t, "--seed", st, seconds=300, env={"FCF_DEEPSEE": str(st)}); check(r["mePos"][1] < -1900 and r["meHp"] == 100, "five minutes in the base, unhurt", (t, r["mePos"], r["meHp"]))
    r, _ = _roam(0, seconds=10, env={"FCF_DEEPSEE": "4", "FCF_DEEPDIE": "1"}); b = r["deepAt"]
    check(r["meHp"] == 100 and r["mePos"][1] < -1900 and min(math.hypot(r["mePos"][0] - w[4], r["mePos"][2] - w[6]) for w in b) < 6, "dead there, back in the passage", (r["mePos"], b))
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "base")); shutil.copy(os.path.join(ROOT, "gauntlet", "grind.bsp"), os.path.join(d, "base", "base.bsp")); w = r["deepAt"][0]
        def go(): 
            p = subprocess.run([BIN, "--sim", "--nosave", "--track", "0", "--state", "3", "--mode", "1", "--press", "0.05:G", "--seconds", "9", "--footat", str(w[0] + math.sin(w[3]) * 10), str(w[2] + math.cos(w[3]) * 10), str(w[3] + math.pi), "--hold", "1.5:W"], capture_output=True, text=True, timeout=200, cwd=d)
            return json.loads(p.stdout.strip().splitlines()[-1]), p.stderr
        a, e = go(); check(a["deep"][3] == 1 and a["deepOwn"][0] == 1, "your own map under the hill", (a["deep"], a["deepOwn"], e[-300:]))
        open(os.path.join(d, "base", "hilltop.bsp"), "wb").write(b"IBSP" + bytes(400)); a, e = go(); check(a["deep"][3] == 1 and a["deepOwn"][0] == 0 and "built-in" in e, "one that cannot be read: the built-in one", (a["deep"], e[-300:]))


@test
def there_is_no_way_out_of_the_base_but_its_doors():
    """6.4.1 (the user: "You can jump to the window and then out of the map on top of the bsp rooms", "There is a pillar you can clip
    through"): a window's glass was no wall, and the climb went through walls in a Quake 2 level. You run and jump about the base any
    way at all, and are never in anything solid; rays from every room find a wall and a face wherever the map has one (all but the
    doorways cut in it); and put outside, you are back in the passage."""
    for s in (3, 4):
        r, e = _roam(0, "--hold", "1:Space", "--hold", "1:W", seconds=2000, env={"FCF_BSPROAM": str(s), "FCF_BSPTHRU": "1", "FCF_DEEPSEE": "1"}); check(r["deepRoam"][0] > 1500 and r["deepRoam"][1:] == [0, 0] and "BSPTHRU" not in e, "running about", (r["deepRoam"], e[-400:]))
    r, e = _roam(0, seconds=2, env={"FCF_BSPAUDIT": "1", "FCF_DEEPSEE": "1"}); m = re.search(r"rays (\d+) no wall (\d+) no face (\d+)", e); h = [l for l in e.splitlines() if l.startswith("HOLE") and " leaf 1:" in l]
    check(int(m.group(1)) > 3000 and int(m.group(3)) == 0 and len(h) < 15, "every wall there and drawn", (m.group(0), h[:5]))
    r, _ = _roam(0, seconds=5, env={"FCF_DEEPAT": "48.75 -2600 -31.25 0"}); check(r["deepRoam"][2] >= 1 and r["mePos"][1] > -2601 and r["mePos"][1] < -2590, "outside: brought back", (r["deepRoam"], r["mePos"]))


@test
def you_can_walk_through_every_door():
    """6.4 (the user: "The Doors open, but you can't walk in", "cant get into some elevators", on Lagoon): you, by the game's
    own walking, through every inner door both ways, every tower's front door and every shop's, and into every lift at its first
    floors. (What is left over: a cupboard's back wall, a counter close behind a door: the check is put down inside them.)"""
    _, e = _roam(5, "--hold", "1:W", seconds=2600, env={"FCF_WALKME": "1"}); n = [int(x) for x in re.search(r"WALKMEDONE (.*)", e).group(1).split()]
    check(n[0] > 1000 and n[1] <= 3 and n[2] > 250 and n[3] <= 1 and n[4] > 10 and n[5] == 0, "Lagoon: doors, fronts, shops", (n, e[-600:]))
    _, e = _roam(5, "--hold", "1:W", seconds=8000, env={"FCF_WALKLIFT": "1"}); n = [int(x) for x in re.search(r"WALKLIFTDONE (.*)", e).group(1).split()]
    check(n[0] > 900 and n[1] <= 2, "and its lifts", (n, e[-600:]))


@test
def gauntlet_bots_find_their_way_round_the_map():
    """5.0.1 (nav.h buildQ2): the gauntlet's map gets its own walking mesh from its own faces (beside the island's), the
    guns are laid only where they can be walked to, and the duel's bots take the way round its rooms and stairs: on
    every map, every bot step pathed, and the duels settled before sudden death more often than not."""
    n = _gauntlet_maps()
    for m in range(n):
        d = _br("--br", "--brtrack", 0, "--gauntletmap", m, seconds=240); g, nv = d["gauntlet"], d["gauntletNav"]   # (polys, pathed, straight, ms, unreachable spots, spots kept)
        check(nv[0] > 100 and nv[5] >= 2, "map %d: a mesh, and somewhere to lay the guns" % m, nv)
        check(nv[1] > 1000 and nv[2] <= nv[1] // 20, "map %d: the bots' steps found on the mesh" % m, nv)
        check(g[2] >= 2 and g[3] >= 1, "map %d: duels fought, winners back in" % m, g)



@test
def nobody_is_inside_the_gauntlets_lift():
    """6.9.2 (the user: "bots are clipping through teh gauntley elevator"): on every map, with the lift also called at odd
    times (FCF_LIFTBUSY), no body is ever inside its slab: bots ride it by its own outline (one is a triangle), wait at the
    foot of their way and not in its shaft, and coming down on somebody it goes back up."""
    for m in range(_gauntlet_maps()):
        d = _br("--br", "--brtrack", 0, "--gauntlet", 2, "--gauntletmap", m, seconds=200, env={"FCF_LIFTBUSY": "1"})
        n = d["liftIn"]; check(n[0] > 500, "map %d: bodies looked at" % m, n); check(n[1] <= 2, "map %d: none inside the lift" % m, n)


@test
def nobody_drops_through_the_gauntlets_lift():
    """6.9.3 (the user: "THE GAUNTLET ELEVATOR STILL DROPS BOTS THROUGH IT"): the dead did. The ragdolls' physics had a lift set in the
    ground where it stood when the ground was made; now lifts and doors are bodies of their own, carried along, wherever you
    are. FCF_LIFTKILL: whoever stands on a moving lift dies there; their body stays on it. The living, at 20 frames a second too."""
    if os.system("nm -C %s 2>/dev/null | grep -q JPH::" % BIN) != 0: return
    rode = 0
    for m in range(_gauntlet_maps()):
        d = _br("--br", "--brtrack", 0, "--gauntlet", 2, "--gauntletmap", m, "--seed", 2, seconds=160, env={"FCF_LIFTKILL": "1", "FCF_DEBRIS": "1"})["liftDrop"]
        check(d[0] == 0 and d[1] == 0, "map %d: none through it, alive or dead" % m, d); check(d[3] > 0, "map %d: some died on it" % m, d); rode += d[2]
        e = _br("--br", "--brtrack", 0, "--gauntlet", 2, "--gauntletmap", m, seconds=160, env={"FCF_HZ": "20", "FCF_LIFTBUSY": "1"})["liftDrop"]; check(e[0] == 0, "map %d: at 20 frames a second" % m, e)
    check(rode > 600, "their bodies rode it", rode)


@test
def the_gauntlets_lift_lifts_you():
    """6.9.4 (the user, on Grind: "the elevator stops working .goes up but doesnt lift you"). Two faults. Standing where it lands, it
    touched you and went back up for ever (6.9.2's doing): now you are slid out from under it and it lands beside you.
    And in a later match on another island its floor could be wiped, by numbers the bunkers had kept from the island before
    (complex.h `mine`). FCF_LIFTME: you on it, then under it, ride after ride, on every map."""
    for m in range(_gauntlet_maps()):
        r = _br("--br", "--brtrack", 0, "--gauntlet", 1, "--gauntletmap", m, seconds=100, env={"FCF_LIFTME": "1"})["liftMe"]
        check(r[0] >= 3 and r[1] >= r[0] - 1, "map %d: up with it on every ride" % m, r); check(r[2] > 5, "map %d: slid out from under it" % m, r)
    c = open(os.path.join(ROOT, "src", "game", "complex.h")).read(); u = c[c.index("static void setUp()"):]; check("mine.clear();" in u[:u.index("for (const auto& s : W.shafts)")], "a new island: the old one's numbers forgotten")


@test
def gauntlet_ladders_and_lifts_work():
    """5.0.5 (the user: "can we fix lifts and ladders in the q2 gauntlet"): the map's ladders (contents 0x20000000, a
    stack of rungs one ladder) are climbed, pushing into them, as Quake 2 has it; its lifts run in the gauntlet for
    whoever is in it; the walking mesh links each ladder's foot to its top and each lift's bottom to its top, and the
    duel's bots take them (on until they are off the other end, waiting beside a lift that is not down for them). Nobody
    falls out of the map for ever. On q2duel2 (map 1, sorted): one ladder, one lift."""
    m = 0   # (5.7.2 Grind, the user's map, once q2duel2.bsp: built in, map 0 for everyone)
    d = _br("--br", "--brtrack", 0, "--gauntletmap", m, seconds=240); g, nv, lv = d["gauntlet"], d["gauntletNav"], d["gauntletLevel"]
    check(lv[0] >= 1 and lv[1] == 1, "its ladder and its lift read", lv)
    check(lv[4] == 2, "a link up the ladder and one up the lift", lv)
    check(lv[5] > 2, "bots climbed the ladder", lv)
    check(lv[6] == 0, "nobody fell out of the map", lv)
    check(nv[2] <= nv[1] // 20 and g[2] >= 2, "bots still find their way, duels fought", (nv, g))



@test
def gauntlet_feet_stand_on_the_stairs_and_lifts():
    """5.1.9 (the user: "fix feet sinking through teh floor on gauntlet on stairs and lifts"): the drawn body's feet, each
    against the floor under its heel and its ball, every fighter in the Quake 2 level every frame (FCF_FEETTEST: no
    graphics needed). Without the plant about 1 frame in 60 had a foot 5 cm or more in a stair; with it, about 1 in 1000,
    never more than 0.3 m. And someone rode the lift, carried with it"""
    m = 0   # (5.7.2 Grind, the user's map, once q2duel2.bsp: built in, map 0 for everyone)
    p = subprocess.run([BIN, "--sim", "--nosave", "--seconds", "240", "--br", "--brtrack", "0", "--gauntletmap", str(m)], capture_output=True, text=True, timeout=500, cwd=ROOT, env=dict(os.environ, FCF_FEETTEST="1"))
    f = json.loads(p.stdout.strip().splitlines()[-1])["feet"]
    check(f[0] > 20000 and f[1] > f[0] // 250, "enough frames, and the unplanted feet do go into the stairs", f)
    check(f[2] <= f[0] // 500 and f[3] < 0.6, "planted: a foot in the floor rarely, never far", f)
    check(f[4] > 0, "someone rode the lift", f)
    # 5.1.10 (the user: "youve made the running weird"): 5.1.9 dropped the body to whichever foot was lowest against the
    # floor, and running one foot is always up, so it dropped every stride. On a flat road, running: no drops, no knees bent
    q = subprocess.run([BIN, "--sim", "--nosave", "--seconds", "5", "--track", "0", "--state", "3", "--press", "0.05:G", "--hold", "0.6:UP"], capture_output=True, text=True, timeout=120, cwd=ROOT, env=dict(os.environ, FCF_FEETTEST="1", FCF_FEETALL="1"))
    p = json.loads(q.stdout.strip().splitlines()[-1])["feetPlant"]
    check(p[0] > 150 and p[2] <= p[0] // 50 and p[1] <= p[0] // 10, "running on the flat: the body not dropped, the knees not bent for the floor", p)


@test
def quake2_stairs_are_steps_not_falls():
    """5.0.7 (the user: "When climbing the stairs, the footstep sound sounds like a machine gun"): a Quake 2 stair is
    0.5 m, past the old 0.35 m step down, so each one was a fall and a landing thud. Now down a flight on q2duel2 you stay
    on your feet: no landings, and footsteps at a walk's pace (never faster than one each 0.16 s)."""
    # (5.7.2 Grind, once q2duel2.bsp, is in the repository: gauntlet/grind.bsp)
    for z, yaw in ((15, 3.14), (9, 0)):   # down the flight, then up it
        d = sim("--track", 0, "--state", 3, "--press", "0.05:G", "--q2", "gauntlet", "--q2map", "grind", "--q2at", -17.5, z, yaw, "--hold", "0.5:UP", seconds=4)
        check(d["fLands"] == 0, "no landing thuds on the stairs", d["fLands"])
        check(4 <= sum(d["footSteps"]) <= 16, "footsteps at a walk", d["footSteps"])

@test
def battle_royale_bots_find_their_way_round_buildings():
    """5.0.5 (the user: "ai is getting stuck in buildings still. they need to be way smarter"): off the walking mesh a bot
    feels ahead and goes round what is in its way; running for the circle (or getting nowhere) it follows a field of the
    whole island in 2 m cells, built a slice a frame, that goes round buildings, rocks, walls and water; it leaves loot it
    cannot get nearer, and everything by it; and one caught fast in something is let out. Counted: bots on their way
    somewhere more than 6 m off that have not got 4 m in 8 s (it was 57 and 83 here before)."""
    for t, sd in ((0, 1), (4, 1)):
        d = _br("--br", "--brtrack", t, "--seed", sd, seconds=300); w = d["botWedged"]
        check(w[3] >= 2 and w[2] > 1000, "track %d: the field built and followed" % t, w[:6])
        check(w[0] <= 30, "track %d: bots stuck in one place 8 s" % t, w[:6])

@test
def the_title_offers_racing_or_battle_royale():
    """5.0: ENTER on the title is RACING (the campaign map); RIGHT then ENTER the battle royale's menu, ENTER again a match."""
    d = sim("--nosave", "--state", 0, "--press", "0.5:RETURN", seconds=1.2)
    check(d["state"] == 12, "ENTER: the campaign map", d["state"])
    d = sim("--nosave", "--state", 0, "--press", "0.3:RIGHT", "--press", "0.6:RETURN", "--press", "1.0:RETURN", seconds=2)
    check(d["state"] == 3 and d["onFoot"] == 1, "RIGHT, ENTER, ENTER: in a battle royale match", (d["state"], d["onFoot"]))


@test
def the_game_starts_and_ends():
    """5.0 (campaign.h): a start and a finish. The first ENTER on the title tells the story (three pages, ENTER on, ESC
    past), once: it is kept with the campaign. Winning the finale ends the game: the ending (FOG CITY IS FREE, what the
    city remembers of you, THE END), then the map again. With progress made, the map has a NEW GAME row (ENTER twice)
    that starts the story over and wipes the city's memory. Near misses and drifts feed the heat (city.h)."""
    run = _home()
    d = run("--state", 0, "--press", "0.5:RETURN", seconds=1.5)
    check(d["state"] == 12 and d["campStory"][0] == 1 and d["campStory"][1] == 0, "the first time: the story", d["campStory"])
    d = run("--state", 0, "--press", "0.5:RETURN", "--press", "0.7:RETURN", "--press", "0.9:RETURN", "--press", "1.1:RETURN", seconds=1.5)
    check(d["campStory"][:3] == [0, 3, 1], "three pages, then the map; seen", d["campStory"])
    d = run("--state", 0, "--press", "0.5:RETURN", seconds=1.5)
    check(d["state"] == 12 and d["campStory"][0] == 0, "and not again", d["campStory"])
    d = sim("--seed", 1, "--ai", 0, "--campdone", "7,7,7,7,7,7,0", "--camp", 6, 0, "--auto", "--press", "290:RETURN", seconds=300)
    check(d["state"] == 12 and d["campDone"][6] == 1 and d["campStory"][0] == 2 and d["campStory"][3] == 1, "the finale won: the ending", (d["campDone"], d["campStory"]))
    d = sim("--seed", 1, "--ai", 0, "--campdone", "7,7,7,7,7,7,0", "--camp", 6, 0, "--auto", "--press", "290:RETURN", "--press", "292:RETURN", "--press", "294:RETURN", "--press", "296:RETURN", seconds=297)
    check(d["state"] == 12 and d["campStory"][0] == 0, "its three pages, then the map", d["campStory"])
    run = _home()
    run("--campdone", "1", "--state", 12, "--press", "0.3:ESCAPE", seconds=1)   # (progress saved: the first two events; the map opens on the third, two rows above NEW GAME)
    d = run("--state", 12, "--press", "0.25:DOWN", "--press", "0.3:DOWN", "--press", "0.35:DOWN", "--press", "0.4:DOWN", "--press", "0.5:RETURN", seconds=0.8)   # (6.0 one more: 5.5.0 put the GARAGE above FREE PLAY)
    check(d["campDone"][0] == 1, "NEW GAME once: only asks", d["campDone"])
    d = run("--state", 12, "--press", "0.25:DOWN", "--press", "0.3:DOWN", "--press", "0.35:DOWN", "--press", "0.4:DOWN", "--press", "0.5:RETURN", "--press", "0.6:RETURN", seconds=0.8)
    check(d["campDone"][0] == 0 and d["campStory"][0] == 1, "twice: every district back, and the story from the start", (d["campDone"], d["campStory"]))


@test
def districts_build_their_own_way():
    """3.6.10.49 (world.h districtStyle, styledBuilding, scatter): each district's buildings in its own style (report
    styled: Victorian, deco, docks, cold, adobe), and rocks, plants and wrecks by the roads on every land (scattered)."""
    want = {"0": 0, "3": 1, "1": 2}
    for t, i in want.items():
        d = sim("--track", int(t), "--state", 3, "--mode", 1, seconds=1)
        check(d["styled"][i] > 50 and sum(d["styled"]) == d["styled"][i], "track %s: its own style" % t, d["styled"])
        check(d["scattered"][0] > 100 and d["scattered"][1] > 100 and d["scattered"][2] >= 1, "track %s: rocks, plants, wrecks" % t, d["scattered"])
    for f, i in (("frostbite", 3), ("dust-bowl", 4)):
        d = sim("--trackfile", os.path.join(ROOT, "tracks", f + ".fcft"), "--state", 3, "--mode", 1, seconds=1)
        check(d["styled"][i] > 10, f + ": its own", d["styled"])
        check(d["scattered"][0] > 100, f + ": its rocks", d["scattered"])


@test
def free_roams_objectives_open_the_portal():
    """3.6.10.46 (objectives.h): three objectives a track, made from what it has (kinds: 0 keys, 1 Wardens, 2 a jump,
    3 a top speed, 4 a jetski jump, 5 jetski speed, 6 drive your car, 7 polar bears, 8 the Sand Elemental); counted from
    the start of the visit; all done, the portal opens."""
    lists = {"0": [0, 1, 2], "1": [0, 1, 5], "3": [0, 1, 3]}
    for t, want in lists.items():
        d = sim("--track", int(t), "--state", 3, "--mode", 1, seconds=1)
        check(d["objKinds"] == want and d["objOpen"] == 0, "track %s's list, none done yet" % t, d["objKinds"])
    for f, want in (("dust-bowl", [8, 1, 3, 9]), ("frostbite", [7, 1, 3]), ("marine-mayhem", [5, 4, 6])):   # (3.6.10.53 Dust Bowl: top speed (no ramps), and the Giant Cactus last)
        d = sim("--trackfile", os.path.join(ROOT, "tracks", f + ".fcft"), "--state", 3, "--mode", 1, seconds=1)
        check(d["objKinds"] == want, f + "'s own", d["objKinds"])
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--nobotguns", "--rockets", 2, "--fire", 6, seconds=12)
    check(d["objHave"][1] == 1, "3.6.10.48 a Warden taken down counts", d["objHave"])
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--nobotguns", "--rockets", 2, "--fire", 6, seconds=40)
    check(d["miniSpawned"] >= 4, "none left and more wanted: the next lot within 20 s", d["miniSpawned"])
    d = sim("--track", 3, "--state", 3, "--mode", 1, "--auto", seconds=120)
    check(d["objHave"][2] >= 190, "Midnight Mile's top speed reached on its straights (km/h)", d["objHave"])
    mm = os.path.join(ROOT, "tracks", "marine-mayhem.fcft")
    d = sim("--trackfile", mm, "--state", 3, "--mode", 1, "--hold", "UP", seconds=14)
    check(d["objHave"][0] >= 75 and d["jskiPos"][1] > -1.5, "the jetski's speed, from the water (it started on the beach, stuck)", (d["objHave"], d["jskiPos"]))
    d = sim("--trackfile", mm, "--state", 3, "--mode", 1, "--pos", 56, -250, 1.57, "--press", "6:G", "--footto", 7, 70, -254, "--press", "8:G", "--hold", "8.2:UP", seconds=20)
    check(d["objHave"][2] > 20, "driving your car counts (m)", d["objHave"])


@test
def a_portal_out_of_free_roam():
    """3.6.10.45 (portal.h): in free roam a portal stands beside the road near the start line on every track, facing it.
    Through it (driving, on foot, on a jetski) you're on the track screen; a campaign district's roam event goes back to
    the map. Not until you've been 15 m away; never in a race."""
    import math
    d = sim("--track", 0, "--state", 3, "--mode", 1, seconds=1)
    p = d["portal"]; y = p[4]; bx, bz, y = p[1] + math.sin(y) * 18, p[3] + math.cos(y) * 18, y + math.pi   # (from the road side, turned to it)
    check(p[0] == 1 and 20 < math.hypot(p[1] - d["carX"], p[3] - d["carZ"]) < 90, "roaming: a portal near the start (m)", (p, d["carX"], d["carZ"]))
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--pos", bx, bz, y, "--hold", "UP", seconds=6)
    check(d["state"] == 3 and d["objOpen"] == 0 and d["portal"][5] == 0, "3.6.10.46 closed until the objectives are done: driven through, still roaming", (d["state"], d["objOpen"]))
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--pos", bx, bz, y, "--hold", "UP", "--objdone", seconds=6)
    check(d["state"] == 2 and d["explore"] == 0 and d["portal"][5] == 1, "driven through: the track screen", (d["state"], d["portal"]))
    d = sim("--track", 0, "--state", 3, "--mode", 1, seconds=6)
    check(d["state"] == 3 and d["portal"][5] == 0, "not by standing near it", d["state"])
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--auto", seconds=150)
    check(d["state"] == 3 and d["explore"] == 1 and d["portal"][5] == 0, "nor by lapping the track: it's off the road", (d["state"], d["portal"]))
    d = sim("--track", 0, "--state", 3, "--mode", 1, "--press", "2:G", "--footto", 4, p[1], p[3], "--objdone", seconds=5)
    check(d["state"] == 2, "walked through, too", d["state"])
    d = sim("--track", 0, "--state", 3, "--mode", 0, "--pos", bx, bz, y, "--hold", "UP", seconds=6)
    check(d["state"] == 3 and d["portal"][5] == 0, "a race: no portal", d["state"])
    mm = os.path.join(ROOT, "tracks", "marine-mayhem.fcft")
    w = sim("--trackfile", mm, "--state", 3, "--mode", 1, seconds=1)["portal"]
    d = sim("--trackfile", mm, "--state", 3, "--mode", 1, "--pos", w[1] + math.sin(w[4]) * 25, w[3] + math.cos(w[4]) * 25, w[4] + math.pi, "--hold", "UP", "--objdone", seconds=8)
    check(d["state"] == 2, "on the water, ridden through on the jetski", d["state"])


@test
def roam_on_after_the_race():
    """2.9.3: from the results, ENTER (A, the ROAM button) carries the race's world on as free roam from where the car
    stopped: the racers go, the mini Wardens and the town's pick-ups come out. ESC goes back to the menus as before.
    After a rampage's showdown too."""
    r = sim("--track", 1, "--state", 3, "--auto", "--laps", 1, "--nobotguns", "--press", "85:RETURN", seconds=130)
    check(r["state"] == 3 and r["explore"] == 1 and r["roamAfters"] == 1, "ENTER: roaming the track", (r["state"], r["explore"], r["roamAfters"]))
    check(r["miniSpawned"] > 0 and r["drops"] > 10, "mini Wardens come, and the pick-ups are about the town", (r["miniSpawned"], r["drops"]))   # (2.9.8.1 spawned, not yet hopping at you: the car rolls on before ENTER now)
    m = sim("--track", 1, "--state", 3, "--auto", "--laps", 1, "--nobotguns", "--press", "85:ESCAPE", seconds=90)
    check(m["state"] != 3 and m["roamAfters"] == 0, "ESC: back to the menus", (m["state"], m["roamAfters"]))
    s = sim("--track", 0, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--footai", "--press", "125:RETURN", seconds=140)
    check(s["state"] == 3 and s["explore"] == 1 and s["onFoot"] == 0, "after a rampage's showdown: roaming, back in the car", (s["state"], s["explore"], s["onFoot"]))
    t = sim("--touch", "--track", 1, "--state", 3, "--auto", "--laps", 1, "--nobotguns", seconds=85)
    check("ROAM" in t["touchBtns"] and "MENU" in t["touchBtns"], "on a touch screen: ROAM and MENU", t["touchBtns"])
    w = sim("--track", 1, "--state", 3, "--auto", "--laps", 1, "--nobotguns", seconds=95)
    check(w["state"] == 5 and w["vf"] > 10 and w["wrecks"] == 0, "2.9.8.1 waiting at the results, the car drives itself on (a cool-down lap)", (w["state"], w["vf"], w["wrecks"]))


@test
def fcfedit_preview_rewinds_exactly():
    """2.9.4 fcfedit's preview has a tape: pause, back, on and slow motion. Going back runs the race again from the
    start to that moment, so it must come out the same: the car where it was, each event going off at the same step
    (a mini Warden drop, a rocket at a building, a blast), on every stock track."""
    import tempfile
    tmp = tempfile.mkdtemp()
    ev = ("event minis -147 30 -93; set to -170 0 -110; set k 3; set on time 4; event rocket -200 10 -100; set on time 10; "
          "set to -150 0 -90; set fells yes; event blast 0 0 0; set on time 20; preview")
    def run(track, script, back, secs):
        p = subprocess.run([EDIT, "--sim", "--seconds", str(secs), "--auto", "--evedit", "--track", str(track), "--evscript", script, "--tapeback", back],
                           cwd=tmp, capture_output=True, text=True, timeout=200)
        return json.loads(p.stdout.strip().splitlines()[-1])
    for back in ("50:8", "50:30", "50:45"):
        d = run(0, ev, back, 60)
        check(d["tapeSeeks"] == 1 and d["tapeErr"] == 0, "back to %s s: the car exactly where it was" % back.split(":")[1], (d["tapeSeeks"], d["tapeErr"]))
        check(d["tapeMarks"] == 3 and d["jetDrops"] == 3, "each event once on the tape, the drop again", (d["tapeMarks"], d["jetDrops"]))
    for t in range(7):
        d = run(t, "preview", "110:70", 120)
        check(d["tapeErr"] == 0, "track %d: back from 110 s to 70 s, the same race" % t, d["tapeErr"])


@test
def fcfedit_places_pickups_and_single_minis():
    """2.9.6 fcfedit: rocket crates (R) and shields (H) placed one by one replace the track's own; a group of mini
    Wardens SPLITs into one each, on its own spot, and each can carry a machine gun that fires bursts at the car."""
    import tempfile
    tmp = tempfile.mkdtemp()
    subprocess.run([EDIT, "--sim", "--seconds", "0.1", "--evedit", "--track", "0", "--evscript",
                    "moment 8; lapstart; click -144 -110; click -146 -130; split; gun mg; pickup rocket -480 -175; pickup shield -470 -170; save"],
                   cwd=tmp, capture_output=True, timeout=120)
    f = os.path.join(tmp, "events", "track0.fcfe"); t = open(f).read() if os.path.exists(f) else ""
    check(t.count(" minis ") == 3 and t.count("  k 1 ") == 3 and t.count("gun mg") == 1, "split into three single minis, the first with a machine gun", t[:600])
    check("pickup rocket" in t and "pickup shield" in t, "the crate and the shield saved", t[:300])
    d = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--events", f, seconds=30)
    check(d["crateCount"] == 1 and d["shieldPUs"] == 1 and abs(d["crate0"][0] + 480) < 0.5 and abs(d["shield0"][0] + 470) < 0.5, "one crate and one shield, where they were put", (d["crateCount"], d["shieldPUs"], d["crate0"], d["shield0"]))
    check(d["jetDrops"] == 3 and d["mgBursts"] >= 1 and d["mgRounds"] >= 6 and d["mgHits"] >= 1 and d["jetShots"] == 2, "three come down; one fires a machine gun burst that hits, the other two a rocket each", (d["jetDrops"], d["mgBursts"], d["mgRounds"], d["mgHits"], d["jetShots"]))
    n = sim("--track", 0, "--state", 3, seconds=1)
    check(n["crateCount"] == 12 and n["pickupsPlaced"] == 0, "without any placed, the track's own crates", (n["crateCount"], n["pickupsPlaced"]))
    g = os.path.join(tmp, "roam.fcfe"); open(g, "w").write("roamminis off\nevent m1 minis  at -147 30 -93  to -170 0 -110  k 1  gun mg  on time 5\n")
    on = sim("--track", 0, "--state", 3, "--mode", 1, "--auto", "--nobotguns", seconds=150)
    off = sim("--track", 0, "--state", 3, "--mode", 1, "--auto", "--nobotguns", "--events", g, seconds=150)
    subprocess.run([EDIT, "--sim", "--seconds", "0.1", "--evedit", "--track", "0", "--evscript", "race 3; racename night run; racemode rampage; raceweather fog; racelaps 2; pickup ghost -480 -175; save"], cwd=tmp, capture_output=True, timeout=120)
    f3 = os.path.join(tmp, "events", "track0-r3.fcfe"); t3 = open(f3).read() if os.path.exists(f3) else ""
    check('race "NIGHT RUN"  mode rampage  weather fog  laps 2' in t3 and "pickup ghost" in t3, "2.9.8.3 fcfedit: race 3's own file, its race line and a ghost", t3[:300])
    check(on["miniSpawned"] >= 3 and off["miniSpawned"] == 0 and off["jetDrops"] == 1, "2.9.7 ROAM MINIS OFF: no groups drop in while roaming; the one placed still comes", (on["miniSpawned"], off["miniSpawned"], off["jetDrops"]))


@test
def held_shields_and_ghosts():
    """2.9.8.3 shields and ghosts you drive through are held (up to 3 each) and used when you choose: X (pad: D-pad up)
    uses the selected one, Z (D-pad left / right) switches. A ghost gives 7 seconds when you pass through other cars."""
    d = sim("--track", 1, "--state", 3, seconds=0.2)
    gx, gz = d["ghostPU0"]
    check(d["ghostPUs"] == 2, "two ghosts round the lap", d["ghostPUs"])
    h = sim("--track", 1, "--state", 3, "--pos", gx, gz, 0, seconds=2)
    check(h["heldGhosts"] == 1 and h["itemSel"] == 1 and h["ghostLeft"] == 0, "driving through a ghost: it's held, and selected", (h["heldGhosts"], h["itemSel"], h["ghostLeft"]))
    u = sim("--track", 1, "--state", 3, "--pos", gx, gz, 0, "--press", "1:X", seconds=2)
    check(u["heldGhosts"] == 0 and u["ghostsUsed"] == 1 and 5.5 < u["ghostLeft"] < 6.5, "X: 7 seconds of ghost", (u["heldGhosts"], u["ghostsUsed"], u["ghostLeft"]))
    a = sim("--track", 1, "--state", 3, "--overlap", "--held", 1, seconds=3)
    b = sim("--track", 1, "--state", 3, "--overlap", "--held", 1, "--press", "0.02:Z", "--press", "0.03:X", seconds=3)
    check(a["carTouches"] > 5 and b["ghostsUsed"] == 1 and b["ghostPasses"] > 30 and b["carTouches"] <= 2, "started inside the pole car: it shoves you out; as a ghost you sit in it untouched", (a["carTouches"], b["ghostsUsed"], b["ghostPasses"], b["carTouches"]))
    s = sim("--track", 1, "--state", 3, "--held", 2, "--press", "0.5:X", "--press", "1:Z", "--press", "1.5:X", seconds=2)
    check(s["shieldsUsed"] == 1 and s["ghostsUsed"] == 1 and s["heldShields"] == 1 and s["heldGhosts"] == 1, "the shield first, then Z switches to the ghost", (s["shieldsUsed"], s["ghostsUsed"], s["heldShields"], s["heldGhosts"]))
    r = sim("--track", 1, "--state", 3, "--mode", 1, "--pos", gx, gz, 0, seconds=2)
    check(r["heldGhosts"] == 0, "roaming: no ghosts to pick up", r["heldGhosts"])


@test
def showdown_always_ends_with_one_winner():
    off, cov, heal, wall = [], [], [], []
    for track in range(NTRACKS):
        d = sim("--track", track, "--state", 3, "--mode", 2, "--sdnow", "--auto", "--keys", 5, "--footai", seconds=240)
        fs = fighters(d)
        check(d["state"] == 5 and d["shdResult"] == 1, "track %d: the showdown reaches its results" % track, (d["state"], d["shdPhase"], d["prepAt"], d["fighters"]))
        check(sorted(f["place"] for f in fs) == [1, 2, 3, 4, 5], "track %d: all five places are decided" % track, d["fighters"])
        alive = sum(f["alive"] for f in fs)   # (if you go down early and the others take their time, they are placed by health)
        check(alive == 1 or not fs[0]["alive"], "track %d: the winner is the last one standing" % track, d["fighters"])
        off.append(d["shdOffRoad"]); cov.append(d["botCoverT"]); heal.append(d["botHealRuns"])
        wall.append(d["botWallT"]); check(d["navOk"] == 1 and d["navPolys"] > 50, "track %d: the ring has its walking mesh (Recast & Detour)" % track, (d["navOk"], d["navPolys"]))
        check(sum(f["kills"] for f in fs) >= 1, "track %d: it was settled with guns, not just the ring" % track, d["fighters"])
    check(sum(off) >= 2, "left to itself the ring goes up off the road, and everyone still gets there", off)
    check(sum(wall) < 10, "2.8: with the mesh to find their way, the bots hardly ever walk into a wall (it was 10 s and more a round)", wall)
    check(sum(heal) >= 3, "2.9: badly hurt, the bots run for a medkit (cover is off for now)", (cov, heal))


@test
def rooftop_snipers_warn_with_a_laser():
    """2.9: a rooftop sniper paints you with a red laser for a full second before every shot (a soft note when it lands
    on you). Stand in it and most shots land; break its line of sight while it is on you and that shot never comes;
    run across it and it trails you and misses."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event s1 minis  at -476 70 -164  to -495 9 -170  k 2  stay  on time 1\n")   # (3.6.10.70 a tall one in the row along the road)
    still = sim("--track", 0, "--state", 3, "--onfoot", "--events", f, seconds=14)
    check(still["snipes"] >= 6 and still["lasers"] >= still["snipes"] and still["minLaser"] >= 0.95, "every shot comes after a second of laser", (still["snipes"], still["lasers"], still["minLaser"]))
    check(still["laserTones"] >= still["snipes"] and still["snipeHits"] >= 1, "the note sounds as it lands on you; standing in it, you are hit", (still["laserTones"], still["snipeHits"]))
    duck = sim("--track", 0, "--state", 3, "--onfoot", "--pos", -515, -185, 0, "--hold", "4.5:D", "--events", f, seconds=14)   # (3.6.10.70 across the road and in behind the far row, out of its sight; 5.0 the row a little changed: from here)
    check(duck["laserDodged"] >= 1, "out of its sight while the laser is on you: that shot is off", duck["laserDodged"])
    across = sim("--track", 0, "--state", 3, "--onfoot", "--hold", "3:D", "--events", f, seconds=14)
    check(across["snipes"] >= 3 and across["snipeHits"] < still["snipeHits"], "running across the laser shakes it off", (across["snipes"], across["snipeHits"], still["snipeHits"]))


@test
def landed_mini_wardens_fight_from_cover():
    """2.9: with you on foot, mini Wardens that have jetted down take cover (out of your sight, with a step out that
    sees you), peek out to fire short bursts after a charge glows at the muzzle, move between covers, and one of the
    group goes round your flank. Shooting at one in cover mostly hits the wall. All of it is the same every run."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event m1 minis  at -147 30 -93  to -176 0 -112  k 3  on time 1\n")   # (3.6.10.70 the buildings face the road now: a landing among the new cover)
    a = ["--track", 0, "--state", 3, "--mode", 1, "--pos", -170, -80, 0, "--onfoot", "--ads", "--aimmini", "--gun", 1, "--keys", 5, "--events", f]
    d = sim(*a, seconds=30)
    check(d["covers"] >= 3 and d["flanks"] >= 1 and d["coverT"] > 3, "they take cover, move between covers, and one flanks", (d["covers"], d["flanks"], d["coverT"]))
    check(d["bursts"] >= 3 and 0 < d["miniRoundHits"] < d["miniRounds"] * 0.5, "they peek out and fire bursts; fewer than half land", (d["bursts"], d["miniRounds"], d["miniRoundHits"]))
    check(d["hitsCover"] / max(d["coverT"], 0.01) < d["hitsOpen"] / max(d["openT"], 0.01), "in cover they are hit less often than out of it", (d["hitsCover"], d["coverT"], d["hitsOpen"], d["openT"]))
    e = sim(*a, seconds=30)
    check([e[k] for k in ("covers", "miniRounds", "miniRoundHits", "meHp", "jetDowned")] == [d[k] for k in ("covers", "miniRounds", "miniRoundHits", "meHp", "jetDowned")], "the same every time", (d["miniRounds"], e["miniRounds"]))


@test
def mini_warden_plating_wants_the_right_gun():
    """2.9: a mini Warden's plating sheds pistol and SMG rounds at range (blue numbers, sparks, and once an ARMOURED
    hint); the shotgun, the rifle and a round to the head go straight through."""
    import tempfile
    tmp = tempfile.mkdtemp(); f = os.path.join(tmp, "e.fcfe")
    open(f, "w").write("event s1 minis  at -490 0 -175  to -495 0 -175  k 1  stay  on time 1\n")
    run = lambda *g: sim("--track", 0, "--state", 3, "--onfoot", "--ads", "--keys", 5, "--events", f, *g, seconds=6)
    smg, head, sg, rifle = run("--aimmini", "--gun", 3), run("--aimhead", "--gun", 1), run("--aimmini", "--gun", 4), run("--aimmini", "--gun", 2)
    check(smg["plateHits"] > 5 and smg["plateShed"] > 0.4 * (smg["plateShed"] + smg["jetDmg"]), "the SMG at 19 m: much of it glances off", (smg["plateHits"], smg["plateShed"], smg["jetDmg"]))
    check(head["headshots"] >= 1 and head["plateShed"] == 0 and head["jetDowned"] == 1, "the head: no plating there", (head["headshots"], head["plateShed"], head["jetDowned"]))
    check(sg["plateHits"] == 0 and sg["jetDowned"] == 1 and rifle["plateHits"] == 0 and rifle["jetDowned"] == 1, "shotgun and rifle go through", (sg["plateHits"], rifle["plateHits"], sg["jetDowned"], rifle["jetDowned"]))


# ----------------------------------------------------------------------------- 2.6.3
@test
def car_is_drawn_on_foot_in_every_camera():
    """2.6.3: on foot in the bonnet camera the parked car vanished. It is drawn in every camera unless you sit in it
    (bonnet view) or are watching a showdown you are not in (carHidden)."""
    for cam in range(3):
        d = sim("--track", 0, "--state", 3, "--cammode", cam, "--onfoot", seconds=5)
        check(d["meOn"] == 1 and d["playerCarDrawn"] == 1, "camera %d, on foot: the parked car is drawn" % cam, (d["meOn"], d["playerCarDrawn"]))
    d = sim("--track", 0, "--state", 3, "--cammode", 2, seconds=5)
    check(d["playerCarDrawn"] == 0, "in the car, bonnet camera: not drawn (the view is from inside it)", d["playerCarDrawn"])


@test
def every_weapon_hurts_mini_wardens():
    """2.6.3: fists, every gun, grenades and the car's rockets all take mini Wardens down: free roam's, and those that
    jetpack off a roof, hip fire (lock-on) and down the sights."""
    for g in range(6):
        d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--outcar", "--footai", "--gun", g, "--objdone", seconds=25)   # (3.6.10.48 --objdone: no hurried next group)
        check(d["miniKilled"] == 1 and d["minis"] == 0, "free roam, gun %d: it goes down" % g, (d["miniKilled"], d["minis"]))
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--rockets", 2, "--fire", 3, seconds=8)
    check(d["rocketsFired"] == 1 and d["miniKilled"] == 1, "a rocket from the car takes it down", (d["rocketsFired"], d["miniKilled"]))
    f = os.path.join(tempfile.mkdtemp(), "ev.fcfe")
    open(f, "w").write("event m1 minis  at -144 40 -110  to -170 0 -100  k 3  on time 1\n")   # (3.6.10.49 -170 -110 is among the new row houses now, out of hip fire's line; 3.6.10.70 the buildings face the road now: the roof at -147 -93 is gone)
    for g in range(1, 6):
        h = sim("--track", 0, "--state", 3, "--pos", -160, -98, 3.9, "--onfoot", "--hipfire", "--gun", g, "--events", f, seconds=20)
        check(h["jetDowned"] >= 2, "jetted down, gun %d from the hip: they go down" % g, h["jetDowned"])
    for g in (1, 2, 3):
        a = sim("--track", 0, "--state", 3, "--pos", -160, -98, 3.9, "--onfoot", "--ads", "--aimmini", "--gun", g, "--events", f, seconds=20)
        check(a["jetDowned"] == 3, "jetted down, gun %d down the sights: all three go down" % g, a["jetDowned"])


@test
def car_damage_slows_wrecks_and_mends():
    """2.6.3: in a race knocks hurt the car (the CAR meter). Hurt, it is slower; at none it is wrecked and comes back
    whole; a shield keeps knocks off; it mends as it goes. Normal racing hardly scratches it. Not in MANIC."""
    whole = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", seconds=30)
    hurt = sim("--track", 0, "--state", 3, "--auto", "--nobotguns", "--carhp", 10, seconds=30)
    check(whole["carDmgWrecks"] == 0 and whole["carHp"] > 90, "the autopilot races on unhurt", (whole["carDmgTaken"], whole["carHp"]))
    check(hurt["dist"] < whole["dist"] * 0.92, "a badly hurt car is slower", (hurt["dist"], whole["dist"]))
    check(30 < hurt["carHp"] < 60, "and mends a little as it goes", hurt["carHp"])
    bump = ("--seed", 5, "--track", 0, "--state", 3, "--nobotguns", "--pos", -501.1, -182.8, 2.698, "--speed", 25)
    d = sim(*bump, seconds=2)
    check(d["carDmgTaken"] > 5 and d["wrecks"] == 0, "a rear-end hurts the car, a little", (d["carDmgTaken"], d["wrecks"]))
    d = sim(*bump, "--carhp", 5, seconds=2)
    check(d["carDmgWrecks"] == 1 and d["dead"] == 1, "with nothing left it is wrecked", (d["carDmgWrecks"], d["dead"]))
    d = sim(*bump, "--carhp", 5, seconds=5)
    check(d["dead"] == 0 and d["carHp"] == 100, "and back on the road whole", (d["dead"], d["carHp"]))
    d = sim(*bump, "--carhp", 5, "--shield", seconds=2)
    check(d["carDmgTaken"] == 0 and d["dead"] == 0, "a shield keeps the knock off", (d["carDmgTaken"], d["dead"]))
    d = sim("--track", 0, "--state", 3, "--mode", 4, "--auto", "--carhp", 10, seconds=10)
    check(d["carTopK"] == 1 and d["carDmgTaken"] == 0, "MANIC: no damage at all", (d["carTopK"], d["carDmgTaken"]))


@test
def incoming_warns_of_a_wardens_revenge_rocket():
    """2.6.3: run a mini Warden down and the Warden's rocket comes for you: INCOMING! flashes with a warning tone, and an
    arrow points at it all the way in."""
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", "--auto", "--flowers", 30, seconds=12)
    check(d["miniRockets"] == 1 and d["incomingSaid"] == 1, "one revenge rocket, one INCOMING!", (d["miniRockets"], d["incomingSaid"]))
    check(d["incomingMax"] == 1 and d["incomingFlight"] > 1.0, "the arrow is up while it flies (s)", (d["incomingMax"], d["incomingFlight"]))
    d = sim("--track", 1, "--state", 3, "--mode", 1, "--minisnow", "--minishold", seconds=12)
    check(d["incomingSaid"] == 0 and d["incomingFlight"] == 0, "nothing fired at you: no warning", (d["incomingSaid"], d["incomingFlight"]))


@test
def dolphins_leap_higher_with_a_little_variety():
    """2.6.3: a leap is about 5.5 m high (per unit of size) over 16 m and 2.1 s in the air, each one up to 15% higher or
    lower from a hash (not the race's dice), in and out over water. The same in every run."""
    f = os.path.join(tempfile.mkdtemp(), "dol.fcfe")
    open(f, "w").write("pod p1  -455 -530  r 55  n 3  k 1\nevent l1 dolphin  at -430 0 -540  to -400 0 -550  on time 2\n"
                       "event l2 dolphin  at -470 0 -515  to -500 0 -500  on time 9\nevent l3 dolphin  at -440 0 -520  to -420 0 -560  on time 16\n")
    d = sim("--track", 0, "--state", 3, "--events", f, seconds=30)
    check(d["leaps"] == 3 and d["dolphinSplashes"] == 3, "three leaps", (d["leaps"], d["dolphinSplashes"]))
    lo, hi = d["leapApexK"]
    check(5.5 * 0.85 - 0.01 <= lo and hi <= 5.5 * 1.15 + 0.01 and hi - lo > 0.3, "apex 5.5 m +-15% per unit size, and not all the same", (lo, hi))
    check(1.8 <= d["leapAir"][0] and d["leapAir"][1] <= 2.5, "about 2.1 s in the air", d["leapAir"])
    check(d["leapWetMin"] > 1.0, "out of and back into water", d["leapWetMin"])
    e = sim("--track", 0, "--state", 3, "--events", f, seconds=30)
    check(e["leapApexK"] == d["leapApexK"], "the same leaps every run", (e["leapApexK"], d["leapApexK"]))


@test
def the_layers_only_reach_down():
    """6.0: src/ is in layers (docs/MODULES.md): a file includes its own folder and the ones under it, never one above. The
    two old exceptions are named; the list may only get shorter. And everything lies in a layer."""
    order = ["data", "private", "platform", "base", "engine", "actors", "game", "tools"]
    old = {("actors/combat.h", "game/mech.h"), ("actors/combat.h", "game/wardenfx.h")}
    src = os.path.join(ROOT, "src"); up, seen = [], set()
    for d, _, fs in os.walk(src):
        for f in fs:
            rel = os.path.relpath(os.path.join(d, f), src).replace(os.sep, "/")
            if "/" not in rel or not f.endswith(".h") or rel.split("/")[0] not in order[2:]: continue
            for inc in re.findall(r'^\s*#\s*include\s+"([^"]+)"', open(os.path.join(src, rel), encoding="utf-8", errors="replace").read(), re.M):
                to = os.path.normpath(os.path.join(os.path.dirname(rel), inc)).replace(os.sep, "/")
                if to.split("/")[0] not in order: continue
                if order.index(to.split("/")[0]) > order.index(rel.split("/")[0]): (seen.add if (rel, to) in old else up.append)((rel, to))
    check(not up, "no file reaches up", up)
    check(seen == old, "an exception that is gone comes off the list", sorted(old - seen))
    loose = [f for f in os.listdir(src) if f.endswith(".h")]
    check(not loose, "no header lies outside the layers", loose)


@test
def the_engine_stands_without_the_game():
    """6.0: a12.h, the engine's front door, brings in nothing of actors/, game/ or tools/; and a whole small game made from
    it alone (examples/island) builds, drives itself round three islands and gathers every lantern, the same way each time."""
    out = os.path.join(tempfile.mkdtemp(), "island"); src = os.path.join(ROOT, "examples", "island", "island.cpp")
    p = subprocess.run(["g++", "-std=c++17", "-MM", "-Isrc", src], capture_output=True, text=True, cwd=ROOT)
    bad = [w for w in p.stdout.split() if re.search(r"src/(engine/\.\./)?(actors|game|tools)/", os.path.normpath(w) if w != "\\" else "")]
    check(p.returncode == 0 and not bad, "nothing of the game's is read", bad or p.stderr[-300:])
    p = subprocess.run("g++ -std=c++17 -O2 -w -Isrc $(sdl2-config --cflags) -o %s %s $(sdl2-config --libs) -lGL -lm" % (out, src), shell=True, capture_output=True, text=True, cwd=ROOT)
    check(p.returncode == 0, "it builds", p.stderr[-400:])
    for i in range(3):
        a, b = [subprocess.run([out, "--sim", "200", "--island", str(i)], capture_output=True, text=True).stdout for _ in range(2)]
        check(json.loads(a)["found"] == 8, "every lantern on island %d" % i, a.strip()); check(a == b, "the same again", (a, b))


@test
def how_to_play_teaches_by_doing():
    """6.1 (the user: "Lets do a how to play"; lesson.h): HOW TO PLAY on the front menu (DOWN, or H), a page a mode and a lesson at
    the wheel. Each step is done by doing it, with the game's own keys; ENTER skips one; the tower comes down at the end;
    leaving it puts you back on the page, and it never comes on by itself."""
    T0 = ("--nosave", "--state", 0)
    def at(n, *a, seconds): return sim(*T0, "--lesson", n, *a, seconds=seconds)["lesson"]
    check(sim(*T0, *_presses("DOWN", "UP"), seconds=1)["titleAt"][:2] == [0, 0] and sim(*T0, *_presses("RIGHT", "DOWN", "UP"), seconds=1)["titleAt"][:2] == [0, 1], "DOWN to it, UP back where you were")
    d = sim(*T0, *_presses("DOWN", "RETURN", "DOWN", "DOWN"), seconds=1); check(d["titleAt"] == [3, 2, 2] and d["lesson"][0] == 0, "the page, a row a mode", d["titleAt"])
    d = sim(*T0, *_presses("h", "RETURN"), seconds=2); check(d["state"] == 3 and d["lesson"][:3] == [1, 0, 0] and d["explore"] == 1, "its first row: the lesson, waiting for you", d["lesson"])
    for n, what, keys, secs in ((0, "drive", ["--holdat", "0.2:W:6"], 6), (2, "stop", ["--holdat", "0.2:W:3", "--holdat", "3.4:S:4"], 8), (3, "slide", ["--holdat", "0.2:W:9", "--holdat", "2.2:D:0.7", "--holdat", "2.3:Space:0.5", "--holdat", "4.2:A:0.7", "--holdat", "4.3:Space:0.5", "--holdat", "6:D:0.7", "--holdat", "6.1:Space:0.6"], 8),
                                (4, "nitro", ["--holdat", "0.2:W:6", "--hold", "1:Left Shift"], 6), (5, "a rocket", ["--press", "1:F"], 2), (6, "back on the road", ["--press", "1:R"], 2), (9, "back in the car", ["--press", "1:G"], 2)):
        a = at(n, *keys, seconds=secs); check(a[1] == n + 1 and a[2] == 1 and a[3] == 0, what + ": done by doing it", a)
    a = at(7, "--press", "1:G", "--aimmini", "--holdat", "4:F:12", seconds=16); check(a[1] == 9 and a[2] == 2, "out, and the mini Warden shot", a)
    d = sim(*T0, "--lesson", 10, "--auto", seconds=14); check(d["lesson"][1] == 11 and d["fallen"] == 1, "a tower comes down, and that is the end of it", (d["lesson"], d["fallen"]))
    a = at(0, *_presses(*["RETURN"] * 9, start=0.3), seconds=2); check(a[1] == 11 or a[3] >= 8, "every step can be skipped", a)
    d = sim(*T0, "--lesson", 11, "--press", "0.5:ESCAPE", seconds=1); check(d["state"] == 0 and d["lesson"][0] == 0 and d["titleAt"][0] == 3, "ESC at the end: the page again", (d["state"], d["titleAt"]))
    d = sim(*T0, "--lesson", 11, "--press", "0.5:RETURN", seconds=1); check(d["state"] == 12, "ENTER: the campaign", d["state"])
    d = sim(*T0, "--lesson", 2, "--press", "0.5:ESCAPE", "--press", "0.8:q", seconds=1.2); check(d["state"] == 0 and d["lesson"][0] == 0, "or out of it from the pause menu", (d["state"], d["lesson"]))


@test
def towers_have_floors_stairs_a_lift_and_a_roof():
    """6.1 (the user: "We need bigger buildings with stairs and lifts in them ... some buildings that you can see in but not get in
    and others that you can get into some floors and find stuff, get to vantage points"; towers.h): walked, on foot: in at the
    door, up both flights, through the door in a glass front, the lift carries you up and brings you down, the roof holds."""
    base = ("--track", 0, "--state", 3, "--mode", 1); d = sim(*base, seconds=1); n = d["towers"][0]
    al = json.loads(subprocess.run([BIN, "--sim", "--track", "0", "--state", "3", "--mode", "1", "--seconds", "0.1"], capture_output=True, text=True, env=dict(os.environ, FCF_TOWERS_ALL="1")).stdout.strip().splitlines()[-1])["towersAll"]
    x, y, z, ix, iz, N, A, D = [t for t in al if t[5] >= 7 and t[6] >= 8.6 and t[7] >= 17 and t[10] > 90][0][:8]   # (a tall one, with rooms, no steps in it)
    check(n >= 3 and N >= 7 and d["lift"][0] == n, "a few to a town, seven storeys or more, a lift in each", (d["towers"], d["lift"]))
    check(A >= 6.5 and D >= 14, "roomy", (A, D)); F = 4.0; c0 = D - 5.8; into = math.atan2(ix, iz); out = into + math.pi
    def at(s, dd, yy, yaw, *a, seconds=4):
        r = sim(*base, "--onfoot", "--footat", "%.2f" % (x + iz * s + ix * dd), "%.2f" % (z - ix * s + iz * dd), "%.3f" % yaw, "--footy", "%.2f" % yy, *a, seconds=seconds); p = r["mePos"]
        return (p[0] - x) * ix + (p[2] - z) * iz, p[1] - y, r["lift"]
    W = ("--hold", "0.5:W")
    r = at(0, -3, y, into, *W, seconds=3); check(r[0] > 4 and abs(r[1]) < 0.1, "in at the front door", r)
    r = at(-3.9, c0 - 1.2, y, into, *W); check(abs(r[1] - F / 2) < 0.1, "up the first flight to the landing", r)
    r = at(-1.7, D - 1.0, y + F / 2, out, *W, seconds=3); check(abs(r[1] - F) < 0.1, "and the second to the floor above", r)
    r = at(0, c0 - 1.0, y + F, out, *W, seconds=3); check(r[0] < c0 - 4.0 and abs(r[1] - F) < 0.1, "a floor of flats: through the door in its glass front", r)
    r = at(2.0, c0 - 1.0, y + F, out, *W, seconds=3); check(c0 - 3.5 < r[0], "and not through the glass beside it", r)
    r = at(-3.9, c0 - 3, y + 2 * F, out, *W, seconds=3); check(r[0] < c0 - 2.6 and abs(r[1] - 2 * F) < 0.1, "the next is open: past where the glass was", r)
    # 6.2 (the user: "elevators need a button system") in the cab: Page Up chooses the floor, G goes there, and it stays there
    r = at(1.5, c0 + 1.6, y, out, "--press", "1:PAGEUP", "--press", "1.2:PAGEUP", "--press", "1.4:G", seconds=16); check(abs(r[1] - 3 * F) < 0.15 and r[2][1] == 1, "the lift: to the third floor in one go, with you in it", r)
    r = at(1.5, c0 + 1.6, y, out, seconds=10); check(abs(r[1]) < 0.15 and r[2][1] == 0, "and nowhere unless you ask", r)
    r = at(3 - A, 3, y + N * F, into, seconds=2); check(abs(r[1] - N * F) < 0.1, "the roof holds you", r)



@test
def lifts_come_when_called():
    """6.2 lifts have buttons: called from another floor the cab comes there and opens; asked for from two floors it stops at
    both; its doors wait for whoever stands in them; a bot shut in is let out at the street; an empty one stays where it is."""
    base = ("--track", 0, "--state", 3, "--mode", 1)
    def run(mode, seconds):
        r = subprocess.run([BIN, "--sim", "--nosave", *map(str, base), "--onfoot", "--seconds", str(seconds)], capture_output=True, text=True, env=dict(os.environ, FCF_LIFTTEST=mode)); return json.loads(r.stdout.strip().splitlines()[-1])
    al = json.loads(subprocess.run([BIN, "--sim", "--track", "0", "--state", "3", "--mode", "1", "--seconds", "0.1"], capture_output=True, text=True, env=dict(os.environ, FCF_TOWERS_ALL="1")).stdout.strip().splitlines()[-1])["towersAll"]
    x, y, z, ix, iz, N, A, D = [t for t in al if t[5] >= 7 and t[6] >= 8.6 and t[7] >= 17 and t[10] > 90][0][:8]; F = 4.0; c0 = D - 5.8
    def at(s, dd, yy, *a, seconds=10):
        return sim(*base, "--onfoot", "--footat", "%.2f" % (x + iz * s + ix * dd), "%.2f" % (z - ix * s + iz * dd), "0", "--footy", "%.2f" % yy, *a, seconds=seconds)
    best = None
    for s in (0.2, 2.8):
        r = at(s, c0 - 0.7, y + 2 * F, "--press", "1:G")["liftNear"]
        if r and r[5] == 1 or (r and r[9] > 0): best = r
    check(best and abs(best[0] - 2 * F) < 0.05 and best[1] == 2 and best[2] == 0, "called at the second floor it comes there", best)
    r = at(1.5, c0 - 2.5, y + 2 * F)["liftNear"]; check(r and r[0] < 0.05, "nobody calls: it stays at the street", r)
    k = [i for i, t in enumerate(al) if t[5] >= 9][0]
    d = run("4:%d" % k, 30); check(d["lift"][0] == len(al), "a lift in every one", d["lift"])


@test
def glass_smashes():
    """6.2 (the user: "and glass smashing") a tower's window shot at breaks and throws shards, its solid gone; it is still
    broken once the tower has been streamed out and in again, with a dark hole from afar; a whole one stops people as before."""
    base = ("--track", 0, "--state", 3, "--mode", 1)
    al = json.loads(subprocess.run([BIN, "--sim", "--track", "0", "--state", "3", "--mode", "1", "--seconds", "0.1"], capture_output=True, text=True, env=dict(os.environ, FCF_TOWERS_ALL="1")).stdout.strip().splitlines()[-1])["towersAll"]
    k, t = [(i, t) for i, t in enumerate(al) if t[5] >= 5 and t[6] >= 8.6][0]; x, y, z, ix, iz, N, A, D = t[:8]; got = None
    for s in (-5.0, 5.0, -3.4, 3.4):
        a = ["--footat", "%.2f" % (x + iz * s - ix * 7), "%.2f" % (z - ix * s - iz * 7), "%.3f" % math.atan2(ix, iz), "--onfoot", "--keys", "6", "--ads", "--aimat", "%.2f" % (x + iz * s + ix), "%.2f" % (y + 1.6), "%.2f" % (z - ix * s + iz)]
        r = subprocess.run([BIN, "--sim", "--nosave", *map(str, base), *a, "--seconds", "7"], capture_output=True, text=True, env=dict(os.environ, FCF_GLASSTEST=str(k))); d = json.loads(r.stdout.strip().splitlines()[-1])
        if d["glass"][1] > 0: got = d; break
    check(got, "a shot breaks a pane", d["glass"]); g, st = got["glass"], got["glassStream"]
    check(g[0] > 1000 and g[2] >= 1 and g[5] > 5 and g[7] == 0, "shards, a sound, and the pane is no longer solid", g)
    check(st[3] == 1 and st[4] < st[0] and st[5] > 0 and st[6] >= 1, "still broken when the tower comes back, a hole in it from afar", st)


@test
def gauntlet_water_moves():
    """6.2 (the user: "the water physics in gauntlet needs doing"): a pool of amap3's: a drop in it spreads, comes back off the
    walls and dies away; hammered, it stays finite; somebody dropped in makes waves and gets out again."""
    env = dict(os.environ, FCF_POOLTEST="1"); r = subprocess.run([BIN, "--sim", "--nosave", "--br", "--brplayers", "10", "--gauntletmap", "1", "--seconds", "20"], capture_output=True, text=True, env=env)
    d = json.loads(r.stdout.strip().splitlines()[-1]); w, p = d["q2water"], d["q2pool"]
    check(w[0] >= 1 and w[1] > 500 and w[2] > 4, "its pools, and the ways out of them", w)
    check(p[0] > 0.03 and p[3] > 0.002 and p[2] > p[1] * 0.5, "a ripple goes out, reaches the wall and comes back", p)
    check(0 < p[4] < 60 and p[5] == 1 and p[6] < 0.31 and p[7] > 0, "it dies away, and nothing sends it wild", p)
    q = d["q2pools"][0]; r = subprocess.run([BIN, "--sim", "--nosave", "--br", "--brplayers", "10", "--gauntlet", "1", "--gauntletmap", "1", "--seconds", "8"], capture_output=True, text=True, env=dict(os.environ, FCF_POOLPUT="0 %.1f %.1f" % (q[1], q[3]))); w = json.loads(r.stdout.strip().splitlines()[-1])["q2water"]
    check(w[3] > 100 and w[4] >= 2 and w[5] == 1 and w[11] > 0.1, "you drop into the real pool: it is hit, and waves run on it", w)


@test
def a_chest_shot_lights_and_blows():
    """6.2 (the user: "a chance of it illuminating the chest area then causing the body to explode like a rocket ... time to see
    yourself play through this"): the chest lit, the body blown apart 1.8 s later, the camera on it, slow motion; then the gauntlet."""
    def run(flag, secs):
        r = subprocess.run([BIN, "--sim", "--nosave", "--br", "--brplayers", "25", flag, "125", "--seconds", str(secs)], capture_output=True, text=True, env=dict(os.environ, FCF_BURN="2")); return json.loads(r.stdout.strip().splitlines()[-1])
    a = run("--chestme", 128); check(a["laser"][1] >= 1 and a["laser"][3] >= 1 and a["laser"][5] < 0.6, "yours: lit, time slowed", a["laser"])
    b = run("--chestme", 140); check(b["laser"][2] >= 1 and b["laser"][5] == 1 and b["gore"][0] >= 1, "then blown up, and time runs again", (b["laser"], b["gore"]))
    c = run("--killchest", 140); check(c["laser"][2] >= 1 and c["laser"][4] >= 1, "and one you light", c["laser"])


@test
def sniper_wardens_come_for_everyone():
    """6.2 (the user: "have sniper wardens come down as well occasionally to attack all")."""
    r = subprocess.run([BIN, "--sim", "--nosave", "--br", "--brtrack", "1", "--seconds", "300"], capture_output=True, text=True, env=dict(os.environ, FCF_BRWARDENS="1")); w = json.loads(r.stdout.strip().splitlines()[-1])["brWardens"]
    check(w[0] >= 4 and w[1] >= 8 and w[2] >= 1 and w[5] >= 5, "they come down, shoot, hit, and at bots too", w)


@test
def battle_royale_cars_blow_up_with_you_in_them():
    """6.2 (the user: "blowing up a car with someone in needs to eliminate them"): shot at, a car burns and goes up; you in it
    are down. Driven into another it pushes it, and both are hurt."""
    r = sim("--br", "--brplayers", 10, "--brnearveh", 0, "--press", "75:G", "--carhurt", "78:1000", seconds=82); check(r["brCars"][1] == 1 and r["brCars"][2] == 1, "it blew up with you in it", r["brCars"])
    r = sim("--br", "--brplayers", 10, "--brnearveh", 0, "--press", "75:G", "--carhurt", "78:250", seconds=80); check(r["brCars"][1] == 0 and r["myVeh"] == 0, "on fire, there is time to get out", (r["brCars"], r["myVeh"]))


@test
def rain_falls_where_you_are():
    """6.2 (the user: "rain needs to actually have raindrops coming down"): on foot, far from the car."""
    d = sim("--track", 1, "--state", 3, "--weather", 1, "--press", "0.05:G", "--footat", 300, 300, 0, seconds=2); check(d["rainDrops"] > 1000, "streaks round you", d["rainDrops"])



@test
def loot_boxes_hum():
    """6.2.1 (the user: "boxes need to have an audible hum when you are near the building they are in"): heard near one in a
    match, silent up in the plane; and it is a sound, not a number."""
    d = sim("--br", "--brnearveh", 3, seconds=100); check(d["hum"][0] > 0.01 and d["hum"][4] >= 0, "a box near by hums", d["hum"])
    d = sim("--br", seconds=10); check(d["hum"][0] == 0, "none heard from the plane", d["hum"])
    f = os.path.join(tempfile.gettempdir(), "fcf_hum.wav"); lv = []
    for h in ("0", "0.5"):
        subprocess.run([BIN, "--wav", f, "3"], env=dict(os.environ, FCF_HUM=h), capture_output=True, timeout=60)
        with wave.open(f) as w: n = w.getnframes(); a = struct.unpack("<%dh" % (n * 2), w.readframes(n))[n:]; lv.append(math.sqrt(sum(v * v for v in a) / len(a)) / 32768)
    check(lv[1] > lv[0] + 0.02 and lv[1] < 0.4, "heard, and not loud", lv)



@test
def the_simple_keys_on_foot():
    """6.2.2 (the user: "need to simplify the controls. H is ... Goggles on and off. pressing the weapon number again turns IR on
    and off for that weapon if it has a scope"; "also need to be able to collect medkits"; the goggles' beam from the goggles, and
    turning a little after the mouse; a hit dazes the view)."""
    B = ("--track", 1, "--state", 3, "--mode", 1, "--press", "0.05:G", "--gun", 6)
    a = sim(*B, "--goggles", seconds=3); b = sim(*B, "--goggles", "--press", "1.5:6", seconds=3); c = sim(*B, "--goggles", "--press", "1.5:6", "--press", "2.2:6", seconds=3); n = sim(*B, "--press", "1.5:6", seconds=3)
    check([a["kit"][0], b["kit"][0], c["kit"][0], n["kit"][0]] == [2, 0, 2, 0], "the scope sees heat with the goggles, 6 again off, again on; never without them", [x["kit"] for x in (a, b, c, n)])
    h = sim(*B, "--goggles", "--press", "1.5:H", seconds=3); check(h["goggles"][1] == 0 and a["goggles"][1] == 1, "H the goggles", (a["goggles"], h["goggles"]))
    r, l = (sim(*B, "--goggles", "--hold", "0.4:" + k, seconds=2)["look"] for k in "DA"); check(0.5 < r[0] < 0.7 and -0.7 < l[0] < -0.5 and 1.4 < a["look"][5] < 1.9, "the head after the mouse, a little; the beam from the height of the eyes", (r, l, a["look"]))
    os.environ["FCF_MEDTEST"] = "30"
    try: m = sim(*B, "--press", "1.5:7", seconds=3)
    finally: del os.environ["FCF_MEDTEST"]
    check(m["meds"][0] == 1 and m["meds"][2] == 1 and m["meHp"] == 80, "7 uses a medkit from your bag", (m["meds"], m["meHp"]))
    src = "".join(open(os.path.join(ROOT, "src", d, f)).read() for d, f in (("game", "input.h"), ("game", "showdown.h"))); check(not re.search(r"SDLK_[uj]\b[^;]{0,80}(suppressor|optic)", src) and "[U]" not in src and "[J]" not in src and "[L]" not in src, "U, J and L are gone")



@test
def a_hidden_car_shines_no_lights():
    """6.2.3 (the user: "there is random headlights from an invisible car on track"): watching a showdown, your car is off the road
    and its headlights with it; in the fight, and in a race, they are on."""
    S = ("--track", 1, "--state", 3, "--mode", 2, "--sdnow", "--auto")
    check(sim(*S, "--sdplace", 7, seconds=4)["carLights"] == [0, 1], "watching: hidden, no lights")
    check(sim(*S, "--sdplace", 1, seconds=4)["carLights"] == [1, 0], "in the fight: your car there, lit")
    check(sim("--track", 1, "--state", 3, seconds=3)["carLights"] == [1, 0], "in a race")



@test
def net_lan_game_is_hosted_and_found():
    """6.3 (the user: "I want a LAN lobby with host and join option"): one game hosts from the LAN page (the server's own code on a
    thread of it), another finds it on the network by itself and joins: a race, free roam, the battle royale. Left, it closes; and
    it can be hosted again, another mode, by the menu's keys. The battle royale's lobby waits till everyone is ready."""
    def go(*a): return subprocess.Popen([BIN, "--sim", "--nosave", "--ready", "--brready"] + [str(x) for x in a], stdout=subprocess.PIPE, text=True)
    def rep(p): return json.loads(p.communicate(timeout=150)[0].strip().splitlines()[-1])
    for m, phase in ((0, 2), (1, 5)):
        h = go("--name", "dave", "--lanhost", m, "--auto", "--seconds", 17); time.sleep(1); j = go("--name", "kate", "--lanjoin", "--seconds", 13); h, j = rep(h), rep(j)
        check(h["lan"][1] == 1 and 27015 <= h["lan"][2] < 27023 and j["lan"][1] == 0, "one hosts, one does not", (h["lan"], j["lan"]))
        check(h["netPhase"] == phase and j["netPhase"] == phase and h["netId"] != j["netId"] and j["netRemoteMoved"] > 20, "both in it, and the host seen to move (mode %d)" % m, (h["netPhase"], j["netPhase"], j["netRemoteMoved"]))
    h = go("--name", "dave", "--lanhost", 2, "--seconds", 22); time.sleep(1); j = go("--name", "kate", "--lanjoin", "--seconds", 18); h, j = rep(h)["lanBr"], rep(j)["lanBr"]
    check(h[0] == j[0] != 0 and j[1] == 2 and h[2] == j[2] == 1, "the battle royale: one match, both in it", (h, j))
    K = lambda *q: sum((["--press", "%s:%s" % x] for x in q), [])
    host = [(.5, "L"), (1, "RETURN"), (1.3, "UP"), (1.6, "RETURN")]
    d = sim("--nosave", *K(*host), seconds=4); check(d["lan"][1] == 1 and d["net"] == 1, "hosted by the menu's keys", (d["lan"], d["net"]))
    out = [(3, "ESCAPE"), (3.4, "ESCAPE")]
    d = sim("--nosave", *K(*host, *out), seconds=6); check(d["lan"][1] == 0 and d["net"] == 0 and d["state"] == 0, "left: closed, and back at the title", (d["lan"], d["net"], d["state"]))
    d = sim("--nosave", *K(*host, *out, (4.4, "L"), (4.8, "RETURN"), (5, "RIGHT"), (5.3, "UP"), (5.6, "RETURN")), seconds=9); check(d["lan"][1] == 1 and d["netPhase"] == 5, "hosted again, free roam this time", (d["lan"], d["netPhase"], d["netError"]))


if __name__ == "__main__":
    sys.exit(main())
