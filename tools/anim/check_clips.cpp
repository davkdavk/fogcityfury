// check_clips.cpp - reads src/anim_clips.h back with its own C++ (quat, sample, model) and prints every joint of every
// frame, for tools/anim/fcf_anim.py --check-cpp to hold against what it packed. Also a pose between two frames of
// every clip, and one past the end of every loop, must be whole numbers' worth of sane (finite, bones their length).
//   g++ -std=c++17 -I src tools/anim/check_clips.cpp -o /tmp/check_clips && /tmp/check_clips > /tmp/cpp.txt
#include <stdio.h>
#include "anim_clips.h"
int main() {
    int bad = 0;
    for (int c = 0; c < aclip::NCLIPS; c++) {
        const aclip::Clip& k = aclip::CLIPS[c]; float q[aclip::NB][4], g[aclip::NB][4], p[aclip::NB][3], h[3];
        for (int f = 0; f < k.frames; f++) {
            float t = k.frames > 1 ? k.seconds * f / (k.loop ? k.frames : k.frames - 1) : 0;
            aclip::sample(k, t, q, h); aclip::model(q, h, g, p);
            for (int b = 0; b < aclip::NB; b++) printf("%s %d %d %.5f %.5f %.5f\n", k.name, f, b, p[b][0], p[b][1], p[b][2]);
        }
        for (int i = 0; i < 40; i++) {   // (in between frames, before the start and past the end)
            float t = k.seconds * (-0.5f + 2.0f * i / 39); aclip::sample(k, t, q, h); aclip::model(q, h, g, p);
            for (int b = 1; b < aclip::NB; b++) { int a = aclip::PARENT[b]; float d = 0, r = 0;
                for (int j = 0; j < 3; j++) { float x = p[b][j] - p[a][j]; d += x * x; r += aclip::REST[b][j] * aclip::REST[b][j]; }
                if (!(fabsf(sqrtf(d) - sqrtf(r)) < 2e-4f)) bad++; }
        }
    }
    fprintf(stderr, "%d clips, %d bad bone lengths between frames\n", (int)aclip::NCLIPS, bad);
    return bad ? 1 : 0;
}
