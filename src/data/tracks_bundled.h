// tracks_bundled.h - 2.9.9.21 the tracks that come with the game (copies of tracks/*.fcft): put in the player's own
// tracks folder the first time the game runs, so they're on the track screen with no copying by hand. A marker file
// says it's been done, so one the player deletes stays deleted. Keep in step with tracks/ (test bundled_tracks_match).
#pragma once
struct BundledTrack { const char* file; const char* text; };
static const BundledTrack BUNDLED[] = {
    { "dust-bowl.fcft", R"FCFT(fcft 1
name    DUST BOWL
sub     THE DESERT - RUINS, CACTI AND DUST DEVILS
seed    91
land    base 9  noise 3.2  radius 700  city 0.47
sky     top 0.16 0.38 0.72  horizon 0.86 0.74 0.56  fog 0.00055
sun     dir 0.30 0.80 0.52  colour 3.0 2.55 1.95
night   0
song    2
weather clear
theme   desert
waves   0.6
wardens 2
road    -450 -150  -380 -400  -184.878 -463.097  52.8337 -422.768  180 -460  380 -400 
road    460 -150  440 180  300 420  -1.12756 275.476  -267.003 288.429  -440 180 
hill    1.42796 -486.097 -40 150
hill    350 230 26 95
hill    -290 210 18 85
hill    -470 -260 12 40
hill    3.05677 178.61 30 120
hill    600.179 -56.0606 40 70
hill    -150 -150 14 60
hill    200 -100 10 70
branch  0.7107 0.9507
)FCFT" },
    { "frostbite.fcft", R"FCFT(fcft 1
name    FROSTBITE
sub     THE ICE - SNOW, A FROZEN CHANNEL AND POLAR BEARS
seed    101
land    base 8  noise 2.6  radius 600  city 0.46
sky     top 0.30 0.48 0.78  horizon 0.80 0.86 0.92  fog 0.0009
sun     dir -0.44 0.52 -0.57  colour 2.5 2.45 2.4
night   0
song    8
weather clear
theme   ice
waves   0.25
road    540 175  560 320  520 470  400 560  270 560  180 470 
road    120 346  -35 191  -191 35  -346 -120  -540 -175  -560 -320 
road    -520 -470  -400 -560  -270 -560  -180 -470  -120 -346  35 -191 
road    191 -35  346 120 
hill    -349.423 -367.553 56 110
hill    340.002 262.02 60 110
branch  0.0768562 0.201856 
branch  0.520592 0.689095 
tunnel  0.2494 0.4408  depth 19  glass 0.2877 0.4025
tunnel  0.7494 0.9408  depth 19  glass 0.7877 0.9025
island  -330 -330 320
island  330 330 320
wardens 2
)FCFT" },
    { "marine-mayhem.fcft", R"FCFT(fcft 1
name    MARINE MAYHEM
sub     JETSKIS - ROUND THE BAY, THROUGH THE NARROWS
seed    131
land    base 7  noise 2.2  radius 600  city 0.50
sky     top 0.05 0.28 0.62  horizon 0.55 0.74 0.86  fog 0.0007
sun     dir -0.30 0.62 0.45  colour 2.8 2.5 2.1
night   0
song    6
weather clear
waves   0.8
road    12 -170  110 -60  250 -60  330 -200  350 -410  250 -570 
road    100 -600  12 -540  12 -380 
hill    0 820 36 160
hill    -150 -380 20 60
hill    165 -380 16 55
island  0 800 680
island  -420 0 200
island  520 0 160
island  -150 -380 140
island  165 -380 135
wardens 0
water
)FCFT" },   // 3.6.10.36 the jetski race
    { "storm-point.fcft", R"FCFT(fcft 1
name    STORM POINT
sub     OPEN SEA - BIG SWELLS ROUND THE HEADLAND
seed    211
land    base 8  noise 2.6  radius 380  city 0.70
sky     top 0.22 0.27 0.34  horizon 0.52 0.56 0.60  fog 0.0011
sun     dir -0.50 0.35 0.30  colour 1.6 1.55 1.5
night   0
song    7
weather storm
waves   2.4
road    0 -235  165 -190  260 -30  235 150  100 260  -80 280  -240 210  -280 30  -210 -165
island  0 0 150
island  -210 190 55
islet  190 210  radius 18  lighthouse
sea     default fast
sea  0 -235  radius 65  calm
jump    0.15 0  length 16  height 3.5  depth 0.3
jump    0.40 0  length 16  height 3.5  depth 0.3
jump    0.65 0  length 16  height 3.5  depth 0.3
jump    0.88 0  length 16  height 3.5  depth 0.3
wardens 0
water
)FCFT" },   // 4.4 jetski: open sea, big swells round a headland
    { "coral-lagoon.fcft", R"FCFT(fcft 1
name    CORAL LAGOON
sub     SHALLOW LAGOON - SANDBARS, REEFS AND ISLETS
seed    307
land    base 5  noise 1.2  radius 380  city 0.75
sky     top 0.10 0.42 0.78  horizon 0.70 0.86 0.92  fog 0.0005
sun     dir 0.25 0.80 0.30  colour 3.0 2.8 2.4
night   0
song    6
weather clear
waves   0.4
road    0 -204  150 -245  204 -102  224 82  136 218  -27 204  -170 177  -245 41  -177 -122  -102 -224
island  0 0 156
island  -245 -204 61
island  258 -177 54
island  0 292 68
islet  82 -286  radius 14  lighthouse
islet  -286 102  radius 12
sea     default calm
sea  204 82  radius 82  swell
shoal  177 -204  length 54  angle 40  width 14  depth 0.4  sandbar
shoal  -224 -82  length 61  angle 100  width 18  depth 1.2  reef
shoal  68 204  length 41  angle 0  width 12  depth 0.3  sandbar
jump    0.10 0  length 12  height 2.5  depth 0.3
jump    0.35 6  length 12  height 2.5  depth 0.3
jump    0.60 -6  length 12  height 2.5  depth 0.3
jump    0.82 0  length 12  height 2.5  depth 0.3
wardens 0
water
)FCFT" },   // 4.4 jetski: a shallow lagoon: sandbars, reefs, islets
    { "harbour-dash.fcft", R"FCFT(fcft 1
name    HARBOUR DASH
sub     AFTER DARK - CANALS THROUGH THE CITY
seed    419
land    base 9  noise 1.5  radius 380  city 0.25
sky     top 0.02 0.03 0.08  horizon 0.12 0.10 0.18  fog 0.0009
sun     dir -0.30 0.50 0.40  colour 0.35 0.40 0.60
night   1
song    3
weather clear
waves   0.3
road    0 -252  156 -216  228 -72  180 72  72 120  36 252  -120 228  -192 96  -120 -24  -216 -156  -108 -252
channel 3 8
channel 6 8
channel 9 9
sea     default calm
jump    0.22 0  length 12  height 2.5  depth 0.3
jump    0.55 0  length 12  height 2.5  depth 0.3
wardens 0
water
)FCFT" },   // 4.4 jetski: after dark: canals through the city
};
