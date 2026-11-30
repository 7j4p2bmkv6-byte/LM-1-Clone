// LM 101 - pattern memory, song chains and the step clock
#pragma once
#include "LmRom.h"
#include <atomic>
#include <vector>
#include <functional>

namespace lm
{
constexpr int kNumPatterns   = 99;
constexpr int kMaxSteps      = 64;
constexpr int kNumSongs      = 8;
constexpr int kMaxSongSteps  = 64;
constexpr int kNumTimings    = 6;
constexpr int kNumShuffles   = 6;

inline const char* timingName (int i)   { static const char* n[] = { "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T" }; return n[std::clamp (i, 0, 5)]; }
inline int stepsPerBeat (int timing)    { static const int s[] = { 2, 3, 4, 6, 8, 12 }; return s[std::clamp (timing, 0, 5)]; }
inline bool timingIsStraight (int t)    { return t == 0 || t == 2 || t == 4; }
inline const char* shuffleName (int i)  { static const char* n[] = { "A", "B", "C", "D", "E", "F" }; return n[std::clamp (i, 0, 5)]; }
inline double shufflePercent (int i)    { static const double p[] = { 50, 54, 58, 62, 66, 71 }; return p[std::clamp (i, 0, 5)]; }

// cell value: 0 = off, 1 = soft, 2 = medium, 3 = loud
inline float levelToVelocity (int lvl)  { static const float v[] = { 0.0f, 0.42f, 0.68f, 1.0f }; return v[std::clamp (lvl, 0, 3)]; }
inline int velocityToLevel (float v)    { return v > 0.84f ? 3 : (v > 0.55f ? 2 : 1); }

struct PatternBank
{
    std::atomic<uint8_t> cells[kNumPatterns][kNumTriggers][kMaxSteps];
    std::atomic<int>     length[kNumPatterns];
    std::atomic<int>     song[kNumSongs][kMaxSongSteps];   // 0-based pattern index
    std::atomic<int>     songLength[kNumSongs];
    std::atomic<uint32_t> version { 0 };

    PatternBank() { clearAll(); }

    void clearAll()
    {
        for (int p = 0; p < kNumPatterns; ++p) clearPattern (p);
        for (int s = 0; s < kNumSongs; ++s)
        {
            songLength[s].store (0);
            for (int i = 0; i < kMaxSongSteps; ++i) song[s][i].store (0);
        }
        ++version;
    }

    void clearPattern (int p)
    {
        for (int t = 0; t < kNumTriggers; ++t)
            for (int s = 0; s < kMaxSteps; ++s) cells[p][t][s].store (0);
        length[p].store (16);
        ++version;
    }

    bool isEmpty (int p) const
    {
        for (int t = 0; t < kNumTriggers; ++t)
            for (int s = 0; s < kMaxSteps; ++s) if (cells[p][t][s].load() != 0) return false;
        return true;
    }

    void copyPattern (int from, int to)
    {
        if (from == to) return;
        for (int t = 0; t < kNumTriggers; ++t)
            for (int s = 0; s < kMaxSteps; ++s) cells[to][t][s].store (cells[from][t][s].load());
        length[to].store (length[from].load());
        ++version;
    }

    void set (int p, int t, int s, int lvl) { cells[p][t][s].store ((uint8_t) std::clamp (lvl, 0, 3)); ++version; }
    int  get (int p, int t, int s) const    { return cells[p][t][s].load(); }

    //--------------------------------------------------------------------------
    void loadFactory()
    {
        clearAll();
        auto row = [this] (int p, int t, const char* s)
        {
            for (int i = 0; s[i] != 0 && i < kMaxSteps; ++i)
            {
                int v = s[i] == 'X' ? 3 : s[i] == 'x' ? 2 : s[i] == 'o' ? 1 : 0;
                cells[p][t][i].store ((uint8_t) v);
            }
        };
        // 1 - Eighties pop
        row (0, tBass,      "X.......X.X.....");
        row (0, tSnare,     "....X.......X...");
        row (0, tClaps,     "....x.......x...");
        row (0, tHatClosed, "X.x.X.x.X.x.X...");
        row (0, tHatOpen,   "..............x.");
        row (0, tTamb,      "o.o.o.o.o.o.o.o.");
        // 2 - Funk
        row (1, tBass,      "X..X..X...X..x..");
        row (1, tSnare,     "....X..o.o..X..o");
        row (1, tHatClosed, "XxoxXxoxXxoxXx..");
        row (1, tHatOpen,   "..............X.");
        row (1, tCowbell,   "........o.......");
        // 3 - Synth pop
        row (2, tBass,      "X.....X.X..X....");
        row (2, tClaps,     "....X.......X...");
        row (2, tSnare,     "....x.......x...");
        row (2, tCabasa,    "oxoxoxoxoxoxoxox");
        row (2, tHatClosed, "..X...X...X...X.");
        row (2, tCowbell,   "...o.......o..o.");
        // 4 - Latin percussion
        row (3, tCongaHi,   "..X..x....X.x...");
        row (3, tCongaLo,   "......X.X.....X.");
        row (3, tCowbell,   "X...x...X.x.x...");
        row (3, tCabasa,    "xoxoxoxoxoxoxoxo");
        row (3, tSidestick, "...X..X.....X...");
        row (3, tBass,      "X.......X.......");
        // 5 - Rock
        row (4, tBass,      "X.......X.X.....");
        row (4, tSnare,     "....X.......X...");
        row (4, tRide,      "X.x.X.x.X.x.X.x.");
        row (4, tCrash,     "X...............");
        // 6 - Ballad (half time)
        row (5, tBass,      "X.........X.....");
        row (5, tSnare,     "........X.......");
        row (5, tSidestick, "....o.......o...");
        row (5, tHatClosed, "x.x.x.x.x.x.x.x.");
        // 7 - Electro
        row (6, tBass,      "X..X..X...X.....");
        row (6, tClaps,     "....X.......X...");
        row (6, tHatClosed, "XXxXXXxXXXxXXXxX");
        row (6, tTomLo,     "..........x...x.");
        row (6, tTomMid,    "..............x.");
        // 8 - Tom fill
        row (7, tSnare,     "XxXx............");
        row (7, tTomHi,     "....XxXx........");
        row (7, tTomMid,    "........XxXx....");
        row (7, tTomLo,     "............XXX.");
        row (7, tBass,      "X...........X..X");
        row (7, tCrash,     "...............X");

        songLength[0].store (8);
        const int chain[] = { 0, 0, 0, 7, 1, 1, 1, 7 };
        for (int i = 0; i < 8; ++i) song[0][i].store (chain[i]);
        ++version;
    }
};

//==============================================================================
// Step clock - works in beats (quarter notes). Global step g has its time at
//   t(g) = (g + (g odd ? swing : 0)) / stepsPerBeat
struct StepClock
{
    int spb = 4;
    double swingOff = 0.0;

    void configure (int timing, int shuffle)
    {
        spb = stepsPerBeat (timing);
        swingOff = timingIsStraight (timing) ? 2.0 * shufflePercent (shuffle) / 100.0 - 1.0 : 0.0;
    }

    double timeOf (long long g) const
    {
        const bool odd = (g & 1) != 0;
        return ((double) g + (odd ? swingOff : 0.0)) / spb;
    }

    long long firstAtOrAfter (double beat) const
    {
        long long g = (long long) std::floor (beat * spb) - 1;
        if (g < 0) g = 0;
        while (timeOf (g) < beat - 1.0e-9) ++g;
        return g;
    }

    long long nearest (double beat) const
    {
        long long g0 = (long long) std::floor (beat * spb);
        long long best = std::max (0LL, g0 - 1);
        double bestD = 1.0e9;
        for (long long g = std::max (0LL, g0 - 1); g <= g0 + 2; ++g)
        {
            double d = std::fabs (timeOf (g) - beat);
            if (d < bestD) { bestD = d; best = g; }
        }
        return best;
    }
};
} // namespace lm
