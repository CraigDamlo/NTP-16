// wave_test.cpp - numerical checks for src/wave_shapes.h (no plugin framework needed).
//   ./build.sh test        runs this, the envelope checks and the audio harness
#include "../src/wave_shapes.h"
#include <complex>
#include <cstdio>
#include <vector>

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("FAIL  "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static const double PI = 3.14159265358979323846;

static float naiveSaw(float t) { return 2 * t - 1; }
static float naiveTri(float t) { return t < 0.5f ? -1 + 4 * t : 3 - 4 * t; }
static float naivePulse(float t, float pw) { return (t < pw ? 1.0f : -1.0f) - (2 * pw - 1); }

static void fft(std::vector<std::complex<double>>& a)       // iterative radix-2
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    { std::complex<double> wl = std::polar(1.0, -2 * PI / (double)len);
      for (size_t i = 0; i < n; i += len) { std::complex<double> w = 1; for (size_t k = 0; k < len / 2; ++k) { auto u = a[i + k], v = a[i + k + len / 2] * w; a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl; } } }
}

int main()
{
    // 1. the Wave knob mapping
    { ntp::WaveMap w0 = ntp::mapWave(0.0f), w1 = ntp::mapWave(1.0f);
      CHECK(w0.a == 0 && w0.mix == 0.0f, "x=0 must be pure sine");
      CHECK(w1.a == 2 && w1.b == 3 && w1.mix == 1.0f, "x=1 must be pure pulse");
      float prev = -1.0f; bool mono = true, cont = true; float last = 0;
      for (int i = 0; i <= 10000; ++i) { ntp::WaveMap w = ntp::mapWave(i / 10000.0f); float pos = w.a + w.mix; if (pos < prev - 1e-6f) mono = false; if (i && std::fabs(pos - last) > 0.01f) cont = false; prev = last = pos; }
      CHECK(mono, "mapping not monotonic"); CHECK(cont, "mapping has a jump");
      for (int stop = 0; stop <= 3; ++stop)                       // pure zone: +-4% of the knob around every stop
      { for (float d : {-0.039f, 0.0f, 0.039f}) { float x = stop / 3.0f + d; if (x < 0 || x > 1) continue; ntp::WaveMap w = ntp::mapWave(x);
          int shape = (w.mix >= 1.0f) ? w.b : w.a; CHECK((w.mix == 0.0f || w.mix == 1.0f) && shape == stop, "stop %d not pure at offset %g (a=%d mix=%g)", stop, d, w.a, w.mix); } }
      CHECK(std::fabs(ntp::mapWave(0.5f).mix - 0.5f) < 1e-4f && ntp::mapWave(0.5f).a == 1, "midpoint between triangle and saw");
      CHECK(ntp::waveLabel(0.0f) == "Sine" && ntp::waveLabel(1.0f / 3) == "Triangle" && ntp::waveLabel(2.0f / 3) == "Saw" && ntp::waveLabel(1.0f) == "Pulse", "stop labels");
      for (int i = 0; i <= 1000; ++i) CHECK(ntp::waveLabel(i / 1000.0f).size() <= 10 || ntp::waveLabel(i / 1000.0f) == "Triangle", "label too long: %s", ntp::waveLabel(i / 1000.0f).c_str());
      CHECK(ntp::waveLabel(0.8333f) == "Saw>Pls 50", "between label: %s", ntp::waveLabel(0.8333f).c_str()); }

    // 2. levels: all pure shapes have the saw's RMS, and no DC
    ntp::SineLUT sine;
    for (float pw : {0.5f, 0.2f, 0.05f, 0.95f})
    { const int N = 20000; const float dt = 1.0f / N; double rms[4] = {0, 0, 0, 0}, mean[4] = {0, 0, 0, 0};
      for (int i = 0; i < N; ++i) { float t = (i + 0.5f) / N; for (int s = 0; s < 4; ++s) { float y = ntp::shapeGain(s, pw) * ntp::shapeAt(s, sine, t, dt, pw); rms[s] += y * y; mean[s] += y; } }
      for (int s = 0; s < 4; ++s) { rms[s] = std::sqrt(rms[s] / N); mean[s] /= N;
        CHECK(std::fabs(20 * std::log10(rms[s] / 0.5774)) < 0.5, "shape %d RMS %g is not level-matched at pw %g", s, rms[s], pw);
        CHECK(std::fabs(mean[s]) < 0.01, "shape %d DC %g at pw %g", s, mean[s], pw); } }

    // 3. sine purity
    { double e = 0; for (int i = 0; i < 100000; ++i) { double t = i / 100000.0; e = std::max(e, std::fabs((double)sine((float)t) - (-std::cos(2 * PI * t)))); }
      CHECK(e < 1e-5, "sine table error %g", e); }

    // 4. aliasing: energy at non-harmonic frequencies in a sampled wave, naive vs corrected (FFT, 3.3 kHz at 44.1 kHz)
    for (int shape : {0, 1, 2})                       // 0 saw, 1 triangle, 2 pulse
    { const float f0 = 3300.0f, fs = 44100.0f, dt = f0 / fs; const int N = 16384; double al[2];
      for (int corrected = 0; corrected < 2; ++corrected)
      { std::vector<std::complex<double>> x(N); float t = 0.3f;
        for (int i = 0; i < N; ++i)
        { float y;
          if (shape == 0) y = corrected ? ntp::sawShape(t, dt) : naiveSaw(t);
          else if (shape == 1) y = corrected ? ntp::triShape(t, dt) : naiveTri(t);
          else y = corrected ? ntp::pulseShape(t, dt, 0.3f) : naivePulse(t, 0.3f);
          x[i] = y * (0.5 - 0.5 * std::cos(2 * PI * i / (N - 1))); t += dt; if (t >= 1.0f) t -= 1.0f; }
        fft(x); double tot = 0, alias = 0;
        for (int k = 3; k < N / 2; ++k)
        { double f = (double)k * fs / N, e = std::norm(x[k]); tot += e; bool harm = false;
          for (int h = 1; h * f0 <= fs / 2; ++h) if (std::fabs(f - h * f0) < 8.0 * fs / N) { harm = true; break; }
          if (!harm) alias += e; }
        al[corrected] = 10 * std::log10(alias / tot); }
      std::printf("  %-8s alias energy: naive %.1f dB, corrected %.1f dB re total (%.1f dB better)\n", shape == 0 ? "saw" : shape == 1 ? "triangle" : "pulse", al[0], al[1], al[0] - al[1]);
      CHECK(al[0] - al[1] > (shape == 1 ? 8.0 : 10.0), "shape %d: correction improves aliasing by only %.1f dB", shape, al[0] - al[1]); }

    // 5. phase alignment: sine, triangle and saw all start at -1 and are in step at t = 0
    { CHECK(std::fabs(sine(0.0f) + 1) < 1e-5f && std::fabs(ntp::triShape(0.0f, 1e-4f) + 1) < 1e-2f && std::fabs(ntp::sawShape(0.0001f, 1e-5f) + 1) < 1e-2f, "start phase");
      CHECK(std::fabs(sine(0.5f) - 1) < 1e-5f && std::fabs(ntp::triShape(0.5f, 1e-4f) - 1) < 1e-2f, "peak phase"); }

    std::printf(failures ? "wave_test: %d FAILURES\n" : "wave_test: all checks passed\n", failures);
    return failures ? 1 : 0;
}
