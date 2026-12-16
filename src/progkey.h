// progkey.h - 5.1 a program's key (docs/VULKAN.md 2): FNV-1a 64 over its source strings, a 0x01 byte between them, in the
// order of the make call's arguments (the name not included). gfx_gl.h's FCF_DUMP_PROGS and the Vulkan backend share it
#pragma once
#include <cstdint>
static inline uint64_t progKey(const char* const* parts, int n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (int i = 0; i < n; i++) {
        if (i) { h ^= 0x01; h *= 0x100000001b3ull; }   // the separator
        for (const unsigned char* p = (const unsigned char*)parts[i]; *p; p++) { h ^= *p; h *= 0x100000001b3ull; }
    }
    return h;
}
