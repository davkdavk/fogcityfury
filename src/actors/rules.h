// rules.h - gravity, crashes and nitro: the numbers driving goes by
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
static float& GRAV = cv::f("car_gravity", 18, 1, 100, "gravity on cars"); static float& EXPLODE_SPEED = cv::f("car_explode", 30, 1, 500, "how hard a crash blows a car up, metres a second");
// Nitro: a full tank is NITRO_TANK seconds of boost, and an empty one refills in NITRO_REFILL seconds.
// Running it dry locks it out until the button is released and the tank is back above NITRO_ARM, so holding
// the button on an empty tank refills rather than firing a string of useless bursts.
static float& NITRO_TANK = cv::f("car_nitro", 2.5f, 0, 100, "seconds of nitro in a full tank"); static float& NITRO_REFILL = cv::f("car_nitro_refill", 10, 0.1f, 600, "seconds an empty tank takes to fill"); static const float NITRO_ARM = 0.18f;
