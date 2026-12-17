// rig.h - drives the real plugin for the engine tests: MIDI, audio, and a stand-in host that reports a tempo.
#pragma once
#include "../src/NTP16.cpp"
#include <cstdio>

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("FAIL  "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
using P = NTP16;
typedef std::vector<std::pair<int, float>> Prm;
typedef std::vector<float> Buf;

static double hostBpm = 0.0;          // 0 = the host reports no tempo
static int displayUpdates = 0;
static VstIntPtr testHost(AEffect*, VstInt32 opcode, VstInt32, VstIntPtr, void*, float)
{
    static VstTimeInfo t;
    if (opcode == audioMasterUpdateDisplay) ++displayUpdates;
    if (opcode != audioMasterGetTime) return 0;
    std::memset(&t, 0, sizeof t);
    if (hostBpm > 0.0) { t.flags = kVstTempoValid; t.tempo = hostBpm; }
    return (VstIntPtr)&t;
}

struct Rig
{
    P* p = new P();
    AEffect fx{};
    Buf bl = Buf(128), br = Buf(128);
    explicit Rig(const Prm& prm = {})
    {
        p->effect_ = &fx; p->host_ = testHost;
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

static float maxDiff(const Buf& a, const Buf& b, size_t from = 0) { float m = 0; for (size_t i = from; i < a.size(); ++i) m = std::fmax(m, std::fabs(a[i] - b[i])); return m; }
static float rms(const Buf& a) { double s = 0; for (float x : a) s += (double)x * x; return (float)std::sqrt(s / (double)a.size()); }
static Prm with(Prm base, std::initializer_list<std::pair<int, float>> more) { base.insert(base.end(), more.begin(), more.end()); return base; }
