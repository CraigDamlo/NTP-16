// modulation.h - controller destinations and their scalings.
//
// SPDX-License-Identifier: MIT
//
// A source has a depth d (-1..1, the Amount) and a value l (0..1, wheel or pressure). Its contributions are summed
// into a Mods block, which the engine adds to the knob settings once per 32-sample chunk. An LFO is
// another source, with l running -1..1. kDestLfoDepth is for the controllers only: the engine applies it to the LFOs. New destinations are only ever appended.
#pragma once
#include <cmath>

namespace ntp {

enum Dest { kDestOff, kDestPitch, kDestWave, kDestPwm, kDestSpread, kDestFmDepth, kDestDrive, kDestSubLevel, kDestWidth, kDestVolume, kDestLfoDepth, kNumDests };

struct Mods
{
    float pitch = 0.0f;                                  // semitones
    float wave = 0.0f, spread = 0.0f, fm = 0.0f, drive = 0.0f, sub = 0.0f, width = 0.0f;   // added to the knob position, 0..1
    float pwm = 0.0f;                                    // added to the pulse width
    float gain = 1.0f;                                   // volume multiplier: only ducks
};

inline void addMod(Mods& m, int dest, float d, float l)
{
    const float x = d * l;
    switch (dest)
    {
        case kDestPitch:    m.pitch += 12.0f * x; break;
        case kDestWave:     m.wave += x; break;
        case kDestPwm:      m.pwm += 0.45f * x; break;
        case kDestSpread:   m.spread += x; break;
        case kDestFmDepth:  m.fm += x; break;
        case kDestDrive:    m.drive += x; break;
        case kDestSubLevel: m.sub += x; break;
        case kDestWidth:    m.width += x; break;
        case kDestVolume:   m.gain *= 1.0f + 0.5f * (x - std::fabs(d)); break;
        default: break;
    }
}

} // namespace ntp
