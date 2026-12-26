// platform.h - the services the game needs from its operating system or console, behind one small interface.
// Step 1 of the port: these are implemented on SDL2 (which is what Linux, Windows and Android use). A console
// backend implements the same names. Window, keyboard/mouse/touch events, and the OpenGL context are not here yet.
#pragma once
#ifdef __ANDROID__
#include "SDL.h"
#else
#include <SDL2/SDL.h>
#endif
#include <cstdint>
#include <cstdio>
#include <vector>
#include <algorithm>
#ifdef FCF_GFX_VK
#include "platform_vk.h"   // 5.1 the Vulkan window, device and swapchain (gfx_vk.h draws the frame; its hooks below)
namespace gfx { static bool vkInit(); static void vkBeginFrame(int w, int h); static void vkEndFrame(); }
#endif


namespace plat {

// ---- display and frame lifecycle ----
struct Display {
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    int width = 0, height = 0;
    uint32_t frameAddress = 0;
    uint32_t beginStatus = 0;
    uint32_t frameCount = 0;
    bool open = false;
};

static int glVersion = 0;      // 3.6.10.2 the OpenGL version made: 46, 45, 33 (desktop) or 30 (ES)
static bool glForce33 = false; // --gl33: the old 3.3 path, to compare
#ifdef FCF_GFX_VK
// 5.1 Vulkan (docs/VULKAN.md): an SDL_WINDOW_VULKAN window, no GL context. gles and msaa are not used (the scene has its
// own multisampled target; the window is a swapchain the finished frame is copied into)
inline bool openDisplay(Display& d, const char* title, int w, int h, bool windowed, bool, int) {
    SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");   // (5.3.0 Android, as the OpenGL ES build)
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0 && SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    if (!vkl::loadGlobal()) { SDL_Quit(); SDL_SetError("no Vulkan loader (vulkan-1.dll / libvulkan.so.1: the graphics driver installs it)"); return false; }   // (the error after SDL_Quit, which clears it)
    d.window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | (windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
    if (!d.window) { SDL_Quit(); return false; }
    if (!vkp::open(d.window) || !::gfx::vkInit()) { SDL_SetError("no usable Vulkan 1.3 device (see the log)"); SDL_DestroyWindow(d.window); d.window = nullptr; return false; }
    SDL_Vulkan_GetDrawableSize(d.window, &d.width, &d.height); d.open = true; return true;
}
inline void* window(const Display& d) { return d.window; }
inline bool displayExtension(const char*) { return false; }   // (GL extension names: none here)
inline void displaySize(const Display& d, int& w, int& h) {
    SDL_DisplayMode dm; int idx = std::max(0, SDL_GetWindowDisplayIndex(d.window));
    if (SDL_GetDesktopDisplayMode(idx, &dm) == 0) { w = dm.w; h = dm.h; } else { w = d.width; h = d.height; }
}
inline void setVsync(bool on) { if (vkp::d.vsync != on) { vkp::d.vsync = on; vkp::d.wantRecreate = true; } }
inline void setFullscreen(Display& d, bool on) { if (d.window) SDL_SetWindowFullscreen(d.window, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); }
inline void setWindowSize(Display& d, int w, int h) { if (d.window) { SDL_SetWindowSize(d.window, w, h); SDL_SetWindowPosition(d.window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); } }
inline void beginFrame(Display& d, int& w, int& h) { SDL_Vulkan_GetDrawableSize(d.window, &w, &h); d.width = w; d.height = h; d.beginStatus = 0; ::gfx::vkBeginFrame(w, h); }
inline void endFrame(Display& d) { if (d.window) ::gfx::vkEndFrame(); ++d.frameCount; }
inline void closeDisplay(Display& d) { vkp::close(); if (d.window) SDL_DestroyWindow(d.window); d.window = nullptr; d.open = false; SDL_Quit(); }
#else
inline bool openDisplay(Display& d, const char* title, int w, int h, bool windowed, bool gles, int msaa) {
    SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0 && SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    // 3.6.10.2 the PC asks for OpenGL 4.6 first, then 4.5, then 3.3 (what the game needed before): a driver too old for 4.x
    // still runs it as it was. OpenGL ES (phones, --gles) stays 3.0. glVersion: what was made (major*10+minor)
    static const int WANT[][2] = { { 4, 6 }, { 4, 5 }, { 3, 3 } };
    for (int v = gles ? 2 : (glForce33 ? 2 : 0); v < 3 && !d.context; v++) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, gles ? 3 : WANT[v][0]); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, gles ? 0 : WANT[v][1]);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, gles ? SDL_GL_CONTEXT_PROFILE_ES : SDL_GL_CONTEXT_PROFILE_CORE);
        for (int samples = msaa; samples >= 0 && !d.context; samples -= 4) {
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples ? 1 : 0); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
            d.window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
                SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
            if (d.window) { d.context = SDL_GL_CreateContext(d.window); if (!d.context) { SDL_DestroyWindow(d.window); d.window = nullptr; } }
        }
        if (d.context) glVersion = gles ? 30 : WANT[v][0] * 10 + WANT[v][1];
    }
    if (!d.context) { SDL_Quit(); return false; }
    d.open = true; SDL_GL_SetSwapInterval(1); return true;
}
inline void* window(const Display& d) { return d.window; }
inline bool displayExtension(const char* name) { return SDL_GL_ExtensionSupported(name) == SDL_TRUE; }
inline void displaySize(const Display& d, int& w, int& h) {
    SDL_DisplayMode dm; int idx = std::max(0, SDL_GetWindowDisplayIndex(d.window));
    if (SDL_GetDesktopDisplayMode(idx, &dm) == 0) { w = dm.w; h = dm.h; } else { w = d.width; h = d.height; }
}
inline void setVsync(bool on) { SDL_GL_SetSwapInterval(on ? 1 : 0); }
inline void setFullscreen(Display& d, bool on) { if (d.window) SDL_SetWindowFullscreen(d.window, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); }
inline void setWindowSize(Display& d, int w, int h) { if (d.window) { SDL_SetWindowSize(d.window, w, h); SDL_SetWindowPosition(d.window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); } }
inline void beginFrame(Display& d, int& w, int& h) { SDL_GL_GetDrawableSize(d.window, &w, &h); d.width = w; d.height = h; d.beginStatus = 0; }
inline void endFrame(Display& d) { if (d.window) SDL_GL_SwapWindow(d.window); ++d.frameCount; }
inline void closeDisplay(Display& d) {
    if (d.context) SDL_GL_DeleteContext(d.context); if (d.window) SDL_DestroyWindow(d.window);
    d.context = nullptr; d.window = nullptr; d.open = false; SDL_Quit();
}
#endif

// ---- clock ----
inline uint64_t ticks() { return SDL_GetPerformanceCounter(); }
inline double tickFreq() { return (double)SDL_GetPerformanceFrequency(); }
inline double nowSec() { return (double)ticks() / tickFreq(); }

// ---- threads ----
struct Atomic { SDL_atomic_t a; };
inline void atomicSet(Atomic& x, int v) { SDL_AtomicSet(&x.a, v); }
inline int atomicGet(Atomic& x) { return SDL_AtomicGet(&x.a); }
// start a detached thread; if the platform cannot make one, the caller runs fn(arg) itself
inline void runDetached(int (*fn)(void*), void* arg, const char* name) {
    SDL_Thread* t = SDL_CreateThread(fn, name, arg); if (t) SDL_DetachThread(t); else fn(arg);
}

// ---- audio: a float stereo stream at the platform sample rate, pulled by the device through `cb` ----
using AudioCB = void (*)(void* user, uint8_t* stream, int bytes);
inline uint32_t audioOpen(AudioCB cb, bool& ok) {
    SDL_AudioSpec want = {}, have; want.freq = 44100; want.format = AUDIO_F32SYS; want.channels = 2; want.samples = 1024; want.callback = cb;
    SDL_AudioDeviceID d = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0); ok = d != 0; return d;
}
inline void audioPause(uint32_t dev, bool paused) { SDL_PauseAudioDevice((SDL_AudioDeviceID)dev, paused ? 1 : 0); }
inline void audioLock(uint32_t dev) { SDL_LockAudioDevice((SDL_AudioDeviceID)dev); }
inline void audioUnlock(uint32_t dev) { SDL_UnlockAudioDevice((SDL_AudioDeviceID)dev); }
inline void audioClose(uint32_t dev) { SDL_CloseAudioDevice((SDL_AudioDeviceID)dev); }

// ---- gamepad (polled state; button and axis numbering is ours, not the platform's) ----
enum PadAxis { AX_LX, AX_LY, AX_RX, AX_RY, AX_TRIG_L, AX_TRIG_R };   // sticks -32768..32767, triggers 0..32767
enum PadBtn { BT_A, BT_B, BT_X, BT_LB, BT_RB, BT_LSTICK, BT_RSTICK };
struct Pad;
inline int padCount() { return SDL_NumJoysticks(); }
inline bool padIsController(int i) { return SDL_IsGameController(i) != 0; }
inline Pad* padOpen(int i) { return (Pad*)SDL_GameControllerOpen(i); }
inline int16_t padAxisRaw(Pad* p, PadAxis a) {
    static const SDL_GameControllerAxis m[] = { SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY, SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY, SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_CONTROLLER_AXIS_TRIGGERRIGHT };
    return SDL_GameControllerGetAxis((SDL_GameController*)p, m[a]);
}
inline bool padButton(Pad* p, PadBtn b) {
    static const SDL_GameControllerButton m[] = { SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK };
    return SDL_GameControllerGetButton((SDL_GameController*)p, m[b]) != 0;
}
inline void padRumble(Pad* p, uint16_t lo, uint16_t hi, uint32_t ms) { SDL_GameControllerRumble((SDL_GameController*)p, lo, hi, ms); }

// ---- dialogs and logs ----
inline void logLine(const char* s) { SDL_Log("%s", s); }
inline void errorBox(const char* title, const char* msg) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, msg, nullptr); }

// ---- storage (Android only: the app's private folder) ----
#ifdef __ANDROID__
inline const char* internalStorage() { return SDL_AndroidGetInternalStoragePath(); }
inline const char* externalStorage() { return SDL_AndroidGetExternalStoragePath(); }   // (3.7.6 Android/data/<the app>/files: reachable over USB)
#endif

// ---- input events ----
// The game's main loop reads only the list filled by pollEvents(). Key numbers are SDL's (keycodes and
// scancodes), so saved bindings and the tests' --press/--hold names keep working. Mouse and touch carry
// SDL's raw fields unchanged, including the touch-as-mouse flag, so their behaviour is exactly as before.
enum EvType : uint8_t {
    EV_QUIT, EV_KEY_DOWN, EV_KEY_UP, EV_TEXT, EV_PAD_DOWN, EV_PAD_UP, EV_PAD_ADDED,
    EV_FINGER_DOWN, EV_FINGER_MOVE, EV_FINGER_UP,
    EV_MOUSE_DOWN, EV_MOUSE_UP, EV_MOUSE_MOVE, EV_MOUSE_WHEEL,
    EV_BG_ENTER, EV_FG_ENTER, EV_WINDOW_RESIZED
};
struct Event {
    EvType type;
    int key = 0, scancode = 0; bool repeat = false;   // EV_KEY_*
    char text[32] = {};                                // EV_TEXT (UTF-8, as SDL gives it)
    int button = 0;                                    // EV_PAD_*: plat::PadBtn-style SDL button id; EV_MOUSE_*: SDL button
    int padIndex = 0;                                  // EV_PAD_ADDED: device index to open
    int64_t fingerId = 0; float x = 0, y = 0;          // EV_FINGER_* (normalised 0..1) and EV_MOUSE_* (pixels)
    float xrel = 0, yrel = 0; uint32_t which = 0;      // EV_MOUSE_*: relative motion, and the SDL device id ('which')
    int w = 0, h = 0;                                  // EV_WINDOW_RESIZED
};
// the SDL touch-as-mouse marker, so the game can tell real mice from touch input
inline uint32_t touchMouseId() { return SDL_TOUCH_MOUSEID; }
// fill `out` with everything waiting; returns false once the queue is empty
inline bool pollEvents(std::vector<Event>& out) {
    out.clear(); SDL_Event e;
    while (SDL_PollEvent(&e)) {
        Event v{}; bool keep = true;
        switch (e.type) {
        case SDL_QUIT: v.type = EV_QUIT; break;
        case SDL_KEYDOWN: case SDL_KEYUP:
            v.type = e.type == SDL_KEYDOWN ? EV_KEY_DOWN : EV_KEY_UP; v.key = e.key.keysym.sym; v.scancode = e.key.keysym.scancode; v.repeat = e.key.repeat != 0; break;
        case SDL_TEXTINPUT: v.type = EV_TEXT; snprintf(v.text, sizeof v.text, "%s", e.text.text); break;
        case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP:
            v.type = e.type == SDL_CONTROLLERBUTTONDOWN ? EV_PAD_DOWN : EV_PAD_UP; v.button = e.cbutton.button; break;
        case SDL_CONTROLLERDEVICEADDED: v.type = EV_PAD_ADDED; v.padIndex = e.cdevice.which; break;
        case SDL_FINGERDOWN: case SDL_FINGERMOTION: case SDL_FINGERUP:
            v.type = e.type == SDL_FINGERDOWN ? EV_FINGER_DOWN : e.type == SDL_FINGERMOTION ? EV_FINGER_MOVE : EV_FINGER_UP;
            v.fingerId = e.tfinger.fingerId; v.x = e.tfinger.x; v.y = e.tfinger.y; break;
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP:
            v.type = e.type == SDL_MOUSEBUTTONDOWN ? EV_MOUSE_DOWN : EV_MOUSE_UP; v.button = e.button.button; v.x = (float)e.button.x; v.y = (float)e.button.y; v.which = e.button.which; break;
        case SDL_MOUSEWHEEL: v.type = EV_MOUSE_WHEEL; v.yrel = (float)e.wheel.y; v.which = e.wheel.which; break;   // (the editor zooms with it)
        case SDL_MOUSEMOTION:
            v.type = EV_MOUSE_MOVE; v.x = (float)e.motion.x; v.y = (float)e.motion.y; v.xrel = (float)e.motion.xrel; v.yrel = (float)e.motion.yrel; v.which = e.motion.which; break;
        case SDL_APP_WILLENTERBACKGROUND: v.type = EV_BG_ENTER; break;
        case SDL_APP_DIDENTERFOREGROUND: v.type = EV_FG_ENTER; break;
        case SDL_WINDOWEVENT:
            keep = e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED; v.type = EV_WINDOW_RESIZED; v.w = e.window.data1; v.h = e.window.data2; break;
        default: keep = false; break;
        }
        if (keep) out.push_back(v);
    }
    return !out.empty();
}
// text input and relative mouse: switched by the game, implemented here
inline void textInput(bool on) { if (on) SDL_StartTextInput(); else SDL_StopTextInput(); }
inline void relativeMouse(bool on) { SDL_SetRelativeMouseMode(on ? SDL_TRUE : SDL_FALSE); }
inline void windowSize(void* win, int& w, int& h) { SDL_GetWindowSize((SDL_Window*)win, &w, &h); }
inline const char* displayError() { return SDL_GetError(); }

} // namespace plat
