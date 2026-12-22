// rules.h - gravity, crashes and nitro: the numbers driving goes by
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
static const float GRAV = 18.0f, EXPLODE_SPEED = 30.0f;
// Nitro: a full tank is NITRO_TANK seconds of boost, and an empty one refills in NITRO_REFILL seconds.
// Running it dry locks it out until the button is released and the tank is back above NITRO_ARM, so holding
// the button on an empty tank refills rather than firing a string of useless bursts.
static const float NITRO_TANK = 2.5f, NITRO_REFILL = 10.0f, NITRO_ARM = 0.18f;
