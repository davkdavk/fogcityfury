#!/usr/bin/env python3
"""6.1 how the battle royale plays, measured: many whole matches between bots (one to a seed and an island), every fall
written down (FCF_BRSTATS). What each gun does and from how far, how long a match lasts, how quickly people get a gun, how
many fall early or to the fog. For balancing: change a number, run it again, compare.
    python3 tests/br_balance.py [binary] [seeds] [islands, as 0,1,2]"""
import collections, json, os, re, statistics, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "fogcityfury")
SEEDS = int(sys.argv[2]) if len(sys.argv) > 2 else 4
ISL = [int(v) for v in (sys.argv[3] if len(sys.argv) > 3 else "0,1,3").split(",")]
EXTRA = sys.argv[4:]   # more for the game, as: --set bot_plans 0
GUN = ["fists", "pistol", "rifle", "smg", "shotgun", "rocket", "sniper"]
kills, dist, when, ends, unarmed, fog, armed60, first = collections.Counter(), collections.defaultdict(list), [], [], 0, 0, [], []
own = collections.Counter()
plans, pkills, who = [0] * 6, [0] * 6, [0] * 6   # 7.0 the bots' battle plans
for tr in ISL:
    for seed in range(1, SEEDS + 1):
        p = subprocess.run([BIN, "--sim", "--nosave", "--seconds", "1000", "--br", "--brtrack", str(tr), "--seed", str(seed), *EXTRA], capture_output=True, text=True, env=dict(os.environ, FCF_BRSTATS="1"))
        d = json.loads(p.stdout.strip().splitlines()[-1]); ts = []
        for m in re.finditer(r"^DOWN ([\d.]+) gun (-?\d+) dist ([\d.]+) vgun (\d+) vhad (-?\d+) up (-?[\d.]+) id (\d+) by (-?\d+)", p.stderr, re.M):
            t, g, ds, vg = float(m[1]), int(m[2]), float(m[3]), int(m[4]); ts.append(t); own[GUN[vg]] += 1
            if m[7] == "0": continue   # (you: nobody is playing)
            if int(m[8]) < 0 or m[7] == m[8]: fog += float(m[6]) > -500   # (deep under the ground: out of the gauntlet)
            else: kills[GUN[g]] += 1; dist[GUN[g]].append(ds)
            unarmed += vg == 0
        plans = [a + b for a, b in zip(plans, d.get("plans", [0] * 6))]; pkills = [a + b for a, b in zip(pkills, d.get("planKills", [0] * 6))]; who = [a + b for a, b in zip(who, d.get("planWho", [0] * 6))]
        ends.append(d["matchT"]); when.append([sum(1 for t in ts if t < x) for x in (60, 120, 180, 240, 300, 400, 600)]); first.append(d["phase"])
n = len(ends); tot = sum(kills.values())
print("%d matches; lasted %.0f s (%.0f to %.0f), the fog at phase %.1f" % (n, statistics.mean(ends), min(ends), max(ends), statistics.mean(first)))
print("fallen of 50 by 60, 120, 180, 240, 300, 400 s:", " ".join("%.0f" % statistics.mean(c) for c in zip(*when)))
print("to the fog or a fall: %.1f a match; fell with no gun: %.0f%%" % (fog / n, 100 * unarmed / max(1, sum(own.values()))))
for g in GUN:
    if own[g] or kills[g]: print("  %-8s %4.0f%% of the kills, carried by %3.0f%% of the fallen (kills for each: %.2f), from %.0f m on average, %.0f at most" % (g, 100 * kills[g] / max(1, tot), 100 * own[g] / max(1, sum(own.values())), kills[g] / max(1, own[g]), statistics.mean(dist[g] or [0]), max(dist[g] or [0])))
print("plans a match:", ", ".join("%s %.0f (%.1f marks down)" % (k, a / n, b / n) for k, a, b in zip(("arm", "snipe", "hunt", "ambush", "fell", "hold"), plans, pkills)))
print("you the mark %.1f, rockets into buildings %.1f, glints %.0f, ran from a falling building %.1f, armed up %.0f of 49 after %.0f s" % tuple(v / n for v in who))
