// NTP16.cpp - NTP-16: a 16-slot DCO-style oscillator stack synth for the MPC.
//
// SPDX-License-Identifier: MIT
// By Soap Box Rocket. Inspired by the *concept* of multi-voice digitally controlled
// oscillators (many saw/pulse waves from one core, with unison/octave stacks, detune,
// drift and phase sync). Written from public descriptions of the behaviour only.
//
// Signal flow, per note (up to 8 notes):
//   16 slots, each a band-limited oscillator that morphs Sine - Triangle - Saw - Pulse (one Wave knob, with detents)
//     slot pitch = note + coarse + fine + layout offset (unison / octaves / fifths)
//                  + spread (even or random static detune) + drift (slow random walk)
//     FM: one sine modulator per note scales every slot's frequency
//     sync: phases are reset on note-on (and optionally repeatedly) with a skew
//   -> slots panned across the stereo field (Width) + sub sine -> shaped ADSR * velocity
//   -> sum of notes -> Drive (tanh) -> Volume -> out
//
// Controllers: Mod Wheel (CC 1) and aftertouch (channel or polyphonic) each move one destination (modulation.h).
// LFOs: four, shared by all notes, each with a destination, shape, speed and depth (lfo.h). One mode switch: free or tempo
// speed, with or without a restart on each note. A controller set to "LFO Depth" scales all four depths.
// Effective values are worked out once per 32-sample chunk; the master stage ramps across each chunk.
//
// CPU: total oscillators = Voices x Notes. Default 8 x 4 = 32. Maximum is 16 x 8 = 128.
//
// Parameter order below is PERMANENT once projects exist: append only.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/oscillator.h"
#include "shaped_env.h"
#include "wave_shapes.h"
#include "modulation.h"
#include "lfo.h"
#include "dsp/smoother.h"
#include "dsp/voice.h"
#include "dsp/noise.h"

using namespace mpc::dsp;

class NTP16 : public mpc::Plugin
{
public:
    enum Params
    {
        kVolume, kVoices, kLayout, kOctaves, kNotes,
        kCoarse, kFine, kWave, kPwm,
        kSpread, kSpreadMode, kDrift,
        kDrive, kWidth, kBend,
        kSyncMode, kSyncRate, kSyncSkew,
        kFmDepth, kFmRatio,
        kAttack, kDecay, kSustain, kRelease,
        kAtkCurve, kDecCurve, kRelCurve,
        kSubLevel, kSubOct,
        kWheelDest, kWheelAmt, kTouchDest, kTouchAmt,
        kLfo1Dest, kLfo1Shape, kLfo1Speed, kLfo1Depth, kLfo2Dest, kLfo2Shape, kLfo2Speed, kLfo2Depth,
        kLfo3Dest, kLfo3Shape, kLfo3Speed, kLfo3Depth, kLfo4Dest, kLfo4Shape, kLfo4Speed, kLfo4Depth,
        kLfoMode,
        kNumParams
    };

    static constexpr char kUid[5] = "SmGW";   // must match "uid" in plugin.json

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "NTP-16";
        info.vendor       = "Soap Box Rocket";   // must match plugin.json "manufacturer"
        info.uniqueId     = MPC_FOURCC(kUid[0], kUid[1], kUid[2], kUid[3]);
        info.version      = 1300;
        info.isInstrument = true;
        info.numInputs    = 0;
        info.numOutputs   = 2;
        info.tailSamples  = 0;
        return info;
    }

    NTP16() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        // Parameter 0 is nudged by the host on load: Volume is harmless.
        addParam(floatParam (kIdVolume,  "Volume",      -40.0f, 6.0f, -6.0f, "dB", 1));
        addParam(intParam   ("voices",   "Voices",      1, 16, 8));
        addParam(choiceParam("layout",   "Layout",      {"Unison", "Octaves", "Fifths"}, 0));
        addParam(intParam   ("octaves",  "Octaves",     1, 6, 3));
        addParam(intParam   ("notes",    "Notes",       1, 8, 4));
        addParam(intParam   ("coarse",   "Coarse",      -36, 36, 0, "st"));
        addParam(floatParam ("fine",     "Fine",        -100.0f, 100.0f, 0.0f, "ct", 0));
        addParam(floatParam ("wave",     "Wave",        0.0f, 100.0f, 66.667f, "%", 1));   // Sine - Triangle - Saw - Pulse, with detents
        addParam(floatParam ("pwm",      "PWM",         5.0f, 95.0f, 50.0f, "%", 0));
        addParam(floatParam ("spread",   "Spread",      0.0f, 100.0f, 30.0f, "%", 0));
        addParam(choiceParam("sprmode",  "Spread Mode", {"Even", "Random"}, 0));
        addParam(floatParam ("drift",    "Drift",       0.0f, 100.0f, 15.0f, "%", 0));
        addParam(floatParam ("drive",    "Drive",       0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam ("width",    "Width",       0.0f, 100.0f, 50.0f, "%", 0));
        addParam(intParam   ("bend",     "Bend",        0, 24, 2, "st"));
        addParam(choiceParam("syncmode", "Sync Mode",   {"Free", "Note", "Loop"}, 1));
        addParam(logParam   ("syncrate", "Sync Rate",   0.05f, 20.0f, 1.0f, "Hz", 2));
        addParam(floatParam ("syncskew", "Sync Skew",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam ("fmdepth",  "FM Depth",    0.0f, 100.0f, 0.0f, "%", 0));
        addParam(logParam   ("fmratio",  "FM Ratio",    0.25f, 8.0f, 1.0f, "x", 2));
        addParam(logParam   ("attack",   "Attack",      1.0f, 5000.0f, 5.0f, "ms", 0));
        addParam(logParam   ("decay",    "Decay",       1.0f, 5000.0f, 300.0f, "ms", 0));
        addParam(floatParam ("sustain",  "Sustain",     0.0f, 100.0f, 80.0f, "%", 0));
        addParam(logParam   ("release",  "Release",     1.0f, 5000.0f, 250.0f, "ms", 0));
        // Appended after the first 24: per-stage envelope curves. 0 = straight line, + = fast-then-slow (exponential), - = mirror.
        addParam(floatParam ("atkcurve", "Atk Curve",   -100.0f, 100.0f, 30.0f, "%", 0));
        addParam(floatParam ("deccurve", "Dec Curve",   -100.0f, 100.0f, 60.0f, "%", 0));
        addParam(floatParam ("relcurve", "Rel Curve",   -100.0f, 100.0f, 60.0f, "%", 0));
        // Appended after the envelope curves: a sub oscillator. One sine per note, one or two octaves below the note.
        addParam(floatParam ("sublevel", "Sub Level",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(choiceParam("suboct",   "Sub Octave",  {"-1 Oct", "-2 Oct"}, 0));
        // Appended in 1.1: controllers. The destination order matches ntp::Dest.
        const std::vector<std::string> dests = {"Off", "Pitch", "Wave", "PWM", "Spread", "FM Depth", "Drive", "Sub Level", "Width", "Volume"};
        std::vector<std::string> ctlDests = dests; ctlDests.push_back("LFO Depth");      // 1.2: controllers only
        addParam(choiceParam("wheeldest", "Wheel Dest",   ctlDests, 0));
        addParam(floatParam ("wheelamt",  "Wheel Amount", -100.0f, 100.0f, 0.0f, "%", 0));
        addParam(choiceParam("touchdest", "Touch Dest",   ctlDests, 0));
        addParam(floatParam ("touchamt",  "Touch Amount", -100.0f, 100.0f, 0.0f, "%", 0));
        // Appended in 1.2: four LFOs, then their shared mode.
        for (int i = 0; i < ntp::kNumLfos; ++i)
        {
            const std::string id = "lfo" + std::to_string(i + 1), name = "LFO" + std::to_string(i + 1) + " ";
            addParam(choiceParam((id + "dest").c_str(),  (name + "Dest").c_str(),  dests, 0));
            addParam(choiceParam((id + "shape").c_str(), (name + "Shape").c_str(), {"Sine", "Tri", "Saw", "Sqr"}, 0));
            addParam(logParam   ((id + "speed").c_str(), (name + "Speed").c_str(), 0.05f, 20.0f, 2.0f, "Hz", 2));
            addParam(floatParam ((id + "depth").c_str(), (name + "Depth").c_str(), -100.0f, 100.0f, 0.0f, "%", 1));
        }
        addParam(choiceParam("lfomode", "LFO Mode", {"Free", "Note", "Sync", "S+N"}, 0));

        if (numParams() != kNumParams) mpc::log("NTP-16: parameter count mismatch (%d vs %d)", numParams(), (int)kNumParams);

        // Per-slot constants: random static detune pattern and drift state.
        Xorshift32 rng(0xC0FFEE11u);
        for (int k = 0; k < kSlots; ++k) { rand_[k] = rng.nextBipolar(); drift_[k] = 0.0f; driftTarget_[k] = rng.nextBipolar(); }

        auto program = [this](const char* name, std::initializer_list<std::pair<int, float>> overrides)
        {
            std::vector<float> v((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) v[(size_t)i] = param(i).def;
            for (const auto& o : overrides) v[(size_t)o.first] = o.second;
            addProgram(name, std::move(v));
        };
        program("Init Core", {});
        program("Phoebus Bass", {{kVoices, 12}, {kNotes, 1}, {kSubLevel, 45}, {kSpread, 35}, {kDrift, 10}, {kWave, 73.3f},
                                 {kSyncMode, 1}, {kSyncSkew, 0}, {kDrive, 30}, {kWidth, 30},
                                 {kAttack, 2}, {kDecay, 300}, {kSustain, 60}, {kRelease, 80},
                                 {kAtkCurve, 60}, {kDecCurve, 80}, {kRelCurve, 80}});
        program("Rover Pad",    {{kVoices, 16}, {kNotes, 6}, {kLayout, 1}, {kOctaves, 2}, {kSpread, 60}, {kSpreadMode, 1},
                                 {kDrift, 40}, {kWave, 76.7f}, {kSyncMode, 0}, {kWidth, 85},
                                 {kAttack, 900}, {kDecay, 1500}, {kSustain, 80}, {kRelease, 1400},
                                 {kAtkCurve, 20}, {kDecCurve, 50}, {kRelCurve, 40},
                                 {kLfo1Dest, ntp::kDestSpread}, {kLfo1Speed, 0.15f}, {kLfo1Depth, 20}});
        program("Kiwi Strings", {{kVoices, 12}, {kNotes, 6}, {kSpread, 45}, {kDrift, 30}, {kWave, 66.7f}, {kSyncMode, 0}, {kWidth, 90},
                                 {kAttack, 400}, {kDecay, 800}, {kSustain, 85}, {kRelease, 600},
                                 {kAtkCurve, 20}, {kDecCurve, 50}, {kRelCurve, 40}});
        program("NERVA Brass",  {{kVoices, 6}, {kNotes, 4}, {kLayout, 1}, {kOctaves, 3}, {kSpread, 15}, {kWave, 86.7f}, {kPwm, 35},
                                 {kDrive, 40}, {kSyncMode, 1}, {kSyncSkew, 30}, {kWidth, 40},
                                 {kAttack, 80}, {kDecay, 400}, {kSustain, 70}, {kRelease, 200},
                                 {kAtkCurve, 50}, {kDecCurve, 60}, {kRelCurve, 60}});
        program("Pewee Lead",   {{kVoices, 4}, {kNotes, 1}, {kSpread, 20}, {kWave, 90.0f}, {kPwm, 40}, {kFmDepth, 20}, {kFmRatio, 2.0f},
                                 {kDrive, 25}, {kSyncMode, 0},
                                 {kAttack, 5}, {kDecay, 200}, {kSustain, 80}, {kRelease, 150},
                                 {kAtkCurve, 60}, {kDecCurve, 70}, {kRelCurve, 70},
                                 {kLfo1Dest, ntp::kDestPitch}, {kLfo1Speed, 5.5f}, {kLfo1Depth, 1.5f}});
        program("Glass Choir",   {{kVoices, 16}, {kNotes, 6}, {kLayout, 1}, {kOctaves, 3}, {kWave, 0.0f}, {kSpread, 25}, {kDrift, 30},
                                 {kSyncMode, 0}, {kWidth, 85}, {kAttack, 700}, {kDecay, 1200}, {kSustain, 85}, {kRelease, 1500},
                                 {kAtkCurve, 20}, {kDecCurve, 40}, {kRelCurve, 40},
                                 {kLfo1Dest, ntp::kDestWave}, {kLfo1Shape, ntp::kLfoTri}, {kLfo1Speed, 0.08f}, {kLfo1Depth, 20}});
        program("Hollow Bass",   {{kVoices, 6}, {kNotes, 1}, {kSubLevel, 55}, {kWave, 33.3f}, {kSpread, 14}, {kDrift, 8}, {kSyncMode, 1},
                                 {kSyncSkew, 0}, {kDrive, 20}, {kWidth, 25}, {kAttack, 3}, {kDecay, 250}, {kSustain, 55}, {kRelease, 90},
                                 {kAtkCurve, 50}, {kDecCurve, 70}, {kRelCurve, 70}});
        program("Flux Flanger", {{kVoices, 8}, {kNotes, 4}, {kSpread, 15}, {kSyncMode, 2}, {kSyncRate, 0.5f}, {kSyncSkew, 0},
                                 {kWidth, 70}, {kAttack, 20}, {kDecay, 600}, {kSustain, 85}, {kRelease, 400},
                                 {kAtkCurve, 40}, {kDecCurve, 60}, {kRelCurve, 60}});

        // Added in 1.3.0. Appended after the originals so existing program numbers do not move. Init Core stays the
        // plain parameter defaults (the recipes in the user guide start from it); Idle Core is the playable one.
        // Mod wheel fades the vibrato in: Wheel Dest = LFO Depth at +100%.
        program("Idle Core",    {{kNotes, 6}, {kWidth, 60}, {kAttack, 8}, {kRelease, 300},
                                 {kLfo1Dest, ntp::kDestPitch}, {kLfo1Speed, 5.0f}, {kLfo1Depth, 1.2f},
                                 {kWheelDest, ntp::kDestLfoDepth}, {kWheelAmt, 100},
                                 {kTouchDest, ntp::kDestSpread}, {kTouchAmt, 25}});
        program("XE Prime",     {{kVoices, 8}, {kNotes, 1}, {kWave, 62}, {kSpread, 40}, {kSubLevel, 25}, {kDrive, 35},
                                 {kAttack, 3}, {kDecay, 250}, {kSustain, 75}, {kRelease, 120},
                                 {kLfo1Dest, ntp::kDestPitch}, {kLfo1Speed, 5.5f}, {kLfo1Depth, 1.2f},
                                 {kWheelDest, ntp::kDestLfoDepth}, {kWheelAmt, 100}});
        program("Jackass Flats", {{kVoices, 4}, {kNotes, 1}, {kWave, 100}, {kSpread, 18}, {kWidth, 70}, {kDrive, 15},
                                 {kLfo1Dest, ntp::kDestPwm}, {kLfo1Shape, ntp::kLfoTri}, {kLfo1Speed, 0.6f}, {kLfo1Depth, 35}});
        program("Dumbo",        {{kVoices, 2}, {kNotes, 4}, {kWave, 0}, {kSpread, 6}, {kFmDepth, 45}, {kFmRatio, 2.0f},
                                 {kAttack, 1}, {kDecay, 700}, {kSustain, 15}, {kRelease, 400}, {kDecCurve, 80},
                                 {kTouchDest, ntp::kDestFmDepth}, {kTouchAmt, 40}});
        program("Tory II",      {{kVoices, 8}, {kNotes, 1}, {kLayout, 2}, {kOctaves, 2}, {kWave, 70}, {kSpread, 12}, {kDrive, 50},
                                 {kAttack, 4}, {kDecay, 400}, {kSustain, 70}, {kRelease, 160},
                                 {kTouchDest, ntp::kDestDrive}, {kTouchAmt, 30}});
        program("Timberwind",   {{kVoices, 12}, {kNotes, 6}, {kWave, 55}, {kSpread, 50}, {kDrift, 35}, {kWidth, 90},
                                 {kAttack, 1200}, {kDecay, 2000}, {kSustain, 85}, {kRelease, 2500},
                                 {kLfo1Dest, ntp::kDestWave}, {kLfo1Shape, ntp::kLfoTri}, {kLfo1Speed, 0.1f}, {kLfo1Depth, 12},
                                 {kWheelDest, ntp::kDestWave}, {kWheelAmt, 30}});
        program("Pluto Drift",  {{kVoices, 16}, {kNotes, 6}, {kLayout, 1}, {kOctaves, 4}, {kWave, 40}, {kSpread, 35}, {kSpreadMode, 1},
                                 {kDrift, 50}, {kWidth, 100}, {kSubLevel, 30}, {kDrive, 10},
                                 {kAttack, 1800}, {kRelease, 3000},
                                 {kLfo1Dest, ntp::kDestSpread}, {kLfo1Speed, 0.07f}, {kLfo1Depth, 25},
                                 {kLfo2Dest, ntp::kDestWidth}, {kLfo2Shape, ntp::kLfoTri}, {kLfo2Speed, 0.12f}, {kLfo2Depth, 30}});
        // Orion Drive: LFO Mode Tempo, so Speed picks a note length. 3.61 Hz sits on 1/8, 0.05 Hz on 4 bar.
        program("Orion Drive",  {{kVoices, 8}, {kNotes, 6}, {kWave, 80}, {kPwm, 45}, {kSpread, 30},
                                 {kAttack, 200}, {kDecay, 600}, {kSustain, 80}, {kRelease, 900}, {kLfoMode, ntp::kLfoTempo},
                                 {kLfo1Dest, ntp::kDestVolume}, {kLfo1Shape, ntp::kLfoTri}, {kLfo1Speed, 3.61f}, {kLfo1Depth, -40},
                                 {kLfo2Dest, ntp::kDestPwm}, {kLfo2Speed, 0.05f}, {kLfo2Depth, 25}});
        program("Nuclear Furnace", {{kVoices, 8}, {kNotes, 6}, {kWave, 33.3f}, {kFmDepth, 30}, {kFmRatio, 1.5f}, {kSpread, 40},
                                 {kDrift, 45}, {kWidth, 85}, {kAttack, 1500}, {kRelease, 2200},
                                 {kLfo1Dest, ntp::kDestFmDepth}, {kLfo1Shape, ntp::kLfoTri}, {kLfo1Speed, 0.05f}, {kLfo1Depth, 30},
                                 {kTouchDest, ntp::kDestFmDepth}, {kTouchAmt, 40}});
    }

    // The Wave readout names the shape: "Saw" on a stop, "Saw>Pls 40%" between two stops.
    // In the tempo modes an LFO's Speed readout names the note length its knob position picks.
    bool formatValue(int index, float plainValue, std::string& out) override
    {
        if (index >= kLfo1Speed && index <= kLfo4Speed && (index - kLfo1Speed) % 4 == 0 && ntp::lfoSynced(getInt(kLfoMode)))
        {
            out = ntp::lfoDivisionName(ntp::lfoDivision(param(index).toNormalised(plainValue)));
            return true;
        }
        if (index != kWave) return false;
        out = ntp::waveLabel(plainValue * 0.01f);
        return true;
    }

    // ----- lifecycle --------------------------------------------------------
    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sr_ = (float)sampleRate;
        for (auto& v : voices_) { v.env.setSampleRate(sampleRate); v.mod.setSampleRate(sampleRate); }
        vol_.setTime(10.0f, sampleRate);
        vol_.snap(dbToGain(get(kVolume)));
        resetControllers();
        resetLfos();
        masterPrimed_ = false;
    }

    void reset() override
    {
        for (auto& v : voices_) { v.env.reset(); v.note = -1; v.syncPhase = 0.0f; }
        alloc_.reset();
        vol_.snap(dbToGain(get(kVolume)));
        resetControllers();
        resetLfos();
        masterPrimed_ = false;
    }

    // ----- audio ------------------------------------------------------------
    void process(mpc::ProcessContext& ctx) override
    {
        updateBlockSettings(ctx);

        int pos = 0;
        for (int e = 0; e < ctx.numMidiEvents; ++e)
        {
            const mpc::MidiEvent& ev = ctx.midi[e];
            if (ev.sampleOffset > pos) { render(ctx, pos, ev.sampleOffset); pos = ev.sampleOffset; }
            handleMidi(ev);
        }
        render(ctx, pos, ctx.numFrames);
    }

private:
    static constexpr const char* kIdVolume = "volume";
    static constexpr int kSlots = 16;
    static constexpr int kNumVoices = 8;
    static constexpr int kChunk = 32;

    struct Voice
    {
        ntp::ShapedEnv env;
        WavetableSine mod;               // FM modulator
        float phase[kSlots] = {0};
        float inc[kSlots] = {0};
        float syncPhase = 0.0f;
        float subPhase = 0.0f;                   // the sub oscillator's phase (one sine per note)
        float velGain = 1.0f;
        int note = -1;
    };

    struct Settings
    {
        int nSlots = 8, layout = 0, octaves = 3, notes = 4, syncMode = 1, spreadMode = 0;
        ntp::WaveMap wave{2, 3, 0.0f}; float gA = 1.0f, gB = 1.0f;
        float coarse = 0, fine = 0, pw = 0.5f, spread = 0, drift = 0, drive = 0, width = 0;
        float syncRate = 1, syncSkew = 0, fmDepth = 0, fmRatio = 1, subLevel = 0, subMul = 0.5f;
        float pitchMod = 0, gain = 1;
    } s_{};                                  // effective values: knobs plus controllers, per chunk

    // The knob positions that controllers can move (0..1, pulse width as a fraction).
    struct Knobs { float wave = 0, pw = 0.5f, spread = 0, fm = 0, drive = 0, sub = 0, width = 0; } k_{};

    struct Lfo { int dest = 0, shape = 0; float hz = 2, depth = 0, phase = 0, now = 0; } lfo_[ntp::kNumLfos];

    void resetLfos() { for (Lfo& l : lfo_) l.phase = l.now = 0.0f; }
    void restartLfos() { for (Lfo& l : lfo_) l.phase = 0.0f; }

    // Advance each LFO by one chunk and add it to the modulation. `scale` is the controllers' "LFO Depth".
    void applyLfos(ntp::Mods& m, int n, float scale)
    {
        const float c = 1.0f - std::exp(-(float)n / (ntp::kLfoSlewSeconds * sr_));
        for (Lfo& l : lfo_)
        {
            const float target = ntp::lfoShape(l.shape, l.phase);
            l.now += (target - l.now) * c;
            if (std::fabs(target - l.now) < 1.0e-4f) l.now = target;
            l.phase = wrapPhase(l.phase + l.hz * (float)n / sr_);
            ntp::addMod(m, l.dest, std::fmin(1.0f, std::fmax(-1.0f, l.depth * scale)), l.now);
        }
    }

    static float unit(float x) { return std::fmin(1.0f, std::fmax(0.0f, x)); }

    void resetControllers()
    {
        wheel_ = chanPressure_ = wheelNow_ = touchNow_ = 0.0f;
        for (float& x : polyPressure_) x = 0.0f;
    }

    void clearPressure()
    {
        chanPressure_ = 0.0f;
        for (float& x : polyPressure_) x = 0.0f;
    }

    // Smooth the controllers, add them to the knobs and redo whatever depends on the result.
    void applyModulation(int n)
    {
        float touch = chanPressure_;
        for (float x : polyPressure_) touch = std::fmax(touch, x);
        const float c = 1.0f - std::exp(-(float)n / (0.010f * sr_));       // 10 ms
        auto glide = [c](float& now, float target) { now += (target - now) * c; if (std::fabs(target - now) < 1.0e-4f) now = target; };
        glide(wheelNow_, wheel_);
        glide(touchNow_, touch);

        // "LFO Depth": the wheel crossfades the depth up from (1 - amount), pressure adds to it. 0 to 2 times.
        float scale = 1.0f;
        if (getInt(kWheelDest) == ntp::kDestLfoDepth) scale += get(kWheelAmt) * 0.01f * (wheelNow_ - 1.0f);
        if (getInt(kTouchDest) == ntp::kDestLfoDepth) scale += get(kTouchAmt) * 0.01f * touchNow_;

        ntp::Mods m;
        applyLfos(m, n, std::fmin(2.0f, std::fmax(0.0f, scale)));
        ntp::addMod(m, getInt(kWheelDest), get(kWheelAmt) * 0.01f, wheelNow_);
        ntp::addMod(m, getInt(kTouchDest), get(kTouchAmt) * 0.01f, touchNow_);

        s_.pitchMod = m.pitch;
        s_.gain     = m.gain;
        s_.pw       = std::fmin(0.95f, std::fmax(0.05f, k_.pw + m.pwm));
        s_.fmDepth  = unit(k_.fm + m.fm);
        s_.drive    = unit(k_.drive + m.drive);
        s_.subLevel = unit(k_.sub + m.sub);
        s_.wave     = ntp::mapWave(unit(k_.wave + m.wave));
        s_.gA       = ntp::shapeGain(s_.wave.a, s_.pw);
        s_.gB       = ntp::shapeGain(s_.wave.b, s_.pw);
        s_.spread   = unit(k_.spread + m.spread);
        s_.width    = unit(k_.width + m.width);
        if (s_.spread != lastSpread_) updateSlotPitch();
        if (s_.width != lastWidth_ || s_.nSlots != lastSlots_) updateSlotPan();
    }

    // Per-slot pitch ratio (16 exp2): once per block for drift, and again only if Spread is moved within it.
    void updateSlotPitch()
    {
        const int n = s_.nSlots;
        for (int k = 0; k < kSlots; ++k)
        {
            const float u = (s_.spreadMode == 1) ? rand_[k] : (n > 1 ? ((float)k / (float)(n - 1)) * 2.0f - 1.0f : 0.0f);
            const float cents = u * s_.spread * 40.0f + drift_[k] * s_.drift * 20.0f;
            const float semis = (float)layoutSemis(s_.layout, k, s_.octaves) + cents * 0.01f;
            ratio_[k] = std::exp2(semis * (1.0f / 12.0f));
        }
        lastSpread_ = s_.spread;
    }

    // Per-slot level and stereo position: only when Width or the slot count changes.
    void updateSlotPan()
    {
        const int n = s_.nSlots;
        const float slotGain = 0.5f / std::sqrt((float)n);
        for (int k = 0; k < kSlots; ++k)
        {
            // Alternate slots left/right, outermost last; width 0 = all centre.
            const float side = (k & 1) ? 1.0f : -1.0f;
            const float mag = n > 1 ? (float)((k >> 1) + 1) / (float)((n + 1) >> 1) : 0.0f;
            float gl, gr; equalPowerPan(side * mag * s_.width, gl, gr);
            wl_[k] = gl * 1.41421356f * slotGain;
            wr_[k] = gr * 1.41421356f * slotGain;
        }
        lastWidth_ = s_.width; lastSlots_ = n;
    }

    // Master: drive (tanh), compensation, volume, tremolo. Drive and tremolo ramp from the previous chunk's values.
    void applyMaster(float* L, float* R, int n)
    {
        const float dg = 1.0f + s_.drive * 4.0f, comp = 1.0f / (1.0f + s_.drive * 0.8f), trem = s_.gain;
        if (!masterPrimed_) { dg_ = dg; comp_ = comp; trem_ = trem; masterPrimed_ = true; }
        const float inv = 1.0f / (float)n;
        const float ddg = (dg - dg_) * inv, dcomp = (comp - comp_) * inv, dtrem = (trem - trem_) * inv;
        for (int i = 0; i < n; ++i)
        {
            dg_ += ddg; comp_ += dcomp; trem_ += dtrem;
            const float g = vol_.process() * trem_;
            L[i] = fastTanh(L[i] * dg_) * comp_ * g;
            if (R != L) R[i] = fastTanh(R[i] * dg_) * comp_ * g;
        }
        dg_ = dg; comp_ = comp; trem_ = trem;
    }

    static int layoutSemis(int layout, int k, int octaves)
    {
        static const int fifths[12] = {0, 7, 12, 19, 24, 31, 36, 43, 48, 55, 60, 67};
        if (layout == 1) return 12 * ((k % octaves) - octaves / 2);
        if (layout == 2) return fifths[k % (octaves * 2)] - 12 * (octaves / 2);
        return 0;
    }

    void updateBlockSettings(mpc::ProcessContext& ctx)
    {
        s_.nSlots   = getInt(kVoices);
        s_.layout   = getInt(kLayout);
        s_.octaves  = getInt(kOctaves);
        s_.notes    = getInt(kNotes);
        s_.coarse   = (float)getInt(kCoarse);
        s_.fine     = get(kFine);
        k_.pw       = get(kPwm) * 0.01f;
        k_.spread   = get(kSpread) * 0.01f;
        s_.spreadMode = getInt(kSpreadMode);
        s_.drift    = get(kDrift) * 0.01f;
        k_.drive    = get(kDrive) * 0.01f;
        k_.width    = get(kWidth) * 0.01f;
        s_.syncMode = getInt(kSyncMode);
        s_.syncRate = get(kSyncRate);
        s_.syncSkew = get(kSyncSkew) * 0.01f;
        k_.fm       = get(kFmDepth) * 0.01f;
        s_.fmRatio  = get(kFmRatio);
        k_.sub      = get(kSubLevel) * 0.01f;
        s_.subMul   = getInt(kSubOct) == 0 ? 0.5f : 0.25f;                  // -1 or -2 octaves
        k_.wave     = get(kWave) * 0.01f;

        lfoMode_ = getInt(kLfoMode);
        const bool synced = ntp::lfoSynced(lfoMode_);
        for (int i = 0; i < ntp::kNumLfos; ++i)
        {
            const int first = kLfo1Dest + 4 * i, speed = first + 2;
            Lfo& l = lfo_[i];
            l.dest  = getInt(first);
            l.shape = getInt(first + 1);
            l.hz    = synced ? ntp::lfoSyncHz(ntp::lfoDivision(getNormalised(speed)), ctx.transport.tempoValid ? ctx.transport.bpm : 120.0) : get(speed);
            l.depth = get(first + 3) * 0.01f;
        }
        // The Speed readouts change meaning with the mode: have the screen re-read them (it rebuilds the page, so only then).
        if (lfoScreenSynced_ >= 0 && lfoScreenSynced_ != (int)synced) requestDisplayUpdate();
        lfoScreenSynced_ = (int)synced;
        alloc_.setBendRange((float)getInt(kBend));
        vol_.setTarget(dbToGain(get(kVolume)));

        const float a = get(kAttack), d = get(kDecay), su = get(kSustain) * 0.01f, r = get(kRelease);
        const float ca = get(kAtkCurve) * 0.01f, cd = get(kDecCurve) * 0.01f, cr = get(kRelCurve) * 0.01f;
        for (auto& v : voices_) v.env.set(a, d, su, r, ca, cd, cr);

        // Drift: every ~0.4 s pick new random targets; glide towards them each block.
        const float dt = (float)ctx.numFrames / sr_;
        driftTimer_ -= dt;
        if (driftTimer_ <= 0.0f)
        {
            driftTimer_ = 0.4f;
            for (int k = 0; k < kSlots; ++k) driftTarget_[k] = rng_.nextBipolar();
        }
        const float dc = 1.0f - std::exp(-dt / 0.35f);
        for (int k = 0; k < kSlots; ++k) drift_[k] += (driftTarget_[k] - drift_[k]) * dc;

        lastSpread_ = -1.0f;                                                 // drift moved: redo the slot pitches
    }

    void resetPhases(Voice& v)
    {
        for (int k = 0; k < kSlots; ++k) v.phase[k] = wrapPhase(s_.syncSkew * (float)k / (float)s_.nSlots);
    }

    void killOldest()
    {
        int best = -1;
        for (int i = 0; i < kNumVoices; ++i)
            if (alloc_.isActive(i) && (best < 0 || alloc_.slot(i).order < alloc_.slot(best).order)) best = i;
        if (best >= 0) { voices_[best].env.reset(); alloc_.voiceFinished(best); }
    }

    void handleMidi(const mpc::MidiEvent& ev)
    {
        if (ev.isNoteOn())
        {
            if (ntp::lfoRestarts(lfoMode_)) restartLfos();
            for (int guard = 0; guard < kNumVoices && alloc_.numActive() >= s_.notes; ++guard) killOldest();
            const int vi = alloc_.noteOn(ev.note(), ev.velocity());
            Voice& v = voices_[vi];
            v.note = ev.note();
            v.velGain = 0.25f + 0.75f * ((float)ev.velocity() / 127.0f);
            v.syncPhase = 0.0f; v.subPhase = 0.0f;
            if (s_.syncMode == 0) { for (int k = 0; k < kSlots; ++k) v.phase[k] = rng_.nextFloat(); }   // free-running start
            else resetPhases(v);
            v.env.reset();
            v.env.noteOn();
            polyPressure_[ev.note() & 127] = 0.0f;
        }
        else if (ev.isNoteOff())
        {
            polyPressure_[ev.note() & 127] = 0.0f;
            const int vi = alloc_.noteOff(ev.note());
            if (vi >= 0) voices_[vi].env.noteOff();
        }
        else if (ev.isAllNotesOff())
        {
            clearPressure();
            alloc_.allNotesOff([this](int vi) { voices_[vi].env.noteOff(); });
        }
        else if (ev.isController() && ev.controller() == 64)
        {
            alloc_.setSustain(ev.controllerValue() >= 64, [this](int vi) { voices_[vi].env.noteOff(); });
        }
        else if (ev.isController() && ev.controller() == 1)
        {
            wheel_ = (float)ev.controllerValue() / 127.0f;
        }
        else if (ev.isController() && ev.controller() == 121)           // Reset All Controllers
        {
            wheel_ = 0.0f;
            clearPressure();
        }
        else if (ev.isAftertouch())                                     // channel pressure
        {
            chanPressure_ = (float)ev.data[1] / 127.0f;
        }
        else if (ev.status() == 0xA0)                                   // polyphonic pressure
        {
            polyPressure_[ev.data[1] & 127] = (float)ev.data[2] / 127.0f;
        }
        else if (ev.isPitchBend())
        {
            alloc_.setPitchBend(ev.pitchBend());
        }
    }

    void render(mpc::ProcessContext& ctx, int from, int to)
    {
        float* L = ctx.outputs[0];
        float* R = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        while (from < to)
        {
            const int n = (to - from) < kChunk ? (to - from) : kChunk;
            applyModulation(n);
            for (int vi = 0; vi < kNumVoices; ++vi)
            {
                Voice& v = voices_[vi];
                if (!v.env.isActive()) continue;
                renderVoice(v, L + from, R + from, n, L != R);
                if (!v.env.isActive()) alloc_.voiceFinished(vi);
            }
            applyMaster(L + from, R + from, n);
            from += n;
        }
    }

    void renderVoice(Voice& v, float* outL, float* outR, int n, bool stereo)
    {
        const float hz = alloc_.noteToHz((float)v.note + s_.coarse + s_.fine * 0.01f + s_.pitchMod);
        const float baseInc = hz / sr_;
        const int slots = s_.nSlots;
        for (int k = 0; k < slots; ++k) v.inc[k] = std::fmin(baseInc * ratio_[k], 0.45f);
        const bool fm = s_.fmDepth > 0.001f;
        if (fm) v.mod.setFrequency(hz * s_.fmRatio);
        const bool loopSync = s_.syncMode == 2;
        const float syncInc = s_.syncRate / sr_;
        const float pw = s_.pw;
        // Sub: a pure sine that follows the note, Coarse, Fine and pitch bend. It ignores Spread, Drift, FM and Width, so it stays
        // steady and centred under the stack. Full level is 0.45 of full scale.
        const float subInc = baseInc * s_.subMul, subAmp = s_.subLevel * 0.45f;
        const ntp::WaveMap wm = s_.wave;
        const float gA = s_.gA * (1.0f - wm.mix), gB = s_.gB * wm.mix;    // shape gains with the crossfade folded in
        const bool two = wm.mix > 0.0f;                                     // two neighbouring shapes only while crossfading

        for (int i = 0; i < n; ++i)
        {
            if (loopSync)
            {
                v.syncPhase += syncInc;
                if (v.syncPhase >= 1.0f) { v.syncPhase -= 1.0f; resetPhases(v); }
            }
            const float fmScale = fm ? 1.0f + s_.fmDepth * 0.5f * v.mod.process() : 1.0f;
            float sumL = 0.0f, sumR = 0.0f;
            for (int k = 0; k < slots; ++k)
            {
                float inc = v.inc[k] * fmScale;
                if (inc > 0.49f) inc = 0.49f;
                float t = v.phase[k];
                float y = gA * ntp::shapeAt(wm.a, sine_, t, inc, pw);
                if (two) y += gB * ntp::shapeAt(wm.b, sine_, t, inc, pw);
                t += inc; if (t >= 1.0f) t -= 1.0f;
                v.phase[k] = t;
                sumL += y * wl_[k];
                sumR += y * wr_[k];
            }
            if (subAmp > 0.0f)
            {
                const float sub = subAmp * sine_(v.subPhase);
                v.subPhase += subInc; if (v.subPhase >= 1.0f) v.subPhase -= 1.0f;
                sumL += sub; sumR += sub;
            }
            const float g = v.env.process() * v.velGain;
            outL[i] += sumL * g;
            if (stereo) outR[i] += sumR * g;
        }
    }

    float sr_ = 44100.0f;
    ntp::SineLUT sine_;
    Voice voices_[kNumVoices];
    VoiceAllocator<kNumVoices> alloc_;
    Smoother vol_;
    Xorshift32 rng_{0xBADC0DEu};
    float ratio_[kSlots] = {1}, wl_[kSlots] = {1}, wr_[kSlots] = {1};
    float rand_[kSlots] = {0}, drift_[kSlots] = {0}, driftTarget_[kSlots] = {0};
    float driftTimer_ = 0.0f;
    float lastSpread_ = -1.0f, lastWidth_ = -1.0f;
    int lastSlots_ = 0;
    float wheel_ = 0.0f, chanPressure_ = 0.0f, polyPressure_[128] = {0};      // as received, 0..1
    float wheelNow_ = 0.0f, touchNow_ = 0.0f;                                 // smoothed
    float dg_ = 1.0f, comp_ = 1.0f, trem_ = 1.0f;                             // master stage, end of the last chunk
    bool masterPrimed_ = false;
    int lfoMode_ = ntp::kLfoFree, lfoScreenSynced_ = -1;
};

MPC_PLUGIN_ENTRY(NTP16)
