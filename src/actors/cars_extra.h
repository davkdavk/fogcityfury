// cars_extra.h - written by tools/blender/fcf_car.py from models/*/car.json; do not edit. The added cars' models
// and unlock codes (an empty code: there from the start). Included by model.h.
#pragma once
#include "../data/model_bananaracer.h"
#include "../data/model_cubano.h"
static const CarModel EXTRA_bananaracer = { model_bananaracer::BODY_V, model_bananaracer::BODY_NV, model_bananaracer::BODY_I, model_bananaracer::BODY_NI,
    model_bananaracer::WHEEL_V, model_bananaracer::WHEEL_NV, model_bananaracer::WHEEL_I, model_bananaracer::WHEEL_NI, model_bananaracer::WHEEL_R, model_bananaracer::AO, model_bananaracer::AO_N, 1.12f };
static const CarModel EXTRA_cubano = { model_cubano::BODY_V, model_cubano::BODY_NV, model_cubano::BODY_I, model_cubano::BODY_NI,
    model_cubano::WHEEL_V, model_cubano::WHEEL_NV, model_cubano::WHEEL_I, model_cubano::WHEEL_NI, model_cubano::WHEEL_R, model_cubano::AO, model_cubano::AO_N, 1.12f };
static const int NEXTRA = 2;
static const CarModel* const EXTRA_MODELS[] = { &EXTRA_bananaracer, &EXTRA_cubano, nullptr };
static const char* const EXTRA_CODES[] = { "", "", nullptr };
