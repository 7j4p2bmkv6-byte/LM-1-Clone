#pragma once
#include <JuceHeader.h>
#include "LmEngine.h"
#include "LmSequencer.h"

//==============================================================================
class LM101Processor : public juce::AudioProcessor
{
public:
    LM101Processor();
    ~LM101Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                         { return true; }

    const juce::String getName() const override             { return "LM 101"; }
    bool acceptsMidi() const override                        { return true; }
    bool producesMidi() const override                       { return false; }
    bool isMidiEffect() const override                       { return false; }
    double getTailLengthSeconds() const override             { return 2.6; }

    int getNumPrograms() override                            { return 1; }
    int getCurrentProgram() override                         { return 0; }
    void setCurrentProgram (int) override                    {}
    const juce::String getProgramName (int) override         { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Called from the editor (message thread)
    void padHit (int trigger, float velocity);
    void setRunning (bool shouldRun);
    bool isRunning() const                                   { return running.load(); }
    bool isTransportMoving() const                           { return transportMoving.load(); }
    void setParam (const juce::String& id, float plainValue);
    float getParam (const juce::String& id) const;

    // Sample slots: 0..15 = mixer channels, 16 = open hi-hat
    static constexpr int kNumSlots = lm::DrumEngine::kNumSlots;
    static int slotForTrigger (int trigger)  { return trigger == lm::tHatOpen ? lm::DrumEngine::kOpenHatSlot : lm::channelForTrigger (trigger); }
    static juce::String slotName (int slot)  { return slot == lm::DrumEngine::kOpenHatSlot ? juce::String ("Hi-hat open") : juce::String (lm::channelName (slot)); }

    bool loadUserSample (int slot, const juce::File& file);
    bool assignRom (int slot, const juce::String& romName);
    void assignSynth (int slot);
    void resetSample (int slot);                    // back to the default kit
    juce::String getSampleName (int slot) const;
    juce::String getSlotSource (int slot) const     { return slotSource[(size_t) slot]; }
    juce::StringArray getRomNames() const;
    bool hasRomKit() const                          { return ! romLibrary.empty(); }
    const juce::Image& getLogo() const              { return logo; }

    bool saveBankToFile (const juce::File& file);
    bool loadBankFromFile (const juce::File& file);

    juce::String songToString (int song) const;
    void songFromString (int song, const juce::String& text);

    static int triggerForNote (int note);
    static int noteForTrigger (int trigger);

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    lm::PatternBank bank;

    std::atomic<int>  selectedPattern { 0 };   // pattern being edited / queued
    std::atomic<int>  playingPattern  { 0 };
    std::atomic<int>  playStep        { -1 };
    std::atomic<int>  songPosition    { -1 };
    std::atomic<bool> recording       { false };
    std::atomic<float> displayBpm     { 112.0f };
    std::array<std::atomic<uint32_t>, lm::kNumTriggers> triggerCount;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateEngineSettings();
    std::unique_ptr<juce::XmlElement> bankToXml() const;
    void bankFromXml (const juce::XmlElement& xml);

    struct Event { int offset; int trigger; float velocity; };   // trigger -1 = click
    struct Located { int pattern; int step; int songIndex; };
    Located locate (long long g, bool allowSwitch);
    void recordHit (int trigger, float velocity, double beat);

    lm::DrumEngine engine;
    std::array<lm::Sample, lm::kNumChannels> factory;
    std::vector<std::unique_ptr<lm::Sample>> sampleStore;   // user samples (kept alive)
    std::vector<std::unique_ptr<lm::Sample>> romLibrary;    // samples embedded from /Samples at build time
    std::array<juce::String, kNumSlots> slotSource;         // "" = default, "rom:Name", "synth", "file:path"
    juce::Image logo;

    void loadEmbeddedAssets();
    const lm::Sample* findRom (const juce::String& name) const;
    juce::String defaultSourceFor (int slot) const;
    void applySource (int slot, const juce::String& source);

    lm::StepClock clock;
    double sampleRate = 44100.0;
    std::atomic<bool> running { false };
    std::atomic<bool> transportMoving { false };
    std::atomic<bool> restartRequested { false };
    double internalPpq = 0.0, expectedPpq = 0.0;
    bool wasPlaying = false;
    int lastSpb = 0;
    long long nextG = 0, patternStartG = 0;
    std::vector<std::pair<long long, int>> skipOnce;
    std::vector<Event> events;
    std::vector<float> scratchR;

    juce::AbstractFifo padFifo { 256 };
    std::array<Event, 256> padBuffer {};

    // cached parameter pointers
    std::array<std::atomic<float>*, lm::kNumChannels> pLevel {}, pPan {}, pTune {};
    std::atomic<float>* pHatDecay = nullptr; std::atomic<float>* pVolume = nullptr;
    std::atomic<float>* pTempo = nullptr;    std::atomic<float>* pTiming = nullptr;
    std::atomic<float>* pShuffle = nullptr;  std::atomic<float>* pCharacter = nullptr;
    std::atomic<float>* pExtSync = nullptr;  std::atomic<float>* pSongMode = nullptr;
    std::atomic<float>* pSongNum = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LM101Processor)
};
