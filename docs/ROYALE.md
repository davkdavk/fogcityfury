# The battle royale, domination and the gauntlet (5.0)

From Pub Dick's BG (`davkdavk/PDBGRoyale`, a fork of this engine at 4.5.3). Files: `src/game/br.h` (the match: plane, drop,
loot, fog, bots, vehicles, domination), `src/game/netbr.h` (the game's side online), `src/brserver.cpp` (the server; included
by `server.cpp`), `src/game/gauntlet.h`.

- Start: title, BATTLE ROYALE. Flags: `--br`, `--dom`, `--brtrack N`, `--brplayers N`, `--gauntlet 1|2` (you straight
  into the gauntlet; 2: a bot too), `--gauntletmap N`, `--brconnect HOST`, `--brready`.
- Shops: `br::layLoot` puts a box of rounds on the floor of each street-level room in `W.zones` (ids from `net::BR_SHOP`).
- Bots in cars: `botWantsCar`, `botCarIn`, `botCar`, `botCarOut` in `br.h`. Report `botDrives`.
- Domination: `br::mode == 1`, `startDom`, `layFlags`, `domStep`, `deploy`. Sides: even places BLUE, odd RED. First to
  `DOM_WIN` (300). Online the host's game keeps the score (`BrMe::domScore`) and the server calls the end.
- The gauntlet: `gnt::begin` picks a `.bsp` from `gauntlet/` and loads it with `q2level.h`; `gnt::take` on the first
  downing; `gnt::step` runs the wait, the countdown, the duel and the redeploy; `gnt::think` is the bots' duel brain.
  Online the server decides who is in it (`BrSlot::gaunt`, `partner`; `--nogauntlet` turns it off) and each game moves
  its own fighters (`gnt::netSync`). No Quake 2 installed: `q2::standIn` draws each texture from its name.
  The maps are not in the repository (`/gauntlet/*.bsp` is ignored).
  5.0.1: `gnt::begin` also builds the level's own walking mesh (`nav::buildQ2`: Recast from its solid faces, 0.25 m
  cells, kept beside the island's mesh), drops item spots no bot can walk to from most starts (`nav::reachQ2`), and
  `gnt::think` steers by `nav::wayQ2` when the opponent is out of sight or the bot is after a gun. `--gauntletmap N`
  picks a map (sorted by name); the dump's `gauntletNav` is polys, pathed steps, straight steps, build ms, spots
  dropped, spots kept.
  5.0.2: the gauntlet is a queue (`gnt::wq`, first downed first in). With a duel on, the next downed waits, parked
  under the level (`parkAt`) and watching the duel (`qWatch`: the camera, and `earPos`, on a fighter in it); when it
  ends, `next()` takes the two at the front. The server keeps the same queue (`brserver.cpp`: `gauntWaiting`,
  `nextDuel`). Online, the duel's two guns are taken in each game (they have no number at the server), and a gun a
  remote fighter stands on goes in this game too. The dump's `gauntletQ` is queued now, longest, duels from it,
  you watching, you hearing it.
- Battle plans (7.0): `src/game/brplan.h`. `planThink` runs each step for each bot (not in domination, nor a partner following its lead):
  `choosePlan` when the last is done, `findVantage` for a place to shoot from, `planMove` for where to go. `Brain::plan`, `mark`, `planAt`. What they know
  of others is `known[]`, from shots without a suppressor (`pingAt`). The report's `plans`, `planKills`, `planWho`; compare with `--set bot_plans 0`.
  `FCF_WATCHPLAN=1` (snipe; 2 hunt, 3 ambush, 4 building, 5 hold) puts the camera on whoever is at it. `tests/br_balance.py` prints all of it.
- Ways (7.0.1): `src/game/brway.h`. `goTo` and `goCircle` ask `wayTo`; one A* at a time runs in `wayStep`, limited by squares looked at, not by
  the clock, so every machine finds the same way. `cellAt` says what a half-metre square is like and is remembered (`cells`); it must see what
  `ctPush` and `collide` do, or a bot is sent at something it cannot pass. `towerWay` still takes the stairs. The report's `ways`: found, none, cut
  short, squares, panes gone for, sills climbed, the longest slice in ms.
- Bots (5.0.2): their drops are spread (each aims at the reachable crate furthest from the others' aims); they fight
  only with a gun, or with fists against bare fists that hit them first, close; unarmed, someone in sight is kept
  away from (`fleeT`); hurt and outgunned, they break off; a crate or pick-up another bot nearer is going for is left
  to it (`claimed`). The dump's `botSpread` is the mean distance to the nearest other landing, downs by fists, downs
  in the first 90 s, steps fled.
- Server: `fogcityfury-server --royale|--domination [--players N] [--nobots] [--min N] [--lobby S] [--track N]
  [--fixedmode] [--nogauntlet]`, UDP 27019. Lobby votes: `BrMe::voteI`, `voteM`; tallied in `startMatch`.
- 6.2: `src/actors/laser.h` the sniper rifle's beam, a chest set alight (`lz::ignite`), the body blown up, bullet time (`lz::clock`, offline only) and its camera. `brwardens.h` sniper Wardens (offline only). `brcars.h` cars with health (`Veh::hp`), fire, blasts, knocks and people run over. Tests: `--chestme S`, `--killchest S`, `--carhurt S:D`, `FCF_BURN`, `FCF_BRWARDENS`, `FCF_ALLDARK`.
- 6.1: loot is in the buildings (`towerStock`, `BR_LOOT` 384 is all the network can number). Bots climb with `towerWay`, leave with `viaDoor`, snipe from `findNest`. Balance: `brGun` and `BR_BOT` in `src/actors/foot.h`, `gunFor` and the fog in `br.h`. Change a number, run `python3 tests/br_balance.py`, compare.
- 6.0: `gnt::findMaps` lists the built-in maps, then every loose one (`gauntlet/` where the game runs and beside it, beside your tracks, and duel maps beside the game). Online only the built-in ones are used.
- Tests: Pub Dick's `tests/br_tests.py` and `br_net_tests.py` pass against this build (run from that repository with
  the paths changed); they are not yet part of `tests/run_tests.py`.
