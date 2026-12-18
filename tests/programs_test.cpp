// Factory programs: count and order, Init Core = plain defaults, every program renders finite, audible, un-clipped sound,
// and the tempo-synced Speed readouts of Orion Drive land on the note lengths they are meant to.
#include "../src/NTP16.cpp"
#include <cstdio>
#include <cstring>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); } } while (0)

static double render(NTP16* p, std::initializer_list<int> notes, float secs, bool& finite)
{
    p->internalSetSampleRate(44100.0); p->internalSetBlockSize(128); p->internalResume();
    const int total = (int)(secs * 44100); std::vector<float> bl(128), br(128); float* outs[2] = {bl.data(), br.data()};
    double pk = 0; finite = true;
    for (int pos = 0; pos < total; pos += 128)
    {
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
        p->internalProcess(nullptr, outs, 128);
        for (int i = 0; i < 128; ++i) { if (!std::isfinite(bl[i]) || !std::isfinite(br[i])) finite = false; pk = std::max(pk, (double)std::max(std::fabs(bl[i]), std::fabs(br[i]))); }
    }
    return pk;
}

int main()
{
    const char* names[] = {"Init Core", "Phoebus Bass", "Rover Pad", "Kiwi Strings", "NERVA Brass", "Pewee Lead", "Glass Choir", "Hollow Bass", "Flux Flanger",
                           "Idle Core", "XE Prime", "Jackass Flats", "Dumbo", "Tory II", "Timberwind", "Pluto Drift", "Orion Drive", "Nuclear Furnace"};
    NTP16 probe; const int n = probe.numPrograms();
    CHECK(n == 18, "expected 18 programs, found %d", n);
    for (int i = 0; i < n && i < 18; ++i) CHECK(!std::strcmp(probe.programName(i), names[i]), "program %d is \"%s\", expected \"%s\"", i, probe.programName(i), names[i]);

    for (int i = 0; i < n; ++i)
    {
        NTP16* p = new NTP16(); p->setProgram(i);
        if (i == 0) for (int k = 0; k < p->numParams(); ++k) CHECK(std::fabs(p->get(k) - p->param(k).def) <= 1e-4f * std::fmax(1.f, std::fabs(p->param(k).def)), "Init Core parameter %d is not its default", k);
        bool fin; const double pk = render(p, {48, 55, 60, 64}, 2.0f, fin);
        std::printf("%-16s peak %.3f\n", p->programName(i), pk);
        CHECK(fin, "%s produced NaN or inf", p->programName(i));
        CHECK(pk > 0.02, "%s is nearly silent (peak %.4f)", p->programName(i), pk);
        CHECK(pk < 1.0, "%s clips (peak %.3f)", p->programName(i), pk);
        if (i == 16)
        {
            CHECK(p->displayText(NTP16::kLfo1Speed) == "1/8", "Orion Drive LFO1 Speed reads \"%s\", expected 1/8", p->displayText(NTP16::kLfo1Speed).c_str());
            CHECK(p->displayText(NTP16::kLfo2Speed) == "4 bar", "Orion Drive LFO2 Speed reads \"%s\", expected 4 bar", p->displayText(NTP16::kLfo2Speed).c_str());
        }
        delete p;
    }
    std::printf(fails ? "%d FAILED\n" : "programs_test: all passed\n", fails);
    return fails ? 1 : 0;
}
