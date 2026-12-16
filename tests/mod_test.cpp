// mod_test.cpp - Mod Wheel and Aftertouch: the scalings, then every destination through the real engine.
//
// Method for the engine checks: send the controller, let the smoothing settle with no note held, then play. The result
// must equal the same note with the destination's own knob set to the equivalent value.
#include "../src/NTP16.cpp"
#include <cstdio>

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("FAIL  "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
using P = NTP16;
typedef std::vector<std::pair<int, float>> Prm;
typedef std::vector<float> Buf;

struct Rig
{
    P* p = new P();
    Buf bl = Buf(128), br = Buf(128);
    explicit Rig(const Prm& prm = {})
    {
        for (int i = 0; i < p->numParams(); ++i) p->set(i, p->param(i).def);
        for (auto& o : prm) p->set(o.first, o.second);
        p->internalSetSampleRate(44100.0); p->internalSetBlockSize(128); p->internalResume();
    }
    ~Rig() { delete p; }
    void midi(int status, int d1, int d2 = 0)
    {
        VstEvents e; VstMidiEvent m; std::memset(&e, 0, sizeof e); std::memset(&m, 0, sizeof m);
        m.type = kVstMidiType; m.byteSize = sizeof m; m.midiData[0] = (char)status; m.midiData[1] = (char)d1; m.midiData[2] = (char)d2;
        e.numEvents = 1; e.events[0] = (VstEvent*)&m; p->internalAddMidi(&e);
    }
    void on(int note = 57)  { midi(0x90, note, 100); }
    void off(int note = 57) { midi(0x80, note, 0); }
    void wheel(int v)       { midi(0xB0, 1, v); }
    void pressure(int v)    { midi(0xD0, v); }
    Buf run(int blocks = 160)                          // left then right, appended block by block
    {
        Buf out; float* o[2] = {bl.data(), br.data()};
        for (int b = 0; b < blocks; ++b)
        {
            std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f); p->internalProcess(nullptr, o, 128);
            out.insert(out.end(), bl.begin(), bl.end()); out.insert(out.end(), br.begin(), br.end());
        }
        return out;
    }
};

static float maxDiff(const Buf& a, const Buf& b) { float m = 0; for (size_t i = 0; i < a.size(); ++i) m = std::fmax(m, std::fabs(a[i] - b[i])); return m; }
static float rms(const Buf& a) { double s = 0; for (float x : a) s += (double)x * x; return (float)std::sqrt(s / (double)a.size()); }

// prm + controller settings; `send` moves the controller before the note is played.
template <typename F> static Buf play(const Prm& prm, F send)
{
    Rig r(prm); send(r); r.run(200); r.on(); return r.run();
}
static void none(Rig&) {}
static Prm with(Prm base, std::initializer_list<std::pair<int, float>> more) { base.insert(base.end(), more.begin(), more.end()); return base; }

static void scalings()
{
    using namespace ntp;
    auto one = [](int dest, float d, float l) { Mods m; addMod(m, dest, d, l); return m; };
    CHECK(one(kDestPitch, 1, 1).pitch == 12.0f && one(kDestPitch, -1, 0.5f).pitch == -6.0f, "pitch scaling");
    CHECK(one(kDestWave, 0.5f, 1).wave == 0.5f, "wave scaling");
    CHECK(std::fabs(one(kDestPwm, 1, 1).pwm - 0.45f) < 1e-6f, "pwm scaling");
    CHECK(one(kDestSpread, -1, 0.5f).spread == -0.5f && one(kDestFmDepth, 1, 0.25f).fm == 0.25f, "spread / fm scaling");
    CHECK(one(kDestDrive, 1, 1).drive == 1.0f && one(kDestSubLevel, 1, 1).sub == 1.0f && one(kDestWidth, 1, 1).width == 1.0f, "drive / sub / width scaling");
    CHECK(one(kDestVolume, 1, 1).gain == 1.0f && one(kDestVolume, 1, 0).gain == 0.5f, "volume +100%%");
    CHECK(one(kDestVolume, -1, 1).gain == 0.0f && one(kDestVolume, -1, 0).gain == 0.5f, "volume -100%%");
    CHECK(one(kDestVolume, 0, 1).gain == 1.0f, "volume at amount 0");
    const Mods off = one(kDestOff, 1, 1);
    CHECK(off.pitch == 0 && off.wave == 0 && off.drive == 0 && off.gain == 1.0f, "Off does something");
}

static void parameters()
{
    Rig r; P* p = r.p;
    CHECK(p->numParams() == 33 && P::kSubOct == 28 && P::kWheelDest == 29 && P::kWheelAmt == 30 && P::kTouchDest == 31 && P::kTouchAmt == 32, "parameter order");
    const char* names[4] = {"Wheel Dest", "Wheel Amount", "Touch Dest", "Touch Amount"};
    for (int i = 0; i < 4 && p->numParams() == 33; ++i)
    {
        CHECK(p->param(29 + i).name == names[i], "name of parameter %d", 29 + i);
        CHECK(p->param(29 + i).def == 0.0f, "default of %s", names[i]);
    }
    CHECK(p->param(P::kWheelDest).choices.size() == ntp::kNumDests && ntp::kNumDests == 10, "10 destinations");
}

int main()
{
    scalings();
    parameters();

    const Prm base = {{P::kSustain, 100}, {P::kWave, 66.667f}};
    const Buf plain = play(base, none);
    CHECK(rms(plain) > 0.01f, "silent reference");

    // Dest Off, or Amount 0: the controllers change nothing at all.
    auto both = [](Rig& r) { r.wheel(127); r.pressure(127); };
    CHECK(maxDiff(plain, play(with(base, {{P::kWheelAmt, 100}, {P::kTouchAmt, 100}}), both)) == 0.0f, "Dest Off changed the sound");
    CHECK(maxDiff(plain, play(with(base, {{P::kWheelDest, ntp::kDestPitch}, {P::kTouchDest, ntp::kDestDrive}}), both)) == 0.0f, "Amount 0 changed the sound");

    // Every destination against its own knob. {dest, amount %, extra setup, knob, value the knob should be at}
    struct Case { const char* name; int dest; float amt; Prm setup; int knob; float value; };
    const Case cases[] = {
        {"pitch up",   ntp::kDestPitch,    100, {},                                  P::kCoarse,   12},
        {"pitch down", ntp::kDestPitch,   -100, {},                                  P::kCoarse,  -12},
        {"wave",       ntp::kDestWave,     -50, {},                                  P::kWave,     16.667f},
        {"pwm",        ntp::kDestPwm,       50, {{P::kWave, 100}},                   P::kPwm,      72.5f},
        {"spread",     ntp::kDestSpread,    60, {},                                  P::kSpread,   90},
        {"fm depth",   ntp::kDestFmDepth,   40, {},                                  P::kFmDepth,  40},
        {"drive",      ntp::kDestDrive,     70, {},                                  P::kDrive,    70},
        {"sub level",  ntp::kDestSubLevel,  80, {},                                  P::kSubLevel, 80},
        {"width",      ntp::kDestWidth,     45, {},                                  P::kWidth,    95},
    };
    for (const Case& c : cases)
    {
        Prm s = base; s.insert(s.end(), c.setup.begin(), c.setup.end());
        const Buf knob = play(with(s, {{c.knob, c.value}}), none), ref = play(s, none);
        CHECK(maxDiff(knob, ref) > 0.01f, "%s: the reference knob makes no difference, test is blind", c.name);
        const Buf w = play(with(s, {{P::kWheelDest, (float)c.dest}, {P::kWheelAmt, c.amt}}), [](Rig& r) { r.wheel(127); });
        CHECK(maxDiff(w, knob) < 2e-3f, "%s by wheel differs from the knob by %g", c.name, maxDiff(w, knob));
        const Buf t = play(with(s, {{P::kTouchDest, (float)c.dest}, {P::kTouchAmt, c.amt}}), [](Rig& r) { r.pressure(127); });
        CHECK(maxDiff(t, knob) < 2e-3f, "%s by aftertouch differs from the knob by %g", c.name, maxDiff(t, knob));
    }

    // Volume only ducks: with +100% the wheel runs from half level (down) to full (up); -100% goes to silence.
    const Prm vol = with(base, {{P::kWheelDest, ntp::kDestVolume}, {P::kWheelAmt, 100}});
    const float full = rms(plain);
    CHECK(std::fabs(rms(play(vol, none)) / full - 0.5f) < 0.01f, "volume, wheel down");
    CHECK(std::fabs(rms(play(vol, [](Rig& r) { r.wheel(127); })) / full - 1.0f) < 0.01f, "volume, wheel up");
    CHECK(rms(play(with(vol, {{P::kWheelAmt, -100}}), [](Rig& r) { r.wheel(127); })) < 1e-4f, "volume -100%% not silent");

    // Wheel and aftertouch on one destination add up.
    const Prm two = with(base, {{P::kWheelDest, ntp::kDestPitch}, {P::kWheelAmt, 50}, {P::kTouchDest, ntp::kDestPitch}, {P::kTouchAmt, 50}});
    CHECK(maxDiff(play(two, both), play(with(base, {{P::kCoarse, 12}}), none)) < 2e-3f, "two controllers do not add");

    // Polyphonic aftertouch: the hardest-pressed held key wins; releasing the key or All Notes Off clears it.
    const Prm at = with(base, {{P::kTouchDest, ntp::kDestVolume}, {P::kTouchAmt, 100}, {P::kRelease, 1}});
    auto level = [&](void (*send)(Rig&)) { Rig r(at); r.on(); r.run(20); send(r); r.run(100); return rms(r.run(100)); };
    const float soft = level([](Rig&) {});
    CHECK(std::fabs(level([](Rig& r) { r.midi(0xA0, 57, 127); }) / soft - 2.0f) < 0.03f, "poly aftertouch");
    CHECK(std::fabs(level([](Rig& r) { r.midi(0xA0, 57, 127); r.midi(0xA0, 60, 10); }) / soft - 2.0f) < 0.03f, "poly aftertouch: maximum");
    CHECK(std::fabs(level([](Rig& r) { r.midi(0xA0, 57, 127); r.off(); r.on(); }) / soft - 1.0f) < 0.03f, "poly pressure survived note off");
    CHECK(std::fabs(level([](Rig& r) { r.pressure(127); r.midi(0xB0, 123, 0); r.on(); }) / soft - 1.0f) < 0.03f, "pressure survived All Notes Off");

    // Smoothed: a jump of the wheel glides in, it does not step.
    { Rig r(with(base, {{P::kWheelDest, ntp::kDestVolume}, {P::kWheelAmt, -100}})); r.on(); r.run(100);
      const Buf before = r.run(1); r.wheel(127); const Buf first = r.run(1); r.run(100); const Buf after = r.run(1);
      CHECK(rms(first) > 0.3f * rms(before), "wheel step was not smoothed");
      CHECK(rms(after) < 1e-4f, "wheel did not arrive");
      r.wheel(0); r.run(100); CHECK(rms(r.run(8)) > 0.01f, "wheel back down"); }

    std::printf(failures ? "mod_test: %d FAILURES\n" : "mod_test: all checks passed\n", failures);
    return failures ? 1 : 0;
}
