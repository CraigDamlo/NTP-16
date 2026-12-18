// shaped_env.h - ADSR envelope with true time-based stages and a per-stage curve.
//
// SPDX-License-Identifier: MIT
//
// Time semantics (what the drawing on the ENVELOPE page shows):
//   Attack  = time to rise from the current level to full level
//   Decay   = time to fall from full level to the sustain level
//   Release = time to fall from the level at note-off to silence
// Every stage ends exactly on time, whatever its curve.
//
// Curve per stage, c in [-1, +1]:
//    0   straight line
//   +c   "fast then slow" (analog-style exponential); +1 is strongly exponential
//   -c   "slow then fast" (the mirror image)
// shape(p, c) maps progress p in [0,1] to eased progress in [0,1], with shape(0)=0 and shape(1)=1 for every c.
#pragma once
#include <algorithm>
#include <cmath>

namespace ntp {

inline float shape(float p, float c)
{
    const float k = 9.0f * std::fabs(c);                 // 9 = about -78 dB at the end of the stage, like an analog RC envelope
    if (k < 1.0e-3f) return p;
    const float den = 1.0f - std::exp(-k);
    if (c > 0.0f) return (1.0f - std::exp(-k * p)) / den;
    return (std::exp(-k * (1.0f - p)) - std::exp(-k)) / den;
}

class ShapedEnv
{
public:
    void setSampleRate(double sr) { sr_ = (float)sr; smooth_ = 1.0f - std::exp(-1.0f / (0.005f * sr_)); }

    // Times in milliseconds, sustain 0..1, curves -1..+1. Cheap enough to call every block.
    void set(float aMs, float dMs, float sustain, float rMs, float cA, float cD, float cR)
    {
        dpA_ = perSample(aMs); dpD_ = perSample(dMs); dpR_ = perSample(rMs);
        sus_ = std::min(1.0f, std::max(0.0f, sustain));
        cA_ = cA; cD_ = cD; cR_ = cR;
    }

    void noteOn()  { stage_ = Attack; p_ = 0.0; from_ = level_; }                      // attack starts from wherever the level is
    void noteOff() { if (stage_ != Idle && stage_ != Release) { stage_ = Release; p_ = 0.0; from_ = level_; } }
    // A voice that is being stolen: fade it out over a few milliseconds from wherever it is, whatever the Release setting.
    void fadeOut(float ms) { if (stage_ == Idle) return; stage_ = Release; p_ = 0.0; from_ = level_; dpR_ = perSample(ms); cR_ = 0.0f; }
    void reset()   { stage_ = Idle; p_ = 0.0; level_ = 0.0f; from_ = 0.0f; }
    bool isActive() const { return stage_ != Idle; }
    float level() const { return level_; }

    float process()
    {
        switch (stage_)
        {
        case Attack:
            p_ += dpA_;
            if (p_ >= 1.0) { level_ = 1.0f; stage_ = Decay; p_ = 0.0; }
            else level_ = from_ + (1.0f - from_) * shape((float)p_, cA_);
            break;
        case Decay:
            p_ += dpD_;
            if (p_ >= 1.0) { level_ = sus_; stage_ = Sustain; }
            else level_ = 1.0f + (sus_ - 1.0f) * shape((float)p_, cD_);
            break;
        case Sustain:
            level_ += (sus_ - level_) * smooth_;                                         // follows the Sustain control smoothly
            break;
        case Release:
            p_ += dpR_;
            if (p_ >= 1.0) { level_ = 0.0f; stage_ = Idle; }
            else level_ = from_ * (1.0f - shape((float)p_, cR_));
            break;
        case Idle: break;
        }
        return level_;
    }

private:
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    double perSample(float ms) const { return 1.0 / std::max(1.0, (double)ms * 0.001 * sr_); }

    Stage stage_ = Idle;
    float sr_ = 44100.0f, smooth_ = 0.01f;
    double p_ = 0.0, dpA_ = 0.01, dpD_ = 0.01, dpR_ = 0.01;        // stage progress in double so stage lengths are exact
    float from_ = 0.0f, level_ = 0.0f, sus_ = 0.8f, cA_ = 0.0f, cD_ = 0.0f, cR_ = 0.0f;
};

} // namespace ntp
