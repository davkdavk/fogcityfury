// progkey.h - 5.1 the key a program is found by in vk_shaders.h (docs/VULKAN.md section 2): FNV-1a 64 over the exact
// source strings the game passes, in the order of the call's arguments, a 0x01 byte between them. The name is not in it.
#pragma once
#include <cstdint>

static inline uint64_t progKey(const char* const* parts, int n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (int i = 0; i < n; i++) {
        if (i) { h ^= 0x01; h *= 0x100000001b3ull; }
        for (const unsigned char* s = (const unsigned char*)(parts[i] ? parts[i] : ""); *s; s++) { h ^= *s; h *= 0x100000001b3ull; }
    }
    return h;
}
