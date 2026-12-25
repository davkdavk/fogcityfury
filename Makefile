CXX ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wno-unused-function -Wno-misleading-indentation
SDL_CFLAGS := $(shell pkg-config --cflags sdl2)
SDL_LIBS := $(shell pkg-config --libs sdl2)

default: all

# 6.0 a quicker build for working on the game here (tools/dev.py): the pictures, models and sounds compiled once and kept
dev:
	python3 tools/dev.py
.PHONY: dev

# 3.6.10.73 ray-traced lighting (docs/RT.md): built in when the Vulkan headers are here (libvulkan-dev). Only the headers:
# the loader is opened at run time, so the game still starts, with the shadow map, on a machine without Vulkan.
# RT=0 leaves it out
RT ?= $(shell test -f /usr/include/vulkan/vulkan_core.h && echo 1)
RT_FLAGS := $(if $(filter 1,$(RT)),-DFCF_RT)
# 6.7 Jolt Physics (third_party/jolt, MIT) with the game's side of it (src/engine/rigid.cpp), once, into a library for Linux
# and one for Windows; -DFCF_JOLT is what tells the game it is there. JOLT=0 leaves it out: no cases or chips on the floor.
JOLT ?= 1
JOLT_SRC := $(shell find third_party/jolt/Jolt -name '*.cpp') src/engine/rigid.cpp
JOLT_FLAGS = -O2 -std=c++17 -DNDEBUG -DFCF_JOLT -Ithird_party/jolt -w
build/jolt/linux/%.o: %.cpp src/engine/rigid.h
	@mkdir -p $(@D) && $(CXX) $(JOLT_FLAGS) -c -o $@ $<
build/jolt/win/%.o: %.cpp src/engine/rigid.h
	@mkdir -p $(@D) && $(MINGW_CXX) $(JOLT_FLAGS) -D_USE_MATH_DEFINES -c -o $@ $<
build/jolt/linux.a: $(JOLT_SRC:%.cpp=build/jolt/linux/%.o)
	@rm -f $@ && ar rcs $@ $^
build/jolt/win.a: $(JOLT_SRC:%.cpp=build/jolt/win/%.o)
	@rm -f $@ && x86_64-w64-mingw32-ar rcs $@ $^
ifeq ($(JOLT),1)
JOLT_L := build/jolt/linux.a
JOLT_W := build/jolt/win.a
JOLT_D := -DFCF_JOLT
endif

fogcityfury: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h) $(wildcard src/rt/*.comp) $(JOLT_L)
	$(CXX) $(CXXFLAGS) $(RT_FLAGS) $(SDL_CFLAGS) -o $@ $(JOLT_D) src/game.cpp $(JOLT_L) $(SDL_LIBS) -lGL -lm -lpthread

# the ray tracer's compute shaders to SPIR-V, into src/data/rt_spirv.h (checked in; needs glslangValidator)
# 4.0 the interiors (docs/INTERIORS.md): the shops' .glb files made from nothing (4.1 a kit and a generator: four kinds, two widths), then every .glb in assets/interiors into src/data/interior_data.h
interiors: tools/interiors/make_shops.py tools/interiors/embed.py
	python3 -I tools/interiors/make_shops.py assets/interiors
	python3 -I tools/interiors/embed.py src/data/interior_data.h assets/interiors/*.glb

rt-shaders: src/rt/trace.comp src/rt/denoise.comp src/rt/spatial.comp src/rt/embed.py
	glslangValidator -V --target-env vulkan1.2 -o /tmp/fcf_trace.spv src/rt/trace.comp
	glslangValidator -V --target-env vulkan1.2 -o /tmp/fcf_denoise.spv src/rt/denoise.comp
	glslangValidator -V --target-env vulkan1.2 -o /tmp/fcf_spatial.spv src/rt/spatial.comp
	python3 -I src/rt/embed.py src/data/rt_spirv.h SPV_TRACE=/tmp/fcf_trace.spv SPV_DENOISE=/tmp/fcf_denoise.spv SPV_SPATIAL=/tmp/fcf_spatial.spv
	rm -f /tmp/fcf_trace.spv /tmp/fcf_denoise.spv /tmp/fcf_spatial.spv

# 5.1 the Vulkan renderer's shaders (docs/VULKAN.md 2): every program the GL build makes, rewritten for Vulkan and compiled
# to SPIR-V, into src/data/vk_shaders.h (checked in; needs Xvfb and glslangValidator). The GL build is made with the ray tracer
# always (-DFCF_RT, whatever RT says), as the Vulkan build is: FS_COMMON, and so the programs' keys, differ with FCF_RT. Its
# G-buffer program is made in a dump (FCF_DUMP_PROGS) even where this machine cannot trace
fogcityfury-glrt: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h) $(wildcard src/rt/*.comp) $(JOLT_L)
	$(CXX) $(CXXFLAGS) -DFCF_RT $(SDL_CFLAGS) -o $@ $(JOLT_D) src/game.cpp $(JOLT_L) $(SDL_LIBS) -lGL -lm -lpthread
vk-shaders: fogcityfury-glrt tools/vk/gen_shaders.py
	python3 -I tools/vk/gen_shaders.py src/data/vk_shaders.h --bin fogcityfury-glrt

# the game in a web page (3.0): WebAssembly + WebGL2, built with Emscripten (emsdk). Puts web/fcf.js and web/fcf.wasm
# beside web/index.html; copy those three to the site. See docs/WEB.md
EMXX ?= em++
web: web/fcf.js
web/fcf.js: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h)
	$(EMXX) -O2 -std=c++17 -Wno-unused-function -Wno-switch -DFCF_GLES src/game.cpp -o web/fcf.js \
	  -sUSE_SDL=2 -sUSE_WEBGL2=1 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sFULL_ES3=1 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456 \
	  -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sTOTAL_STACK=5242880 -lidbfs.js -sEXPORTED_RUNTIME_METHODS=FS

# the same game on OpenGL ES 3.0 (what the Android build uses), for testing that code path on Linux with Mesa
gles: fogcityfury-gles
fogcityfury-gles: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h)
	$(CXX) $(CXXFLAGS) -DFCF_GLES -DFCF_MOBILE $(SDL_CFLAGS) -o $@ src/game.cpp $(SDL_LIBS) -lGLESv2 -lm

# dedicated multiplayer server: no SDL or OpenGL needed
fogcityfury-server: src/server.cpp src/brserver.cpp src/engine/net.h
	$(CXX) $(CXXFLAGS) -o $@ src/server.cpp

# 5.1 the Vulkan renderer (docs/VULKAN.md): gfx_vk.h instead of gfx_gl.h, no GL at all. Its shaders are vk_shaders.h
# (make vk-shaders), or until that is checked in a three-program stand-in (vk_shaders_stub.h). The ray tracer is always in
# (-DFCF_RT: it runs on the renderer's own device where the GPU has ray queries; the shaders' keys need it).
# Only the Vulkan headers (libvulkan-dev): the loader is opened at run time through SDL (vk_loader.h), so no -lvulkan
vulkan: fogcityfury-vk
fogcityfury-vk: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h) $(wildcard src/rt/*.comp) $(JOLT_L)
	$(CXX) $(CXXFLAGS) -DFCF_GFX_VK -DFCF_RT $(SDL_CFLAGS) -o $@ $(JOLT_D) src/game.cpp $(JOLT_L) $(SDL_LIBS) -lm -lpthread

# 6.0 a whole small game on the engine alone (examples/island), to copy from
island: examples/island/island.cpp $(wildcard src/*/*.h)
	$(CXX) $(CXXFLAGS) -w -Isrc $(SDL_CFLAGS) -o $@ examples/island/island.cpp $(SDL_LIBS) -lGL -lm

# the event editor: the same engine, opening straight into the event editor (src/tools/evedit.h)
fcfedit: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h) $(JOLT_L)
	$(CXX) $(CXXFLAGS) -DFCF_EVEDIT_APP $(SDL_CFLAGS) -o $@ $(JOLT_D) src/game.cpp $(JOLT_L) $(SDL_LIBS) -lGL -lm -lpthread

all: fogcityfury fogcityfury-server fcfedit fogcityfury-wsbridge

# browser players into the lobbies: WebSocket <-> the lobbies' UDP (3.0; see docs/WEB.md)
fogcityfury-wsbridge: src/wsbridge.cpp
	$(CXX) -O2 -std=c++17 -Wall -o $@ src/wsbridge.cpp

run: fogcityfury
	./fogcityfury

# ---- Windows (cross-compiled from Linux with MinGW-w64) ----
# Needs: apt install g++-mingw-w64-x86-64, and SDL2's MinGW development archive unpacked somewhere:
#   https://github.com/libsdl-org/SDL/releases  ->  SDL2-devel-2.x.y-mingw.tar.gz
#   make windows SDL2_MINGW=/path/to/SDL2-2.x.y/x86_64-w64-mingw32
# Produces self-contained .exe files (SDL2 and the C++ runtime are linked in statically).
MINGW_CXX ?= x86_64-w64-mingw32-g++-posix
SDL2_MINGW ?= ../third_party/sdl2-mingw/SDL2-2.30.9/x86_64-w64-mingw32
WIN_FLAGS = -O2 -std=gnu++17 -Wall -Wno-unused-function -Wno-misleading-indentation -D_USE_MATH_DEFINES -static -static-libgcc -static-libstdc++

# 3.9.7 ray tracing on Windows too (the user): the same Khronos Vulkan headers as the Linux build (libvulkan-dev). MinGW
# doesn't look in /usr/include, so it is given a folder with just them in it. The loader, vulkan-1.dll, is opened at run
# time (rt_vk.h): without it the game runs with the shadow map
WIN_VK := $(if $(filter 1,$(RT)),/tmp/fcf_vkinc)
WIN_RT := $(if $(WIN_VK),-DFCF_RT -isystem $(WIN_VK))
WIN_VK_DEP := $(if $(WIN_VK),$(WIN_VK)/vulkan)
/tmp/fcf_vkinc/vulkan:
	mkdir -p /tmp/fcf_vkinc && ln -sfn /usr/include/vulkan /tmp/fcf_vkinc/vulkan && if [ -d /usr/include/vk_video ]; then ln -sfn /usr/include/vk_video /tmp/fcf_vkinc/vk_video; fi

fogcityfury.exe: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h) $(wildcard src/rt/*.comp) $(JOLT_W) | $(WIN_VK_DEP)
	$(MINGW_CXX) $(WIN_FLAGS) $(WIN_RT) -I$(SDL2_MINGW)/include -o $@ $(JOLT_D) src/game.cpp $(JOLT_W) -L$(SDL2_MINGW)/lib -lmingw32 -lSDL2main -lSDL2 -mwindows \
	  -lopengl32 -lws2_32 -lm -lkernel32 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi -lshell32 -ldinput8

fcfedit.exe: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h) $(JOLT_W) | $(WIN_VK_DEP)
	$(MINGW_CXX) $(WIN_FLAGS) $(WIN_RT) -I$(SDL2_MINGW)/include -DFCF_EVEDIT_APP -o $@ $(JOLT_D) src/game.cpp $(JOLT_W) -L$(SDL2_MINGW)/lib -lmingw32 -lSDL2main -lSDL2 -mwindows \
	  -lopengl32 -lws2_32 -lm -lkernel32 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi -lshell32 -ldinput8

# 5.1 the Vulkan renderer on Windows (make windows-vk): vulkan-1.dll is opened at run time (vk_loader.h), as on Linux,
# so MinGW needs no import library for it; only the headers, from the same folder as the ray tracer's. -DFCF_RT as on Linux
fogcityfury-vk.exe: src/game.cpp $(wildcard src/*.h src/*server.cpp src/*/*.h) $(wildcard src/rt/*.comp) $(JOLT_W) | /tmp/fcf_vkinc/vulkan
	$(MINGW_CXX) $(WIN_FLAGS) -DFCF_GFX_VK -DFCF_RT -isystem /tmp/fcf_vkinc -I$(SDL2_MINGW)/include -o $@ $(JOLT_D) src/game.cpp $(JOLT_W) -L$(SDL2_MINGW)/lib -lmingw32 -lSDL2main -lSDL2 -mwindows \
	  -lws2_32 -lm -lkernel32 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi -lshell32 -ldinput8
windows-vk: fogcityfury-vk.exe

fogcityfury-server.exe: src/server.cpp src/brserver.cpp src/engine/net.h
	$(MINGW_CXX) $(WIN_FLAGS) -o $@ src/server.cpp -lws2_32

windows: fogcityfury.exe fogcityfury-server.exe fcfedit.exe

# headless test suite (no display needed); see docs/TESTING.md
test: fogcityfury fogcityfury-server
	python3 tests/run_tests.py

# as above plus rendering smoke tests under xvfb + Mesa software GL
test-render: fogcityfury fogcityfury-server
	python3 tests/run_tests.py --render

# 5.8.5 the offline builder: give a built Quake 2 map our textures (tools/texturize/fcf_texturize.cpp)
fcf_texturize: tools/texturize/fcf_texturize.cpp src/engine/q2tex.h
	$(CXX) -O2 -std=c++17 -Isrc -o $@ tools/texturize/fcf_texturize.cpp

# 5.8.6 the same by pointing and clicking on the map in 3D
fcf_texpaint: tools/texturize/fcf_texpaint.cpp src/engine/q2tex.h src/data/font_sdf.h
	$(CXX) -O2 -std=c++17 -Isrc $(SDL_CFLAGS) -o $@ tools/texturize/fcf_texpaint.cpp $(SDL_LIBS) -lGL

fcf_texturize.exe: tools/texturize/fcf_texturize.cpp src/engine/q2tex.h
	$(MINGW_CXX) -O2 -std=c++17 -Isrc -static -o $@ tools/texturize/fcf_texturize.cpp

clean:
	rm -f web/fcf.js web/fcf.wasm fogcityfury-glnort fogcityfury-glrt fogcityfury-wsbridge fogcityfury-wsbridge-arm64 fogcityfury fogcityfury-server fogcityfury.exe fogcityfury-server.exe fogcityfury-server-arm64 fogcityfury-server-armhf fogcityfury-gles fogcityfury-vk fogcityfury-vk.exe fcf_texturize fcf_texturize.exe fcf_texpaint

.PHONY: all windows windows-vk vulkan run test test-render clean web vk-shaders

# ARM Linux builds of the dedicated server (Raspberry Pi and other ARM boards), statically linked.
#   sudo apt install g++-aarch64-linux-gnu g++-arm-linux-gnueabihf      (qemu-user-static to test them here)
arm: fogcityfury-server-arm64 fogcityfury-server-armhf fogcityfury-wsbridge-arm64 fogcityfury-gles
fogcityfury-wsbridge-arm64: src/wsbridge.cpp
	aarch64-linux-gnu-g++ -O2 -std=c++17 -Wall -static -o $@ src/wsbridge.cpp
	aarch64-linux-gnu-strip $@
fogcityfury-server-arm64: src/server.cpp src/engine/net.h
	aarch64-linux-gnu-g++ -O2 -std=c++17 -Wall -static -o $@ src/server.cpp
	aarch64-linux-gnu-strip $@
fogcityfury-server-armhf: src/server.cpp src/engine/net.h
	arm-linux-gnueabihf-g++ -O2 -std=c++17 -Wall -static -o $@ src/server.cpp
	arm-linux-gnueabihf-strip $@
