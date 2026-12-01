# Animation: clips for the people on foot (roadmap 3.7, groundwork)

Today every pose of a person on foot is worked out by code (`src/foot.h` `poseOf`) for a 10-bone body (`src/skin.h`).
This is the groundwork for clips instead: a library, a skeleton, a clip format with a tool that writes it, what the
360's shader can take, and the plan. **Nothing in the engine reads any of it yet.** What was measured is marked
*measured*; the rest is design.

Added by this stage (nothing existing was changed):

    tools/anim/get_ual.sh           fetches the library (pinned commit, checksums) into a new directory
    tools/anim/fcf_anim.py          the library's glTF -> src/anim_clips.h, and the checks below
    tools/anim/check_clips.cpp      reads the header back with its own C++, for fcf_anim.py --check-cpp
    tools/anim/palette_measure.py   the 360 shader measurements below, with the real xsc
    src/anim_clips.h                19 clips, 24.0 s, 100,878 bytes packed (included by nothing yet)

## The library

**Quaternius, Universal Animation Library, standard (free) version. CC0 1.0.** The author's pages say: "Free to use in
personal, educational and commercial projects. (CC0 License)"
([quaternius.com](https://quaternius.com/packs/universalanimationlibrary.html),
[itch.io](https://quaternius.itch.io/universal-animation-library)). The copy used is the glTF one kept at
[github.com/J-Ponzo/gltf-universal-animation-library](https://github.com/J-Ponzo/gltf-universal-animation-library)
(commit `e24c23c`, its `LICENSE` the CC0 1.0 text), because this machine reaches GitHub and not quaternius.com or
itch.io. The library itself (4 MB) is not in this repository; `src/anim_clips.h` is made from it.

Three things to know:

- **It is not motion capture.** It is animated by hand (keys at 24 a second, a planted foot moving back at an exactly
  even speed). No library that is both real mocap and CC0 was found that this machine can fetch: see the table.
- The free version has 45 clips. It has **no** strafe or backwards walk, no get-up, no throw, no rifle, no fall apart
  from `Jump_Loop`. The paid Pro version (same licence, by the pages above) is said to have locomotion in 8
  directions; it was not seen. `CREDITS.md` needs a row for the library when the engine starts to use it.
- Clips it has, of those wanted: idle, walk, jog, sprint, crouch idle and walk, jump start/loop/land, roll, pistol
  idle/aim (up, level, down)/shoot/reload, hit to chest and head, death. Also sword, punches, swim, sit, drive, push.

| Library | Licence | What it is | Fetchable here | Verdict |
| --- | --- | --- | --- | --- |
| Quaternius UAL 1 (standard) | CC0 1.0 (author's pages; the mirror's LICENSE) | hand-keyed, glTF/FBX, 53-bone Rigify skeleton, 45 clips | yes (GitHub mirror) | **used** |
| Quaternius UAL 2 | CC0 1.0 ([page](https://quaternius.com/packs/universalanimationlibrary2.html)) | 130+ clips: melee, parkour, zombie; same rig | no mirror found on GitHub | later, by hand |
| CMU mocap, cgspeed BVH conversion | not CC0. CMU: "You may include this data in commercially-sold products, but you may not resell this data directly, even in converted form"; the conversion's README: "CMU places no restrictions on the use of the original dataset" | real mocap, 2,548 BVH, raw (no loops, needs cleaning) | yes ([meshula/cmu-mocap](https://github.com/meshula/cmu-mocap), about 900 MB) | not committed: the no-resale line is a condition CC0 does not have |
| 100STYLE | CC BY 4.0 ([Zenodo](https://zenodo.org/record/8127870)) | real mocap, BVH, styled locomotion | no (Zenodo; the GitHub retarget repository holds tools, not the data) | usable with credit; not CC0 |
| LAFAN1 (Ubisoft) | CC BY-NC-ND 4.0 ([repository](https://github.com/ubisoft/ubisoft-laforge-animation-dataset)) | real mocap, BVH, has aiming, falls, get-ups | yes | **rejected**: non-commercial, no derivatives |
| Rokoko free packs | no licence named; "from passion project to commercial use"; nothing on redistribution ([page](https://www.rokoko.com/resources/rokoko-mocap-16-free-walk-and-run-cycle-animations)) | real mocap, FBX on the Mixamo skeleton, behind a sign-up form | no | rejected: unclear, and Mixamo's skeleton |
| Kenney animated characters | CC0 1.0 ([page](https://kenney-assets.itch.io/animated-characters-3)) | idle, run, a jump pose | no | too little |

For real mocap later (a get-up, a throw), CMU is the candidate, with its own notice kept beside it; `fcf_anim.py` has
no BVH reader yet.

## The skeleton

22 bones, a parent always before its children. Axes as `foot.h` and glTF: y up, z forward, and someone facing +z has
their **left** hand at +x. Metres; 1.80 m tall (the library's body is 1.829 m: everything is scaled by 0.984). At rest
(every turn none) the body stands in a T. The library's `root` is not a bone here: it is the person's own place and
heading. Its 30 finger bones are left out (the game's hands are gloves); what they carry rides the hand.

     0 hips          6 clavicle_l   10 clavicle_r   14 thigh_l   18 thigh_r
     1 spine1        7 upperarm_l   11 upperarm_r   15 shin_l    19 shin_r
     2 spine2        8 forearm_l    12 forearm_r    16 foot_l    20 foot_r
     3 chest         9 hand_l       13 hand_r       17 toe_l     21 toe_r
     4 neck   5 head

Parents: `-1, 0, 1, 2, 3, 4, 3, 6, 7, 8, 3, 10, 11, 12, 0, 14, 15, 16, 0, 18, 19, 20`. Lengths: thigh 0.394, shin 0.423,
ankle 0.087 above the toe joint, upper arm 0.270, forearm 0.268, hips 0.902 above the ground (`aclip::REST`). The
shader's palette should be **24**: the 22 and two spare (the gun, a prop). Today's body is another shape (thigh 0.45,
shoulders 0.26 out): the mesh in `skin.h` has to be rebuilt on this skeleton, not the clips bent to the old one.

## The clip format (`src/anim_clips.h`, namespace `aclip`)

- A clip: `frames` poses over `seconds`. 30 a second, near enough: a loop's frames are spread over its exact length
  (the jog is 28 frames in 0.9167 s), so play by phase. A loop does not repeat its first frame at the end.
- A pose: for each bone its turn from rest in its parent's frame, 48 bits (the largest of the quaternion's four left
  out, the other three 15 bits each), then the hips' position, three 16-bit numbers of 1/2048 m. 138 bytes a pose,
  4.2 KB a second. No keys are dropped and no still bones skipped yet: that would be the next saving.
- `speed`: for a loop walked on the spot, how fast the ground passes under the planted feet.
- `aclip::quat`, `mix`, `sample` (pose at a time, wrapping loops), `model` (joints in the model): plain floats, no
  engine types.

How a clip gets there: each library bone's turn from its rest pose, in the model, is given to the game bone of the
same place; the hips' position is scaled. A loop whose last key is not its first is closed (the difference taken out
little by little along the clip).

*Measured* by `fcf_anim.py`, from the packed numbers back (`python3 -I tools/anim/fcf_anim.py <gltf> -o src/anim_clips.h --check-cpp`):

| Clip | Frames | Seconds | Bytes | Loop closed by | Seam jolt | Speed m/s |
| --- | --- | --- | --- | --- | --- | --- |
| Idle_Loop | 75 | 2.500 | 10,350 | 3.3 mm | 0.99 | 0 |
| Walk_Loop | 40 | 1.333 | 5,520 | 0 | 0.93 | 1.04 |
| Jog_Fwd_Loop | 28 | 0.917 | 3,864 | 29.9 mm | 1.18 | 5.71 |
| Sprint_Loop | 20 | 0.667 | 2,760 | 4.1 mm | 0.42 | 8.46 |
| Crouch_Idle_Loop | 88 | 2.917 | 12,144 | 0.15 mm | 0.49 | 0 |
| Crouch_Fwd_Loop | 60 | 2.000 | 8,280 | 0 | 0.35 | 0.70 |
| Jump_Start / Jump_Loop / Jump_Land | 41 / 75 / 39 | 1.333 / 2.5 / 1.25 | 5,658 / 10,350 / 5,382 | - / 0 / - | - / 0.75 / - | |
| Roll | 45 | 1.458 | 6,210 | | | |
| Pistol_Idle_Loop | 50 | 1.667 | 6,900 | 0 | 0.93 | 0 |
| Pistol_Aim_Neutral / _Up / _Down | 1 each | (a pose) | 138 each | | | |
| Pistol_Shoot / Pistol_Reload | 20 / 51 | 0.625 / 1.667 | 2,760 / 7,038 | | | |
| Hit_Chest / Hit_Head / Death01 | 11 / 13 / 72 | 0.333 / 0.417 / 2.375 | 1,518 / 1,794 / 9,936 | | | |

(Seam jolt: the change of step over the loop's seam against the worst change of step inside the clip; 1 or less is as
smooth as the clip itself. All 45 clips: 66.6 s, 279,726 bytes.)

- **Bone lengths**: the library's own joints keep their lengths to 0.0006 mm through every clip (it moves no bone but
  the hips, and scales none: its scale tracks are 1 to 2e-6). The game skeleton's joints, before packing, are within
  0.002 mm of the library's (scaled). Packing moves a joint by at most 0.44 mm and a turn by 0.005 degrees.
- **The C++ in the header** reads all 16,082 joints back within 0.02 mm of the tool's, and keeps every bone's length
  between frames, before the start and past the end.
- **Feet in the walk**: the lower toe joint stays between 13.9 and 29.0 mm above the ground (15.0 at rest). The
  library's own body, bent by the packed clip, has its lowest point between 25 mm under the ground and 2 mm over it
  through the walk (the same as bent by the library's own bones, to 0.4 mm): the shoe dips 25 mm in the source. The
  sprint's dips 55 mm. Foot IK is to settle that.
- **Not verified**: nothing was looked at. No picture of any clip was drawn, so a clip that is numerically sound but
  looks wrong (a twisted wrist, a bad retarget of the shoulders onto another mesh) would not have been caught. The
  mesh check used the library's body, not the game's (which is not on this skeleton yet). Speeds are estimates from
  the toes. The closed jog now puts a toe 5.5 mm under the ground at one frame. `Jump_Loop` and `Death01` hang or lie
  below the origin (to 14 cm and 8 cm) and need placing by the code that plays them.

The clips' speeds against the game's: walk 1.04, jog 5.71 (`FOOT_RUN` 5.2), sprint 8.46 (`FOOT_SPRINT` 7.8), crouch
0.70 (`FOOT_CROUCH` **2.6**: the crouch walk would be played at 3.7 times its speed, which will not do; slow the
crouch, or find a crouch run).

## The 360's bone palette (*measured*)

`python3 tools/anim/palette_measure.py`: the 360's `WORLD_VS` with its skinning swapped, through glslang 15.1 and
xsdk's xsc (xsdk `9e6de98`). The first row is today's shader, byte for byte what the build makes. Registers of 64;
constants of 256.

| Skinning | Compiles | Registers | Constants | Texture fetches | Instructions | Bytes |
| --- | --- | --- | --- | --- | --- | --- |
| today: 10 bones, 30 rows, matched by comparing | yes | 16 | 87 | 0 | 285 | 7,344 |
| (a) 24 bones, 72 rows, by comparing | yes | 19 | 141 | 0 | 467 | 11,812 |
| (a) 32 bones, 96 rows, by comparing | yes | 21 | 173 | 0 | 571 | 14,360 |
| (b) 24 bones, quaternion + position (48), blended then applied | yes | 19 | 117 | 0 | 453 | 10,560 |
| (b) 24 bones, quaternion + position, each applied then blended | yes | 22 | 117 | 0 | 466 | 10,748 |
| (c) 24 bones from a texture, three rows a bone | yes | 16 | 51 | 6 | 175 | 4,836 |
| (c) 24 bones from a texture, quaternion + position | yes | 15 | 50 | 4 | 180 | 4,828 |
| (d) 24 bones, `vec4 uB[72]` indexed by the bone number | yes | 15 | 121 | 0 | 179 | 4,676 |

What it says:

- **Registers are not the limit.** 24 bones the present way is 19 of 64. Quaternions save constants (117 against
  141) and no registers.
- **The cost is length.** xsc flattens `if (uSkin > 0.5)`: there is no branch in the listing, so every vertex of every
  world program (ground, road, walls) runs the bone matching. By comparing, 24 bones is 467 instructions against
  today's 285.
- **This xsc does take uniform arrays** (d): it reads `c[20 + a0]` with the address register (`xsc.md`, "block array
  at a run-time index"). That is the shortest and does not grow with the bone count: shorter than today's shader.
- **It does take vertex texture fetch** with `textureLod` (c). But `xsc.md` ("Vertex textures") lists two precautions
  "neither checked on the console"; the engine's float textures on the 360 are 16-bit (so bones would have to be
  relative to the person, not the world); and the texture would be sent every frame.

**Recommendation: (d), 24 bones as `uniform vec4 uB[72]`, on the PC and the 360 alike**, once two things are checked
that were NOT checked here: that `xenon/transform.py`, `pack_shaders.py` and `gfx_xsdk.h`'s uniform table carry an
array (they were written for single uniforms), and that the indexed read draws right in Xenia and on a console (only
the compile was measured). If either fails, **(a) as now with 72 rows** works today with no new machinery, at the
cost of 182 more instructions on every world vertex; better then to give skinned bodies their own vertex program so
the world stops paying. (c) is for crowds drawn in one call, which this game does not need.

## Weight packing in `skin.h` for more than 16 bones

Now: `mat = material + 8*bone0 + 128*bone1 + 0.9*weight1`: bone0 has 4 bits (and `packable` allows 10). For 24 (up to
32) bones give bone0 five bits:

    mat = material + 8*bone0 + 256*bone1 + 0.9*weight1          (material 0..7, bones 0..31: at most 8191.9)
    shader: q = floor(aM + 0.00001); w = (aM - q)/0.9; b1 = floor(q/256.0); r = q - b1*256.0; b0 = floor(r/8.0); sM = r - b0*8.0;

A float holds it: at 8191 its step is 1/2048, so the weight keeps 1,800 steps. `GPU_NB` becomes 24, `packable` checks
`< GPU_NB`, `gpuDraw` sends 72 rows. Every variant in the table above was compiled with this unpacking. Two bones a
vertex stays: enough for this body.

## The blend tree (sized for this game)

One `Animator` a person: a few numbers, no graph editor. Each frame: sample, blend, IK, then bone matrices for
`skin::gpuDraw`.

1. **Locomotion, by speed.** One phase 0..1 for the legs, shared by Idle, Walk (1.04 m/s), Jog (5.71), Sprint (8.46):
   blend the two clips either side of the person's speed, advance the phase by speed over the blended stride length
   (each clip's `speed * seconds`), so feet do not slide. All three loops start with the left toe forward (seen in the
   data), the foot landing a little earlier in the faster ones: roughly in step, not exactly. Crouched: Crouch_Idle and Crouch_Fwd the same way.
2. **Direction.** The free library has forward only. Until strafes are had: turn the hips and legs towards the
   velocity (up to 45 degrees, the chest turned back), and play the phase backwards past 90 degrees. With the
   8-direction clips: a second blend by angle between neighbours, same phase.
3. **Upper body layer** (spine2 up: bones 2 to 13): Pistol_Idle, the three aim poses blended by pitch, Pistol_Shoot and
   Pistol_Reload as one-shots, a throw when there is one. A mask of weights per bone (spine2 0.3, chest 0.7, arms and
   head 1) so the legs' swing still shows in the trunk. Applied in the model, not the parent's frame, so the aim
   holds while the hips sway.
4. **One-shots over all bones**: Jump_Start, Jump_Loop while in the air, Jump_Land, Roll, Hit_Chest/Hit_Head (added
   on top, 0.1 s in and out), Death01. Cross-fades 0.15 s.
5. **Foot IK**, with `foot.h`'s `ik2` (two bones in a plane, the knee's range limited, as it does for the legs now):
   after the blend, for each foot whose toe the clip has within 3 cm of the ground, cast down for the road's height,
   move the ankle's target by the difference, solve thigh and shin with `ik2` in the leg's own plane (L1 the thigh's
   0.394, tip the shin's 0.423), turn the foot to the slope, and lower the hips by the larger shortfall. This also
   takes up the 25 to 55 mm the source's shoes dip.
6. **Hands**: `ik2` again (`ikArm` does it now) to put the left hand on a two-handed gun.
7. **Ragdoll, later**: the same 22 bones as capsules; on death the pose and its speeds are handed over, and
   Death01 is only the fallback (the 360).

Cost a person: 2 to 4 clips sampled (22 bones each), one blend, two `ik2`, 22 matrices: small beside the present
`poseOf`. The procedural poses stay behind a switch until the clips cover every state it has (slide, cheer, the
mech and vehicle seats have no clip).

## Open

- Nobody has seen a clip play. First engine step: a debug draw of `aclip::model`'s joints as lines.
- The array uniforms through the 360 pipeline, and on hardware (above).
- Strafes, backwards, get-up, throw, rifle: the Pro version, UAL 2, or CMU with its notice.
- The crouch speed.
- The body mesh on the new skeleton (who is weighted to the clavicles, the three spine bones, the toes).
