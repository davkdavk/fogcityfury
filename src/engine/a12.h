// a12.h - the A12 Engine, for a game of your own: include this one file and nothing of Fog City Fury's comes with it
// 6.0 (docs/MODULES.md, docs/ENGINE.md; a whole small game made from it: examples/island). Everything here is platform,
// base or engine; a test compiles it alone, so it stays that way. Fog City Fury itself includes the same files, one by
// one and in its own order, from game.cpp.
#pragma once
#include <ctime>
#include "../base/base.h"             // maths, meshes, text; the window, input and threads (platform.h); graphics (gfx.h)
#include "../base/shaders.h"          // the game's shaders, to use or to leave
#include "../base/detail.h"
#include "world.h"                    // islands: terrain, roads, towns, what you stand on and bump into
#include "../base/rt.h"
#include "weather.h"                  // its kinds, how it turns, what it does to the road's grip
#include "waves.h"                    // the sea's height anywhere
#include "../base/particles.h"
#include "audio.h"                    // sounds made as they play: tone(), the music
#include "the_world.h"                // W, the world you are in
#include "net.h"                      // the protocol the servers speak
#include "../platform/paths.h"
#include "trackfile.h"                // worlds as text files
#include "tracks_dir.h"
#include "driveprobe.h"
#include "trackcache.h"
#include "radio.h"
#include "../base/watersim.h"
#include "bt.h"                       // a very small behaviour tree
#include "modelload.h"
#include "gltf.h"
#include "interior.h"
#include "q2level.h"                  // Quake 2 maps
#include "../base/facades.h"
#include "../base/walltex.h"
