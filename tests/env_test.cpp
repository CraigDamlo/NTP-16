// env_test.cpp - numerical checks for src/shaped_env.h (no plugin framework needed).
//   ./build.sh test        runs this and the audio harness
#include "../src/shaped_env.h"
#include <cstdio>
#include <vector>

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("FAIL  "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static const double SR = 44100.0;
static int ms(float t) { return (int)(t * 0.001 * SR + 0.5); }

int main()
{
    // 1. shape(): exact endpoints for every curve, monotonic, straight line at 0
    for (float c : {-1.0f, -0.6f, -0.2f, 0.0f, 0.2f, 0.6f, 1.0f})
    {
        CHECK(std::fabs(ntp::shape(0.0f, c)) < 1e-6f, "shape(0,%g) != 0", c);
        CHECK(std::fabs(ntp::shape(1.0f, c) - 1.0f) < 1e-5f, "shape(1,%g) != 1", c);
        float prev = -1.0f; bool mono = true;
        for (int i = 0; i <= 1000; ++i) { float y = ntp::shape(i / 1000.0f, c); if (y < prev - 1e-6f) mono = false; prev = y; }
        CHECK(mono, "shape not monotonic for c=%g", c);
    }
    CHECK(std::fabs(ntp::shape(0.5f, 0.0f) - 0.5f) < 1e-6f, "linear midpoint");
    CHECK(ntp::shape(0.5f, 0.6f) > 0.5f && ntp::shape(0.5f, -0.6f) < 0.5f, "curve directions");
    CHECK(std::fabs(ntp::shape(0.3f, 0.7f) - (1.0f - ntp::shape(0.7f, -0.7f))) < 1e-5f, "mirror symmetry");

    // 2. linear envelope: stage durations are exact (A=100 ms, D=200 ms, S=0.5, R=300 ms)
    ntp::ShapedEnv e; e.setSampleRate(SR); e.set(100, 200, 0.5f, 300, 0, 0, 0);
    e.noteOn();
    const int nA = ms(100), nD = ms(200), nR = ms(300);
    float y = 0; int peakAt = -1; float peak = 0;
    for (int i = 0; i < nA + nD + 2000; ++i)
    {
        y = e.process();
        if (y > peak) { peak = y; peakAt = i; }
        if (i == nA / 2 - 1) CHECK(std::fabs(y - 0.5f) < 0.01f, "attack midpoint %g", y);
        if (i == nA + nD / 2 - 1) CHECK(std::fabs(y - 0.75f) < 0.01f, "decay midpoint %g", y);
    }
    CHECK(std::fabs(peak - 1.0f) < 1e-4f && std::abs(peakAt - nA) <= 1, "peak %g at %d, expected 1.0 at %d", peak, peakAt, nA);
    CHECK(std::fabs(y - 0.5f) < 1e-3f, "sustain level %g", y);
    e.noteOff(); int released = -1;
    for (int i = 0; i < nR + 100; ++i) { e.process(); if (!e.isActive()) { released = i + 1; break; } }
    CHECK(released > 0 && std::abs(released - nR) <= 1, "release took %d samples, expected %d", released, nR);

    // 3. every curve is monotonic within each stage, never exceeds 1, ends exactly on time
    for (float c : {-1.0f, -0.5f, 0.0f, 0.5f, 1.0f})
    {
        ntp::ShapedEnv f; f.setSampleRate(SR); f.set(50, 80, 0.4f, 120, c, c, c); f.noteOn();
        float prev = 0; bool up = true, down = true;
        for (int i = 0; i < ms(50) - 1; ++i) { float v = f.process(); if (v < prev - 1e-6f || v > 1.0001f) up = false; prev = v; }
        CHECK(up, "attack not monotonic/bounded, c=%g", c);
        for (int i = 0; i < ms(80) + 3; ++i) { float v = f.process(); if (i > 3 && v > prev + 1e-6f) down = false; prev = v; }
        CHECK(down && std::fabs(f.level() - 0.4f) < 0.02f, "decay, c=%g, level %g", c, f.level());
        f.noteOff(); int n = 0; while (f.isActive() && n < 100000) { f.process(); ++n; }
        CHECK(std::abs(n - ms(120)) <= 1, "release c=%g took %d, expected %d", c, n, ms(120));
    }

    // 4. note-off during the attack releases from the current level, no jump
    { ntp::ShapedEnv g; g.setSampleRate(SR); g.set(100, 100, 0.5f, 100, 0, 0, 0); g.noteOn();
      float last = 0; for (int i = 0; i < ms(40); ++i) last = g.process();
      g.noteOff(); float first = g.process(); CHECK(std::fabs(first - last) < 0.02f, "jump at early note-off: %g -> %g", last, first); }

    // 5. retrigger during release starts from the current level (no click to zero)
    { ntp::ShapedEnv g; g.setSampleRate(SR); g.set(10, 100, 0.8f, 400, 0, 0, 0); g.noteOn();
      for (int i = 0; i < ms(200); ++i) g.process();
      g.noteOff(); float mid = 0; for (int i = 0; i < ms(100); ++i) mid = g.process();
      g.noteOn(); float next = g.process(); CHECK(next > mid - 0.01f, "retrigger dropped: %g -> %g", mid, next); }

    // 6. sustain follows live changes smoothly (no step)
    { ntp::ShapedEnv g; g.setSampleRate(SR); g.set(1, 1, 0.8f, 100, 0, 0, 0); g.noteOn();
      for (int i = 0; i < ms(50); ++i) g.process();
      g.set(1, 1, 0.2f, 100, 0, 0, 0); float a = g.process(), b = g.process();
      CHECK(std::fabs(a - 0.8f) < 0.01f && std::fabs(b - a) < 0.01f, "sustain stepped: %g %g", a, b); }

    std::printf(failures ? "env_test: %d FAILURES\n" : "env_test: all checks passed\n", failures);
    return failures ? 1 : 0;
}
