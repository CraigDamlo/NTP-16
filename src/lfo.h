// lfo.h - LFO shapes, modes and tempo maths.
//
// SPDX-License-Identifier: MIT
//
// All shapes start at 0 (the square starts high), run from -1 to 1 and average zero over a cycle. The engine evaluates
// them once per 32-sample chunk and slews the result over 2 ms, so the edges of the saw and square cannot click.
#pragma once
#include <cmath>

namespace ntp {

constexpr int kNumLfos = 4;
enum LfoShape { kLfoSine, kLfoTri, kLfoSaw, kLfoSqr };
enum LfoMode  { kLfoFree, kLfoNote, kLfoTempo, kLfoTempoNote };
constexpr float kLfoSlewSeconds = 0.002f;

inline bool lfoSynced(int mode)   { return mode == kLfoTempo || mode == kLfoTempoNote; }
inline bool lfoRestarts(int mode) { return mode == kLfoNote || mode == kLfoTempoNote; }

inline float lfoShape(int shape, float p)          // p = phase, 0..1
{
    switch (shape)
    {
        case kLfoTri: return p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
        case kLfoSaw: return p < 0.5f ? 2.0f * p : 2.0f * p - 2.0f;          // rises, drops half way
        case kLfoSqr: return p < 0.5f ? 1.0f : -1.0f;
        default:      return std::sin(6.28318530718f * p);
    }
}

// Tempo modes: the Speed knob picks one of eight note lengths (4/4 bars), slowest first.
constexpr int kNumLfoDivisions = 8;
inline const char* lfoDivisionName(int d)
{
    static const char* const names[kNumLfoDivisions] = {"4 bar", "2 bar", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32"};
    return names[d];
}
inline int lfoDivision(float knob01)
{
    const int d = (int)std::lround(knob01 * (float)(kNumLfoDivisions - 1));
    return d < 0 ? 0 : (d >= kNumLfoDivisions ? kNumLfoDivisions - 1 : d);
}
inline float lfoSyncHz(int division, double bpm)
{
    const float beats = 16.0f / (float)(1 << division);                      // quarter notes per cycle
    const float t = (bpm > 1.0 && bpm < 999.0) ? (float)bpm : 120.0f;
    return t / (60.0f * beats);
}

} // namespace ntp
