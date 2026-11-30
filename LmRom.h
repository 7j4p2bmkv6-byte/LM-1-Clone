// LM 101 - factory "ROM" sounds
// ---------------------------------------------------------------------------
// The original 1982 drum machine played 8-bit companded recordings of real
// drums at ~28 kHz. Those recordings are copyrighted, so LM 101 does NOT
// contain them. Instead, every sound below is modelled from scratch
// (modal drum heads, metallic partial clouds, filtered noise, small room),
// rendered once at start-up, band-limited to the 28 kHz "ROM" rate and then
// pushed through an 8-bit mu-law companding stage - the same signal path that
// gives the classic machine its punchy, slightly gritty character.
// ---------------------------------------------------------------------------
#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <array>

namespace lm
{
constexpr double kRomRate      = 28000.0;
constexpr int    kNumChannels  = 16;   // mixer channels (15 drums + click)
constexpr int    kNumTriggers  = 16;   // sequencer rows / pads

enum Channel { chBass, chSnare, chSidestick, chHiHat, chTomHi, chTomMid, chTomLo, chRide, chCrash,
               chCabasa, chTamb, chCongaHi, chCongaLo, chCowbell, chClaps, chClick };

enum Trigger { tBass, tSnare, tSidestick, tHatClosed, tHatOpen, tTomHi, tTomMid, tTomLo, tRide, tCrash,
               tCabasa, tTamb, tCongaHi, tCongaLo, tCowbell, tClaps };

inline int channelForTrigger (int t) { return t <= tHatClosed ? t : t - 1; }

inline const char* channelName (int ch)
{
    static const char* n[] = { "Bass", "Snare", "Sidestick", "Hi-hat", "Tom Hi", "Tom Mid", "Tom Lo", "Ride", "Crash",
                               "Cabasa", "Tambourine", "Conga Hi", "Conga Lo", "Cowbell", "Claps", "Click" };
    return n[std::clamp (ch, 0, kNumChannels - 1)];
}

inline const char* triggerName (int t)
{
    static const char* n[] = { "BASS", "SNARE", "SIDESTICK", "HH CLOSED", "HH OPEN", "TOM HI", "TOM MID", "TOM LO",
                               "RIDE", "CRASH", "CABASA", "TAMB", "CONGA HI", "CONGA LO", "COWBELL", "CLAPS" };
    return n[std::clamp (t, 0, kNumTriggers - 1)];
}

struct Sample
{
    std::vector<float> clean;     // band-limited, full resolution
    std::vector<float> crushed;   // 8-bit mu-law companded copy
    double rate = kRomRate;
    std::string name;
    bool factory = true;
};

//==============================================================================
namespace dsp
{
    constexpr double twoPi = 6.283185307179586;

    inline float muLaw8 (float x)
    {
        constexpr float mu = 255.0f;
        const float s = x < 0 ? -1.0f : 1.0f;
        const float a = std::min (1.0f, std::fabs (x));
        float y = std::log1p (mu * a) / std::log1p (mu);
        y = std::round (y * 127.0f) / 127.0f;
        return s * (std::pow (1.0f + mu, y) - 1.0f) / mu;
    }

    struct Rng
    {
        uint32_t s;
        explicit Rng (uint32_t seed) : s (seed ? seed : 0x9E3779B9u) {}
        float bi()  { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) ((double) s / 4294967296.0 * 2.0 - 1.0); }
        float uni() { return 0.5f * (bi() + 1.0f); }
        float range (float lo, float hi) { return lo + (hi - lo) * uni(); }
    };

    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void set (double nb0, double nb1, double nb2, double a0, double na1, double na2)
        { b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0; }
        void lp (double f, double q, double sr)
        { double w = twoPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
          set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
        void hp (double f, double q, double sr)
        { double w = twoPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
          set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
        void bp (double f, double q, double sr)
        { double w = twoPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
          set (al, 0, -al, 1 + al, -2 * c, 1 - al); }
        void reset() { z1 = z2 = 0; }
        float process (float x)
        { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; }
    };

    // Small Schroeder room used to give the "studio" ambience of the recordings
    inline void addRoom (std::vector<float>& x, double sr, float wet, float rt60, uint32_t seed)
    {
        const double base[4] = { 0.0113, 0.0137, 0.0151, 0.0179 };
        Rng r (seed);
        std::vector<float> out (x.size(), 0.0f);
        for (int c = 0; c < 4; ++c)
        {
            int d = (int) ((base[c] * (1.0 + 0.04 * r.bi())) * sr);
            float g = (float) std::pow (10.0, -3.0 * (d / sr) / rt60);
            std::vector<float> buf ((size_t) d, 0.0f);
            Biquad damp; damp.lp (5500.0, 0.6, sr);
            size_t idx = 0;
            for (size_t i = 0; i < x.size(); ++i)
            {
                float y = buf[idx];
                buf[idx] = x[i] + g * damp.process (y);
                idx = (idx + 1) % buf.size();
                out[i] += y * 0.25f;
            }
        }
        const double ap[2] = { 0.0051, 0.0017 };
        for (double a : ap)
        {
            int d = (int) (a * sr);
            std::vector<float> buf ((size_t) d, 0.0f);
            size_t idx = 0;
            for (auto& v : out)
            {
                float b = buf[idx];
                float in = v + 0.6f * b;
                buf[idx] = in;
                v = b - 0.6f * in;
                idx = (idx + 1) % buf.size();
            }
        }
        for (size_t i = 0; i < x.size(); ++i) x[i] += wet * out[i];
    }
}

//==============================================================================
class RomBuilder
{
public:
    static constexpr double OS = 2.0;
    static constexpr double R  = kRomRate * OS;   // render rate (56 kHz)

    static std::array<Sample, kNumChannels> buildAll()
    {
        std::array<Sample, kNumChannels> s;
        s[chBass]      = finish (kick(),      "Bass",       0.003f);
        s[chSnare]     = finish (snare(),     "Snare",      0.003f);
        s[chSidestick] = finish (sidestick(), "Sidestick",  0.003f);
        s[chHiHat]     = finish (hat(),       "Hi-hat",     0.002f);
        auto t = finish (tom(), "Tom", 0.003f);
        s[chTomHi] = t; s[chTomMid] = t; s[chTomLo] = t;
        s[chRide]      = finish (ride(),      "Ride",       0.002f);
        s[chCrash]     = finish (crash(),     "Crash",      0.002f);
        s[chCabasa]    = finish (cabasa(),    "Cabasa",     0.003f);
        s[chTamb]      = finish (tamb(),      "Tambourine", 0.003f);
        auto c = finish (conga(), "Conga", 0.003f);
        s[chCongaHi] = c; s[chCongaLo] = c;
        s[chCowbell]   = finish (cowbell(),   "Cowbell",    0.003f);
        s[chClaps]     = finish (claps(),     "Claps",      0.003f);
        s[chClick]     = finish (click(),     "Click",      0.004f);
        return s;
    }

    // Base playback ratio for channels that share one ROM sound
    static double baseRatio (int ch)
    {
        switch (ch)
        {
            case chTomHi:   return 1.30;
            case chTomMid:  return 1.00;
            case chTomLo:   return 0.76;
            case chCongaHi: return 1.00;
            case chCongaLo: return 0.74;
            default:        return 1.0;
        }
    }

    static Sample fromBuffer (const std::vector<float>& mono, double rate, const std::string& name)
    {
        Sample s;
        s.rate = rate; s.name = name; s.clean = mono; s.factory = false;
        float peak = 1.0e-6f;
        for (float v : mono) peak = std::max (peak, std::fabs (v));
        s.crushed.resize (mono.size());
        for (size_t i = 0; i < mono.size(); ++i) s.crushed[i] = dsp::muLaw8 (mono[i] / peak) * peak;
        return s;
    }

private:
    using Buf = std::vector<float>;
    static size_t len (double sec) { return (size_t) (sec * R); }

    // decimate 2x with windowed-sinc low-pass (cut ~12.6 kHz), normalise, trim, crush
    static Sample finish (Buf x, const char* name, float floor)
    {
        constexpr int taps = 95;
        const double fc = 12600.0 / R;
        double h[taps]; double sum = 0;
        for (int i = 0; i < taps; ++i)
        {
            double m = i - (taps - 1) / 2.0;
            double sinc = m == 0 ? 2 * fc : std::sin (dsp::twoPi * fc * m) / (3.141592653589793 * m);
            double w = 0.42 - 0.5 * std::cos (dsp::twoPi * i / (taps - 1)) + 0.08 * std::cos (2 * dsp::twoPi * i / (taps - 1));
            h[i] = sinc * w; sum += h[i];
        }
        for (auto& v : h) v /= sum;
        Buf y;
        y.reserve (x.size() / 2 + 1);
        for (size_t n = 0; n < x.size(); n += 2)
        {
            double acc = 0;
            for (int k = 0; k < taps; ++k)
            {
                long idx = (long) n - k + (taps - 1) / 2;
                if (idx >= 0 && idx < (long) x.size()) acc += h[k] * x[(size_t) idx];
            }
            y.push_back ((float) acc);
        }
        // gentle DC blocker (~15 Hz), then normalise
        { double xm1 = 0, ym1 = 0; const double a = 1.0 - dsp::twoPi * 15.0 / kRomRate;
          for (auto& v : y) { double o = v - xm1 + a * ym1; xm1 = v; ym1 = o; v = (float) o; } }
        float peak = 1.0e-9f;
        for (auto& v : y) peak = std::max (peak, std::fabs (v));
        for (auto& v : y) v *= 0.95f / peak;
        // trim tail below floor, with short fade
        size_t last = y.size();
        while (last > 1 && std::fabs (y[last - 1]) < floor) --last;
        y.resize (std::max<size_t> (last, 64));
        const size_t fade = std::min<size_t> (y.size() / 4, 280);
        for (size_t i = 0; i < fade; ++i) y[y.size() - 1 - i] *= (float) i / (float) fade;

        Sample s;
        s.rate = kRomRate; s.name = name; s.clean = y;
        s.crushed.resize (y.size());
        for (size_t i = 0; i < y.size(); ++i) s.crushed[i] = dsp::muLaw8 (y[i]);
        return s;
    }

    //--------------------------------------------------------------------------
    static Buf kick()
    {
        Buf x (len (0.42)); dsp::Rng r (11);
        dsp::Biquad click; click.bp (3200, 0.9, R);
        dsp::Biquad thump; thump.lp (900, 0.7, R);
        double ph = 0, ph2 = 0;
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R;
            double f = 50.0 + 120.0 * std::exp (-t / 0.016) + 22.0 * std::exp (-t / 0.10);
            ph += dsp::twoPi * f / R; ph2 += dsp::twoPi * f * 1.62 / R;
            double atk = std::min (1.0, t / 0.0008);
            double body = std::sin (ph) * std::exp (-t / 0.20) * atk;
            double ov   = std::sin (ph2) * 0.18 * std::exp (-t / 0.045) * atk;
            float nz = r.bi();
            double cl = click.process (nz) * 1.4 * std::exp (-t / 0.0035);
            double th = thump.process (nz) * 0.9 * std::exp (-t / 0.010);
            x[n] = (float) std::tanh (1.6 * (body + ov + cl + th));
        }
        dsp::addRoom (x, R, 0.05f, 0.25f, 101);
        return x;
    }

    static Buf snare()
    {
        Buf x (len (0.60)); dsp::Rng r (22);
        const double f0 = 186.0;
        const double ratio[] = { 1.0, 1.59, 2.14, 2.30, 2.65, 2.92, 3.16 };
        const double amp[]   = { 1.0, 0.65, 0.45, 0.38, 0.30, 0.22, 0.16 };
        const double dec[]   = { 0.15, 0.09, 0.07, 0.06, 0.05, 0.045, 0.04 };
        double ph[7] = {};
        dsp::Biquad wHp; wHp.hp (1700, 0.7, R);
        dsp::Biquad wBp; wBp.bp (4800, 0.6, R);
        dsp::Biquad wLp; wLp.lp (11000, 0.7, R);
        dsp::Biquad sHp; sHp.hp (3000, 0.7, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R;
            double bend = 1.0 + 0.07 * std::exp (-t / 0.010);
            double shell = 0;
            for (int m = 0; m < 7; ++m)
            {
                ph[m] += dsp::twoPi * f0 * ratio[m] * bend / R;
                shell += amp[m] * std::sin (ph[m]) * std::exp (-t / dec[m]);
            }
            float nz = r.bi();
            double wire = wHp.process (nz);
            wire = 0.6 * wLp.process ((float) wire) + 0.8 * wBp.process ((float) wire);
            double wEnv = (1.0 - std::exp (-t / 0.0025)) * (0.75 * std::exp (-t / 0.11) + 0.25 * std::exp (-t / 0.26));
            double stick = sHp.process (nz) * std::exp (-t / 0.0025);
            double atk = std::min (1.0, t / 0.0006);
            x[n] = (float) std::tanh (1.25 * atk * (0.55 * shell + 1.25 * wire * wEnv + 0.7 * stick));
        }
        dsp::addRoom (x, R, 0.22f, 0.38f, 202);
        return x;
    }

    static Buf sidestick()
    {
        Buf x (len (0.22)); dsp::Rng r (33);
        const double fr[]  = { 520, 1180, 1720, 2480, 3360 };
        const double am[]  = { 0.8, 1.0, 0.7, 0.5, 0.35 };
        const double de[]  = { 0.045, 0.028, 0.020, 0.015, 0.011 };
        dsp::Biquad hp; hp.hp (2200, 0.7, R);
        dsp::Biquad wood; wood.bp (900, 1.4, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R, v = 0;
            for (int m = 0; m < 5; ++m) v += am[m] * std::sin (dsp::twoPi * fr[m] * t) * std::exp (-t / de[m]);
            float nz = r.bi();
            v += 1.2 * hp.process (nz) * std::exp (-t / 0.0016);
            v += 1.5 * wood.process (nz) * std::exp (-t / 0.018);
            x[n] = (float) std::tanh (1.1 * v * std::min (1.0, t / 0.0003));
        }
        dsp::addRoom (x, R, 0.16f, 0.3f, 303);
        return x;
    }

    // a cloud of inharmonic partials - base of hats and cymbals
    static void partials (Buf& x, dsp::Rng& r, int count, double fLo, double fHi, double dLo, double dHi,
                          double gain, double decayTilt)
    {
        for (int p = 0; p < count; ++p)
        {
            double f = fLo * std::pow (fHi / fLo, r.uni());
            double d = r.range ((float) dLo, (float) dHi) * std::pow (fLo / f, decayTilt);
            double a = gain * r.range (0.3f, 1.0f) / std::sqrt ((double) count);
            double ph = r.uni() * dsp::twoPi;
            double inc = dsp::twoPi * f / R;
            double k = std::exp (-1.0 / (d * R)), env = a;
            // light FM shimmer
            double wob = r.range (2.0f, 7.0f), wobD = 0.0015 * r.uni();
            for (size_t n = 0; n < x.size(); ++n)
            {
                double t = n / R;
                ph += inc * (1.0 + wobD * std::sin (dsp::twoPi * wob * t));
                x[n] += (float) (env * std::sin (ph));
                env *= k;
                if (env < 1.0e-6) break;
            }
        }
    }

    static Buf hat()
    {
        Buf x (len (1.35)); dsp::Rng r (44);
        partials (x, r, 70, 3200, 13200, 0.35, 1.1, 1.0, 0.35);
        dsp::Biquad hp1; hp1.hp (5200, 0.7, R);
        dsp::Biquad hp2; hp2.hp (4200, 0.7, R);
        dsp::Biquad tick; tick.bp (8500, 1.0, R);
        dsp::Biquad nhp; nhp.hp (6500, 0.7, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R; float nz = r.bi();
            double v = x[n] * std::exp (-t / 0.9);
            v += 0.55 * nhp.process (nz) * std::exp (-t / 0.45);
            v += 1.2 * tick.process (nz) * std::exp (-t / 0.003);
            v = hp2.process (hp1.process ((float) v));
            x[n] = (float) std::tanh (2.0 * v * std::min (1.0, t / 0.0004));
        }
        return x;
    }

    static Buf ride()
    {
        Buf x (len (2.4)); dsp::Rng r (55);
        partials (x, r, 55, 1800, 12500, 0.9, 2.3, 0.7, 0.25);
        Buf bell (x.size(), 0.0f);
        const double bf[] = { 620, 935, 1490, 2230, 3050, 4180 };
        const double ba[] = { 0.25, 0.35, 0.3, 0.22, 0.15, 0.1 };
        for (int b = 0; b < 6; ++b)
            for (size_t n = 0; n < x.size(); ++n)
                bell[n] += (float) (ba[b] * std::sin (dsp::twoPi * bf[b] * n / R) * std::exp (-(n / R) / (1.6 - 0.15 * b)));
        dsp::Biquad tick; tick.bp (5200, 1.2, R);
        dsp::Biquad wash; wash.hp (4500, 0.7, R);
        dsp::Biquad hp; hp.hp (350, 0.7, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R; float nz = r.bi();
            double v = x[n] + 0.5 * bell[n];
            v += 1.3 * tick.process (nz) * std::exp (-t / 0.004);
            v += 0.12 * wash.process (nz) * (1 - std::exp (-t / 0.02)) * std::exp (-t / 0.8);
            x[n] = (float) std::tanh (1.4 * hp.process ((float) v));
        }
        return x;
    }

    static Buf crash()
    {
        Buf x (len (2.6)); dsp::Rng r (66);
        partials (x, r, 110, 900, 13000, 0.9, 2.2, 1.1, 0.2);
        dsp::Biquad nhp; nhp.hp (2800, 0.6, R);
        dsp::Biquad nlp; nlp.lp (11000, 0.7, R);
        dsp::Biquad hp;  hp.hp (300, 0.7, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R; float nz = r.bi();
            double swell = 0.55 + 0.45 * (1 - std::exp (-t / 0.012));
            double v = x[n] * swell;
            v += 0.75 * nlp.process (nhp.process (nz)) * (0.6 * std::exp (-t / 0.25) + 0.4 * std::exp (-t / 1.1));
            v += 0.8 * nz * std::exp (-t / 0.002);
            x[n] = (float) std::tanh (1.3 * hp.process ((float) v));
        }
        return x;
    }

    static Buf tom()
    {
        Buf x (len (0.95)); dsp::Rng r (77);
        const double f0 = 116.0;
        const double ratio[] = { 1.0, 1.50, 1.98, 2.44 };
        const double amp[]   = { 1.0, 0.35, 0.18, 0.10 };
        const double dec[]   = { 0.40, 0.19, 0.11, 0.08 };
        double ph[4] = {};
        dsp::Biquad stick; stick.bp (1600, 0.9, R);
        dsp::Biquad snap;  snap.hp (3200, 0.7, R);
        dsp::Biquad shell; shell.lp (650, 0.8, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R;
            double bend = 1.0 + 0.14 * std::exp (-t / 0.035);
            double v = 0;
            for (int m = 0; m < 4; ++m)
            {
                ph[m] += dsp::twoPi * f0 * ratio[m] * bend / R;
                v += amp[m] * std::sin (ph[m]) * std::exp (-t / dec[m]);
            }
            float nz = r.bi();
            v += 0.9 * stick.process (nz) * std::exp (-t / 0.006);
            v += 0.6 * snap.process (nz) * std::exp (-t / 0.0018);
            v += 0.5 * shell.process (nz) * std::exp (-t / 0.07);
            x[n] = (float) std::tanh (1.3 * v * std::min (1.0, t / 0.0006));
        }
        dsp::addRoom (x, R, 0.2f, 0.5f, 707);
        return x;
    }

    static Buf conga()
    {
        Buf x (len (0.55)); dsp::Rng r (88);
        const double f0 = 335.0;
        const double ratio[] = { 1.0, 1.52, 2.27 };
        const double amp[]   = { 1.0, 0.25, 0.12 };
        const double dec[]   = { 0.20, 0.07, 0.045 };
        double ph[3] = {};
        dsp::Biquad slap; slap.bp (1250, 1.0, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R;
            double bend = 1.0 + 0.035 * std::exp (-t / 0.02);
            double v = 0;
            for (int m = 0; m < 3; ++m)
            {
                ph[m] += dsp::twoPi * f0 * ratio[m] * bend / R;
                v += amp[m] * std::sin (ph[m]) * std::exp (-t / dec[m]);
            }
            v += 1.6 * slap.process (r.bi()) * std::exp (-t / 0.007);
            x[n] = (float) std::tanh (1.2 * v * std::min (1.0, t / 0.0005));
        }
        dsp::addRoom (x, R, 0.1f, 0.3f, 808);
        return x;
    }

    static Buf cowbell()
    {
        Buf x (len (0.5)); dsp::Rng r (99);
        const double fr[] = { 562, 845, 1490, 2350, 3110 };
        const double am[] = { 1.0, 0.85, 0.28, 0.16, 0.1 };
        dsp::Biquad bp; bp.bp (1100, 0.6, R);
        dsp::Biquad tick; tick.hp (3000, 0.7, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R, v = 0;
            for (int m = 0; m < 5; ++m) v += am[m] * std::sin (dsp::twoPi * fr[m] * t + m);
            v *= 0.7 * std::exp (-t / 0.03) + 0.3 * std::exp (-t / 0.26);
            v = std::tanh (2.2 * v);
            v = bp.process ((float) v) * 1.6 + 0.4 * v;
            v += 0.6 * tick.process (r.bi()) * std::exp (-t / 0.002);
            x[n] = (float) v;
        }
        return x;
    }

    static Buf cabasa()
    {
        Buf x (len (0.2)); dsp::Rng r (111);
        dsp::Biquad hp; hp.hp (5200, 0.7, R);
        dsp::Biquad bp; bp.bp (8200, 1.4, R);
        float grain = 1.0f; int hold = 0;
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R;
            if (--hold <= 0) { grain = 0.35f + 0.65f * r.uni(); hold = 8 + (int) (r.uni() * 40); }
            double env = (1 - std::exp (-t / 0.010)) * std::exp (-t / 0.035);
            double v = bp.process (hp.process (r.bi())) * env * grain;
            x[n] = (float) v;
        }
        return x;
    }

    static Buf tamb()
    {
        Buf x (len (0.5)); dsp::Rng r (122);
        // jingle grains with decaying density
        double t = 0.0;
        while (t < 0.32)
        {
            double a = std::exp (-t / 0.09) * r.range (0.4f, 1.0f);
            size_t start = (size_t) (t * R);
            for (int p = 0; p < 4; ++p)
            {
                double f = r.range (5200, 12000), d = r.range (0.025f, 0.08f), ph = r.uni() * dsp::twoPi;
                for (size_t n = start; n < x.size(); ++n)
                {
                    double tt = (n - start) / R;
                    double e = a * std::exp (-tt / d);
                    if (e < 1.0e-5) break;
                    x[n] += (float) (0.4 * e * std::sin (ph + dsp::twoPi * f * tt));
                }
            }
            t += 0.002 + 0.02 * r.uni() * (0.3 + t * 6.0);
        }
        dsp::Biquad hp; hp.hp (3800, 0.7, R);
        for (size_t n = 0; n < x.size(); ++n)
        {
            double tt = n / R;
            double v = x[n] + 0.7 * r.bi() * std::exp (-tt / 0.008);
            x[n] = (float) std::tanh (1.5 * hp.process ((float) v));
        }
        return x;
    }

    static Buf claps()
    {
        Buf x (len (0.5)); dsp::Rng r (133);
        // a small group of people clapping, slightly out of sync
        for (int person = 0; person < 4; ++person)
        {
            dsp::Biquad bp; bp.bp (r.range (950, 1650), 1.1, R);
            dsp::Biquad bp2; bp2.bp (r.range (2200, 3000), 1.5, R);
            double offs = person * 0.0035 + r.uni() * 0.004;
            const double bursts[] = { 0.0, 0.0095, 0.0185 };
            for (size_t n = 0; n < x.size(); ++n)
            {
                double t = n / R - offs;
                double env = 0;
                if (t >= 0)
                {
                    for (double b : bursts) if (t >= b) env += std::exp (-(t - b) / 0.0045) * (b == 0 ? 0.8 : 1.0);
                    if (t >= 0.0275) env += 1.1 * std::exp (-(t - 0.0275) / 0.095);
                }
                float nz = r.bi();
                x[n] += (float) (env * (bp.process (nz) + 0.5 * bp2.process (nz)) * 0.45);
            }
        }
        for (auto& v : x) v = std::tanh (1.8f * v);
        dsp::addRoom (x, R, 0.3f, 0.45f, 909);
        return x;
    }

    static Buf click()
    {
        Buf x (len (0.03));
        for (size_t n = 0; n < x.size(); ++n)
        {
            double t = n / R;
            x[n] = (float) (std::sin (dsp::twoPi * 1650 * t) * std::exp (-t / 0.004));
        }
        return x;
    }
};
} // namespace lm
