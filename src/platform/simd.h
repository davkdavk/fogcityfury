// simd.h - 3.2 wide maths: four floats (or ints) at a time, on every platform from one source.
//
// F4, I4 and U4 are the compiler's own vector types (GCC and Clang's vector_size), so the same lines become SSE on a
// PC, NEON on a phone, VMX on the Xbox 360 and WebAssembly's SIMD on the web (or plain loops where a target has none):
// no per-platform intrinsics to keep in step, and nothing here that one platform's compiler takes and another's won't.
//
// The rule, as with jobs.h: a wide routine does to each of its four lanes exactly what the plain one does to one
// number, in the same order, so the answer is the same bits. vnoise4 is vnoise four times over; fbm (base.h) uses it
// with a lane an octave. The tests check the world comes out the same with --nosimd (the plain routines).
#pragma once
typedef float F4 __attribute__((vector_size(16)));
typedef int I4 __attribute__((vector_size(16)));
typedef unsigned U4 __attribute__((vector_size(16)));
static bool simdOn = true;   // (--nosimd, tests: the plain routines)
static inline F4 splatF(float a) { return F4{ a, a, a, a }; }
static inline I4 splatI(int a) { return I4{ a, a, a, a }; }
static inline F4 toF(I4 v) { return __builtin_convertvector(v, F4); }
static inline I4 toI(F4 v) { return __builtin_convertvector(v, I4); }      // (toward zero, as (int) does)
static inline I4 floorI(F4 x) { I4 t = toI(x); return t + (I4)(toF(t) > x); }   // (int)floorf(x): one less where the cut went up (a true lane is -1)
// base.h's hash2, four at once: the same whole-number steps
// (on the Xbox 360 the whole-number multiplies go a lane at a time: VMX has no 32-bit multiply, so the compiler
//  built one from vmulouh and vmsumuhm, which the Xenia emulator doesn't implement and stops at. Same numbers either way.)
static __attribute__((noinline)) int hashLane(int x, int y) {   // (noinline: so the compiler can't make the four of them one vector multiply again)
    unsigned n = (unsigned)x * 374761393u + (unsigned)y * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; n ^= n >> 16; return (int)(n & 0xffffffu); }
static inline F4 hash2x4(I4 x, I4 y) {
#if defined(FCF_GFX_XSDK) || defined(__PPC__) || defined(__powerpc__) || defined(FCF_SIMD_LANE_HASH)
    I4 m; for (int k = 0; k < 4; k++) m[k] = hashLane(x[k], y[k]);
    return toF(m) / splatF(16777215.f);
#else
    U4 n = (U4)x * 374761393u + (U4)y * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; n ^= n >> 16;
    return toF((I4)(n & 0xffffffu)) / splatF(16777215.f);
#endif
}
// base.h's vnoise, four points at once
static inline F4 vnoise4(F4 x, F4 y) {
    I4 xi = floorI(x), yi = floorI(y); F4 fx = x - toF(xi), fy = y - toF(yi);
    fx = fx * fx * (splatF(3) - splatF(2) * fx); fy = fy * fy * (splatF(3) - splatF(2) * fy);
    F4 a = hash2x4(xi, yi), b = hash2x4(xi + 1, yi), c = hash2x4(xi, yi + 1), d = hash2x4(xi + 1, yi + 1);
    F4 ab = a + (b - a) * fx, cd = c + (d - c) * fx;
    return ab + (cd - ab) * fy;
}
