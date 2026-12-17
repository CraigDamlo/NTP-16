// lfo_test.cpp - LFOs: shapes and tempo maths, then everything through the real engine.
#include "rig.h"

static int lfoParam(int lfo, int field) { return P::kLfo1Dest + 4 * lfo + field; }    // field: 0 Dest, 1 Shape, 2 Speed, 3 Depth
static Prm lfo(Prm base, int n, int dest, int shape, float hz, float depth)
{
    return with(base, {{lfoParam(n, 0), (float)dest}, {lfoParam(n, 1), (float)shape}, {lfoParam(n, 2), hz}, {lfoParam(n, 3), depth}});
}
static Buf play(const Prm& prm, int wait = 200, int wheel = -1, int touch = -1)
{
    Rig r(prm); if (wheel >= 0) r.wheel(wheel); if (touch >= 0) r.pressure(touch); r.run(wait); r.on(); return r.run();
}

static void shapes()
{
    using namespace ntp;
    const float at[4][4] = {{0, 1, 0, -1}, {0, 1, 0, -1}, {0, 0.5f, -1, -0.5f}, {1, 1, -1, -1}};    // at phase 0, 1/4, 1/2, 3/4
    const char* names[4] = {"sine", "tri", "saw", "square"};
    for (int s = 0; s < 4; ++s)
    {
        for (int q = 0; q < 4; ++q) CHECK(std::fabs(lfoShape(s, q * 0.25f) - at[s][q]) < 1e-5f, "%s at %d/4 = %g", names[s], q, lfoShape(s, q * 0.25f));
        double sum = 0; float lo = 9, hi = -9;
        for (int i = 0; i < 4000; ++i) { const float y = lfoShape(s, (i + 0.5f) / 4000.0f); sum += y; lo = std::fmin(lo, y); hi = std::fmax(hi, y); }
        CHECK(std::fabs(sum / 4000) < 1e-4, "%s mean %g", names[s], sum / 4000);
        CHECK(lo >= -1.0f && hi <= 1.0f && lo < -0.99f && hi > 0.99f, "%s range %g..%g", names[s], lo, hi);
    }
}

static void tempoMaths()
{
    using namespace ntp;
    const char* names[8] = {"4 bar", "2 bar", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32"};
    const float hz120[8] = {0.125f, 0.25f, 0.5f, 1, 2, 4, 8, 16};
    for (int d = 0; d < 8; ++d)
    {
        CHECK(std::string(lfoDivisionName(d)) == names[d], "name of division %d", d);
        CHECK(std::fabs(lfoSyncHz(d, 120.0) - hz120[d]) < 1e-5f && std::fabs(lfoSyncHz(d, 90.0) - hz120[d] * 0.75f) < 1e-5f, "rate of %s", names[d]);
        CHECK(lfoDivision(d / 7.0f) == d, "knob position of %s", names[d]);
    }
    CHECK(lfoDivision(0.0f) == 0 && lfoDivision(1.0f) == 7, "knob ends");
    CHECK(lfoSyncHz(4, 0.0) == 2.0f, "a tempo of 0 is not taken as 120");
}

static void parameters()
{
    Rig r; P* p = r.p;
    CHECK(p->numParams() == 50 && P::kLfo1Dest == 33 && P::kLfoMode == 49, "parameter order");
    if (p->numParams() != 50) return;
    const char* field[4] = {"Dest", "Shape", "Speed", "Depth"};
    for (int n = 0; n < 4; ++n)
    {
        for (int f = 0; f < 4; ++f) CHECK(p->param(lfoParam(n, f)).name == "LFO" + std::to_string(n + 1) + " " + field[f], "name of parameter %d", lfoParam(n, f));
        CHECK(p->param(lfoParam(n, 0)).def == 0 && p->param(lfoParam(n, 3)).def == 0, "LFO %d is not off by default", n + 1);
        CHECK(p->param(lfoParam(n, 0)).choices.size() == 10, "LFO destinations");          // no "LFO Depth" here
        CHECK((p->param(lfoParam(n, 1)).choices == std::vector<std::string>{"Sine", "Tri", "Saw", "Sqr"}), "shape choices");
    }
    CHECK(p->param(P::kLfoMode).name == "LFO Mode" && (p->param(P::kLfoMode).choices == std::vector<std::string>{"Free", "Note", "Sync", "S+N"}), "LFO Mode");
    CHECK(p->param(P::kWheelDest).choices.back() == "LFO Depth" && p->param(P::kTouchDest).choices.back() == "LFO Depth", "controller destination");
}

static void readouts()
{
    Rig r; P* p = r.p;
    for (int n = 0; n < 4; ++n)
    {
        const int sp = lfoParam(n, 2);
        p->set(P::kLfoMode, 0); CHECK(p->displayText(sp) == "2.00", "free readout: %s", p->displayText(sp).c_str());
        p->set(P::kLfoMode, 2); CHECK(p->displayText(sp) == "1/4", "default sync readout: %s", p->displayText(sp).c_str());
        p->set(P::kLfoMode, 3); p->setNormalised(sp, 0.0f); CHECK(p->displayText(sp) == "4 bar", "slowest"); p->setNormalised(sp, 1.0f); CHECK(p->displayText(sp) == "1/32", "fastest");
        p->set(sp, 2.0f);
    }
    // The screen is asked to re-read once each time the readouts change meaning, and not otherwise.
    Rig u; u.run(2); displayUpdates = 0;
    u.p->set(P::kLfoMode, 1); u.run(4); CHECK(displayUpdates == 0, "update for Free > Note");
    u.p->set(P::kLfoMode, 2); u.run(4); CHECK(displayUpdates == 1, "no update for Note > Sync (%d)", displayUpdates);
    u.p->set(P::kLfoMode, 3); u.run(4); CHECK(displayUpdates == 1, "update for Sync > S+N");
    u.p->set(P::kLfoMode, 0); u.run(4); CHECK(displayUpdates == 2, "no update for S+N > Free");
}

// A square tremolo on a pure high note: the time the level first drops is half an LFO cycle.
static float dropSeconds(float mode, float hz, float norm, double bpm)
{
    hostBpm = bpm;
    Prm prm = lfo({{P::kWave, 0}, {P::kVoices, 1}, {P::kDrift, 0}, {P::kSustain, 100}, {P::kAttack, 1}, {P::kLfoMode, mode}}, 0, ntp::kDestVolume, 3, hz, 100);
    Rig r(prm); if (norm >= 0) r.p->setNormalised(lfoParam(0, 2), norm);
    r.run(300); r.on(81); r.run(4); const float high = rms(r.run(1));
    int b = 5; while (b < 4000 && rms(r.run(1)) > 0.75f * high) ++b;
    hostBpm = 0;
    return b * 128 / 44100.0f;
}

static void engine()
{
    const Prm base = {{P::kSustain, 100}, {P::kWave, 66.667f}};
    const Buf plain = play(base);
    CHECK(rms(plain) > 0.01f, "silent reference");

    // Off, or Depth 0: nothing changes at all.
    Prm off = base, zero = base;
    for (int n = 0; n < 4; ++n) { off = lfo(off, n, ntp::kDestOff, 3, 7, 100); zero = lfo(zero, n, ntp::kDestPitch, 3, 7, 0); }
    CHECK(maxDiff(plain, play(off)) == 0.0f, "Dest Off changed the sound");
    CHECK(maxDiff(plain, play(zero)) == 0.0f, "Depth 0 changed the sound");

    // A very slow square holds +1, so each LFO on a destination must equal that destination's knob.
    struct Case { const char* name; int dest; float depth; Prm setup; int knob; float value; };
    const Case cases[] = {
        {"pitch",     ntp::kDestPitch,    100, {},                    P::kCoarse,   12},
        {"pitch neg", ntp::kDestPitch,   -100, {},                    P::kCoarse,  -12},
        {"wave",      ntp::kDestWave,     -50, {},                    P::kWave,     16.667f},
        {"pwm",       ntp::kDestPwm,       50, {{P::kWave, 100}},     P::kPwm,      72.5f},
        {"spread",    ntp::kDestSpread,    60, {},                    P::kSpread,   90},
        {"fm depth",  ntp::kDestFmDepth,   40, {},                    P::kFmDepth,  40},
        {"drive",     ntp::kDestDrive,     70, {},                    P::kDrive,    70},
        {"sub level", ntp::kDestSubLevel,  80, {},                    P::kSubLevel, 80},
        {"width",     ntp::kDestWidth,     45, {},                    P::kWidth,    95},
    };
    for (const Case& c : cases)
        for (int n = 0; n < 4; ++n)
        {
            Prm s = base; s.insert(s.end(), c.setup.begin(), c.setup.end());
            const Buf knob = play(with(s, {{c.knob, c.value}})), l = play(lfo(s, n, c.dest, 3, 0.05f, c.depth));
            CHECK(maxDiff(l, knob) < 2e-3f, "LFO %d %s differs from the knob by %g", n + 1, c.name, maxDiff(l, knob));
        }

    // Two LFOs on one destination add.
    const Prm two = lfo(lfo(base, 0, ntp::kDestPitch, 3, 0.05f, 50), 3, ntp::kDestPitch, 3, 0.05f, 50);
    CHECK(maxDiff(play(two), play(with(base, {{P::kCoarse, 12}}))) < 2e-3f, "two LFOs do not add");

    // Restart: in the Note modes a note sounds the same whenever it is played; in the others it does not.
    // (Volume, because a pitch difference during the slew would leave the oscillators permanently out of phase.)
    for (int mode = 0; mode < 4; ++mode)
    {
        const Prm prm = lfo({{P::kDrift, 0}, {P::kSustain, 100}, {P::kLfoMode, (float)mode}}, 1, ntp::kDestVolume, 1, 3, 100);
        const float d = maxDiff(play(prm, 100), play(prm, 147), 8 * 256);       // past the 2 ms slew
        if (mode == 1 || mode == 3) CHECK(d < 2e-3f, "mode %d did not restart (%g)", mode, d);
        else                        CHECK(d > 0.02f, "mode %d restarted (%g)", mode, d);
    }

    // Rate through the engine: free Hz, then note lengths at the host's tempo, with 120 when it reports none.
    auto near = [](float got, float want, const char* what) { CHECK(std::fabs(got - want) < 0.012f, "%s: %g s, expected %g", what, got, want); };
    near(dropSeconds(1, 2.0f, -1, 0), 0.25f, "free 2 Hz");
    near(dropSeconds(1, 2.0f, -1, 90), 0.25f, "free rate followed the tempo");
    near(dropSeconds(3, 2.0f, 4 / 7.0f, 90), 1 / 3.0f, "1/4 at 90");
    near(dropSeconds(3, 2.0f, 4 / 7.0f, 150), 0.2f, "1/4 at 150");
    near(dropSeconds(3, 2.0f, 2 / 7.0f, 0), 1.0f, "1 bar with no tempo");

    // Smoothed: the edges of a square on Volume must not click.
    {
        Rig r(lfo({{P::kWave, 0}, {P::kVoices, 1}, {P::kDrift, 0}, {P::kSustain, 100}}, 0, ntp::kDestVolume, 3, 5, -100));
        r.on(81); r.run(20); const Buf a = r.run(400);
        float peak = 0, step = 0;
        for (size_t b = 0; b < a.size(); b += 256) for (size_t i = b; i < b + 128; ++i) { peak = std::fmax(peak, std::fabs(a[i])); if (i > b) step = std::fmax(step, std::fabs(a[i] - a[i - 1])); }
        CHECK(peak > 0.05f && step < 0.16f * peak, "square edge clicks: step %g, peak %g", step, peak);
    }
}

static void controllers()
{
    const Prm base = {{P::kSustain, 100}};
    const Prm wob = lfo(base, 0, ntp::kDestPitch, 3, 0.05f, 50);
    const Buf plain = play(base), half = play(wob), full = play(lfo(base, 0, ntp::kDestPitch, 3, 0.05f, 100));
    const Prm w = with(wob, {{P::kWheelDest, ntp::kDestLfoDepth}, {P::kWheelAmt, 100}});
    CHECK(maxDiff(play(w, 200, 0), plain) < 2e-3f, "wheel down did not silence the LFO");
    CHECK(maxDiff(play(w, 200, 127), half) < 2e-3f, "wheel up is not the knob's depth");
    const Prm t = with(wob, {{P::kTouchDest, ntp::kDestLfoDepth}, {P::kTouchAmt, 100}});
    CHECK(maxDiff(play(t), half) < 2e-3f, "aftertouch at rest changed the depth");
    CHECK(maxDiff(play(t, 200, -1, 127), full) < 2e-3f, "aftertouch did not double the depth");
    // Never beyond 100%: a boosted tremolo at full depth stays a full-depth tremolo.
    const Prm v = lfo(base, 0, ntp::kDestVolume, 3, 0.05f, -100);
    CHECK(rms(play(with(v, {{P::kTouchDest, ntp::kDestLfoDepth}, {P::kTouchAmt, 100}}), 200, -1, 127)) < 1e-4f, "boosted depth went past 100%%");
    // The wheel moved to LFO Depth does nothing else when no LFO is on.
    CHECK(maxDiff(play(with(base, {{P::kWheelDest, ntp::kDestLfoDepth}, {P::kWheelAmt, 100}}), 200, 0), plain) == 0.0f, "LFO Depth without an LFO");
}

// A state saved by 1.1.0, where the controller destinations had 10 choices (normalised = index / 9).
static void oldState()
{
    std::vector<uint8_t> s = {'M', 'P', 'C', 'P'};
    auto u32 = [&s](uint32_t v) { for (int i = 0; i < 4; ++i) s.push_back((uint8_t)(v >> (8 * i))); };
    auto f32 = [&](float f) { uint32_t v; std::memcpy(&v, &f, 4); u32(v); };
    for (int dest = 0; dest <= 9; ++dest)
    {
        s.resize(4); u32(2); u32(2);
        for (const char* id : {"wheeldest", "touchdest"}) { s.push_back((uint8_t)std::strlen(id)); s.insert(s.end(), id, id + std::strlen(id)); f32((float)dest); f32(dest / 9.0f); }
        u32(0);
        Rig r; CHECK(r.p->internalLoadState(s.data(), s.size()), "old state rejected");
        CHECK(r.p->getInt(P::kWheelDest) == dest && r.p->getInt(P::kTouchDest) == dest, "1.1.0 destination %d loaded as %d", dest, r.p->getInt(P::kWheelDest));
    }
}

int main()
{
    shapes(); tempoMaths(); parameters(); readouts(); engine(); controllers(); oldState();
    std::printf(failures ? "lfo_test: %d FAILURES\n" : "lfo_test: all checks passed\n", failures);
    return failures ? 1 : 0;
}
