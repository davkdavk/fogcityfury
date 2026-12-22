# Textures on models (stage 3.3: groundwork)

Until now every model has its textures baked into vertex colours (`tools/blender/fcf_*.py`). Stage 3.3 keeps that as
the **Lean** tier (Xbox 360, low-end phones) and adds a **High** tier where the model keeps its real textures.
This is the converter, the header format and a checker. **Nothing in the game reads the new header yet.**

| File | What |
|---|---|
| `tools/blender/fcf_textured.py` | the converter (numpy DXT1/DXT5 encoder, mips, header writer) |
| `tools/blender/fcf_textured_blender.py` | its Blender half: `fcf_guns_blender.py`'s walk, plus a UV per corner |
| `src/data/model_guns_tex.h` | its output for all six guns of the CC0 guns pack (3.4: the rifle, sniper and grenade; 3.6.7: the pistol, SMG and shotgun too) |
| `tools/blender/check_tex.cpp` | standalone: decodes the DXT on the CPU, writes PNGs to look at |

    python3 -I tools/blender/fcf_textured.py "/path/to/Guns&Explosives" --only rifle,sniper,grenade
    g++ -std=c++17 -O2 -Isrc -o /tmp/check_tex tools/blender/check_tex.cpp && /tmp/check_tex rifle /tmp/rifle

Options: `--size 512` (base colour), `--nsize 256` (normal), `--mrsize 256` (metal/roughness), `--out`, `--ns`
(namespace), `--spec models.json` (other models: the same keys as the `GUNS` table), `--geo` (reuse the Blender
step's json). Without `--only` it converts all six guns of `model_guns.h`. Needs `bpy`, `numpy`, `pillow`.

## The header

    namespace texmodel {                       // shared types, guarded by FCF_TEXMODEL_TYPES
      struct Tex   { int w, h, mips, fmt, bytes; const char* b64; };      // fmt: DXT1 = 1, DXT5 = 5; w == 0: none
      struct Model { const char* name; int nv, ni;
                     const short* p;           // nv*3, /4000 m        (as model_guns.h)
                     const signed char* n;     // nv*3, /127           (as model_guns.h)
                     const unsigned char* c;   // nv*3, /255: the baked base colour, the Lean tier (as model_guns.h)
                     const unsigned short* uv; // nv*2, /65535; v = 0 is the TOP row of the picture
                     const unsigned short* idx;// ni, counter-clockwise triangles
                     float fx, fy, fz, muzzle; // the fore-end point and the muzzle's z (as model_guns.h)
                     Tex base, normal, mr; };
      mipDim(d, m)  mipBytes(tex, m)  mipOffset(tex, m)  unpack(tex, out)   // unpack: base64 -> tex.bytes bytes
    }
    namespace gun_models_tex { rifle, sniper, grenade;  all[] , count }

- **Geometry.** The same frame, decimation and quantisation as `model_guns.h`. A vertex is split where its UV
  differs, so `nv` is a little higher (rifle 5152 against 5075, sniper 2464 / 2325, grenade 1043 / 1029); `ni` is the
  same and every triangle corner has the same position, normal and colour as in `model_guns.h` (checked, see below).
- **Textures.** One UV layout per model, up to three textures on it, each with its full mip chain (down to 1x1),
  top mip first, DXT blocks row by row from the picture's top, base64 in 160-character string pieces.
  - `base`: DXT1. The PNG's values as they are (sRGB-encoded), the same values the vertex colours are baked from.
  - `normal`: DXT5 used as "DXT5nm": **x in alpha, y in green**, red and blue 0; `z = sqrt(1 - x*x - y*y)`.
    Green points the way the stored v grows (down the picture: the DirectX convention). OpenGL-style sources are
    turned over by the converter: it goes by the file name (`_Normal_DirectX`, `_Normal_OpenGL`), and for a plain
    `_Normal` by comparing against the `_Height` map (it prints the correlations).
  - `mr`: DXT1. **Green roughness, blue metallic** (glTF's order), red 0. Absent maps: roughness 255, metallic 0.
  - Mips are 2x2 box averages of the stored values (normals: averaged as vectors and made unit again).
- **Row order.** Rows are stored top first and v is 0 at the top. Hand the rows to `glCompressedTexImage2D` in the
  order stored and sample with the stored UV: no flip anywhere (the DDS / Direct3D convention, and it works as is in GL).
- **`FCF_TEX_LEAN`.** Defined before the include, the texture strings are left out and every `Tex` is zero. The
  geometry, with its UVs, stays. (Object size of the checker: 1.48 MB with textures, 0.25 MB with `FCF_TEX_LEAN`.)

### Sizes (measured)

Per gun, at the defaults: base 512x512 DXT1 10 mips 174,776 bytes; normal 256x256 DXT5 9 mips 87,408; mr 256x256
DXT1 9 mips 43,704. Total 305,888 bytes of DXT = about 426,000 characters of base64 in the header.

| Model | verts | indices | geometry text | texture text | top-mip PSNR base / normal / mr |
|---|---|---|---|---|---|
| rifle | 5152 | 14403 | 293,665 | 425,820 | 41.9 / 44.6 / 34.2 dB |
| sniper | 2464 | 8625 | 146,695 | 425,823 | 42.9 / 50.8 / 41.9 dB |
| grenade | 1043 | 3822 | 60,920 | 425,826 | 38.4 / 46.5 / 33.0 dB |

`src/data/model_guns_tex.h` is 1,782,598 bytes (`model_guns.h`, six guns without textures: 810,300). All six guns at
these sizes came to 3,609,612 bytes in a trial run; that is why only three are committed. Compiling the checker with
the header takes about 1.3 s (g++ -O2). (PSNR is against the downscaled picture, over the channels used.)

## Drawing it: what the main renderer has to do

**Vertices.** No layout change. `Vtx` (`src/base/base.h`, 48 bytes, `gfx::L_MESH`) already has `u, v`:

    m.add(V3(p)/4000, norm(V3(n)), V3(c)/255, uv[0]/65535.0f, uv[1]/65535.0f, mat);

`gunModelMB` (`src/actors/foot.h`) passes `0, 0` for u, v today; a twin of it reading `texmodel::Model` is all the mesh side
needs. Skinned meshes are unaffected: `skin::SV` carries `u, v` through, and bones stay packed in `mat`
(`material + 8*bone0 + 128*bone1 + 0.9*weight1`, material 0..7). So "this mesh is textured" should be a **uniform
per draw call**, not a new material number and not a new vertex attribute. No tangents are stored: there is no room
in `Vtx`, and the fragment shader can make them (below).

**Back end (`src/platform/gfx.h`, `src/platform/gfx_gl.h`).** `gfx::Fmt` has no compressed formats and `tex2D` uploads one level and
calls `glGenerateMipmap`. Needed: something like `texDXT(Tex&, fmt, w, h, mips, bytes, Sampler)` that calls
`glCompressedTexImage2D` once per mip (`GL_COMPRESSED_RGB_S3TC_DXT1_EXT` 0x83F0, `GL_COMPRESSED_RGBA_S3TC_DXT5_EXT`
0x83F3) with `mipOffset` / `mipBytes`, and `glCompressedTexImage2D` in `src/platform/glload.h` (it is not loaded today).
Sampler: linear, mips, clamp (every gun's UVs lie in 0..1), anisotropy as the video settings say. Where the driver
has no S3TC, decode to RGBA8 at load: `colourBlock`, `alphaBlock` and `decodeMip` in `check_tex.cpp` are that decoder.

**Which program.** Guns are drawn through `drawCars` -> `drawShowdown` -> `drawFighters`, so with the **`car`**
program (`VS_MESH` + `FS_COMMON` + `FS_CAR`) for the lit pass, material 0, and the `depth` program for shadows.
`VS_MESH` already passes `vUV`; `FS_DEPTH` needs nothing. So the High tier is an addition to `FS_CAR` only
(`FS_WORLD` too if a textured model is ever drawn with `world`).

**What the High fragment shader needs.** Three samplers and a switch. Units 0, 1, 2, 6, 7, 8, 9 are taken in the
scene passes (shadow, env, height, detail, noise, hash, car AO) and 3, 4, 5, 10 by the post passes; 11 to 13 look free
(from reading `gfx::bind` calls, not tried). A sketch, **not compiled or run**:

    uniform sampler2D uBase, uNrm, uMR; uniform float uTexOn;     // uTexOn 0: exactly today's shading
    ...
    vec3 albedo = vC; float rough = 0.6, metal = 0.0;
    if(uTexOn > 0.5){
      albedo = texture(uBase, vUV).rgb;
      vec2 xy = texture(uNrm, vUV).ag*2.0 - 1.0; vec3 tn = vec3(xy, sqrt(max(0.0, 1.0 - dot(xy, xy))));
      vec3 dp1 = dFdx(vP), dp2 = dFdy(vP); vec2 d1 = dFdx(vUV), d2 = dFdy(vUV);          // tangents from derivatives
      vec3 a = cross(dp2, n), b = cross(n, dp1); vec3 T = a*d1.x + b*d2.x, B = a*d1.y + b*d2.y;
      float s = inversesqrt(max(dot(T,T), dot(B,B))); n = normalize(T*s*tn.x + B*s*tn.y + n*tn.z);
      vec2 mr = texture(uMR, vUV).gb; rough = mr.x; metal = mr.y;
    }
    // then: diffuse albedo*(1-metal); F0 = mix(vec3(0.04), albedo, metal); the sun's highlight power and the
    // uEnv lod from rough (FS_CAR's are fixed today: pow 500 / 40, lod 0.4 / 1.3)

The derivative tangents work on mirrored UVs and on the mirrored (axis-swapped) meshes without a handedness flag;
`check_tex.cpp` does the same thing per triangle on the CPU. `n` must already be flipped for back faces. A model
without a normal or mr map (`w == 0`) binds a flat 1x1 texture instead (normal: alpha 128, green 128).

**Colour space.** The game lights `vC` as if it were linear and `tonemap()` applies `pow(1/2.2)` at the end, so the
baked colours are sRGB values used as linear ones. To make High match Lean, upload `base` as plain RGB (not an sRGB
format). Making both tiers properly linear is a separate decision (it changes how every model looks).

**Rule 7.** Any edit to `src/base/shaders.h` must pass `python3 tests/run_tests.py every_360_shader`, even though the 360
does not compile `FS_CAR` (it has its own `misc` program in `xenon/lean_shaders.py`). Leave the 360's shaders alone.

## The Lean fallback

Draw `p, n, c, idx` exactly as `gunModelMB` does today and ignore `uv` and the `Tex` fields. For the three converted
guns the result is the same triangle list as `model_guns.h` (same `ni`, every corner's position, normal and colour
equal), with 1.4 to 6 % more vertices. Build with `FCF_TEX_LEAN` on the 360 (and wherever High will never run) so
the texture text is not compiled in. Lean needs no shader change, which keeps to the 360 standard in
`xenon/PORT.md` ("Shaders and models on the 360").

## Memory (per gun at the default sizes; proposals, not measurements on devices)

| Platform | Tier | Graphics memory | In the executable |
|---|---|---|---|
| Linux / Windows (GL 3.3, S3TC) | High | 0.29 MiB DXT (base 171 KiB, normal 85 KiB, mr 43 KiB) | 0.41 MiB base64 |
| Browser, desktop (WebGL 2 with `WEBGL_compressed_texture_s3tc`) | High | 0.29 MiB | 0.41 MiB of wasm |
| Android / mobile browser without S3TC | High, decoded | 2.0 MiB as RGBA8 (base 1.33, normal 0.33, mr 0.33); base only: 1.33 MiB, or 0.67 as RGB565 | 0.41 MiB |
| Low-end phones | Lean | none | none with `FCF_TEX_LEAN` |
| Xbox 360 | Lean | none | none with `FCF_TEX_LEAN` |

Six guns on High: about 1.8 MiB of DXT and 2.4 MiB of executable; decoded to RGBA8, 12 MiB. The base64 text stays in
the executable after the textures are uploaded (it costs a third more than the bytes; hex, as `sounds_guns.h` uses,
would cost double). The unpacked bytes are needed only during the upload.

## Open questions

1. **How the tier is chosen.** A video setting, a build flag, or by what the driver offers (S3TC present, memory)?
   I found no tier setting in `src/game/settings.h`.
2. **Android and mobile browsers.** S3TC is mostly missing there. Decode to RGBA8 / RGB565 at load, add an ETC2
   encoder to the converter, or simply run Lean?
3. **Six guns or three, and where the bytes live.** All six at these sizes make a 3.6 MB header in the one translation
   unit. Smaller maps (`--size 256` quarters the base), fewer maps (base only), or a data file loaded at run time?
4. **Replace `model_guns.h`?** The new header's Lean data is the same picture with a few more vertices. One header
   would do for both tiers once all six guns are in it.
5. **The normal maps' green direction was not checked in a renderer.** It follows the file names and the height-map
   test: rifle and grenade are named `_Normal_DirectX`; the sniper's plain `_Normal` tested as DirectX (y -0.37, x
   -0.74); the grenade's own test was weak (y -0.03), so its name decided. In a trial run of the other guns the
   pistol's and SMG's plain `_Normal` tested as OpenGL and were turned over. If bumps look pressed in under a moving
   light, set `"normal_dx"` for that model in the table.
6. **DXT5nm or BC5.** GL 3.3 has RGTC2 in core and the 360 has DXN; both give better normals than DXT5nm at the same
   size. WebGL needs `EXT_texture_compression_rgtc` for it.
7. **The 360, if it ever gets textures.** Its DXT upload path (byte order of the 16-bit words, tiling) is not looked
   at here; `gfx_xsdk.h` keeps ten texture slots (units 0 to 9), most of them in use.
8. **Linear colour** (see "Colour space"): keep matching Lean, or go sRGB-correct on High?
9. **The lighting model for roughness and metal** in `FS_CAR` is only sketched above; its look against the cars'
   paint materials needs tuning by eye.
10. **Other models** (cars, fighters, the eyeball, Ronin) have their own `fcf_*.py` scripts with other frames and
    part lists. `fcf_textured.py --spec` covers single-atlas models walked the way the guns are; the others need
    their walk moved over. A source with several materials needs its atlases merged first (not done here).
11. **Encoder quality.** Main-axis endpoints plus one least-squares pass, no perceptual weighting, no dithering:
    fine at these PSNRs, but the roughness maps are noisy and score lowest (33 to 34 dB on two guns).

## What was checked

- `check_tex.cpp` on rifle, sniper and grenade: indices in range, no unused vertices, base64 length and mip sizes
  add up; every mip of the base decodes to the same average colour (so the mip offsets are right).
- Looked at: the atlases with the UV wireframe over them (islands sit on the painted parts), and the software-drawn
  side views (textured row shows the wood, the metal wear and the grenade's lettering in the right places, the same
  from both sides; the normal-mapped row shows the magazine ribs).
- The Lean data against `model_guns.h`, corner by corner: no differences for the three guns.
- The header compiles with g++, clang++ and MinGW g++ (syntax check), with and without `FCF_TEX_LEAN`.
- **Not checked:** any GPU upload or GLSL; the game build with the header included; the 360; S3TC-less devices;
  the normal maps' green direction by eye.

## In the game (3.4)

- `settings.h`: `optDetail` (the VIDEO page's DETAIL row, the settings line `detail`, `--detail N`) and `detailHigh()`.
  The 360, phones and the web define `FCF_TEX_LEAN`: the texture data is not compiled in and `detailHigh()` is false.
- `foot.h` `gtex`: on High each texture's top level is unpacked (DXT1 / DXT5 to RGBA8, so no S3TC support is asked
  of the driver) and uploaded with mips the card makes; bound on units 11 (base), 12 (normal), 13 (roughness, metal)
  just before the gun is drawn. `gunTexMB` builds the mesh with its UVs and material 6.
- `shaders.h` `FS_CAR`, under `FCF_TEXMAT` (defined in game.cpp where the textures exist): material 6 takes its colour,
  normal, roughness and metal from the maps. No tangents are stored: the normal map's frame comes from the screen
  derivatives of the position and the UV. The header's own mips (item above) are not used yet.
- Checked by eye on the PC build (the AK and the sniper in hand: wood and worn metal in the right places) and by
  the test `render_high_detail_puts_textures_on_the_guns`. Not checked: Windows drivers, the normal map's green
  direction against a reference renderer, the grenade up close (it uses the same path).
