// wave_shapes.h - the four oscillator shapes and the Wave knob's morph-with-detents mapping.
//
// SPDX-License-Identifier: MIT
//
// One Wave knob sweeps through four shapes in order of increasing harmonic richness:
//     Sine  ->  Triangle  ->  Saw  ->  Pulse            (knob stops at 0, 1/3, 2/3 and 1)
// Between two stops the neighbouring shapes crossfade. Around every stop there is a small "sticky" zone where the shape is
// pure, which acts like a detent. Only two shapes are ever computed at once.
//
// Phase convention: every shape is a function of the oscillator phase t in [0,1) and the per-sample phase step dt. All of
// them start at their minimum (-1) at t = 0, except pulse, which starts high; sine, triangle and saw are therefore in step.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace ntp {

enum Shape { kSine = 0, kTriangle = 1, kSaw = 2, kPulse = 3 };

// ---- the Wave knob ---------------------------------------------------------------------------------------------
struct WaveMap { int a; int b; float mix; };            // output = (1-mix) * shape a + mix * shape b,  b = a + 1

// x: knob position 0..1. sticky: width of the pure zone on each side of a stop, as a fraction of one segment
// (0.12 of a segment is 4% of the whole knob).
inline WaveMap mapWave(float x, float sticky = 0.12f)
{
    x = std::min(1.0f, std::max(0.0f, x));
    const float t = x * 3.0f;
    int i = (int)t; if (i > 2) i = 2;
    const float f = t - (float)i;
    float m;
    if (f <= sticky) m = 0.0f;
    else if (f >= 1.0f - sticky) m = 1.0f;
    else { const float s = (f - sticky) / (1.0f - 2.0f * sticky); m = s * s * (3.0f - 2.0f * s); }   // smoothstep crossfade
    return {i, i + 1, m};
}

inline const char* shapeName(int s) { static const char* n[4] = {"Sine", "Triangle", "Saw", "Pulse"}; return n[s & 3]; }
inline const char* shapeShort(int s) { static const char* n[4] = {"Sin", "Tri", "Saw", "Pls"}; return n[s & 3]; }

// Text for the parameter readout: a full name on a stop, "Saw>Pls 40" between two stops (40 = percent of the way to the
// second shape; no % sign, because the on-screen label is only 156 px wide).
inline std::string waveLabel(float x)
{
    const WaveMap w = mapWave(x);
    if (w.mix <= 0.0f) return shapeName(w.a);
    if (w.mix >= 1.0f) return shapeName(w.b);
    const int pct = std::min(99, std::max(1, (int)(w.mix * 100.0f + 0.5f)));          // never 0 or 100 while crossfading
    char buf[32]; std::snprintf(buf, sizeof buf, "%s>%s %d", shapeShort(w.a), shapeShort(w.b), pct);
    return buf;
}

// ---- level matching: every pure shape has the same RMS as the saw, so sweeping the knob does not change the loudness ----
inline float shapeGain(int s, float pw)
{
    if (s == kSine) return 0.8165f;                                                     // sine RMS 0.707 -> 0.577
    if (s == kPulse) { const float r = 2.0f * std::sqrt(pw * (1.0f - pw)); return 0.5774f / std::max(r, 0.2f); }   // pulse RMS = 2 sqrt(pw (1-pw))
    return 1.0f;                                                                        // triangle and saw: RMS 0.577
}

// ---- band-limiting residuals ------------------------------------------------------------------------------------
inline float polyBlep(float t, float dt)               // step discontinuity, 2-point
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
inline float polyBlamp(float t, float dt)              // slope discontinuity (a corner), 2-point
{
    if (t < dt) { t = t / dt - 1.0f; return -1.0f / 3.0f * t * t * t; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt + 1.0f; return 1.0f / 3.0f * t * t * t; }
    return 0.0f;
}

// ---- the shapes --------------------------------------------------------------------------------------------------
struct SineLUT                                         // -cos(2 pi t), 2048 points, linear interpolation (error about -118 dB)
{
    float v[2050];
    SineLUT() { for (int i = 0; i < 2050; ++i) v[i] = (float)-std::cos(6.283185307179586 * i / 2048.0); }
    float operator()(float t) const { const float x = t * 2048.0f; const int i = (int)x; const float f = x - (float)i; return v[i] + (v[i + 1] - v[i]) * f; }
};

inline float sawShape(float t, float dt) { return (2.0f * t - 1.0f) - polyBlep(t, dt); }

inline float triShape(float t, float dt)               // -1 at t = 0, +1 at t = 0.5; corners smoothed with polyBLAMP
{
    float y = t < 0.5f ? -1.0f + 4.0f * t : 3.0f - 4.0f * t;
    y += 4.0f * dt * polyBlamp(t, dt);                 // minimum at t = 0 (slope -4 -> +4, change 8; x0.5 for the 2-point kernel)
    float t2 = t + 0.5f; if (t2 >= 1.0f) t2 -= 1.0f;
    y -= 4.0f * dt * polyBlamp(t2, dt);                // maximum at t = 0.5 (slope +4 -> -4)
    return y;
}

inline float pulseShape(float t, float dt, float pw)   // DC removed so changing PWM does not shift the output
{
    float p = (t < pw ? 1.0f : -1.0f) + polyBlep(t, dt);
    float t2 = t + 1.0f - pw; if (t2 >= 1.0f) t2 -= 1.0f;
    p -= polyBlep(t2, dt);
    return p - (2.0f * pw - 1.0f);
}

inline float shapeAt(int s, const SineLUT& sine, float t, float dt, float pw)
{
    switch (s) { case kSine: return sine(t); case kTriangle: return triShape(t, dt); case kSaw: return sawShape(t, dt); default: return pulseShape(t, dt, pw); }
}

} // namespace ntp
