// LM 101 - voice engine: one voice per mixer channel (like the original),
// with a 3 ms crossfade on re-trigger so cymbals and hats choke cleanly.
#pragma once
#include "LmRom.h"
#include <atomic>

namespace lm
{
enum Character { charClean = 0, charVintage = 1, charGritty = 2 };

struct ChannelSettings
{
    float level = 0.8f;   // 0..1
    float pan   = 0.0f;   // -1..1
    float tune  = 0.0f;   // semitones
};

struct EngineSettings
{
    std::array<ChannelSettings, kNumChannels> ch;
    float hatDecay  = 0.6f;   // 0..1 (open hat VCA decay)
    float volume    = 0.8f;
    int   character = charVintage;
};

class DrumEngine
{
public:
    static constexpr int kOpenHatSlot = kNumChannels;   // 16
    static constexpr int kNumSlots    = kNumChannels + 1;
    DrumEngine() { for (auto& p : samples) p.store (nullptr); }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        fadeStep = (float) (1.0 / (0.003 * sr));
        const double fc = std::min (12500.0, 0.45 * sr);
        for (auto& f : outLp) { f.lp (fc, 0.707, sr); f.reset(); }
        for (auto& c : voices) for (auto& v : c) v.active = false;
    }

    // slot 0..15 = mixer channels, slot 16 = optional dedicated open hi-hat sample
    void setSample (int slot, const Sample* s)
    {
        if (slot == kOpenHatSlot) openHat.store (s);
        else if (slot >= 0 && slot < kNumChannels) samples[(size_t) slot].store (s);
    }
    const Sample* getSample (int slot) const
    {
        if (slot == kOpenHatSlot) return openHat.load();
        return (slot >= 0 && slot < kNumChannels) ? samples[(size_t) slot].load() : nullptr;
    }

    void setSettings (const EngineSettings& s)          { settings = s; }

    // velocity 0..1
    void trigger (int trig, float velocity)
    {
        const Sample* alt = trig == tHatOpen ? openHat.load() : nullptr;
        triggerChannel (channelForTrigger (trig), velocity, trig == tHatClosed, alt);
    }

    void triggerChannel (int ch, float velocity, bool hatClosed = false, const Sample* override = nullptr)
    {
        if (ch < 0 || ch >= kNumChannels) return;
        const Sample* s = override != nullptr ? override : samples[(size_t) ch].load();
        if (s == nullptr || s->clean.empty()) return;

        auto& vv = voices[(size_t) ch];
        for (auto& v : vv) if (v.active && ! v.releasing) v.releasing = true;   // choke (fade)
        Voice* slot = &vv[0];
        for (auto& v : vv) if (! v.active) { slot = &v; break; }
        if (slot->active) // both busy: steal the quieter/releasing one
            slot = vv[0].fade < vv[1].fade ? &vv[0] : &vv[1];

        slot->s = s;
        slot->pos = 0.0;
        slot->active = true;
        slot->releasing = false;
        slot->fade = 1.0f;
        slot->gain = velocity;
        slot->env = 1.0f;
        slot->envMul = 1.0f;
        slot->isHat = (ch == chHiHat);
        slot->closed = hatClosed;
    }

    void render (float* L, float* R, int n)
    {
        const auto& st = settings;
        const bool crushed = st.character != charClean;
        const bool zoh     = st.character == charGritty;

        for (int ch = 0; ch < kNumChannels; ++ch)
        {
            const auto& cs = st.ch[(size_t) ch];
            const float lvl = cs.level * cs.level * 1.2f;
            const float p = std::clamp (cs.pan, -1.0f, 1.0f);
            const float gl = lvl * (float) std::cos ((p + 1.0) * 0.25 * 3.141592653589793);
            const float gr = lvl * (float) std::sin ((p + 1.0) * 0.25 * 3.141592653589793);
            const double tuneRatio = std::pow (2.0, cs.tune / 12.0);

            for (auto& v : voices[(size_t) ch])
            {
                if (! v.active) continue;
                const auto& data = crushed ? v.s->crushed : v.s->clean;
                const double ratio = (v.s->factory ? RomBuilder::baseRatio (ch) : 1.0) * tuneRatio;
                const double inc = ratio * v.s->rate / sr;
                const size_t size = data.size();

                float envMul = 1.0f;
                if (v.isHat && ! (v.closed && ! v.s->factory))   // real closed-hat recordings keep their own decay
                {
                    double tau;
                    if (v.closed) tau = 0.035 + 0.02 * st.hatDecay;
                    else          tau = st.hatDecay >= 0.995f ? 1.0e9 : 0.06 + std::pow (st.hatDecay, 2.2) * 2.0;
                    envMul = (float) std::exp (-1.0 / (tau * sr));
                }

                for (int i = 0; i < n; ++i)
                {
                    const size_t ip = (size_t) v.pos;
                    if (ip + 1 >= size) { v.active = false; break; }
                    float x;
                    if (zoh) x = data[ip];
                    else
                    {
                        const float fr = (float) (v.pos - (double) ip);
                        x = data[ip] + fr * (data[ip + 1] - data[ip]);
                    }
                    x *= v.gain * v.env * v.fade;
                    v.env *= envMul;
                    if (v.releasing)
                    {
                        v.fade -= fadeStep;
                        if (v.fade <= 0.0f) { v.active = false; break; }
                    }
                    L[i] += x * gl;
                    R[i] += x * gr;
                    v.pos += inc;
                }
                if (v.isHat && v.env < 1.0e-4f) v.active = false;
            }
        }

        const float vol = st.volume * st.volume * 1.1f;
        for (int i = 0; i < n; ++i)
        {
            float l = L[i] * vol, r = R[i] * vol;
            if (st.character == charVintage) { l = outLp[0].process (l); r = outLp[1].process (r); }
            // soft ceiling, transparent below ~ -3 dBFS
            L[i] = softClip (l);
            R[i] = softClip (r);
        }
    }

private:
    struct Voice
    {
        const Sample* s = nullptr;
        double pos = 0.0;
        float gain = 1.0f, env = 1.0f, envMul = 1.0f, fade = 1.0f;
        bool active = false, releasing = false, isHat = false, closed = false;
    };

    static float softClip (float x)
    {
        const float a = std::fabs (x);
        if (a < 0.7f) return x;
        const float s = x < 0 ? -1.0f : 1.0f;
        return s * (0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f));
    }

    double sr = 44100.0;
    float fadeStep = 0.01f;
    EngineSettings settings;
    std::array<std::atomic<const Sample*>, kNumChannels> samples;
    std::atomic<const Sample*> openHat { nullptr };
    std::array<std::array<Voice, 2>, kNumChannels> voices;
    dsp::Biquad outLp[2];
};
} // namespace lm
