#!/usr/bin/env python3
"""gen_shaders.py [OUT.h] [--bin GLBUILD] [--dumps DIR] [--keep DIR] - 5.1 the Vulkan renderer's shaders (docs/VULKAN.md section 2).

1. Runs the GL build headless (Xvfb on DISPLAY=:78, started if missing) with FCF_DUMP_PROGS over enough runs to see
   every program the game makes (or reads the dumps already in --dumps DIR). The GL build must be made with the ray
   tracer (-DFCF_RT, `make fogcityfury-glrt`), as the Vulkan build is: FS_COMMON differs with FCF_RT, and so do the keys.
   A dump makes the ray tracer's G-buffer program (gbuf) even where this machine cannot trace.
2. Rewrites each program for Vulkan: the stages are preprocessed as the GL 4.5 path compiles them (#version 450,
   FCF_GLAPI, FCF_GL4, FCF_VULKAN), every loose non-sampler uniform goes into one std140 block U (set 0, binding 0),
   samplers to bindings 1 + k, then images; in/out get locations; gl_VertexID -> gl_VertexIndex; the depth remap is
   appended to the last vertex-processing stage's main (and put before each of its returns).
3. Compiles every stage with glslangValidator -V --target-env vulkan1.2, checks it with spirv-val (when there), and
   writes OUT.h (default src/data/vk_shaders.h) in the vksh format. --keep DIR leaves the rewritten GLSL there.
"""
import glob, json, os, re, shutil, subprocess, sys, tempfile, time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BIN = os.path.join(ROOT, "fogcityfury-glrt")
DISPLAY = ":78"
HEAD = "#version 450\n#define FCF_GLAPI 1\n#define FCF_GL4 1\n#define FCF_VULKAN 1\n"
REMAP = "gl_Position.z = (gl_Position.z + gl_Position.w) * 0.5;"

# ---------------------------------------------------------------------------------------------------------- collection
def runs(qdir):
    """The runs that between them make every program: boot makes most (both detail levels, every track, the title);
    the Quake 2 programs (q2, q2mon) are made when a level is drawn; the water's compute on HIGH as the sea is drawn."""
    shot = ["--nosave", "--size", "320", "180", "--shot", os.path.join(qdir, "shot.bmp")]
    r = [["--detail", "1", "--track", str(t), "--state", "3", "--frames", "2"] for t in range(7)]
    r += [["--detail", "0", "--track", "0", "--state", "3", "--frames", "2"], ["--detail", "1", "--state", "0", "--frames", "2"]]
    r.append(["--detail", "1", "--track", "0", "--state", "3", "--press", "0.05:G", "--q2", qdir, "--q2map", "fight", "--q2go", "--frames", "120"])
    if glob.glob(os.path.join(ROOT, "gauntlet", "*.bsp")):
        r.append(["--detail", "1", "--br", "--brtrack", "0", "--gauntlet", "2", "--gauntletmap", "0", "--frames", "30"])
    return [shot + a for a in r]

def collect(dumps):
    if not os.path.exists(BIN): sys.exit("gen_shaders: build %s first (make fogcityfury-glrt)" % BIN)
    xv = None
    if not os.path.exists("/tmp/.X11-unix/X" + DISPLAY[1:]):   # (an X server on :78 already: used as it is)
        xv = subprocess.Popen(["Xvfb", DISPLAY, "-screen", "0", "1280x720x24"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); time.sleep(2)
    qdir = tempfile.mkdtemp(prefix="fcf_vkq2_")
    try:
        subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "make_q2_test.py"), qdir], check=True, capture_output=True)
        env = dict(os.environ, DISPLAY=DISPLAY, FCF_DUMP_PROGS=dumps)
        for a in runs(qdir):
            t0 = time.time(); before = len(os.listdir(dumps))
            try: p = subprocess.run([BIN] + a, cwd=ROOT, env=env, capture_output=True, timeout=600); rc = p.returncode
            except subprocess.TimeoutExpired: rc = "timeout"
            print("  run %-70s rc %s, %d new, %.0f s" % (" ".join(a[6:])[:70], rc, len(os.listdir(dumps)) - before, time.time() - t0), flush=True)
    finally:
        shutil.rmtree(qdir, ignore_errors=True)
        if xv: xv.terminate(); xv.wait()

# ----------------------------------------------------------------------------------------------------------- parsing
UTYPES = {"float": (0, 4, 4, 1), "vec2": (1, 8, 8, 1), "vec3": (2, 12, 16, 1), "vec4": (3, 16, 16, 1), "int": (4, 4, 4, 1),
          "ivec2": (5, 8, 8, 1), "mat4": (6, 64, 16, 4), "mat3": (7, 48, 16, 3)}   # type: (UType, size, alignment, locations)
STYPES = {"sampler2D": 0, "samplerCube": 1, "sampler2DShadow": 2, "sampler2DArray": 3, "usampler2D": 4, "image2D": 5}
STAGE_BIT = {"vert": 1, "frag": 2, "tesc": 4, "tese": 4, "comp": 8}
QUALS = {"flat", "smooth", "noperspective", "centroid", "sample", "patch", "readonly", "writeonly", "coherent", "volatile", "restrict",
         "highp", "mediump", "lowp", "invariant", "precise"}

def preprocess(stage, src):
    with tempfile.TemporaryDirectory() as d:
        f = os.path.join(d, "s." + stage); open(f, "w").write(HEAD + src)
        p = subprocess.run(["glslangValidator", "-E", f], capture_output=True, text=True)
        if p.returncode: sys.exit("preprocess failed (%s):\n%s" % (stage, p.stdout + p.stderr))
        return re.sub(r"^\s*#version[^\n]*\n", "", p.stdout, count=1)

def statements(t):
    """The top-level statements: (text, is_declaration). A function definition ends at its closing brace."""
    out, i, start, depth, par = [], 0, 0, 0, 0
    while i < len(t):
        c = t[i]
        if c == "(": par += 1
        elif c == ")": par -= 1
        elif c == "{": depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and par == 0:
                j = i + 1
                if re.match(r"\s*;", t[j:]): j = t.index(";", j) + 1   # (a struct or block: ends at its ;)
                out.append(t[start:j]); start = i = j; continue
        elif c == ";" and depth == 0 and par == 0:
            out.append(t[start:i + 1]); start = i + 1
        elif c == "#" and depth == 0 and t[start:i].strip() == "":   # (a directive the preprocessor left: #extension)
            j = t.find("\n", i); j = len(t) if j < 0 else j; out.append(t[start:j + 1]); start = i = j + 1; continue
        i += 1
    if t[start:].strip(): out.append(t[start:])
    return out

def split_top(s, sep=","):
    parts, d, cur = [], 0, ""
    for c in s:
        if c in "([": d += 1
        elif c in ")]": d -= 1
        if c == sep and d == 0: parts.append(cur); cur = ""
        else: cur += c
    parts.append(cur); return [p.strip() for p in parts]

DECL = re.compile(r"^\s*(?:layout\s*\((?P<lay>[^)]*)\)\s*)?(?P<quals>(?:\w+\s+)*?)(?P<io>uniform|in|out)\s+(?P<rest>.*?);\s*$", re.S)

def parse_decl(s):
    """A global uniform/in/out declaration: (layout, qualifiers, io, type, [(name, array suffix)]), or None."""
    m = DECL.match(s)
    if not m or "{" in s: return None
    quals = m.group("quals").split()
    if any(q not in QUALS for q in quals): return None
    rest = m.group("rest").split()
    while rest and rest[0] in QUALS: quals.append(rest.pop(0))
    if len(rest) < 2: return None   # (layout(...) in; : the tessellation / compute layout, kept as it is)
    typ = rest[0]; decls = []
    for d in split_top(" ".join(rest[1:])):
        dm = re.match(r"^(\w+)\s*(\[[^\]]*\])?$", d)
        if not dm: sys.exit("cannot parse declarator %r in %r" % (d, s))
        decls.append((dm.group(1), dm.group(2) or ""))
    return m.group("lay"), quals, m.group("io"), typ, decls

def arrlen(suf):
    if not suf: return 1
    v = suf[1:-1].strip()
    if v == "": return 0   # (unsized: a tessellation stage's per-vertex array)
    if not v.isdigit(): sys.exit("array size %r is not a number" % v)
    return int(v)

# ----------------------------------------------------------------------------------------------------------- rewrite
def stages_of(d):
    s = d["sources"]
    def cat(a, b):   # (gfx_gl.h compile(): the version line is dropped from whichever part starts with it)
        v = "#version 330 core"
        if a.startswith(v): a = a[len(v):]
        elif b.startswith(v): b = b[len(v):]
        return a + b
    if d["kind"] == "prog": return [("vert", cat(s[0], "")), ("frag", cat(s[1], s[2]))]
    if d["kind"] == "tess": return [("vert", cat(s[0], "")), ("tesc", cat(s[1], "")), ("tese", cat(s[2], "")), ("frag", cat(s[3], s[4]))]
    return [("comp", cat(s[0], ""))]

def nice_name(d):
    if d["kind"] == "tess":
        if "FCF_TEXMAT" in d["sources"][4][:200]: return "car_t"
        if "FCF_WSIM" in d["sources"][4][:200]: return "water_t"
        return "tess_" + d["key"][:8]
    if d["kind"] == "compute": return "water_sim" if "uShiftCur" in d["sources"][0] else "compute_" + d["key"][:8]
    return d["name"]

def remap_main(body):
    m = re.search(r"\bvoid\s+main\s*\(\s*(?:void)?\s*\)\s*\{", body)
    if not m: sys.exit("no main()")
    i, depth = m.end(), 1
    while depth:
        depth += {"{": 1, "}": -1}.get(body[i], 0); i += 1
    inner = body[m.end():i - 1]
    inner = re.sub(r"\breturn\s*;", "{ " + REMAP + " return; }", inner)
    return body[:m.end()] + inner + "\n  " + REMAP + "\n}" + body[i:]

def rewrite(d):
    st = stages_of(d)
    pre = [(k, preprocess(k, src)) for k, src in st]
    members, samplers, images = {}, {}, {}   # name -> info, in order of first appearance
    blockStages = 0; parsed = []
    for k, t in pre:
        items = []
        for s in statements(t):
            dc = parse_decl(s)
            if dc and dc[2] == "uniform":
                lay, quals, io, typ, decls = dc
                for n, suf in decls:
                    if typ in STYPES:
                        tab = images if typ.startswith("image") else samplers
                        if n in tab and tab[n]["type"] != typ: sys.exit("%s: %s declared as two types" % (d["name"], n))
                        e = tab.setdefault(n, {"type": typ, "stages": 0, "lay": lay, "quals": quals}); e["stages"] |= STAGE_BIT[k]
                        if suf: sys.exit("%s: sampler array %s not supported" % (d["name"], n))
                    else:
                        if typ not in UTYPES: sys.exit("%s: uniform %s of type %s not in vksh::UType" % (d["name"], n, typ))
                        if n in members and (members[n]["type"], members[n]["count"]) != (typ, arrlen(suf)): sys.exit("%s: %s declared twice differently" % (d["name"], n))
                        members.setdefault(n, {"type": typ, "count": arrlen(suf), "suf": suf}); blockStages |= STAGE_BIT[k]
                items.append(("uniform", dc))
            elif dc: items.append(("io", dc))
            else: items.append(("text", s))
        parsed.append((k, items))
    # std140
    off = 0
    for n, m in members.items():
        _, size, align, _ = UTYPES[m["type"]]
        if m["count"] > 1 or m["suf"]:
            stride = (size + 15) // 16 * 16; off = (off + 15) // 16 * 16; m["off"], m["stride"] = off, stride; off += stride * m["count"]
        else:
            off = (off + align - 1) // align * align; m["off"], m["stride"] = off, 0; off += size
    blockSize = (off + 15) // 16 * 16 if members else 0
    if blockSize > 16384: sys.exit("%s: U is %d bytes, over Vulkan's guaranteed 16 KB" % (d["name"], blockSize))
    smpl = list(samplers.items()) + list(images.items())
    for i, (n, e) in enumerate(smpl): e["binding"] = 1 + i
    block = ""
    if members:
        block = "layout(std140, set = 0, binding = 0) uniform U {\n" + "".join("    layout(offset = %d) %s %s%s;\n" % (m["off"], m["type"], n, m["suf"]) for n, m in members.items()) + "};\n"
    # varyings: each interface numbered in the order the producing stage declares its outputs
    locs = {}   # (stage index, name) -> location for in/out
    layout = -1; vins = {}
    for si, (k, items) in enumerate(parsed):
        nxt = 0
        for kind, dc in items:
            if kind != "io": continue
            lay, quals, io, typ, decls = dc
            for n, suf in decls:
                if k == "vert" and io == "in":
                    lm = re.search(r"location\s*=\s*(\d+)", lay or "")
                    if not lm: sys.exit("%s: vertex input %s has no location" % (d["name"], n))
                    vins[n] = (typ, int(lm.group(1)))
                    continue
                if lay and "location" in lay: continue
                if k == "frag" and io == "out":   # (outputs main itself writes first: FS_COMMON's oCol, written only in a function FS_VOLFOG's main never calls, goes after FS_VOLFOG's oF, as GL's linker, dropping oCol, gave oF location 0)
                    if not re.search(r"\b%s\b" % re.escape(n), main_body("".join(t for kk, t in items if kk == "text"))): locs[(si, n)] = 1000 + nxt; nxt += 1; continue
                    locs[(si, n)] = nxt; nxt += 1; continue
                if k == "comp": continue
                if io == "out":
                    locs[(si, n)] = nxt; nxt += UTYPES.get(typ, (0, 0, 0, 1))[3] * max(1, arrlen(suf) if k != "tesc" else 1)
    for si, (k, items) in enumerate(parsed):   # frag outputs: the written ones 0, 1, ...; the unwritten after them
        if k != "frag": continue
        outs = sorted([(l, n) for (s2, n), l in locs.items() if s2 == si])
        used = [n for l, n in outs if l < 1000]; unused = [n for l, n in outs if l >= 1000]
        for i, n in enumerate(used + unused): locs[(si, n)] = i
    for si, (k, items) in enumerate(parsed):
        if si == 0: continue
        extra = max([v + 1 for (s2, _), v in locs.items() if s2 == si - 1] + [0])
        for kind, dc in items:
            if kind != "io" or dc[2] != "in" or (dc[0] and "location" in dc[0]): continue
            for n, suf in dc[4]:
                if (si - 1, n) in locs: locs[(si, "in:" + n)] = locs[(si - 1, n)]
                else:
                    print("  warning: %s %s reads %s, which %s does not write" % (d["name"], k, n, parsed[si - 1][0])); locs[(si, "in:" + n)] = extra; extra += 1
    if vins:
        names = {n: (t, l) for n, (t, l) in vins.items()}
        if any(t == "vec2" and l == 0 for t, l in names.values()): layout = 2
        elif any(l == 2 and t == "vec4" for t, l in names.values()) or "aMisc" in names: layout = 1
        else: layout = 0
        lim = {0: 4, 1: 3, 2: 2}[layout]
        if any(l > lim for t, l in names.values()): sys.exit("%s: vertex input location past the layout's" % d["name"])
    # emit
    out = {}
    last_vtx = [k for k, _ in parsed if k in ("vert", "tese")][-1:] or [None]
    for si, (k, items) in enumerate(parsed):
        body = []
        for kind, dc in items:
            if kind == "text": body.append(dc); continue
            lay, quals, io, typ, decls = dc
            if kind == "uniform":
                for n, suf in decls:
                    if typ in STYPES and n in samplers:
                        body.append("\nlayout(set = 0, binding = %d) uniform %s %s;" % (samplers[n]["binding"], typ, n))
                    elif typ in STYPES:
                        fmt = [x.strip() for x in (lay or "").split(",") if x.strip() and not x.strip().startswith("binding")]
                        body.append("\nlayout(%s) uniform %s %s %s;" % (", ".join(fmt + ["set = 0", "binding = %d" % images[n]["binding"]]), " ".join(quals), typ, n))
                continue
            for n, suf in decls:
                if lay and "location" in lay: l = None
                elif k == "vert" and io == "in": l = None
                elif k == "comp": l = None
                else: l = locs[(si, n)] if io == "out" else locs[(si, "in:" + n)]
                lays = ([lay] if lay else []) + (["location = %d" % l] if l is not None else [])
                body.append("\n%s%s%s %s %s%s;" % ("layout(%s) " % ", ".join(lays) if lays else "", " ".join(quals) + " " if quals else "", io, typ, n, suf))
        t = "".join(body)
        t = re.sub(r"\bgl_VertexID\b", "gl_VertexIndex", t); t = re.sub(r"\bgl_InstanceID\b", "gl_InstanceIndex", t)
        if k == last_vtx[0]: t = remap_main(t)
        exts = "".join(l + "\n" for l in t.splitlines() if l.strip().startswith("#extension"))
        t = "\n".join(l for l in t.splitlines() if not l.strip().startswith("#extension"))
        out[k] = HEAD + exts + block + t + "\n"
    uni = [(n, m["off"], UTYPES[m["type"]][0], m["count"], m["stride"]) for n, m in members.items()]
    smp = [(n, e["binding"], STYPES[e["type"]], e["stages"]) for n, e in smpl]
    return {"key": d["key"], "name": nice_name(d), "layout": layout, "glsl": out, "blockSize": blockSize,
            "blockStages": blockStages if members else 0, "uni": uni, "smp": smp}

# ----------------------------------------------------------------------------------------------------------- compile
def compile_all(progs, keep):
    work = tempfile.mkdtemp(prefix="fcf_vksh_")
    val = shutil.which("spirv-val")
    try:
        for p in progs:
            p["spv"] = {}
            for k, src in p["glsl"].items():
                f = os.path.join(work, "%s_%s.%s" % (p["name"], p["key"], k)); open(f, "w").write(src)
                if keep: os.makedirs(keep, exist_ok=True); shutil.copy(f, keep)
                o = f + ".spv"
                r = subprocess.run(["glslangValidator", "-V", "--target-env", "vulkan1.2", "-o", o, f], capture_output=True, text=True)
                if r.returncode: sys.exit("%s (%s) did not compile:\n%s" % (p["name"], k, r.stdout[-3000:] + r.stderr[-1000:]))
                if val:
                    v = subprocess.run([val, "--target-env", "vulkan1.2", o], capture_output=True, text=True)
                    if v.returncode: sys.exit("%s (%s): spirv-val:\n%s" % (p["name"], k, v.stdout + v.stderr))
                data = open(o, "rb").read()
                p["spv"][k] = [int.from_bytes(data[i:i + 4], "little") for i in range(0, len(data), 4)]
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return bool(val)

def cid(s): return re.sub(r"\W", "_", s)

def write_header(path, progs):
    L = ["// vk_shaders.h - generated by `make vk-shaders` (tools/vk/gen_shaders.py) from the programs the GL build makes",
         "// (FCF_DUMP_PROGS). Do not edit. The format is docs/VULKAN.md section 2.", "#pragma once", "#include <cstdint>", "",
         "namespace vksh {",
         "enum UType : uint8_t { T_FLOAT, T_VEC2, T_VEC3, T_VEC4, T_INT, T_IVEC2, T_MAT4, T_MAT3 };",
         "enum SKind : uint8_t { S_2D, S_CUBE, S_2D_SHADOW, S_2D_ARRAY, S_U2D, S_IMAGE2D };",
         "struct Uni { const char* name; uint16_t off; uint8_t type; uint16_t count; uint16_t stride; };   // std140 offset in U; count 1 or the array length; stride: the array's std140 stride",
         "struct Smp { const char* name; uint8_t binding; uint8_t kind; uint8_t stages; };                 // stages: 1 vertex, 2 fragment, 4 tess, 8 compute",
         "struct Stage { const uint32_t* code; uint32_t words; };",
         "struct ProgDesc {",
         "    uint64_t key; const char* name; int8_t layout;   // layout: 0 L_MESH, 1 L_PART, 2 L_UI, -1 none (drawFull)",
         "    Stage vs, tcs, tes, fs, cs;                       // words 0: absent",
         "    uint16_t blockSize; uint8_t blockStages;          // U's size in bytes (0: no block); which stages read it",
         "    const Uni* uni; uint16_t nUni; const Smp* smp; uint8_t nSmp;",
         "};", ""]
    rows = []
    for p in progs:
        base = "%s_%s" % (cid(p["name"]), p["key"][:8])
        st = {}
        for k in ("vert", "tesc", "tese", "frag", "comp"):
            if k not in p["spv"]: st[k] = "{ nullptr, 0 }"; continue
            w = p["spv"][k]; nm = "SPV_%s_%s" % (base, k)
            L.append("static const uint32_t %s[%d] = {" % (nm, len(w)))
            for i in range(0, len(w), 8): L.append("    " + ", ".join("0x%08xu" % x for x in w[i:i + 8]) + ",")
            L.append("};"); st[k] = "{ %s, %d }" % (nm, len(w))
        un = sm = "nullptr"
        if p["uni"]:
            un = "UNI_" + base
            L.append("static const Uni %s[] = {" % un)
            L += ['    { "%s", %d, %d, %d, %d },' % u for u in p["uni"]]
            L.append("};")
        if p["smp"]:
            sm = "SMP_" + base
            L.append("static const Smp %s[] = {" % sm)
            L += ['    { "%s", %d, %d, %d },' % s for s in p["smp"]]
            L.append("};")
        L.append("")
        rows.append('    { 0x%sull, "%s", %d, %s, %s, %s, %s, %s, %d, %d, %s, %d, %s, %d },' % (
            p["key"], p["name"], p["layout"], st["vert"], st["tesc"], st["tese"], st["frag"], st["comp"],
            p["blockSize"], p["blockStages"], un, len(p["uni"]), sm, len(p["smp"])))
    L.append("static const ProgDesc PROGS[] = {"); L += rows; L.append("};")
    L.append("static const int NPROGS = %d;" % len(progs)); L.append("}   // namespace vksh"); L.append("")
    open(path, "w").write("\n".join(L))

def main_body(src):
    """the text of void main(){...} in a stage's source, or the whole source if it has none"""
    m = re.search(r"\bvoid\s+main\s*\(\s*(void)?\s*\)\s*\{", src)
    if not m: return src
    i, depth = m.end(), 1
    while i < len(src) and depth:
        depth += {"{": 1, "}": -1}.get(src[i], 0); i += 1
    return src[m.end():i]


def main():
    global BIN
    args = sys.argv[1:]; out = os.path.join(ROOT, "src", "data", "vk_shaders.h"); dumps = keep = None
    while args:
        a = args.pop(0)
        if a == "--dumps": dumps = args.pop(0)
        elif a == "--bin": BIN = os.path.abspath(args.pop(0))
        elif a == "--keep": keep = args.pop(0)
        else: out = a
    tmp = None
    if not dumps:
        dumps = tmp = tempfile.mkdtemp(prefix="fcf_dumps_"); print("collecting the programs (the GL build, headless):", flush=True); collect(dumps)
    try:
        ds = sorted((json.load(open(f)) for f in glob.glob(os.path.join(dumps, "*.json"))), key=lambda d: (d["kind"] != "prog", d["name"], d["key"]))
    finally:
        if tmp: shutil.rmtree(tmp, ignore_errors=True)
    if not ds: sys.exit("no programs dumped")
    progs = [rewrite(d) for d in ds]
    validated = compile_all(progs, keep)
    names = [p["name"] for p in progs]
    for p in progs:
        if names.count(p["name"]) > 1: p["name"] += "_" + p["key"][:8]
    write_header(out, progs)
    print("%-10s %-16s %-16s %6s %5s %4s" % ("name", "key", "stages", "block", "unis", "smp"))
    for p in progs:
        print("%-10s %-16s %-16s %6d %5d %4d" % (p["name"], p["key"], "+".join(p["spv"]), p["blockSize"], len(p["uni"]), len(p["smp"])))
    print("%d programs, every stage compiled%s -> %s" % (len(progs), " and passed spirv-val" if validated else " (spirv-val not found)", os.path.relpath(out, ROOT)))

if __name__ == "__main__":
    main()
