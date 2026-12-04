// dsp_test.cpp - native offline test harness for NTP-16 (no MPC, no host needed).
//
// Renders several scenarios, prints peak / DC / CPU per 128-frame block and writes a WAV for each,
// so you can listen to them. Built and run by:   ./build.sh test
//
// Usage: dsp_test [output-dir]      (default: build/test-audio)
#include "../src/NTP16.cpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <sys/stat.h>

static void wavOut(const std::string& path, const std::vector<float>& L, const std::vector<float>& R)
{
    std::ofstream f(path, std::ios::binary);
    uint32_t n = (uint32_t)L.size(), dataBytes = n * 4, sr = 44100, br = sr * 4, sz = 36 + dataBytes, fs = 16;
    uint16_t ch = 2, bits = 16, ba = 4, fmt = 1;
    f.write("RIFF", 4); f.write((char*)&sz, 4); f.write("WAVEfmt ", 8); f.write((char*)&fs, 4); f.write((char*)&fmt, 2);
    f.write((char*)&ch, 2); f.write((char*)&sr, 4); f.write((char*)&br, 4); f.write((char*)&ba, 2); f.write((char*)&bits, 2);
    f.write("data", 4); f.write((char*)&dataBytes, 4);
    for (uint32_t i = 0; i < n; ++i)
    {
        int16_t a = (int16_t)(std::fmax(-1.f, std::fmin(1.f, L[i])) * 32767), b = (int16_t)(std::fmax(-1.f, std::fmin(1.f, R[i])) * 32767);
        f.write((char*)&a, 2); f.write((char*)&b, 2);
    }
}

static void run(const std::string& dir, const char* name, std::initializer_list<std::pair<int, float>> ov, std::initializer_list<int> notes, float secs)
{
    NTP16* p = new NTP16();
    for (int i = 0; i < p->numParams(); ++i) p->set(i, p->param(i).def);
    for (auto& o : ov) p->set(o.first, o.second);
    p->internalSetSampleRate(44100.0); p->internalSetBlockSize(128); p->internalResume();

    const int total = (int)(secs * 44100);
    std::vector<float> L(total), R(total), bl(128), br(128);
    float* outs[2] = {bl.data(), br.data()};
    double worst = 0, sum = 0; int blocks = 0;
    for (int pos = 0; pos < total; pos += 128)
    {
        const int n = std::min(128, total - pos);
        std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f);
        static char buf[sizeof(VstEvents) + sizeof(VstEvent*) * 16]; static VstMidiEvent me[16];
        if (pos == 0)
        {
            VstEvents* evs = (VstEvents*)buf; evs->numEvents = (int)notes.size(); int j = 0;
            for (int nt : notes)
            {
                std::memset(&me[j], 0, sizeof(VstMidiEvent)); me[j].type = kVstMidiType; me[j].byteSize = sizeof(VstMidiEvent);
                me[j].midiData[0] = (char)0x90; me[j].midiData[1] = (char)nt; me[j].midiData[2] = 100;
                evs->events[j] = (VstEvent*)&me[j]; ++j;
            }
            p->internalAddMidi(evs);
        }
        auto t0 = std::chrono::high_resolution_clock::now();
        p->internalProcess(nullptr, outs, n);
        const double us = std::chrono::duration<double, std::micro>(std::chrono::high_resolution_clock::now() - t0).count();
        worst = std::max(worst, us); sum += us; ++blocks;
        for (int i = 0; i < n; ++i) { L[pos + i] = bl[i]; R[pos + i] = br[i]; }
    }
    double pk = 0, dc = 0;
    for (float x : L) { pk = std::max(pk, (double)std::fabs(x)); dc += x; }
    dc /= total;
    std::printf("%-18s peak %.3f  DC %+.5f  avg %6.1f us/block  worst %6.1f us/block  (block = 2902 us)\n", name, pk, dc, sum / blocks, worst);
    wavOut(dir + "/" + name + ".wav", L, R);
    delete p;
}

int main(int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "build/test-audio";
    mkdir("build", 0755); mkdir(dir.c_str(), 0755);
    using P = NTP16;
    run(dir, "default_saw",       {}, {60}, 2.0f);
    run(dir, "pulse_pwm10",       {{P::kWave, 100}, {P::kPwm, 10}, {P::kSpread, 0}, {P::kDrift, 0}, {P::kVoices, 1}}, {60}, 2.0f);
    run(dir, "octaves_16",        {{P::kVoices, 16}, {P::kLayout, 1}, {P::kOctaves, 6}, {P::kNotes, 8}}, {48, 52, 55, 60}, 2.0f);
    run(dir, "worst_128_osc",     {{P::kVoices, 16}, {P::kNotes, 8}, {P::kWave, 83.3f},   /* saw>pulse crossfade: two shapes per slot */ {P::kFmDepth, 60}, {P::kSyncMode, 2}, {P::kSyncRate, 8}}, {36, 40, 43, 47, 48, 52, 55, 60}, 2.0f);
    run(dir, "worst_128_osc_sub", {{P::kVoices, 16}, {P::kNotes, 8}, {P::kWave, 83.3f}, {P::kFmDepth, 60}, {P::kSyncMode, 2}, {P::kSyncRate, 8}, {P::kSubLevel, 100}}, {36, 40, 43, 47, 48, 52, 55, 60}, 2.0f);
    run(dir, "bass_with_sub",     {{P::kVoices, 12}, {P::kNotes, 1}, {P::kSpread, 40}, {P::kSubLevel, 60}, {P::kSubOct, 0}}, {40}, 2.0f);
    run(dir, "high_note_C8_saw",  {{P::kVoices, 1}, {P::kSpread, 0}, {P::kDrift, 0}, {P::kWave, 66.667f}}, {108}, 1.0f);
    run(dir, "high_note_C8_tri",  {{P::kVoices, 1}, {P::kSpread, 0}, {P::kDrift, 0}, {P::kWave, 33.333f}}, {108}, 1.0f);
    run(dir, "high_note_C8_sine", {{P::kVoices, 1}, {P::kSpread, 0}, {P::kDrift, 0}, {P::kWave, 0.0f}}, {108}, 1.0f);
    run(dir, "shape_sine_stack",  {{P::kVoices, 16}, {P::kWave, 0.0f}}, {48, 55}, 2.0f);
    run(dir, "shape_tri_stack",   {{P::kVoices, 16}, {P::kWave, 33.333f}}, {48, 55}, 2.0f);
    run(dir, "shape_morph_mid",   {{P::kVoices, 16}, {P::kWave, 50.0f}}, {48, 55}, 2.0f);
    run(dir, "unison_sync_note",  {{P::kVoices, 16}, {P::kSpread, 40}, {P::kSyncMode, 1}}, {40}, 2.0f);
    std::printf("WAV files written to %s/\n", dir.c_str());
    return 0;
}
