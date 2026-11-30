#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace lmui
{
    const juce::Colour panelCol  { 0xff141210 };
    const juce::Colour orange    { 0xffea8a2e };
    const juce::Colour orangeDim { 0xff7a4a1c };
    const juce::Colour ledOn     { 0xffff3a1c };
    const juce::Colour ledOff    { 0xff3d120c };

    juce::Font font (float height, bool bold = true);

    //==========================================================================
    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                               float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
        int getSliderThumbRadius (juce::Slider&) override { return 7; }
    };

    //==========================================================================
    struct SquareButton : public juce::Component
    {
        std::function<void (const juce::MouseEvent&)> onPress, onPopup;
        juce::String text;
        float flash = 0.0f;
        bool down = false;

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void setFlash (float f) { if (std::abs (f - flash) > 0.02f || (f == 0.0f && flash != 0.0f)) { flash = f; repaint(); } }
    };

    //==========================================================================
    struct Led : public juce::Component
    {
        std::function<bool()> state;
        std::function<void()> onClick;
        juce::String text;
        float textSize = 10.5f;
        bool lit = false;

        void update() { const bool s = state ? state() : false; if (s != lit) { lit = s; repaint(); } }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    };

    //==========================================================================
    struct SevenSeg : public juce::Component
    {
        explicit SevenSeg (int numDigits) : digits (numDigits) {}
        void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }
        void paint (juce::Graphics&) override;
        int digits;
        juce::String text;
    };

    //==========================================================================
    class StepGrid : public juce::Component
    {
    public:
        explicit StepGrid (LM101Processor& p) : proc (p) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void refresh();
        int page = 0;
        std::function<void (int)> onAudition;
        std::function<void (int)> onRowPopup;

        static constexpr int labelW = 108, headerH = 14, rowH = 17, cellW = 36, visibleSteps = 32;

    private:
        bool cellAt (juce::Point<int> p, int& row, int& step) const;
        void applyPaint (juce::Point<int> p);
        LM101Processor& proc;
        int paintValue = 3, lastPaintRow = -1, lastPaintStep = -1;
        uint32_t lastVersion = 0xffffffff;
        int lastStep = -2, lastSel = -1, lastTiming = -1, lastPage = -1, lastLen = -1;
        bool lastMoving = false;
    };
}

//==============================================================================
class LM101Panel : public juce::Component,
                   public juce::FileDragAndDropTarget,
                   private juce::Timer
{
public:
    static constexpr int W = 1366, H = 900;
    explicit LM101Panel (LM101Processor&);
    ~LM101Panel() override;

    void paint (juce::Graphics&) override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void buildStatic();
    void paintStatic (juce::Graphics&);

    // layout helpers
    void txt (float x, float y, float w, float h, const juce::String& s, float size = 10.5f,
              juce::Justification j = juce::Justification::centred);
    void box (float x, float y, float w, float h, const juce::String& title, bool titleAtBottom = false);
    juce::Slider& knob (const juce::String& paramId, juce::Rectangle<int> r);
    juce::Slider& fader (const juce::String& paramId, juce::Rectangle<int> r);
    lmui::SquareButton& button (juce::Rectangle<int> r, std::function<void (const juce::MouseEvent&)> onPress,
                                const juce::String& faceText = {});
    lmui::Led& led (juce::Rectangle<int> r, std::function<bool()> state, std::function<void()> onClick = nullptr,
                    const juce::String& text = {}, float textSize = 10.5f);

    int padTrigger (int pad) const;
    float padVelocity (int pad) const;
    int padChannel (int pad) const;
    void hitPad (int pad);
    void samplePopup (int slot, juce::Component* target);
    void chooseSample (int channel);
    int  currentSong() const;
    void selectPattern (int p);
    void toggleParam (const juce::String& id);

    LM101Processor& proc;
    lmui::LookAndFeel lnf;

    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::vector<std::unique_ptr<lmui::SquareButton>> buttons;
    std::vector<std::unique_ptr<lmui::Led>> leds;
    std::array<lmui::SquareButton*, 16> pads {};
    lmui::SquareButton* eraseButton = nullptr;
    lmui::SquareButton* pageButtons[2] {};

    lmui::SevenSeg stepDisplay { 2 }, patternDisplay { 2 }, bpmDisplay { 3 };
    lmui::StepGrid grid;
    juce::Label infoLabel, songLabel;
    juce::TextEditor songEdit;

    bool percussionMode = false;
    std::array<uint32_t, lm::kNumTriggers> lastTrig {};
    std::array<float, lm::kNumTriggers> trigFlash {};
    juce::uint32 eraseArmedAt = 0;
    float verifyFlash = 0.0f;
    int blink = 0;

    struct Clip { bool valid = false; int len = 16; uint8_t cells[lm::kNumTriggers][lm::kMaxSteps] {}; } clip;
    std::unique_ptr<juce::FileChooser> chooser;

    struct Txt { juce::Rectangle<float> r; juce::String s; float size; juce::Justification j; };
    struct Box { juce::Rectangle<float> r; juce::String title; bool bottom; };
    std::vector<Txt> texts;
    std::vector<Box> boxes;
    juce::Image background;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LM101Panel)
};

//==============================================================================
class LM101Editor : public juce::AudioProcessorEditor
{
public:
    explicit LM101Editor (LM101Processor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }

private:
    LM101Panel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LM101Editor)
};
