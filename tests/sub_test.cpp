// sub_test.cpp - checks the sub oscillator through the real plugin engine.
//   ./build.sh test        runs this, the envelope and wave-shape checks and the audio harness
#include "../src/NTP16.cpp"
#include "test_util.h"
#include <cstdio>

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("FAIL  "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
using P = NTP16;
typedef std::vector<std::pair<int, float>> Prm;
static const double FS = 44100.0;

// Hold one note for ~3.3 s and return the last 2^17 samples of both channels (skipping the attack).
static void renderNote(const Prm& prm, int note, std::vector<float>& L, std::vector<float>& R)
{
    NTP16* p = new NTP16();
    for (int i = 0; i < p->numParams(); ++i) p->set(i, p->param(i).def);
    for (auto& o : prm) p->set(o.first, o.second);
    p->internalSetSampleRate(FS); p->internalSetBlockSize(128); p->internalResume();
    const int total = 131072 + 14400; std::vector<float> aL(total), aR(total), bl(128), br(128); float* outs[2] = {bl.data(), br.data()};
    static char buf[sizeof(VstEvents) + sizeof(VstEvent*)]; static VstMidiEvent me;
    for (int pos = 0; pos < total; pos += 128)
    {
        const int n = std::min(128, total - pos);
        if (pos == 0) { VstEvents* e = (VstEvents*)buf; e->numEvents = 1; std::memset(&me, 0, sizeof me); me.type = kVstMidiType; me.byteSize = sizeof me;
                        me.midiData[0] = (char)0x90; me.midiData[1] = (char)note; me.midiData[2] = 100; e->events[0] = (VstEvent*)&me; p->internalAddMidi(e); }
        std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f); p->internalProcess(nullptr, outs, n);
        for (int i = 0; i < n; ++i) { aL[pos + i] = bl[i]; aR[pos + i] = br[i]; }
    }
    L.assign(aL.end() - 131072, aL.end()); R.assign(aR.end() - 131072, aR.end()); delete p;
}

// Spectrum peak inside [lo, hi] Hz: returns frequency (parabolic interpolation) and magnitude in dB.
static void peak(const std::vector<float>& x, double lo, double hi, double& freq, double& db)
{
    const int N = (int)x.size(); std::vector<std::complex<double>> a(N);
    for (int i = 0; i < N; ++i) a[i] = x[i] * (0.5 - 0.5 * std::cos(2 * 3.14159265358979 * i / (N - 1)));
    fft(a); std::vector<double> m(N / 2); for (int k = 0; k < N / 2; ++k) m[k] = std::abs(a[k]) / N * 4;
    int best = -1; for (int k = 2; k < N / 2; ++k) { double f = k * FS / N; if (f >= lo && f <= hi && (best < 0 || m[k] > m[best])) best = k; }
    double y0 = std::log(m[best - 1] + 1e-12), y1 = std::log(m[best] + 1e-12), y2 = std::log(m[best + 1] + 1e-12), d = 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2);
    freq = (best + d) * FS / N; db = 20 * std::log10(m[best] + 1e-12);
}

int main()
{
    const double E2 = 82.4069, SUB1 = E2 / 2;                         // MIDI 40
    // a plain sine stack of one slot, no detune, so the only things in the spectrum are the note and the sub
    auto base = [](float subLevel, float subOct) -> Prm
    { return {{P::kVoices, 1}, {P::kWave, 0.0f}, {P::kSpread, 0}, {P::kDrift, 0}, {P::kSustain, 100}, {P::kSubLevel, subLevel}, {P::kSubOct, subOct}, {P::kVolume, -6}}; };
    std::vector<float> L, R; double f, db, fNote, dbNote;

    // 1. sub off: nothing at the sub frequency
    renderNote(base(0, 0), 40, L, R); peak(L, 70, 95, fNote, dbNote); peak(L, 38, 45, f, db);
    CHECK(std::fabs(fNote - E2) < 0.5, "note frequency %g", fNote);
    CHECK(db < dbNote - 50, "sub off but %g dB at the sub frequency (note %g dB)", db, dbNote);

    // 2. -1 octave: a peak at half the note frequency, at a level comparable to the note
    renderNote(base(100, 0), 40, L, R); peak(L, 38, 45, f, db); peak(L, 70, 95, fNote, dbNote);
    std::printf("  sub -1 oct: %.2f Hz (expected %.2f), %.1f dB vs note %.1f dB\n", f, SUB1, db, dbNote);
    CHECK(std::fabs(f - SUB1) < 0.3, "sub -1 at %g Hz, expected %g", f, SUB1);
    CHECK(std::fabs(db - dbNote) < 3.0, "sub level %g dB vs note %g dB", db, dbNote);

    // 3. level control: 50% is about 6 dB below 100%
    double db50; renderNote(base(50, 0), 40, L, R); peak(L, 38, 45, f, db50);
    CHECK(std::fabs((db - db50) - 6.0) < 1.0, "50%% is %g dB below 100%%", db - db50);

    // 4. -2 octaves: a quarter of the note frequency
    renderNote(base(100, 1), 40, L, R); peak(L, 17, 25, f, db);
    std::printf("  sub -2 oct: %.2f Hz (expected %.2f)\n", f, E2 / 4);
    CHECK(std::fabs(f - E2 / 4) < 0.3, "sub -2 at %g Hz, expected %g", f, E2 / 4);

    // 5. it follows Coarse: +12 semitones moves both the note and the sub up an octave
    { Prm v = base(100, 0); v.push_back({P::kCoarse, 12}); renderNote(v, 40, L, R); peak(L, 70, 95, f, db);
      CHECK(std::fabs(f - E2) < 0.5, "with Coarse +12 the sub should sit at %g Hz, found %g", E2, f); }

    // 6. it ignores Spread and Drift (they only move the stack)
    renderNote({{P::kVoices, 1}, {P::kWave, 0.0f}, {P::kSpread, 100}, {P::kDrift, 100}, {P::kSustain, 100}, {P::kSubLevel, 100}, {P::kSubOct, 0}, {P::kVolume, -6}}, 40, L, R); peak(L, 38, 45, f, db);
    CHECK(std::fabs(f - SUB1) < 0.3, "sub moved with Spread/Drift: %g Hz", f);

    // 7. it is centred: identical in both channels even at full Width
    renderNote({{P::kVoices, 1}, {P::kWave, 0.0f}, {P::kWidth, 100}, {P::kSustain, 100}, {P::kSubLevel, 100}, {P::kSubOct, 0}, {P::kVolume, -6}}, 40, L, R);
    double fl, dl, fr, dr; peak(L, 38, 45, fl, dl); peak(R, 38, 45, fr, dr);
    CHECK(std::fabs(dl - dr) < 0.2, "sub differs between channels: %g vs %g dB", dl, dr);

    std::printf(failures ? "sub_test: %d FAILURES\n" : "sub_test: all checks passed\n", failures);
    return failures ? 1 : 0;
}
