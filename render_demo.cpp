// Offline renderer: writes every factory sound and a demo song to WAV.
// g++ -O2 -std=c++17 -I../Source/engine render_demo.cpp -o render_demo
#include "LmEngine.h"
#include "LmSequencer.h"
#include <cstdio>
#include <string>

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    const int n = (int) L.size(), ch = 2, bytes = n * ch * 2;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (ch); w32 (sr); w32 (sr * ch * 2); w16 (ch * 2); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (bytes);
    for (int i = 0; i < n; ++i)
        for (float v : { L[i], R[i] }) { int s = (int) std::lround (std::clamp (v, -1.0f, 1.0f) * 32767.0f); w16 ((uint16_t) (int16_t) s); }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    std::string out = argc > 1 ? argv[1] : ".";
    const int sr = 44100;
    auto rom = lm::RomBuilder::buildAll();
    lm::DrumEngine eng; eng.prepare (sr);
    for (int c = 0; c < lm::kNumChannels; ++c) eng.setSample (c, &rom[(size_t) c]);
    lm::EngineSettings es;
    const float pans[] = { 0, 0, 0.15f, 0.35f, -0.35f, 0, 0.35f, 0.45f, -0.45f, 0.5f, -0.5f, -0.25f, 0.25f, 0.3f, -0.1f, 0 };
    for (int c = 0; c < lm::kNumChannels; ++c) es.ch[(size_t) c].pan = pans[c];
    es.ch[lm::chCabasa].level = 0.6f; es.ch[lm::chTamb].level = 0.6f;
    eng.setSettings (es);

    // 1) each trigger, one after another
    {
        std::vector<float> L (sr * 20, 0.0f), R (sr * 20, 0.0f);
        int pos = 0;
        for (int t = 0; t < lm::kNumTriggers; ++t)
        {
            eng.trigger (t, 1.0f);
            int len = (t == lm::tCrash || t == lm::tRide || t == lm::tHatOpen) ? sr * 2 : sr * 3 / 4;
            eng.render (&L[pos], &R[pos], len); pos += len;
        }
        L.resize (pos); R.resize (pos);
        writeWav (out + "/LM101_all_sounds.wav", L, R, sr);
    }
    // 2) demo song
    {
        lm::PatternBank bank; bank.loadFactory();
        lm::StepClock clk;
        std::vector<int> chain = { 0,0,0,7, 1,1,1,7, 2,2,2,7, 3,3,6,6, 4,4,4,7, 5,5,5,7 };
        const double bpm = 112;
        double beatsPerSample = bpm / 60.0 / sr;
        std::vector<float> L, R;
        long long g = 0;
        for (size_t ci = 0; ci < chain.size(); ++ci)
        {
            int p = chain[ci];
            clk.configure (2, p == 1 ? 2 : (p == 5 ? 4 : 0));
            for (int s = 0; s < 16; ++s, ++g)
            {
                double t0 = clk.timeOf (g), t1 = clk.timeOf (g + 1);
                for (int t = 0; t < lm::kNumTriggers; ++t)
                    if (int lv = bank.get (p, t, s)) eng.trigger (t, lm::levelToVelocity (lv));
                int ns = (int) std::lround (t1 / beatsPerSample) - (int) std::lround (t0 / beatsPerSample);
                size_t at = L.size(); L.resize (at + ns, 0.0f); R.resize (at + ns, 0.0f);
                eng.render (&L[at], &R[at], ns);
            }
        }
        size_t at = L.size(); L.resize (at + sr * 2, 0.0f); R.resize (at + sr * 2, 0.0f);
        eng.render (&L[at], &R[at], sr * 2);
        float pk = 0; for (size_t i = 0; i < L.size(); ++i) pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i])));
        std::printf ("demo peak %.3f, %.1f s\n", pk, L.size() / (double) sr);
        writeWav (out + "/LM101_demo_song.wav", L, R, sr);
    }
    for (int c = 0; c < lm::kNumChannels; ++c)
        std::printf ("%-11s %6zu samples  %.2f s\n", rom[(size_t) c].name.c_str(), rom[(size_t) c].clean.size(), rom[(size_t) c].clean.size() / lm::kRomRate);
    return 0;
}
