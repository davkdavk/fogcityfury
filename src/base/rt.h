// rt.h - ray-traced lighting for the desktop OpenGL renderer (docs/RT.md).
//
// OpenGL still draws every frame. When a preset is on, Vulkan (loaded at run time, sharing the GPU and memory
// with GL) traces one sun ray per pixel - and on Medium / High one short occlusion ray - against acceleration
// structures built from the game's own meshes, and the lit shaders read the result through shadow().
//
// Built only with -DFCF_RT (`make rt`). Every other build - and an RT build on a machine without Vulkan ray
// queries - gets the inline stubs below or an rt::available() of false, and keeps the shadow map.
#pragma once

static const char* RT_PRESET_NAME[4] = { "OFF", "LOW", "MEDIUM", "HIGH" };
// the texture units the main pass reads the results from (3.6.10.73: 8 is the 360's hash texture, free on a PC; 4 is the
// post pass's input, free while the scene is drawn. The zip's 9 is the car paint here)
static const int RT_UNIT_VIS = 8, RT_UNIT_POS = 4, RT_UNIT_LIT = 5;   // (3.7 LIT: the traced lights and bounce, rgb; 5 is the bloom, free while the scene is drawn)

#ifdef FCF_RT
#include "rt_vk.h"
#else
namespace rt {
inline bool init() { return false; }                     // call once, with the GL context current, before any Mesh::upload
inline bool available() { return false; }                // this machine can trace
inline const char* status() { return "NOT IN THIS BUILD"; }
inline int autoPreset() { return 0; }                    // what a first launch should pick
inline int preset() { return 0; }
inline int looks() { return 0; }   // (6.9.8 times every triangle's look was sent again)
inline int traceW() { return 0; }
inline int traceH() { return 0; }
inline void setPreset(int) {}
inline bool active() { return false; }                   // available and not Off
inline void beginInstances() {}                          // the draws between these two are what rays can hit
inline void endInstances() {}
inline bool beginGbuffer(int, int) { return false; }     // binds the G-buffer target; false when not active
inline void trace(const M4&, V3, V3) {}                  // after the G-buffer: trace, denoise, bind units RT_UNIT_VIS and RT_UNIT_POS
inline void invalidate() {}                              // throw away the temporal history (camera cut)
inline int resets() { return 0; }                        // 3.9.7 (tests) frames traced with the history thrown away
inline float gpuMs() { return 0; }
inline void setLights(const float*, int) {}               // 3.7 this frame's lights, 12 floats each (rt_vk.h)
inline void setSky(V3, V3) {}
inline int features() { return 0; }                     // 1 the lamps', neon's and headlights' light traced, 2 the bounce
inline void setHide(const float*, int) {}               // 3.7.1 the fallen buildings' lots (collapse.h hideFloats): rays pass what stood there
inline void setDeep(bool) {}                             // 6.7 in a bunker's level
inline void setNight(bool) {}                           // 3.7.2 the fog's traced light: the lamps' and beams' (night) or the sun's
inline bool bindLit(int) { return false; }               // 3.7.2 binds the traced light image (a: the fog's) to a unit
inline void setSea(bool, float) {}                     // 3.7.1 the sea's level (the tide), or no sea
inline bool bindRefr(int) { return false; }              // 3.7.1 binds what is seen through the sea to a unit; false: none
inline void joinMain() {}                                // 5.2.0 before the main pass: wait for the ray tracing, bind what it made
inline bool asyncOn() { return false; }                  // 5.2.0 traced on a compute queue alongside the shadow maps and reflections
inline void shutdown() {}
}
#endif
