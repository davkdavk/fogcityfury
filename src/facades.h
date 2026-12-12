// facades.h - 3.6.10.57 the buildings' façades: a texture array of things that make one street unlike the next (the
// user: "texture arrays for buildings ... dozens of façade, window and shopfront variants"). Drawn here in code when
// the game starts (original; no image files), 256 x 256 each, mipmapped. The world's shader (FS_WORLD, a wall: m 2)
// picks layers by building and by window bay, and lays them over the wall: most are one window bay (3.4 m by a storey,
// 3.3 m), the rest span two by two. Layers (FAC_*):
//   0 grime: streaks running down from the sills, dark at the top        (two bays by two storeys)
//   1 graffiti: tags in bright paint with their outlines, low down        (a bay, ground floor)
//   2 posters: flyers pasted up, some torn                              (a bay, ground floor, a wall without a window)
//   3 shop sign and awning: a board over the window, a striped awning     (a bay, ground floor; tinted per shop)
//   4 roller shutter: steel slats down over a shop window, a padlock      (a bay, ground floor, shops shut)
//   5 air conditioner: a box under the window with its grille, a drip     (a bay, upper floors)
//   6 ivy: climbing from the ground                                       (two by two, the lowest storeys)
//   7 cracked plaster: cracks, a patch fallen off and the brick behind    (a bay)
//   8 drainpipe and cables: a pipe down the bay's edge, wires sagging     (a bay)
//   9 window box: a planter on the sill, flowers                          (a bay, upper floors)
//  10 a ghost sign: an old painted advert faded into the wall             (two by two, high up)
//  11 rising damp and splashes at the foot of the wall                   (two by two, ground floor)
// Alpha says how much of the wall each covers. Tinted layers (3, 9's flowers) are drawn in greys and coloured there.
#pragma once
namespace facade {
enum { GRIME, GRAFFITI, POSTERS, SHOP, SHUTTER, AIRCON, IVY, CRACKS, PIPES, WINBOX, GHOST, DAMP, N };
static const int S = 256;
static gfx::Tex tex = 0; static bool built = false; static int layersMade = 0;

struct Img {
    std::vector<uint8_t> p; Img() : p(S * S * 4, 0) {}
    void put(int x, int y, V3 c, float a) {   // paint over (straight alpha)
        if (x < 0 || y < 0 || x >= S || y >= S || a <= 0) return; a = std::min(a, 1.0f); uint8_t* q = &p[(y * S + x) * 4];
        float da = q[3] / 255.0f, oa = a + da * (1 - a); if (oa <= 0) return;
        for (int k = 0; k < 3; k++) { float d = q[k] / 255.0f, s = (&c.x)[k]; q[k] = (uint8_t)lroundf(clampf((s * a + d * da * (1 - a)) / oa, 0, 1) * 255); }
        q[3] = (uint8_t)lroundf(oa * 255);
    }
    void rect(float x0, float y0, float x1, float y1, V3 c, float a) { for (int y = (int)y0; y < (int)y1; y++) for (int x = (int)x0; x < (int)x1; x++) put(x, y, c, a); }
    void disc(float cx, float cy, float r, V3 c, float a) { for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++) for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) { float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)); put(x, y, c, a * clampf(r + 0.5f - d, 0, 1)); } }
    void line(float x0, float y0, float x1, float y1, float r, V3 c, float a) { float L = std::max(1.0f, sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0))); for (float t = 0; t <= L; t += std::max(0.5f, r * 0.5f)) disc(x0 + (x1 - x0) * t / L, y0 + (y1 - y0) * t / L, r, c, a); }
};
// rows run up the wall (y 0 at the foot of the bay), as the wall's own v does
static void grime(Img& m, Rng& r) {
    for (int s = 0; s < 4; s++) { float sill = s % 2 == 0 ? 0.28f : 0.78f; float y0 = ((s / 2) * 0.5f + sill * 0.5f) * S;   // (under each of the four sills in the two by two)
        for (int k = 0; k < 14; k++) { float x = ((s % 2) * 0.5f + r.r(0.1f, 0.4f)) * S, len = r.r(20, 70), w = r.r(1.5f, 4.5f), a = r.r(0.15f, 0.45f);
            for (float d = 0; d < len; d += 1) m.disc(x + sinf(d * 0.11f + k) * 1.2f, y0 - d, w * (1 - d / len * 0.6f), V3(0.08f, 0.07f, 0.06f), a * (1 - d / len)); } }
}
static void graffiti(Img& m, Rng& r) {
    static const V3 cols[6] = { V3(0.95f, 0.25f, 0.55f), V3(0.2f, 0.7f, 0.95f), V3(0.98f, 0.82f, 0.15f), V3(0.35f, 0.9f, 0.35f), V3(0.95f, 0.45f, 0.1f), V3(0.65f, 0.35f, 0.95f) };
    for (int t = 0; t < 3; t++) { V3 c = cols[(int)(r.f() * 5.99f)]; float cx = r.r(40, 216), cy = r.r(30, 120), sc = r.r(18, 34);
        std::vector<V3> pts; int n = 6 + (int)(r.f() * 6); for (int i = 0; i < n; i++) pts.push_back(V3(cx + (i - n / 2.0f) * sc * 0.55f + r.r(-6, 6), cy + r.r(-sc, sc), 0));
        for (int pass = 0; pass < 2; pass++) for (int i = 0; i + 1 < n; i++) m.line(pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, pass ? r.r(3, 5) : 7, pass ? c : V3(0.05f, 0.05f, 0.06f), 1);   // (outline, then the colour)
        for (int d = 0; d < 6; d++) { float x = r.r(cx - sc * 2, cx + sc * 2), y = cy - sc; m.line(x, y, x, y - r.r(5, 18), 1, c, 0.8f); } }   // (drips)
}
static void posters(Img& m, Rng& r) {
    int n = 3 + (int)(r.f() * 4);
    for (int i = 0; i < n; i++) { float w = r.r(40, 90), h = w * r.r(1.2f, 1.5f), x = r.r(10, S - 10 - w), y = r.r(30, 200 - h * 0.5f);
        V3 bg = r.f() < 0.5f ? V3(r.r(0.75f, 0.95f), r.r(0.7f, 0.92f), r.r(0.6f, 0.85f)) : V3(r.r(0.2f, 0.95f), r.r(0.2f, 0.6f), r.r(0.2f, 0.7f));
        m.rect(x, y, x + w, y + h, bg, 1);
        V3 ink = bg.x + bg.y + bg.z > 1.8f ? V3(0.1f, 0.1f, 0.12f) : V3(0.95f, 0.93f, 0.85f);
        m.rect(x + 6, y + h - 20, x + w - 6, y + h - 8, ink, 0.9f);                                                                 // a headline
        for (float ly = y + h - 30; ly > y + 10; ly -= 7) m.rect(x + 6, ly, x + 6 + (w - 12) * r.r(0.5f, 1), ly + 3, ink, 0.6f);   // lines of print
        if (r.f() < 0.5f) for (int k = 0; k < 40; k++) { float tx = x + w - r.r(0, w * 0.4f), ty = y + r.r(0, h * 0.35f); m.disc(tx, ty, r.r(2, 7), V3(0, 0, 0), 0); }
        if (r.f() < 0.45f) { float cut = r.r(0.2f, 0.45f); for (int yy = (int)y; yy < (int)(y + h * cut); yy++) for (int xx = (int)x; xx < (int)(x + w); xx++) if ((xx - x) + (yy - y) * 0.6f < w * cut * 1.4f + r.r(-4, 4)) { uint8_t* q = &m.p[(yy * S + xx) * 4]; q[3] = 0; } }   // (a corner torn away)
    }
}
static void shop(Img& m, Rng& r) {   // greys: the shader tints by the shop (white stays white, mid grey takes the shop's colour)
    m.rect(0, 0.80f * S, S, 0.97f * S, V3(0.5f, 0.5f, 0.5f), 1);                                                     // the sign board
    m.rect(0, 0.80f * S, S, 0.815f * S, V3(0.15f, 0.15f, 0.15f), 1); m.rect(0, 0.955f * S, S, 0.97f * S, V3(0.15f, 0.15f, 0.15f), 1);
    float x = 22; while (x < S - 30) { float w = r.r(10, 22); if (r.f() < 0.16f) { x += 12; continue; } m.rect(x, 0.84f * S, x + w, 0.93f * S, V3(0.98f, 0.97f, 0.94f), 1); x += w + 4; }   // its letters, as blocks
    for (int sx = 0; sx < S; sx++) { int band = (sx / 32) % 2; float scal = 0.70f * S - 8 * fabsf(sinf((sx % 32) / 32.0f * 3.14159f));   // the awning, its scalloped edge
        for (int y = (int)scal; y < (int)(0.79f * S); y++) m.put(sx, y, band ? V3(0.97f, 0.97f, 0.95f) : V3(0.5f, 0.5f, 0.5f), 1); }
    for (int sx = 0; sx < S; sx++) for (int y = (int)(0.62f * S); y < (int)(0.70f * S); y++) m.put(sx, y, V3(0, 0, 0), 0.25f * (1 - (y - 0.62f * S) / (0.08f * S)));   // (its shadow on the glass)
}
static void shutter(Img& m, Rng& r) {
    float x0 = 0.08f * S, x1 = 0.92f * S, y0 = 0.12f * S, y1 = 0.78f * S;
    for (int y = (int)y0; y < (int)y1; y++) { float slat = fmodf(y - y0, 9.0f); float sh = slat < 1.5f ? 0.45f : slat > 7.5f ? 0.85f : 0.62f + 0.04f * sinf(y * 0.3f);
        for (int x = (int)x0; x < (int)x1; x++) m.put(x, y, V3(sh, sh * 1.01f, sh * 1.03f), 1); }
    m.rect(x0 - 4, y0, x0, y1 + 6, V3(0.3f, 0.3f, 0.32f), 1); m.rect(x1, y0, x1 + 4, y1 + 6, V3(0.3f, 0.3f, 0.32f), 1); m.rect(x0 - 4, y1, x1 + 4, y1 + 10, V3(0.35f, 0.35f, 0.37f), 1);   // its runners and box
    m.rect(x0, y0, x1, y0 + 5, V3(0.25f, 0.25f, 0.27f), 1); m.disc(S * 0.5f, y0 + 10, 5, V3(0.7f, 0.6f, 0.2f), 1); m.rect(S * 0.5f - 2, y0 + 12, S * 0.5f + 2, y0 + 20, V3(0.4f, 0.4f, 0.4f), 1);   // the padlock
    for (int k = 0; k < 600; k++) m.put((int)r.r(x0, x1), (int)r.r(y0, y1), V3(0.4f, 0.3f, 0.25f), r.r(0, 0.4f));   // rust and dirt
    if (r.f() < 0.6f) graffiti(m, r);
}
static void aircon(Img& m, Rng& r) {
    float x = r.r(0.25f, 0.45f) * S, w = 0.30f * S, y = 0.05f * S, h = 0.20f * S;   // under the window (its sill at 0.28)
    m.rect(x - 4, y - 4, x + w + 4, y, V3(0.3f, 0.3f, 0.32f), 1);                                                         // the bracket
    m.rect(x, y, x + w, y + h, V3(0.86f, 0.86f, 0.84f), 1); m.rect(x, y + h - 3, x + w, y + h, V3(0.7f, 0.7f, 0.68f), 1);
    for (int g = 0; g < 9; g++) m.rect(x + 8, y + 8 + g * 4.5f, x + w * 0.55f, y + 10 + g * 4.5f, V3(0.35f, 0.36f, 0.38f), 1);   // its grille
    m.disc(x + w * 0.78f, y + h * 0.5f, h * 0.36f, V3(0.45f, 0.46f, 0.48f), 1); m.disc(x + w * 0.78f, y + h * 0.5f, h * 0.1f, V3(0.2f, 0.2f, 0.22f), 1);
    for (float d = 0; d < 60; d++) m.disc(x + w * 0.3f, y - 4 - d, 2.5f, V3(0.12f, 0.10f, 0.08f), 0.35f * (1 - d / 60));   // a drip stain down the wall
}
static void ivy(Img& m, Rng& r) {
    for (int stem = 0; stem < 7; stem++) { float x = r.r(0, S), y = 0, a = r.r(-0.3f, 0.3f); float top = r.r(0.4f, 0.95f) * S;
        while (y < top) { float nx = x + sinf(a) * 4, ny = y + 4; m.line(x, y, nx, ny, 1.2f, V3(0.25f, 0.2f, 0.12f), 1); x = nx; y = ny; a += r.r(-0.35f, 0.35f); a = clampf(a, -0.8f, 0.8f);
            for (int l = 0; l < 2; l++) { float lx = x + r.r(-9, 9), ly = y + r.r(-6, 6); float g = r.r(0.25f, 0.5f); m.disc(lx, ly, r.r(2.5f, 5), V3(0.10f + 0.1f * g, 0.32f + 0.3f * g, 0.08f + 0.06f * g), 1); } } }
}
static void cracks(Img& m, Rng& r) {
    float px = r.r(50, 200), py = r.r(30, 120), pw = r.r(30, 60), ph = r.r(20, 45);   // a patch of plaster fallen off: the bricks behind
    for (int y = (int)(py - ph); y < (int)(py + ph); y++) for (int x = (int)(px - pw); x < (int)(px + pw); x++) { float e = ((x - px) * (x - px)) / (pw * pw) + ((y - py) * (y - py)) / (ph * ph) + 0.25f * sinf(x * 0.3f) * sinf(y * 0.4f);
        if (e < 1) { int row = (y / 7), bx = ((x + (row % 2) * 9) / 18); bool mortar = y % 7 == 0 || (x + (row % 2) * 9) % 18 == 0; float hb = sinf(row * 12.9898f + bx * 78.233f) * 43758.5f; hb -= floorf(hb);
            m.put(x, y, mortar ? V3(0.55f, 0.53f, 0.5f) : V3(0.55f + 0.15f * hb, 0.25f + 0.08f * hb, 0.18f), 1); } else if (e < 1.12f) m.put(x, y, V3(0.2f, 0.18f, 0.16f), 0.6f); }
    for (int c = 0; c < 4; c++) { float x = r.r(0, S), y = r.r(0, S), a = r.r(0, 6.28f); for (int s = 0; s < 22; s++) { float nx = x + cosf(a) * 6, ny = y + sinf(a) * 6; m.line(x, y, nx, ny, 0.8f, V3(0.12f, 0.11f, 0.1f), 0.8f); x = nx; y = ny; a += r.r(-0.6f, 0.6f);
        if (r.f() < 0.15f) { float b = a + r.r(-1.2f, 1.2f), bx = x, by = y; for (int q = 0; q < 5; q++) { float nbx = bx + cosf(b) * 5, nby = by + sinf(b) * 5; m.line(bx, by, nbx, nby, 0.6f, V3(0.12f, 0.11f, 0.1f), 0.6f); bx = nbx; by = nby; } } } }
}
static void pipes(Img& m, Rng& r) {
    float x = r.f() < 0.5f ? 10 : S - 22;
    m.rect(x, 0, x + 12, S, V3(0.32f, 0.33f, 0.34f), 1); m.rect(x + 2, 0, x + 4, S, V3(0.5f, 0.51f, 0.53f), 1);   // the pipe, its shine
    for (int b = 0; b < 4; b++) { float y = 20 + b * 64; m.rect(x - 3, y, x + 15, y + 5, V3(0.22f, 0.22f, 0.24f), 1); }
    for (int c = 0; c < 2; c++) { float y0 = r.r(0.75f, 0.95f) * S, sag = r.r(10, 30); for (int sx = 0; sx < S; sx++) { float t = sx / (float)S; m.disc((float)sx, y0 - sag * 4 * t * (1 - t), 1.1f, V3(0.05f, 0.05f, 0.05f), 1); } }
}
static void winbox(Img& m, Rng& r) {   // under the window (0.2..0.8 across, its sill at 0.28): greys and whites; the shader colours the flowers
    float x0 = 0.18f * S, x1 = 0.82f * S, y0 = 0.17f * S, y1 = 0.27f * S;
    m.rect(x0, y0, x1, y1, V3(0.35f, 0.22f, 0.14f), 1); m.rect(x0, y1 - 3, x1, y1, V3(0.45f, 0.3f, 0.2f), 1);
    for (int k = 0; k < 80; k++) { float x = r.r(x0 + 4, x1 - 4), y = r.r(y1, y1 + 26); m.disc(x, y, r.r(2.5f, 4.5f), V3(0.15f, 0.42f, 0.12f), 1); }   // leaves
    for (int k = 0; k < 34; k++) { float x = r.r(x0 + 6, x1 - 6), y = r.r(y1 + 8, y1 + 32); m.disc(x, y, r.r(2.5f, 4), V3(0.98f, 0.98f, 0.98f), 1); m.disc(x, y, 1.2f, V3(0.95f, 0.85f, 0.2f), 1); }   // flowers (white: tinted)
}
static void ghost(Img& m, Rng& r) {
    float x0 = r.r(10, 40), x1 = S - r.r(10, 40), y0 = r.r(60, 100), y1 = y0 + r.r(70, 110);
    V3 bg(r.r(0.7f, 0.9f), r.r(0.65f, 0.85f), r.r(0.5f, 0.7f)), ink(r.r(0.4f, 0.7f), r.r(0.15f, 0.35f), r.r(0.1f, 0.3f));
    m.rect(x0, y0, x1, y1, bg, 0.35f);
    float x = x0 + 10; while (x < x1 - 20) { float w = r.r(12, 26); if (r.f() < 0.15f) { x += 10; continue; } m.rect(x, y0 + (y1 - y0) * 0.45f, x + w, y1 - 12, ink, 0.4f); x += w + 5; }   // its big letters
    for (float yy = y0 + 10; yy < y0 + (y1 - y0) * 0.35f; yy += 8) m.rect(x0 + 14, yy, x0 + 14 + (x1 - x0 - 28) * r.r(0.4f, 1), yy + 4, ink, 0.3f);
    for (int k = 0; k < 2500; k++) { int px = (int)r.r(x0, x1), py = (int)r.r(y0, y1); uint8_t* q = &m.p[(py * S + px) * 4]; q[3] = (uint8_t)(q[3] * r.r(0.2f, 0.9f)); }   // flaked away
}
static void damp(Img& m, Rng& r) {
    for (int x = 0; x < S; x++) { float h = 22 + 14 * sinf(x * 0.05f) + 8 * sinf(x * 0.17f + 1) + r.r(-2, 2); for (int y = 0; y < (int)h; y++) m.put(x, y, V3(0.18f, 0.17f, 0.15f), 0.45f * (1 - y / h)); }
    for (int k = 0; k < 400; k++) m.disc(r.r(0, S), r.r(0, 18), r.r(0.8f, 2.2f), V3(0.25f, 0.22f, 0.18f), r.r(0.2f, 0.6f));   // splashes
}

// ---- 3.8.3 the walls' own textures (the user: "are we moving away from shaders and actually having textures and walls in
// the buildings"). What each wall is made of, drawn here once as a picture that tiles, in place of the pattern the
// shader worked out pixel by pixel: rgb what it looks like (in greys and its own colours; the shader multiplies the
// building's colour in), a its height (the shader bends the light by its slope). Layers after the façades' (WALL0 +):
//   brick (4 bricks by 8 courses, 1.16 m by 0.84 m), cut stone (3 blocks by 4 courses, 1.86 m by 1.24 m), cast concrete
//   (a panel, 3.4 m by 3.3 m), steel cladding (1 m square), weatherboard (1 m by 0.9 m). Each brick, block and board its
//   own: its colour, chips off its corners, the grain of its face. A PC only (the 360's layers are packed in one texture)
enum { BRICK, STONE, CONCRETE, STEEL, BOARD, ADOBE, IRON, NWALL };   // (3.8.4 adobe: earth render, 2 m square; iron: corrugated sheets, 1 m square: the styled buildings' walls, material 3.3 and 3.35)
static const int WALL0 = N; static const int INT0 = N + 7;   // (4.0 the interiors' layers: after the walls' seven)
static float vlat(int x, int y, int px, int py, uint32_t seed) { x = ((x % px) + px) % px; y = ((y % py) + py) % py; uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; }
static float tnoise(float x, float y, int px, int py, uint32_t seed) {   // value noise that tiles every px by py
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = vlat(ix, iy, px, py, seed), b = vlat(ix + 1, iy, px, py, seed), c = vlat(ix, iy + 1, px, py, seed), d = vlat(ix + 1, iy + 1, px, py, seed);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy; }
static float tfbm(float u, float v, int base, uint32_t seed, int oct = 5) {   // u, v in 0..1 of the tile; base: the coarsest cells across it
    float s = 0, a = 0.5f, t = 0; int p = base; for (int o = 0; o < oct; o++) { s += a * tnoise(u * p, v * p, p, p, seed + o * 17u); t += a; a *= 0.5f; p *= 2; } return s / t; }
struct WImg { std::vector<uint8_t> p; WImg() : p(S * S * 4, 0) {}
    void set(int x, int y, V3 c, float h) { uint8_t* q = &p[(y * S + x) * 4]; q[0] = (uint8_t)lroundf(clampf(c.x, 0, 1) * 255); q[1] = (uint8_t)lroundf(clampf(c.y, 0, 1) * 255); q[2] = (uint8_t)lroundf(clampf(c.z, 0, 1) * 255); q[3] = (uint8_t)lroundf(clampf(h, 0, 1) * 255); } };
static float edgeK(float d, float w) { return clampf(d / w, 0, 1); }   // 0 at an edge, 1 a width in from it
static void wBlocks(WImg& m, int nx, int ny, float shift, float mortarX, float mortarY, V3 mortar, V3 c0, V3 c1, float chip, uint32_t seed) {   // brick or stone in courses
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        float u = (x + 0.5f) / S, v = (y + 0.5f) / S, bx = u * nx, by = v * ny; int row = (int)floorf(by); bx += shift * (row % (shift > 0.4f ? 2 : 3)); float fx = bx - floorf(bx), fy = by - row;
        int col = ((int)floorf(bx)) % nx; uint32_t id = (uint32_t)(row * 131 + col * 7) + seed;
        float ex = std::min(fx, 1 - fx) * (1.0f / nx), ey = std::min(fy, 1 - fy) * (1.0f / ny);   // (to the block's edge, in tiles)
        float rough = tfbm(u, v, 16, id * 3u + 1, 3), grain = tfbm(u, v, 64, seed + 99, 3);
        float ch = chip * (tfbm(u, v, 32, id * 7u + 5, 3) - 0.35f);   // (the corners and edges chipped away here and there)
        float k = std::min(edgeK(ex - mortarX + ch * 0.01f, 0.006f), edgeK(ey - mortarY + ch * 0.01f, 0.006f));
        float t = vlat(col, row, 1 << 20, 1 << 20, seed + 3), t2 = vlat(col, row, 1 << 20, 1 << 20, seed + 11);
        float burnt = vlat(col, row, 1 << 20, 1 << 20, seed + 23) < 0.12f ? 0.62f : 1.0f;   // (now and then one fired darker)
        float pit = tfbm(u, v, 128, seed + 41, 2) < 0.3f ? 0.78f : 1.0f, soot = 0.84f + 0.3f * tfbm(u, v, 2, seed + 57, 4);   // (pits in the face; the soot of years, in broad patches)
        float ao = 0.72f + 0.28f * std::min(edgeK(ex - mortarX, 0.02f), edgeK(ey - mortarY, 0.02f));   // (darker into the joints)
        V3 face = (c0 * (1 - t) + c1 * t) * (0.74f + 0.46f * t2) * (0.82f + 0.36f * rough) * (0.92f + 0.16f * grain) * burnt * pit * ao * soot;
        V3 mo = mortar * (0.7f + 0.45f * grain) * soot;
        float h = 0.2f + k * (0.6f + 0.2f * rough) - (pit < 1 ? 0.06f : 0.0f);
        V3 c = mo * (1 - k) + face * k; m.set(x, y, c, h); }
}
static void wConcrete(WImg& m) {
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        float u = (x + 0.5f) / S, v = (y + 0.5f) / S, e = std::min(std::min(u, 1 - u) * 3.4f, std::min(v, 1 - v) * 3.3f);   // (metres to the panel's seam)
        float seam = 1 - edgeK(e - 0.004f, 0.01f);
        float hu = fmodf(u * 4, 1) - 0.5f, hv = fmodf(v * 3, 1) - 0.5f, hole = 1 - edgeK(sqrtf(hu * hu * 0.72f + hv * hv * 1.21f) * 0.9f - 0.012f, 0.008f);   // (the formwork's tie holes)
        float stain = tfbm(u, v, 4, 401, 5), agg = tfbm(u, v, 128, 402, 2), pour = 0.5f + 0.5f * sinf(v * 3.3f / 0.45f * 6.2832f + 3 * tfbm(u, v, 4, 403, 2));   // (the pour's lifts, faint)
        float streak = std::max(0.0f, tfbm(u * 0.3f, v * 0.02f, 8, 404, 3) - 0.55f) * 2.0f * (1 - v);
        float g = (0.82f + 0.18f * stain) * (0.95f + 0.1f * agg) * (1 - 0.03f * pour) * (1 - 0.4f * streak) * (1 - 0.45f * seam) * (1 - 0.55f * hole);
        m.set(x, y, V3(g, g, g * 0.98f), 0.6f + 0.06f * agg + 0.05f * stain - 0.4f * seam - 0.3f * hole); }
}
static void wSteel(WImg& m) {
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        float u = (x + 0.5f) / S, v = (y + 0.5f) / S, rib = 0.5f + 0.5f * cosf(u * 4 * 6.2832f), joint = 1 - edgeK(std::min(u, 1 - u) - 0.003f, 0.008f);
        float ru = std::min(u, 1 - u) - 0.03f, rv = fmodf(v * 1.6667f, 1) - 0.5f; float rivet = 1 - edgeK(sqrtf(ru * ru + rv * rv * 0.36f) - 0.008f, 0.006f);
        float w = tfbm(u, v, 8, 501, 4), rust = std::max(0.0f, tfbm(u, v, 16, 502, 4) - 0.62f) * 3;
        V3 c = V3(0.66f, 0.70f, 0.74f) * (0.88f + 0.16f * w) * (1 - 0.35f * joint) + V3(0.2f, 0.2f, 0.2f) * rivet;
        c = c * (1 - rust) + V3(0.45f, 0.24f, 0.12f) * rust;
        m.set(x, y, c, 0.35f + 0.45f * rib - 0.3f * joint + 0.25f * rivet); }
}
static void wBoard(WImg& m) {
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        float u = (x + 0.5f) / S, v = (y + 0.5f) / S, b = v * 5; int bi = (int)b; float bf = b - bi;
        float lap = 1 - edgeK(bf, 0.14f), grain = tfbm(u * 0.25f, v * 4, 8, 601 + bi, 4), wear = tfbm(u, v, 16, 602, 4);
        float t = vlat(bi, 0, 1 << 20, 1, 603);
        float g = (0.9f + 0.1f * t) * (0.92f + 0.12f * grain) * (1 - 0.4f * lap) * (wear > 0.68f ? 0.8f : 1.0f);
        m.set(x, y, V3(g, g, g * 0.97f), 0.3f + 0.6f * bf + 0.05f * grain); }
}
static void wAdobe(WImg& m) {
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        float u = (x + 0.5f) / S, v = (y + 0.5f) / S, trowel = tfbm(u, v, 6, 801, 4), fine = tfbm(u, v, 48, 802, 3);
        float cr = fabsf(tfbm(u, v, 5, 803, 4) - 0.5f), crack = (1 - edgeK(cr - 0.002f, 0.004f)) * clampf((tfbm(u, v, 3, 805, 3) - 0.55f) * 6, 0, 1);   // (hairline cracks where the noise crosses its middle, here and there)
        float straw = (tnoise(u * 160, v * 40, 160, 40, 804) > 0.86f) ? 1.0f : 0.0f;
        float g = (0.86f + 0.18f * trowel) * (0.95f + 0.08f * fine) * (1 - 0.35f * crack) * (1 + 0.12f * straw);
        m.set(x, y, V3(g, g * 0.97f, g * 0.93f), 0.5f + 0.22f * trowel + 0.05f * fine - 0.25f * crack); }
}
static void wIron(WImg& m) {
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        float u = (x + 0.5f) / S, v = (y + 0.5f) / S, cor = 0.5f + 0.5f * cosf(u * 13 * 6.2832f);
        float nail = 0; { float nu = fmodf(u * 13, 1), nv = fabsf(fmodf(v * 1.25f, 1) - 0.5f); if (nu < 0.12f && nv < 0.012f) nail = 1; }
        float streak = std::max(0.0f, tfbm(u * 0.5f, v * 0.03f, 16, 901, 3) - 0.5f) * 2.4f, patch = std::max(0.0f, tfbm(u, v, 6, 902, 4) - 0.6f) * 2.5f, rust = clampf(streak * (0.4f + 0.6f * v) + patch, 0, 1);
        V3 c = V3(0.74f, 0.76f, 0.78f) * (0.86f + 0.18f * cor) * (0.92f + 0.1f * tfbm(u, v, 32, 903, 2));
        c = c * (1 - rust) + V3(0.52f, 0.28f, 0.14f) * (0.8f + 0.3f * tfbm(u, v, 64, 904, 2)) * rust; c = c * (1 - 0.5f * nail);
        m.set(x, y, c, 0.25f + 0.55f * cor + 0.1f * nail); }
}
static void buildWalls(std::vector<uint8_t>& all) {
    for (int L = 0; L < NWALL; L++) { WImg m;
        switch (L) { case BRICK: wBlocks(m, 4, 8, 0.5f, 0.012f, 0.016f, V3(0.64f, 0.62f, 0.58f), V3(0.60f, 0.26f, 0.19f), V3(0.76f, 0.42f, 0.28f), 1.0f, 701); break;
                     case STONE: wBlocks(m, 3, 4, 0.37f, 0.006f, 0.008f, V3(0.48f, 0.47f, 0.45f), V3(0.84f, 0.80f, 0.72f), V3(0.78f, 0.74f, 0.66f), 0.6f, 702); break;
                     case CONCRETE: wConcrete(m); break; case STEEL: wSteel(m); break; case BOARD: wBoard(m); break; case ADOBE: wAdobe(m); break; case IRON: wIron(m); break; }
        memcpy(&all[(size_t)S * S * 4 * (WALL0 + L)], m.p.data(), m.p.size()); layersMade++; }
}

static void build() {
    if (built) return; built = true;
#ifdef FCF_GFX_XSDK
    const int NL = N;
#else
    const int NL = N + NWALL + (int)g_interiorLayers.size();   // (3.8.3 the walls' textures after the façades')   // (4.0 then the interiors', interior.h)
#endif
    std::vector<uint8_t> all((size_t)S * S * 4 * NL, 0); Rng r; r.s = 0x5f3759dfu;
    for (int L = 0; L < N; L++) { Img m;
        switch (L) { case GRIME: grime(m, r); break; case GRAFFITI: graffiti(m, r); break; case POSTERS: posters(m, r); break; case SHOP: shop(m, r); break;
                     case SHUTTER: shutter(m, r); break; case AIRCON: aircon(m, r); break; case IVY: ivy(m, r); break; case CRACKS: cracks(m, r); break;
                     case PIPES: pipes(m, r); break; case WINBOX: winbox(m, r); break; case GHOST: ghost(m, r); break; case DAMP: damp(m, r); break; }
        memcpy(&all[(size_t)S * S * 4 * L], m.p.data(), m.p.size()); layersMade++; }
#ifdef FCF_GFX_XSDK
    {   // 3.6.10.66 the 360 has no texture arrays: the layers packed four by four in one texture (the lean wall shader's fac())
        const int A = 4; std::vector<uint8_t> at((size_t)S * A * S * A * 4, 0);
        for (int L = 0; L < N; L++) { int tx = L % A, ty = L / A; for (int y = 0; y < S; y++) memcpy(&at[(((size_t)(ty * S + y)) * S * A + tx * S) * 4], &all[((size_t)S * S * L + (size_t)y * S) * 4], (size_t)S * 4); }
        gfx::Sampler s; s.mips = false; s.repeat = false; gfx::tex2D(tex, gfx::RGBA8, S * A, S * A, at.data(), s);
    }
#else
    buildWalls(all);
    for (size_t k = 0; k < g_interiorLayers.size(); k++) memcpy(&all[(size_t)S * S * 4 * (INT0 + k)], g_interiorLayers[k].data(), (size_t)S * S * 4);
    gfx::Sampler s; s.mips = true; s.repeat = true; gfx::tex2DArray(tex, S, S, NL, all.data(), s);
#endif
}
}  // namespace facade
