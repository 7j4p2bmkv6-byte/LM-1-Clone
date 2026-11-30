#include "PluginProcessor.h"
#include "PluginEditor.h"
#if LM101_HAS_ASSETS
 #include "LM101Assets.h"
#endif

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
    const float kDefaultPan[lm::kNumChannels]   = { 0.0f, 0.0f, 0.1f, -0.35f, -0.3f, 0.0f, 0.35f, 0.45f, -0.45f,
                                                    0.5f, -0.5f, -0.25f, 0.25f, 0.3f, 0.0f, 0.0f };
    const float kDefaultLevel[lm::kNumChannels] = { 0.82f, 0.8f, 0.72f, 0.72f, 0.78f, 0.78f, 0.78f, 0.7f, 0.7f,
                                                    0.62f, 0.62f, 0.74f, 0.74f, 0.68f, 0.74f, 0.6f };
    juce::String id (const char* base, int i) { return juce::String (base) + juce::String (i); }
}

//==============================================================================
APVTS::ParameterLayout LM101Processor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto flt = [&] (const juce::String& pid, const juce::String& name, float lo, float hi, float def, const char* unit = "")
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid, 1 }, name,
                         juce::NormalisableRange<float> (lo, hi), def, juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    for (int c = 0; c < lm::kNumChannels; ++c)
    {
        const juce::String n (lm::channelName (c));
        flt (id ("lvl", c),  n + " Level", 0.0f, 1.0f, kDefaultLevel[c]);
        flt (id ("pan", c),  n + " Pan", -1.0f, 1.0f, kDefaultPan[c]);
        flt (id ("tune", c), n + " Tune", -12.0f, 12.0f, 0.0f, "st");
    }
    flt ("hhDecay", "Hi-hat Decay", 0.0f, 1.0f, 0.55f);
    flt ("volume",  "Volume",       0.0f, 1.0f, 0.75f);
    flt ("tempo",   "Tempo",        40.0f, 250.0f, 112.0f, "BPM");

    juce::StringArray timings, shuffles;
    for (int i = 0; i < lm::kNumTimings; ++i)  timings.add (lm::timingName (i));
    for (int i = 0; i < lm::kNumShuffles; ++i) shuffles.add (juce::String (lm::shuffleName (i)) + " ("
                                                             + juce::String ((int) lm::shufflePercent (i)) + "%)");
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "timing", 1 },    "Timing",    timings, 2));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "shuffle", 1 },   "Shuffle",   shuffles, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "character", 1 }, "Character",
                                                               juce::StringArray { "Clean", "Vintage 8-bit", "Gritty" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "extSync", 1 },   "Ext Sync",  true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "songMode", 1 },  "Song Mode", false));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "songNum", 1 },   "Song",      1, lm::kNumSongs, 1));
    return { p.begin(), p.end() };
}

//==============================================================================
LM101Processor::LM101Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LM101", createLayout())
{
    for (int c = 0; c < lm::kNumChannels; ++c)
    {
        pLevel[(size_t) c] = apvts.getRawParameterValue (id ("lvl", c));
        pPan[(size_t) c]   = apvts.getRawParameterValue (id ("pan", c));
        pTune[(size_t) c]  = apvts.getRawParameterValue (id ("tune", c));
    }
    pHatDecay  = apvts.getRawParameterValue ("hhDecay");
    pVolume    = apvts.getRawParameterValue ("volume");
    pTempo     = apvts.getRawParameterValue ("tempo");
    pTiming    = apvts.getRawParameterValue ("timing");
    pShuffle   = apvts.getRawParameterValue ("shuffle");
    pCharacter = apvts.getRawParameterValue ("character");
    pExtSync   = apvts.getRawParameterValue ("extSync");
    pSongMode  = apvts.getRawParameterValue ("songMode");
    pSongNum   = apvts.getRawParameterValue ("songNum");

    // Standalone app has no host transport: default to the internal clock
    if (wrapperType == wrapperType_Standalone)
        if (auto* prm = apvts.getParameter ("extSync"))
            prm->setValueNotifyingHost (0.0f);

    factory = lm::RomBuilder::buildAll();
    loadEmbeddedAssets();
    for (int slot = 0; slot < kNumSlots; ++slot) resetSample (slot);

    for (auto& t : triggerCount) t.store (0);
    bank.loadFactory();
    events.reserve (1024);
    skipOnce.reserve (64);
}

bool LM101Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void LM101Processor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    engine.prepare (sr);
    scratchR.assign ((size_t) juce::jmax (8192, samplesPerBlock * 2), 0.0f);
    wasPlaying = false;
}

juce::AudioProcessorEditor* LM101Processor::createEditor() { return new LM101Editor (*this); }

//==============================================================================
int LM101Processor::triggerForNote (int note)
{
    switch (note)
    {
        case 35: case 36:            return lm::tBass;
        case 38: case 40:            return lm::tSnare;
        case 37:                     return lm::tSidestick;
        case 42: case 44:            return lm::tHatClosed;
        case 46:                     return lm::tHatOpen;
        case 48: case 50:            return lm::tTomHi;
        case 45: case 47:            return lm::tTomMid;
        case 41: case 43:            return lm::tTomLo;
        case 51: case 53: case 59:   return lm::tRide;
        case 49: case 52: case 55: case 57: return lm::tCrash;
        case 69: case 70:            return lm::tCabasa;
        case 54:                     return lm::tTamb;
        case 62: case 63:            return lm::tCongaHi;
        case 64:                     return lm::tCongaLo;
        case 56:                     return lm::tCowbell;
        case 39:                     return lm::tClaps;
        default:                     return -1;
    }
}

int LM101Processor::noteForTrigger (int t)
{
    static const int n[] = { 36, 38, 37, 42, 46, 50, 47, 43, 51, 49, 69, 54, 63, 64, 56, 39 };
    return n[juce::jlimit (0, lm::kNumTriggers - 1, t)];
}

void LM101Processor::setParam (const juce::String& pid, float plain)
{
    if (auto* prm = apvts.getParameter (pid))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
        prm->endChangeGesture();
    }
}

float LM101Processor::getParam (const juce::String& pid) const
{
    if (auto* v = apvts.getRawParameterValue (pid)) return v->load();
    return 0.0f;
}

void LM101Processor::padHit (int trigger, float velocity)
{
    int s1, n1, s2, n2;
    padFifo.prepareToWrite (1, s1, n1, s2, n2);
    if (n1 > 0)      padBuffer[(size_t) s1] = { 0, trigger, velocity };
    else if (n2 > 0) padBuffer[(size_t) s2] = { 0, trigger, velocity };
    padFifo.finishedWrite (n1 + n2);
}

void LM101Processor::setRunning (bool shouldRun)
{
    if (shouldRun) restartRequested.store (true);
    running.store (shouldRun);
    if (! shouldRun) playStep.store (-1);
}

//==============================================================================
void LM101Processor::updateEngineSettings()
{
    lm::EngineSettings s;
    for (int c = 0; c < lm::kNumChannels; ++c)
    {
        s.ch[(size_t) c].level = pLevel[(size_t) c]->load();
        s.ch[(size_t) c].pan   = pPan[(size_t) c]->load();
        s.ch[(size_t) c].tune  = pTune[(size_t) c]->load();
    }
    s.hatDecay  = pHatDecay->load();
    s.volume    = pVolume->load();
    s.character = (int) std::lround (pCharacter->load());
    engine.setSettings (s);
}

LM101Processor::Located LM101Processor::locate (long long g, bool allowSwitch)
{
    const bool songMode = pSongMode->load() > 0.5f;
    const int song = juce::jlimit (0, lm::kNumSongs - 1, (int) std::lround (pSongNum->load()) - 1);
    const int songLen = bank.songLength[song].load();

    if (songMode && songLen > 0)
    {
        long long total = 0;
        for (int i = 0; i < songLen; ++i) total += juce::jlimit (1, lm::kMaxSteps, bank.length[juce::jlimit (0, lm::kNumPatterns - 1, bank.song[song][i].load())].load());
        long long r = ((g % total) + total) % total;
        for (int i = 0; i < songLen; ++i)
        {
            const int pat = juce::jlimit (0, lm::kNumPatterns - 1, bank.song[song][i].load());
            const int len = juce::jlimit (1, lm::kMaxSteps, bank.length[pat].load());
            if (r < len) return { pat, (int) r, i };
            r -= len;
        }
        return { 0, 0, 0 };
    }

    int cur = playingPattern.load();
    int len = juce::jlimit (1, lm::kMaxSteps, bank.length[cur].load());
    long long rel = g - patternStartG;
    if (allowSwitch && rel >= 0 && rel % len == 0 && selectedPattern.load() != cur)
    {
        cur = selectedPattern.load();
        playingPattern.store (cur);
        patternStartG = g;
        len = juce::jlimit (1, lm::kMaxSteps, bank.length[cur].load());
        rel = 0;
    }
    const int step = (int) (((rel % len) + len) % len);
    return { cur, step, -1 };
}

void LM101Processor::recordHit (int trigger, float velocity, double beat)
{
    const long long g = clock.nearest (beat);
    const auto where = locate (g, false);
    bank.set (where.pattern, trigger, where.step, lm::velocityToLevel (velocity));
    if (g >= nextG) skipOnce.push_back ({ g, trigger });   // avoid a double hit when the step comes round
}

void LM101Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n <= 0) return;

    updateEngineSettings();
    events.clear();

    //-- transport -------------------------------------------------------------
    const bool extSync = pExtSync->load() > 0.5f;
    double bpm = pTempo->load();
    bool playing = false;
    double ppq0 = 0.0;

    if (restartRequested.exchange (false)) { internalPpq = 0.0; wasPlaying = false; }

    if (extSync)
    {
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (pos->getIsPlaying() && running.load())
                    if (auto p = pos->getPpqPosition()) { ppq0 = *p; playing = true; }
            }
    }
    else if (running.load())
    {
        playing = true;
        ppq0 = internalPpq;
    }

    bpm = juce::jlimit (20.0, 400.0, bpm);
    displayBpm.store ((float) bpm);
    const double bps = bpm / 60.0 / sampleRate;    // beats per sample
    const double ppq1 = ppq0 + n * bps;
    clock.configure ((int) std::lround (pTiming->load()), (int) std::lround (pShuffle->load()));

    if (playing)
    {
        const bool jumped = std::abs (ppq0 - expectedPpq) > juce::jmax (1.0e-3, 4.0 * bps);
        if (! wasPlaying || jumped || clock.spb != lastSpb)
        {
            nextG = clock.firstAtOrAfter (ppq0);
            patternStartG = 0;
            skipOnce.clear();
            if (! wasPlaying || jumped) playingPattern.store (selectedPattern.load());
        }
        lastSpb = clock.spb;

        for (;;)
        {
            const double t = clock.timeOf (nextG);
            if (t >= ppq1) break;
            const int off = juce::jlimit (0, n - 1, (int) ((t - ppq0) / bps));
            const auto where = locate (nextG, true);
            for (int tr = 0; tr < lm::kNumTriggers; ++tr)
            {
                const int lvl = bank.get (where.pattern, tr, where.step);
                if (lvl == 0) continue;
                bool skip = false;
                for (size_t k = 0; k < skipOnce.size(); ++k)
                    if (skipOnce[k].first == nextG && skipOnce[k].second == tr) { skip = true; skipOnce.erase (skipOnce.begin() + (long) k); break; }
                if (! skip) events.push_back ({ off, tr, lm::levelToVelocity (lvl) });
            }
            playStep.store (where.step);
            songPosition.store (where.songIndex);
            playingPattern.store (where.pattern);
            ++nextG;
        }
        // drop stale skip markers
        skipOnce.erase (std::remove_if (skipOnce.begin(), skipOnce.end(),
                                        [this] (const auto& s) { return s.first < nextG - 256; }), skipOnce.end());

        // record-mode metronome on every beat
        if (recording.load())
            for (long long b = (long long) std::ceil (ppq0 - 1.0e-9); (double) b < ppq1; ++b)
                if (b >= 0)
                    events.push_back ({ juce::jlimit (0, n - 1, (int) (((double) b - ppq0) / bps)), -1,
                                        (b % 4 == 0) ? 1.0f : 0.6f });
    }
    else if (wasPlaying)
    {
        playStep.store (-1);
        songPosition.store (-1);
    }

    //-- pads from the editor -------------------------------------------------
    {
        int s1, n1, s2, n2;
        padFifo.prepareToRead (padFifo.getNumReady(), s1, n1, s2, n2);
        auto take = [&] (int start, int count)
        {
            for (int i = 0; i < count; ++i)
            {
                const auto e = padBuffer[(size_t) (start + i)];
                events.push_back (e);
                if (playing && recording.load()) recordHit (e.trigger, e.velocity, ppq0);
            }
        };
        take (s1, n1); take (s2, n2);
        padFifo.finishedRead (n1 + n2);
    }

    //-- MIDI in ------------------------------------------------------------------
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isNoteOn()) continue;
        const int tr = triggerForNote (msg.getNoteNumber());
        if (tr < 0) continue;
        const int off = juce::jlimit (0, n - 1, meta.samplePosition);
        const float vel = msg.getFloatVelocity();
        events.push_back ({ off, tr, vel });
        if (playing && recording.load()) recordHit (tr, vel, ppq0 + off * bps);
    }

    //-- render ------------------------------------------------------------------
    // stable insertion sort by offset (no allocation on the audio thread)
    for (size_t i = 1; i < events.size(); ++i)
    {
        const Event e = events[i];
        size_t j = i;
        while (j > 0 && events[j - 1].offset > e.offset) { events[j] = events[j - 1]; --j; }
        events[j] = e;
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R == nullptr)
    {
        if ((int) scratchR.size() < n) scratchR.resize ((size_t) n);
        std::fill (scratchR.begin(), scratchR.begin() + n, 0.0f);
        R = scratchR.data();
    }

    int pos = 0;
    size_t ei = 0;
    while (pos < n)
    {
        while (ei < events.size() && events[ei].offset <= pos)
        {
            const auto& e = events[ei++];
            if (e.trigger < 0) engine.triggerChannel (lm::chClick, e.velocity);
            else
            {
                engine.trigger (e.trigger, e.velocity);
                triggerCount[(size_t) e.trigger].fetch_add (1);
            }
        }
        const int end = ei < events.size() ? juce::jlimit (pos + 1, n, events[ei].offset) : n;
        engine.render (L + pos, R + pos, end - pos);
        pos = end;
    }

    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);

    if (! extSync && playing) internalPpq = ppq1;
    expectedPpq = ppq1;
    wasPlaying = playing;
    transportMoving.store (playing);
    midi.clear();
}

//==============================================================================
std::unique_ptr<juce::XmlElement> LM101Processor::bankToXml() const
{
    auto data = std::make_unique<juce::XmlElement> ("LM101DATA");
    data->setAttribute ("selected", selectedPattern.load());
    for (int p = 0; p < lm::kNumPatterns; ++p)
    {
        if (bank.isEmpty (p) && bank.length[p].load() == 16) continue;
        juce::MemoryBlock mb ((size_t) (lm::kNumTriggers * lm::kMaxSteps), true);
        auto* bytes = static_cast<uint8_t*> (mb.getData());
        for (int t = 0; t < lm::kNumTriggers; ++t)
            for (int s = 0; s < lm::kMaxSteps; ++s) bytes[t * lm::kMaxSteps + s] = (uint8_t) bank.get (p, t, s);
        auto* e = data->createNewChildElement ("PAT");
        e->setAttribute ("i", p);
        e->setAttribute ("len", bank.length[p].load());
        e->setAttribute ("cells", mb.toBase64Encoding());
    }
    for (int s = 0; s < lm::kNumSongs; ++s)
    {
        auto* e = data->createNewChildElement ("SONG");
        e->setAttribute ("i", s);
        e->setAttribute ("chain", songToString (s));
    }
    for (int slot = 0; slot < kNumSlots; ++slot)
        if (slotSource[(size_t) slot] != defaultSourceFor (slot))
        {
            auto* e = data->createNewChildElement ("SMP");
            e->setAttribute ("ch", slot);
            e->setAttribute ("src", slotSource[(size_t) slot].isEmpty() ? juce::String ("none") : slotSource[(size_t) slot]);
        }
    return data;
}

void LM101Processor::bankFromXml (const juce::XmlElement& data)
{
    bank.clearAll();
    for (auto* e : data.getChildWithTagNameIterator ("PAT"))
    {
        const int p = e->getIntAttribute ("i", -1);
        if (! juce::isPositiveAndBelow (p, lm::kNumPatterns)) continue;
        bank.length[p].store (juce::jlimit (1, lm::kMaxSteps, e->getIntAttribute ("len", 16)));
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding (e->getStringAttribute ("cells")) && mb.getSize() >= (size_t) (lm::kNumTriggers * lm::kMaxSteps))
        {
            auto* bytes = static_cast<const uint8_t*> (mb.getData());
            for (int t = 0; t < lm::kNumTriggers; ++t)
                for (int s = 0; s < lm::kMaxSteps; ++s) bank.cells[p][t][s].store ((uint8_t) juce::jlimit (0, 3, (int) bytes[t * lm::kMaxSteps + s]));
        }
    }
    for (auto* e : data.getChildWithTagNameIterator ("SONG"))
    {
        const int s = e->getIntAttribute ("i", -1);
        if (juce::isPositiveAndBelow (s, lm::kNumSongs)) songFromString (s, e->getStringAttribute ("chain"));
    }
    for (int slot = 0; slot < kNumSlots; ++slot) resetSample (slot);
    for (auto* e : data.getChildWithTagNameIterator ("SMP"))
    {
        const int slot = e->getIntAttribute ("ch", -1);
        if (! juce::isPositiveAndBelow (slot, kNumSlots)) continue;
        juce::String src = e->getStringAttribute ("src");
        if (src.isEmpty() && e->hasAttribute ("path")) src = "file:" + e->getStringAttribute ("path");   // v1.0 projects
        if (src == "none") applySource (slot, {});
        else if (src.isNotEmpty()) applySource (slot, src);
    }
    selectedPattern.store (juce::jlimit (0, lm::kNumPatterns - 1, data.getIntAttribute ("selected", 0)));
    ++bank.version;
}

void LM101Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr) return;
    xml->addChildElement (bankToXml().release());
    copyXmlToBinary (*xml, destData);
}

void LM101Processor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr) return;
    if (auto* d = xml->getChildByName ("LM101DATA"))
    {
        bankFromXml (*d);
        xml->removeChildElement (d, true);
    }
    if (xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

bool LM101Processor::saveBankToFile (const juce::File& file)
{
    auto xml = bankToXml();
    return xml->writeTo (file);
}

bool LM101Processor::loadBankFromFile (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("LM101DATA")) return false;
    bankFromXml (*xml);
    return true;
}

juce::String LM101Processor::songToString (int s) const
{
    juce::StringArray parts;
    const int len = bank.songLength[s].load();
    for (int i = 0; i < len; ++i) parts.add (juce::String (bank.song[s][i].load() + 1));
    return parts.joinIntoString (" ");
}

void LM101Processor::songFromString (int s, const juce::String& text)
{
    juce::StringArray tokens;
    tokens.addTokens (text.replaceCharacters (",;", "  "), " ", "");
    tokens.removeEmptyStrings();
    int len = 0;
    for (auto& t : tokens)
    {
        if (len >= lm::kMaxSongSteps) break;
        const int v = t.getIntValue();
        if (v >= 1 && v <= lm::kNumPatterns) bank.song[s][len++].store (v - 1);
    }
    bank.songLength[s].store (len);
    ++bank.version;
}

//==============================================================================
// Default kit: which embedded sample (file name without extension, case-insensitive)
// goes to which slot. First match wins; if none is found the modelled sound is used.
namespace
{
    const char* const kDefaultKit[LM101Processor::kNumSlots][3] = {
        { "kick1", "kick", "bass" },        // Bass
        { "snaredrum1", "snare1", "snare" },// Snare
        { "sst", "sidestick", "rim" },      // Sidestick
        { "chh", "hihat", "closedhat" },    // Hi-hat (closed)
        { "hitom", "tomhi", "tom1" },       // Tom hi
        { "midtom", "tommid", "tom2" },     // Tom mid
        { "lotom", "tomlo", "tom3" },       // Tom lo
        { "ride", "ride1", "" },            // Ride
        { "crash", "crash1", "" },          // Crash
        { "cabasa", "cab", "" },            // Cabasa
        { "tamb", "tambourine", "" },       // Tambourine
        { "conga", "congah", "congahi" },   // Conga hi
        { "congal", "congalo", "" },        // Conga lo
        { "cowb", "cowbell", "" },          // Cowbell
        { "clap", "claps", "" },            // Claps
        { "", "", "" },                     // Click (metronome) - modelled
        { "ohh", "openhat", "" } };         // Hi-hat open
}

void LM101Processor::loadEmbeddedAssets()
{
   #if LM101_HAS_ASSETS
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    for (int i = 0; i < LM101Assets::namedResourceListSize; ++i)
    {
        const char* resName = LM101Assets::namedResourceList[i];
        int size = 0;
        const char* data = LM101Assets::getNamedResource (resName, size);
        const juce::String fileName (LM101Assets::getNamedResourceOriginalFilename (resName));
        if (data == nullptr || size <= 0) continue;

        if (fileName.equalsIgnoreCase ("norrsken_logo.png"))
        {
            logo = juce::ImageFileFormat::loadFrom (data, (size_t) size);
            continue;
        }
        if (! juce::File::createFileWithoutCheckingPath (fileName).hasFileExtension ("wav;aif;aiff;flac")) continue;

        auto stream = std::make_unique<juce::MemoryInputStream> (data, (size_t) size, false);
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (std::move (stream)));
        if (reader == nullptr || reader->sampleRate <= 0 || reader->lengthInSamples < 16) continue;

        const int len = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 10.0));
        const int nch = (int) juce::jmax (1u, reader->numChannels);
        juce::AudioBuffer<float> buf (nch, len);
        reader->read (&buf, 0, len, 0, true, true);
        std::vector<float> mono ((size_t) len, 0.0f);
        for (int c = 0; c < nch; ++c)
        {
            const float* d = buf.getReadPointer (c);
            for (int k = 0; k < len; ++k) mono[(size_t) k] += d[k] / (float) nch;
        }
        const auto name = fileName.upToLastOccurrenceOf (".", false, false);
        romLibrary.push_back (std::make_unique<lm::Sample> (lm::RomBuilder::fromBuffer (mono, reader->sampleRate, name.toStdString())));
    }
    std::sort (romLibrary.begin(), romLibrary.end(),
               [] (const auto& a, const auto& b) { return juce::String (a->name).compareNatural (juce::String (b->name)) < 0; });
   #endif
}

const lm::Sample* LM101Processor::findRom (const juce::String& name) const
{
    for (auto& r : romLibrary)
        if (juce::String (r->name).equalsIgnoreCase (name)) return r.get();
    return nullptr;
}

juce::StringArray LM101Processor::getRomNames() const
{
    juce::StringArray names;
    for (auto& r : romLibrary) names.add (juce::String (r->name));
    return names;
}

juce::String LM101Processor::defaultSourceFor (int slot) const
{
    for (auto* candidate : kDefaultKit[slot])
        if (juce::String (candidate).isNotEmpty())
            if (auto* r = findRom (candidate)) return "rom:" + juce::String (r->name);
    return slot == lm::DrumEngine::kOpenHatSlot ? juce::String() : juce::String ("synth");
}

void LM101Processor::applySource (int slot, const juce::String& source)
{
    if (! juce::isPositiveAndBelow (slot, kNumSlots)) return;
    if (source.startsWith ("rom:"))
    {
        if (auto* r = findRom (source.fromFirstOccurrenceOf ("rom:", false, false))) { engine.setSample (slot, r); slotSource[(size_t) slot] = source; return; }
    }
    else if (source.startsWith ("file:"))
    {
        if (loadUserSample (slot, juce::File (source.fromFirstOccurrenceOf ("file:", false, false)))) return;
    }
    else if (source == "synth")
    {
        assignSynth (slot);
        return;
    }
    // fallback: modelled sound (open-hat slot falls back to "no dedicated sample")
    if (slot == lm::DrumEngine::kOpenHatSlot) { engine.setSample (slot, nullptr); slotSource[(size_t) slot] = {}; }
    else assignSynth (slot);
}

bool LM101Processor::assignRom (int slot, const juce::String& romName)
{
    if (findRom (romName) == nullptr) return false;
    applySource (slot, "rom:" + romName);
    return true;
}

void LM101Processor::assignSynth (int slot)
{
    if (! juce::isPositiveAndBelow (slot, kNumSlots)) return;
    if (slot == lm::DrumEngine::kOpenHatSlot) engine.setSample (slot, nullptr);     // uses the hi-hat channel + decay
    else engine.setSample (slot, &factory[(size_t) slot]);
    slotSource[(size_t) slot] = "synth";
}

bool LM101Processor::loadUserSample (int slot, const juce::File& file)
{
    if (! juce::isPositiveAndBelow (slot, kNumSlots)) return false;
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr || reader->sampleRate <= 0) return false;

    const int len = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 10.0));
    if (len < 16) return false;
    const int nch = (int) juce::jmax (1u, reader->numChannels);
    juce::AudioBuffer<float> buf (nch, len);
    reader->read (&buf, 0, len, 0, true, true);

    std::vector<float> mono ((size_t) len, 0.0f);
    for (int c = 0; c < nch; ++c)
    {
        const float* d = buf.getReadPointer (c);
        for (int i = 0; i < len; ++i) mono[(size_t) i] += d[i] / (float) nch;
    }
    auto s = std::make_unique<lm::Sample> (lm::RomBuilder::fromBuffer (mono, reader->sampleRate,
                                                                        file.getFileNameWithoutExtension().toStdString()));
    engine.setSample (slot, s.get());
    sampleStore.push_back (std::move (s));
    slotSource[(size_t) slot] = "file:" + file.getFullPathName();
    return true;
}

void LM101Processor::resetSample (int slot)
{
    applySource (slot, defaultSourceFor (slot));
}

juce::String LM101Processor::getSampleName (int slot) const
{
    if (auto* s = engine.getSample (slot)) return juce::String (s->name) + (s->factory ? " (modelled)" : "");
    return slot == lm::DrumEngine::kOpenHatSlot ? "uses hi-hat sample" : "";
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LM101Processor(); }
