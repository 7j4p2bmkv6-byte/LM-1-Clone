#include "PluginEditor.h"

using namespace lmui;

//==============================================================================
static juce::Font makeFont (const juce::String& face, float h, int style)
{
   #if JUCE_MAJOR_VERSION >= 8
    return face.isEmpty() ? juce::Font (juce::FontOptions (h, style)) : juce::Font (juce::FontOptions (face, h, style));
   #else
    return face.isEmpty() ? juce::Font (h, style) : juce::Font (face, h, style);
   #endif
}

juce::Font lmui::font (float height, bool bold)
{
    auto f = makeFont ({}, height, bold ? juce::Font::bold : juce::Font::plain);
    f.setHorizontalScale (0.93f);
    return f;
}

static float textWidth (const juce::Font& f, const juce::String& s)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, s, 0.0f, 0.0f);
    return ga.getBoundingBox (0, -1, true).getWidth();
}

//==============================================================================
lmui::LookAndFeel::LookAndFeel()
{
    setColour (juce::TextEditor::backgroundColourId,      juce::Colour (0xff0a0908));
    setColour (juce::TextEditor::textColourId,            orange);
    setColour (juce::TextEditor::outlineColourId,         orangeDim);
    setColour (juce::TextEditor::focusedOutlineColourId,  orange);
    setColour (juce::TextEditor::highlightColourId,       orange.withAlpha (0.3f));
    setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour (juce::CaretComponent::caretColourId,       orange);
    setColour (juce::Label::textColourId,                 orange);
    setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (0xff1a1714));
    setColour (juce::PopupMenu::textColourId,             orange);
    setColour (juce::PopupMenu::headerTextColourId,       juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, orange.withAlpha (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId,  juce::Colours::white);
}

void lmui::LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float startAngle, float endAngle, juce::Slider&)
{
    const float d = (float) juce::jmin (w, h) - 4.0f;
    const float rad = d * 0.5f;
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (cx - rad - 1.5f, cy - rad + 1.5f, d + 3.0f, d + 3.0f);

    juce::ColourGradient body (juce::Colour (0xff3b3732), cx - rad * 0.6f, cy - rad * 0.8f,
                               juce::Colour (0xff050404), cx + rad * 0.7f, cy + rad * 0.9f, false);
    g.setGradientFill (body);
    g.fillEllipse (cx - rad, cy - rad, d, d);

    g.setColour (juce::Colours::white.withAlpha (0.08f));
    for (int i = 0; i < 30; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 30.0f;
        g.drawLine (cx + std::sin (a) * rad * 0.84f, cy - std::cos (a) * rad * 0.84f,
                    cx + std::sin (a) * rad * 0.98f, cy - std::cos (a) * rad * 0.98f, 1.0f);
    }

    const float ir = rad * 0.74f;
    juce::ColourGradient cap (juce::Colour (0xff2c2925), cx, cy - ir, juce::Colour (0xff0b0a09), cx, cy + ir, false);
    g.setGradientFill (cap);
    g.fillEllipse (cx - ir, cy - ir, ir * 2.0f, ir * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawEllipse (cx - ir, cy - ir, ir * 2.0f, ir * 2.0f, 1.0f);

    const float ang = startAngle + pos * (endAngle - startAngle);
    const float dr = juce::jmax (1.8f, rad * 0.12f);
    const float px = cx + std::sin (ang) * rad * 0.56f, py = cy - std::cos (ang) * rad * 0.56f;
    g.setColour (juce::Colours::white.withAlpha (0.95f));
    g.fillEllipse (px - dr, py - dr, dr * 2.0f, dr * 2.0f);
}

void lmui::LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                                    float minPos, float maxPos, juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearVertical)
    {
        juce::LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, s);
        return;
    }
    const float cx = x + w * 0.5f;
    g.setColour (juce::Colour (0xff2b2723));
    g.fillRoundedRectangle (cx - 3.5f, (float) y - 2.0f, 7.0f, (float) h + 4.0f, 2.5f);
    g.setColour (juce::Colour (0xff030202));
    g.fillRoundedRectangle (cx - 2.0f, (float) y, 4.0f, (float) h, 2.0f);

    const float capW = juce::jmin ((float) w - 2.0f, 19.0f), capH = 13.0f;
    juce::Rectangle<float> cap (cx - capW * 0.5f, sliderPos - capH * 0.5f, capW, capH);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (cap.translated (0.0f, 2.0f), 2.0f);
    juce::ColourGradient cg (juce::Colour (0xff3a3631), cap.getX(), cap.getY(), juce::Colour (0xff070606), cap.getX(), cap.getBottom(), false);
    g.setGradientFill (cg);
    g.fillRoundedRectangle (cap, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.fillRect (cap.getX() + 2.0f, cap.getCentreY() - 0.75f, cap.getWidth() - 4.0f, 1.5f);
}

//==============================================================================
void SquareButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    if (down) r = r.translated (0.0f, 1.0f);

    g.setColour (juce::Colour (0xff030303));
    g.fillRoundedRectangle (r.expanded (1.0f), 4.0f);
    juce::ColourGradient rim (juce::Colour (0xff3a3631), r.getX(), r.getY(), juce::Colour (0xff0a0908), r.getX(), r.getBottom(), false);
    g.setGradientFill (rim);
    g.fillRoundedRectangle (r, 3.5f);

    auto face = r.reduced (juce::jmax (2.5f, r.getWidth() * 0.11f));
    juce::ColourGradient fg (juce::Colour (down ? 0xff12110f : 0xff201e1b), face.getX(), face.getY(),
                             juce::Colour (0xff080707), face.getX(), face.getBottom(), false);
    g.setGradientFill (fg);
    g.fillRoundedRectangle (face, 2.5f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.5f, 1.0f);

    if (flash > 0.01f)
    {
        g.setColour (orange.withAlpha (0.5f * flash));
        g.fillRoundedRectangle (face, 2.5f);
    }
    if (text.isNotEmpty())
    {
        g.setColour (orange);
        g.setFont (font (juce::jmin (11.0f, face.getHeight() * 0.45f)));
        g.drawFittedText (text, face.toNearestInt(), juce::Justification::centred, 2);
    }
}

void SquareButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopup) onPopup (e);
        return;
    }
    down = true;
    repaint();
    if (onPress) onPress (e);
}

void SquareButton::mouseUp (const juce::MouseEvent&)
{
    down = false;
    repaint();
}

//==============================================================================
void Led::paint (juce::Graphics& g)
{
    const float d = 9.0f;
    const float cy = getHeight() * 0.5f;
    const float cx = text.isEmpty() ? getWidth() * 0.5f : d * 0.5f + 1.5f;
    if (lit)
    {
        juce::ColourGradient glow (ledOn.withAlpha (0.55f), cx, cy, ledOn.withAlpha (0.0f), cx + d, cy, true);
        g.setGradientFill (glow);
        g.fillEllipse (cx - d, cy - d, d * 2.0f, d * 2.0f);
        g.setColour (ledOn);
    }
    else g.setColour (ledOff);
    g.fillEllipse (cx - d * 0.5f, cy - d * 0.5f, d, d);
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.6f : 0.12f));
    g.fillEllipse (cx - d * 0.22f, cy - d * 0.3f, d * 0.22f, d * 0.22f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (cx - d * 0.5f, cy - d * 0.5f, d, d, 0.8f);

    if (text.isNotEmpty())
    {
        g.setColour (orange);
        g.setFont (font (textSize));
        g.drawText (text, juce::Rectangle<float> (cx + d * 0.5f + 4.0f, 0.0f, (float) getWidth() - cx - d * 0.5f - 4.0f, (float) getHeight()),
                    juce::Justification::centredLeft, false);
    }
}

//==============================================================================
void SevenSeg::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff1c0604));
    g.fillRoundedRectangle (b, 3.0f);
    g.setColour (juce::Colour (0xff000000));
    g.drawRoundedRectangle (b.reduced (0.5f), 3.0f, 1.2f);

    static const int masks[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    juce::String t = text;
    while (t.length() < digits) t = " " + t;

    const float pad = 5.0f;
    const float dw = (b.getWidth() - pad * 2.0f) / (float) digits;
    for (int i = 0; i < digits; ++i)
    {
        const juce::juce_wchar c = t[t.length() - digits + i];
        int m = 0;
        if (c >= '0' && c <= '9') m = masks[c - '0'];
        else if (c == '-') m = 0x40;

        const float x = pad + i * dw + dw * 0.12f, y = b.getHeight() * 0.16f;
        const float w = dw * 0.76f, h = b.getHeight() * 0.68f, th = juce::jmax (2.0f, w * 0.17f);
        const juce::Rectangle<float> seg[7] = {
            { x + th * 0.5f, y, w - th, th },                             // a
            { x + w - th, y + th * 0.5f, th, h * 0.5f - th * 0.5f },      // b
            { x + w - th, y + h * 0.5f, th, h * 0.5f - th * 0.5f },       // c
            { x + th * 0.5f, y + h - th, w - th, th },                    // d
            { x, y + h * 0.5f, th, h * 0.5f - th * 0.5f },                // e
            { x, y + th * 0.5f, th, h * 0.5f - th * 0.5f },               // f
            { x + th * 0.5f, y + h * 0.5f - th * 0.5f, w - th, th } };    // g
        for (int s = 0; s < 7; ++s)
        {
            const bool on = (m >> s) & 1;
            g.setColour (on ? juce::Colour (0xffff2d12) : juce::Colour (0xff35100a));
            g.fillRoundedRectangle (seg[s].reduced (0.4f), th * 0.4f);
        }
    }
}

//==============================================================================
bool StepGrid::cellAt (juce::Point<int> p, int& row, int& step) const
{
    if (p.y < headerH || p.x < 0) return false;
    row = (p.y - headerH) / rowH;
    if (row < 0 || row >= lm::kNumTriggers) return false;
    if (p.x < labelW) { step = -1; return true; }
    const int s = (p.x - labelW) / cellW;
    if (s < 0 || s >= visibleSteps) return false;
    step = page * visibleSteps + s;
    return true;
}

void StepGrid::paint (juce::Graphics& g)
{
    const int sel = proc.selectedPattern.load();
    const int len = proc.bank.length[sel].load();
    const int spb = lm::stepsPerBeat ((int) std::lround (proc.getParam ("timing")));
    const bool showHead = proc.isTransportMoving() && proc.playingPattern.load() == sel;
    const int head = proc.playStep.load();

    g.fillAll (juce::Colour (0xff0d0b09));

    g.setFont (font (9.0f));
    for (int s = 0; s < visibleSteps; ++s)
    {
        const int step = page * visibleSteps + s;
        if (step % spb == 0)
        {
            g.setColour (step < len ? orange.withAlpha (0.8f) : orangeDim.withAlpha (0.5f));
            g.drawText (juce::String (step + 1), labelW + s * cellW + 2, 0, cellW, headerH, juce::Justification::centredLeft, false);
        }
    }

    for (int row = 0; row < lm::kNumTriggers; ++row)
    {
        const int y = headerH + row * rowH;
        g.setColour (orange);
        g.setFont (font (10.0f));
        g.drawText (lm::triggerName (row), 6, y, labelW - 10, rowH, juce::Justification::centredLeft, false);

        for (int s = 0; s < visibleSteps; ++s)
        {
            const int step = page * visibleSteps + s;
            const juce::Rectangle<float> cell ((float) (labelW + s * cellW) + 1.5f, (float) y + 1.5f, (float) cellW - 3.0f, (float) rowH - 3.0f);
            const bool inLen = step < len;
            const int lvl = inLen ? proc.bank.get (sel, row, step) : 0;
            juce::Colour c;
            if (! inLen)        c = juce::Colour (0xff080706);
            else if (lvl == 3)  c = orange;
            else if (lvl == 2)  c = juce::Colour (0xffb5661f);
            else if (lvl == 1)  c = juce::Colour (0xff6a3c16);
            else                c = ((step / spb) % 2 == 0) ? juce::Colour (0xff24201c) : juce::Colour (0xff1a1714);
            g.setColour (c);
            g.fillRoundedRectangle (cell, 2.0f);
        }
    }

    if (showHead && head >= 0 && head / visibleSteps == page)
    {
        const float x = (float) (labelW + (head % visibleSteps) * cellW);
        g.setColour (juce::Colours::white.withAlpha (0.13f));
        g.fillRect (x, (float) headerH, (float) cellW, (float) (lm::kNumTriggers * rowH));
        g.setColour (ledOn.withAlpha (0.85f));
        g.drawRect (x, (float) headerH, (float) cellW, (float) (lm::kNumTriggers * rowH), 1.2f);
    }
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    int row = 0, step = 0;
    paintValue = -1;
    if (! cellAt (e.getPosition(), row, step)) return;
    if (step < 0)
    {
        if (e.mods.isPopupMenu()) { if (onRowPopup) onRowPopup (row); }
        else if (onAudition) onAudition (row);
        return;
    }
    const int sel = proc.selectedPattern.load();
    if (step >= proc.bank.length[sel].load()) return;
    const int cur = proc.bank.get (sel, row, step);
    if (e.mods.isPopupMenu())
    {
        const int nv = cur == 0 ? 2 : (cur == 1 ? 3 : cur - 1);   // 3 -> 2 -> 1 -> 3
        proc.bank.set (sel, row, step, nv);
        return;
    }
    paintValue = cur == 0 ? (e.mods.isShiftDown() ? 1 : 3) : 0;
    proc.bank.set (sel, row, step, paintValue);
    lastPaintRow = row; lastPaintStep = step;
    if (paintValue > 0 && ! proc.isTransportMoving() && onAudition) onAudition (row);
}

void StepGrid::mouseDrag (const juce::MouseEvent& e) { applyPaint (e.getPosition()); }

void StepGrid::applyPaint (juce::Point<int> p)
{
    if (paintValue < 0) return;
    int row = 0, step = 0;
    if (! cellAt (p, row, step) || step < 0) return;
    const int sel = proc.selectedPattern.load();
    if (step >= proc.bank.length[sel].load()) return;
    if (row == lastPaintRow && step == lastPaintStep) return;
    lastPaintRow = row; lastPaintStep = step;
    proc.bank.set (sel, row, step, paintValue);
}

void StepGrid::refresh()
{
    const int sel = proc.selectedPattern.load();
    const int len = proc.bank.length[sel].load();
    const bool moving = proc.isTransportMoving();
    const int st = proc.playStep.load();
    if (len <= visibleSteps) page = 0;
    else if (moving && proc.playingPattern.load() == sel && st >= 0) page = st / visibleSteps;

    const uint32_t v = proc.bank.version.load();
    const int timing = (int) std::lround (proc.getParam ("timing"));
    if (v != lastVersion || st != lastStep || sel != lastSel || timing != lastTiming || page != lastPage
        || len != lastLen || moving != lastMoving)
    {
        lastVersion = v; lastStep = st; lastSel = sel; lastTiming = timing; lastPage = page; lastLen = len; lastMoving = moving;
        repaint();
    }
}

//==============================================================================
namespace
{
    struct PadDef { int trig; float vel; };
    const PadDef padDrums[8] = { { lm::tHatClosed, 1.0f }, { lm::tHatClosed, 0.65f }, { lm::tHatOpen, 1.0f },
                                 { lm::tTomHi, 1.0f }, { lm::tTomMid, 1.0f }, { lm::tTomLo, 1.0f },
                                 { lm::tRide, 1.0f }, { lm::tRide, 0.6f } };
    const PadDef padPerc[8]  = { { lm::tCabasa, 1.0f }, { lm::tCabasa, 0.6f }, { lm::tTamb, 1.0f }, { lm::tTamb, 0.6f },
                                 { lm::tCongaHi, 1.0f }, { lm::tCongaLo, 1.0f }, { lm::tCowbell, 1.0f }, { lm::tClaps, 1.0f } };
    const PadDef padRow2[8]  = { { lm::tSidestick, 1.0f }, { lm::tSnare, 1.0f }, { lm::tSnare, 0.7f }, { lm::tSnare, 0.45f },
                                 { lm::tBass, 1.0f }, { lm::tBass, 0.65f }, { lm::tCrash, 1.0f }, { -1, 0.0f } };

    constexpr int padX0 = 60, padDX = 78, padSize = 56, padY1 = 366, padY2 = 462;
    constexpr int mixX0 = 822, mixDX = 31;

    juce::String twoDigits (int v) { return v < 10 ? "0" + juce::String (v) : juce::String (v); }
}

LM101Panel::LM101Panel (LM101Processor& p) : proc (p), grid (p)
{
    setSize (W, H);
    setLookAndFeel (&lnf);

    //-- header ---------------------------------------------------------------------
    txt (W * 0.5f - 200.0f, 74.0f, 400.0f, 14.0f, "DIGITAL  DRUM  COMPUTER", 10.5f);

    //-- cassette (bank store / load) ---------------------------------------------
    box (42, 100, 88, 222, "CASSETTE");
    button ({ 64, 126, 44, 44 }, [this] (const juce::MouseEvent&)
    {
        chooser = std::make_unique<juce::FileChooser> ("Store LM 101 pattern bank",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("LM101 bank.lm101"), "*.lm101");
        juce::Component::SafePointer<LM101Panel> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (safe == nullptr || f == juce::File()) return;
                                  if (safe->proc.saveBankToFile (f.withFileExtension ("lm101"))) safe->verifyFlash = 1.0f;
                              });
    });
    txt (42, 172, 88, 12, "STORE");
    led ({ 80, 188, 12, 12 }, [this] { return verifyFlash > 0.05f; });
    txt (42, 202, 88, 12, "VERIFY");
    led ({ 80, 216, 12, 12 }, [this] { return verifyFlash > 0.05f; });
    txt (42, 232, 88, 12, "LOAD");
    button ({ 64, 250, 44, 44 }, [this] (const juce::MouseEvent&)
    {
        chooser = std::make_unique<juce::FileChooser> ("Load LM 101 pattern bank",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.lm101");
        juce::Component::SafePointer<LM101Panel> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (safe == nullptr || ! f.existsAsFile()) return;
                                  if (safe->proc.loadBankFromFile (f)) safe->verifyFlash = 1.0f;
                              });
    });

    //-- create rhythm pattern / song -----------------------------------------------
    box (140, 100, 560, 222, "CREATE RHYTHM PATTERN / SONG");
    txt (148, 113, 56, 12, "SONG");
    button ({ 154, 126, 44, 44 }, [this] (const juce::MouseEvent&) { toggleParam ("songMode"); });
    txt (144, 172, 64, 12, "PATTERN");
    led ({ 204, 132, 12, 12 }, [this] { return proc.getParam ("songMode") > 0.5f; });
    led ({ 204, 156, 12, 12 }, [this] { return proc.getParam ("songMode") < 0.5f; });

    const char* fnNames[] = { "SONG #", "COPY", "PASTE", "ERASE", "LENGTH \xe2\x88\x92", "LENGTH +", "RECORD" };
    for (int i = 0; i < 7; ++i) txt (216.0f + i * 66.0f, 113.0f, 66.0f, 12.0f, juce::String::fromUTF8 (fnNames[i]), 9.5f);

    button ({ 226, 126, 44, 44 }, [this] (const juce::MouseEvent&)
    {
        proc.setParam ("songNum", (float) (currentSong() % lm::kNumSongs + 1));
    });
    button ({ 292, 126, 44, 44 }, [this] (const juce::MouseEvent&)
    {
        const int sel = proc.selectedPattern.load();
        clip.valid = true;
        clip.len = proc.bank.length[sel].load();
        for (int t = 0; t < lm::kNumTriggers; ++t)
            for (int s = 0; s < lm::kMaxSteps; ++s) clip.cells[t][s] = (uint8_t) proc.bank.get (sel, t, s);
    });
    button ({ 358, 126, 44, 44 }, [this] (const juce::MouseEvent&)
    {
        if (! clip.valid) return;
        const int sel = proc.selectedPattern.load();
        for (int t = 0; t < lm::kNumTriggers; ++t)
            for (int s = 0; s < lm::kMaxSteps; ++s) proc.bank.cells[sel][t][s].store (clip.cells[t][s]);
        proc.bank.length[sel].store (clip.len);
        ++proc.bank.version;
    });
    eraseButton = &button ({ 424, 126, 44, 44 }, [this] (const juce::MouseEvent&)
    {
        const auto now = juce::Time::getMillisecondCounter();
        if (eraseArmedAt != 0 && now - eraseArmedAt < 2500)
        {
            proc.bank.clearPattern (proc.selectedPattern.load());
            eraseArmedAt = 0;
        }
        else eraseArmedAt = now;   // press again within 2.5 s to erase
    });
    auto changeLen = [this] (int dir, const juce::MouseEvent& e)
    {
        const int sel = proc.selectedPattern.load();
        const int d = e.mods.isShiftDown() ? 4 : 1;
        proc.bank.length[sel].store (juce::jlimit (1, lm::kMaxSteps, proc.bank.length[sel].load() + dir * d));
        ++proc.bank.version;
    };
    button ({ 490, 126, 44, 44 }, [changeLen] (const juce::MouseEvent& e) { changeLen (-1, e); });
    button ({ 556, 126, 44, 44 }, [changeLen] (const juce::MouseEvent& e) { changeLen (+1, e); });
    auto& rec = button ({ 622, 126, 44, 44 }, [this] (const juce::MouseEvent&) { proc.recording.store (! proc.recording.load()); });
    leds.push_back (std::make_unique<Led>());
    {
        auto* recLed = leds.back().get();
        recLed->state = [this] { return proc.recording.load(); };
        recLed->setBounds (672, 141, 14, 14);
        addAndMakeVisible (*recLed);
    }
    juce::ignoreUnused (rec);

    txt (226, 172, 450, 12, "TIMING", 9.5f);
    txt (222, 186, 64, 14, "STRAIGHT", 9.5f, juce::Justification::centredLeft);
    for (int i = 0; i < lm::kNumShuffles; ++i)
        led ({ 290 + i * 52, 186, 44, 14 }, [this, i] { return (int) std::lround (proc.getParam ("shuffle")) == i; },
             [this, i] { proc.setParam ("shuffle", (float) i); }, lm::shuffleName (i));
    txt (606, 186, 70, 14, "SHUFFLE", 9.5f, juce::Justification::centredRight);
    for (int i = 0; i < lm::kNumTimings; ++i)
        led ({ 226 + i * 74, 208, 66, 14 }, [this, i] { return (int) std::lround (proc.getParam ("timing")) == i; },
             [this, i] { proc.setParam ("timing", (float) i); }, lm::timingName (i));

    stepDisplay.setBounds (150, 196, 56, 34);    addAndMakeVisible (stepDisplay);
    txt (144, 231, 68, 12, "STEP", 9.5f);
    patternDisplay.setBounds (150, 252, 56, 34); addAndMakeVisible (patternDisplay);
    txt (140, 288, 76, 12, "PATTERN #", 9.5f);

    const char* selNames[] = { "\xe2\x88\x92" "10", "\xe2\x88\x92" "1", "+1", "+10", "NEXT FREE", "COPY \xe2\x86\x92 NEXT", "ADD TO SONG" };
    const int deltas[] = { -10, -1, 1, 10 };
    for (int i = 0; i < 7; ++i)
    {
        std::function<void (const juce::MouseEvent&)> fn;
        if (i < 4) { const int d = deltas[i]; fn = [this, d] (const juce::MouseEvent&) { selectPattern (proc.selectedPattern.load() + d); }; }
        else if (i == 4) fn = [this] (const juce::MouseEvent&)
        {
            const int sel = proc.selectedPattern.load();
            for (int k = 1; k < lm::kNumPatterns; ++k)
                if (proc.bank.isEmpty ((sel + k) % lm::kNumPatterns)) { selectPattern ((sel + k) % lm::kNumPatterns); break; }
        };
        else if (i == 5) fn = [this] (const juce::MouseEvent&)
        {
            const int sel = proc.selectedPattern.load();
            for (int k = 1; k < lm::kNumPatterns; ++k)
            {
                const int pp = (sel + k) % lm::kNumPatterns;
                if (proc.bank.isEmpty (pp)) { proc.bank.copyPattern (sel, pp); selectPattern (pp); break; }
            }
        };
        else fn = [this] (const juce::MouseEvent&)
        {
            const int s = currentSong() - 1;
            const int len = proc.bank.songLength[s].load();
            if (len >= lm::kMaxSongSteps) return;
            proc.bank.song[s][len].store (proc.selectedPattern.load());
            proc.bank.songLength[s].store (len + 1);
            ++proc.bank.version;
        };
        button ({ 228 + i * 66, 240, 40, 40 }, fn);
        txt (216.0f + i * 66.0f, 282.0f, 66.0f, 12.0f, juce::String::fromUTF8 (selNames[i]), 8.5f);
    }
    txt (226, 300, 450, 13, "SELECT RHYTHM PATTERN", 10.0f);

    //-- tempo ------------------------------------------------------------------------
    box (710, 100, 90, 222, "TEMPO");
    knob ("tempo", { 725, 116, 60, 60 });
    bpmDisplay.setBounds (722, 184, 66, 30); addAndMakeVisible (bpmDisplay);
    txt (710, 216, 90, 12, "BPM", 9.5f);
    led ({ 749, 234, 12, 12 }, [this] { return proc.getParam ("extSync") > 0.5f; });
    button ({ 733, 252, 44, 44 }, [this] (const juce::MouseEvent&) { toggleParam ("extSync"); });
    txt (710, 298, 90, 12, "EXT. SYNC", 9.5f);

    //-- tuning -----------------------------------------------------------------------
    box (810, 100, 430, 222, "TUNING");
    const char* tuneIds[]   = { "tune1", "tune4", "tune5", "tune6", "tune11", "tune12", "hhDecay" };
    const char* tuneNames[] = { "SNARE", "HI", "MID", "LO", "HI", "LO", "HIHAT" };
    for (int i = 0; i < 7; ++i)
    {
        knob (tuneIds[i], { 826 + i * 58, 128, 52, 52 });
        txt (818.0f + i * 58.0f, 182.0f, 68.0f, 12.0f, tuneNames[i], 9.5f);
    }
    txt (818.0f + 6 * 58.0f, 194.0f, 68.0f, 12.0f, "DECAY", 9.5f);
    txt (826 + 58, 196, 58 * 2 + 52, 12, juce::String::fromUTF8 ("\xe2\x80\x94  TOMS  \xe2\x80\x94"), 9.5f);
    txt (826 + 4 * 58, 196, 58 + 52, 12, juce::String::fromUTF8 ("\xe2\x80\x94 CONGAS \xe2\x80\x94"), 9.5f);

    const char* extIds[]   = { "tune0", "tune2", "tune3", "tune7", "tune8", "tune9", "tune10", "tune13", "tune14" };
    const char* extNames[] = { "BASS", "SIDESTICK", "HIHAT", "RIDE", "CRASH", "CABASA", "TAMB", "COWBELL", "CLAPS" };
    for (int i = 0; i < 9; ++i)
    {
        knob (extIds[i], { 828 + i * 46, 230, 36, 36 });
        txt (821.0f + i * 46.0f, 268.0f, 50.0f, 11.0f, extNames[i], 8.0f);
    }
    txt (820, 290, 410, 12, "EXTENDED TUNING", 9.0f);

    //-- volume / character -------------------------------------------------------------
    box (1250, 100, 76, 222, "VOLUME");
    knob ("volume", { 1260, 124, 56, 56 });
    txt (1250, 204, 76, 12, "CHARACTER", 9.0f);
    const char* charNames[] = { "CLEAN", "8-BIT", "GRITTY" };
    for (int i = 0; i < 3; ++i)
        led ({ 1258, 222 + i * 22, 64, 16 }, [this, i] { return (int) std::lround (proc.getParam ("character")) == i; },
             [this, i] { proc.setParam ("character", (float) i); }, charNames[i], 9.5f);

    //-- pads ---------------------------------------------------------------------------
    box (42, 334, 658, 222, {});
    auto groupTxt = [this] (int from, int to, float y, const char* s)
    {
        txt ((float) (padX0 + from * padDX - 10), y, (float) ((to - from) * padDX + padSize + 20), 12.0f, s, 10.0f);
    };
    groupTxt (0, 1, 340, "CABASA"); groupTxt (2, 3, 340, "TAMBOURINE"); groupTxt (4, 5, 340, "CONGA");
    groupTxt (6, 6, 340, "COWBELL"); groupTxt (7, 7, 340, "CLAPS");
    const char* r1top[] = { "1", "2", "1", "2", "HI", "LO", "", "" };
    const char* r1bot[] = { "1", "2", "OPEN", "HI", "MID", "LO", "1", "2" };
    const char* r2bot[] = { "", "1", "2", "3", "1", "2", "", "" };
    for (int i = 0; i < 8; ++i)
    {
        txt ((float) (padX0 + i * padDX), 352.0f, (float) padSize, 12.0f, r1top[i], 9.5f);
        txt ((float) (padX0 + i * padDX), 424.0f, (float) padSize, 12.0f, r1bot[i], 9.5f);
        txt ((float) (padX0 + i * padDX), 520.0f, (float) padSize, 12.0f, r2bot[i], 9.5f);
    }
    groupTxt (0, 2, 437, "HI HAT"); groupTxt (3, 5, 437, "TOMS"); groupTxt (6, 7, 437, "RIDE");
    groupTxt (0, 0, 533, "SIDESTICK"); groupTxt (1, 3, 533, "SNARE"); groupTxt (4, 5, 533, "BASS");
    groupTxt (6, 6, 533, "CRASH"); groupTxt (7, 7, 533, "PERCUSSION");

    for (int i = 0; i < 16; ++i)
    {
        const int x = padX0 + (i % 8) * padDX, y = i < 8 ? padY1 : padY2;
        auto& b = button ({ x, y, padSize, padSize }, [this, i] (const juce::MouseEvent&) { hitPad (i); });
        b.onPopup = [this, i] (const juce::MouseEvent&)
        {
            const int ch = padChannel (i);
            if (ch >= 0) samplePopup (ch, pads[(size_t) i]);
        };
        pads[(size_t) i] = &b;
    }
    led ({ padX0 + 7 * padDX + padSize - 4, padY2 - 14, 12, 12 }, [this] { return percussionMode; });

    //-- play / stop ------------------------------------------------------------------
    box (710, 334, 90, 222, {});
    led ({ 749, 372, 12, 12 }, [this]
    {
        return proc.isRunning() && (proc.isTransportMoving() || (blink / 8) % 2 == 0);
    });
    button ({ 727, 396, 56, 56 }, [this] (const juce::MouseEvent&) { proc.setRunning (! proc.isRunning()); });
    txt (710, 460, 90, 14, "PLAY/STOP", 11.0f);
    txt (712, 494, 86, 11, "MIDI: GM DRUM MAP", 7.5f);
    txt (712, 506, 86, 11, "RIGHT-CLICK PAD", 7.5f);
    txt (712, 517, 86, 11, "= LOAD SAMPLE", 7.5f);

    //-- mixer ------------------------------------------------------------------------
    box (810, 334, 516, 222, "MIXER", true);
    const char* mixNames[] = { "BASS", "SNARE", "SIDE|STICK", "HI|HAT", "HI", "MID", "LO", "RIDE", "CRASH",
                               "CABA|SA", "TAMB", "HI", "LO", "COW|BELL", "CLAPS", "CLICK" };
    for (int c = 0; c < lm::kNumChannels; ++c)
    {
        const int x = mixX0 + c * mixDX;
        fader ("pan" + juce::String (c), { x + 4, 344, 23, 58 });
        fader ("lvl" + juce::String (c), { x + 4, 452, 23, 94 });
        const auto parts = juce::StringArray::fromTokens (mixNames[c], "|", "");
        if (parts.size() == 1) txt ((float) x - 4.0f, 420.0f, (float) mixDX + 8.0f, 11.0f, parts[0], 8.0f);
        else { txt ((float) x - 4.0f, 414.0f, (float) mixDX + 8.0f, 11.0f, parts[0], 8.0f);
               txt ((float) x - 4.0f, 424.0f, (float) mixDX + 8.0f, 11.0f, parts[1], 8.0f); }
    }
    txt ((float) (mixX0 + 4 * mixDX), 404.0f, (float) (3 * mixDX), 10.0f, "TOMS", 8.0f);
    txt ((float) (mixX0 + 11 * mixDX), 404.0f, (float) (2 * mixDX), 10.0f, "CONGAS", 8.0f);
    txt ((float) mixX0, 438.0f, (float) (9 * mixDX), 10.0f, "DRUMS", 8.0f);
    txt ((float) (mixX0 + 9 * mixDX), 438.0f, (float) (6 * mixDX), 10.0f, "PERCUSSION", 8.0f);

    //-- pattern grid ---------------------------------------------------------------------
    box (42, 566, 1284, 326, "PATTERN GRID");
    infoLabel.setFont (font (11.5f));
    infoLabel.setColour (juce::Label::textColourId, orange);
    infoLabel.setBounds (52, 576, 540, 22);
    addAndMakeVisible (infoLabel);

    for (int i = 0; i < 2; ++i)
    {
        auto& b = button ({ 600 + i * 70, 574, 64, 26 }, [this, i] (const juce::MouseEvent&) { grid.page = i; grid.refresh(); },
                          juce::String::fromUTF8 (i == 0 ? "1\xe2\x80\x93" "32" : "33\xe2\x80\x93" "64"));
        pageButtons[i] = &b;
    }

    songLabel.setFont (font (11.5f));
    songLabel.setJustificationType (juce::Justification::centredRight);
    songLabel.setBounds (750, 576, 86, 22);
    addAndMakeVisible (songLabel);
    songEdit.setFont (font (13.0f, false));
    songEdit.setMultiLine (false);
    songEdit.setReturnKeyStartsNewLine (false);
    songEdit.setTextToShowWhenEmpty ("Song chain, e.g.  1 1 2 3   (pattern numbers)", orangeDim);
    songEdit.setBounds (842, 574, 474, 26);
    auto commitSong = [this]
    {
        proc.songFromString (currentSong() - 1, songEdit.getText());
        songEdit.setText (proc.songToString (currentSong() - 1), false);
    };
    songEdit.onReturnKey = [this, commitSong] { commitSong(); songEdit.giveAwayKeyboardFocus(); };
    songEdit.onFocusLost = commitSong;
    addAndMakeVisible (songEdit);

    grid.setBounds (50, 604, 1268, StepGrid::headerH + lm::kNumTriggers * StepGrid::rowH);
    grid.onAudition = [this] (int row) { proc.padHit (row, 1.0f); };
    grid.onRowPopup = [this] (int row) { samplePopup (LM101Processor::slotForTrigger (row), &grid); };
    addAndMakeVisible (grid);

    buildStatic();
    startTimerHz (30);
}

LM101Panel::~LM101Panel()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void LM101Panel::txt (float x, float y, float w, float h, const juce::String& s, float size, juce::Justification j)
{
    texts.push_back ({ { x, y, w, h }, s, size, j });
}

void LM101Panel::box (float x, float y, float w, float h, const juce::String& title, bool titleAtBottom)
{
    boxes.push_back ({ { x, y, w, h }, title, titleAtBottom });
}

juce::Slider& LM101Panel::knob (const juce::String& pid, juce::Rectangle<int> r)
{
    auto s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
    s->setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    s->setMouseDragSensitivity (180);
    s->setBounds (r);
    addAndMakeVisible (*s);
    attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, *s));
    if (auto* prm = proc.apvts.getParameter (pid))
        s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    sliders.push_back (std::move (s));
    return *sliders.back();
}

juce::Slider& LM101Panel::fader (const juce::String& pid, juce::Rectangle<int> r)
{
    auto s = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, juce::Slider::NoTextBox);
    s->setBounds (r);
    addAndMakeVisible (*s);
    attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, *s));
    if (auto* prm = proc.apvts.getParameter (pid))
        s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    sliders.push_back (std::move (s));
    return *sliders.back();
}

SquareButton& LM101Panel::button (juce::Rectangle<int> r, std::function<void (const juce::MouseEvent&)> onPress, const juce::String& faceText)
{
    auto b = std::make_unique<SquareButton>();
    b->onPress = std::move (onPress);
    b->text = faceText;
    b->setBounds (r);
    addAndMakeVisible (*b);
    buttons.push_back (std::move (b));
    return *buttons.back();
}

Led& LM101Panel::led (juce::Rectangle<int> r, std::function<bool()> state, std::function<void()> onClick,
                      const juce::String& text, float textSize)
{
    auto l = std::make_unique<Led>();
    l->state = std::move (state);
    l->onClick = std::move (onClick);
    l->text = text;
    l->textSize = textSize;
    l->setBounds (r);
    if (l->onClick) l->setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (*l);
    leds.push_back (std::move (l));
    return *leds.back();
}

//==============================================================================
int LM101Panel::padTrigger (int pad) const
{
    if (pad < 8) return percussionMode ? padPerc[pad].trig : padDrums[pad].trig;
    return padRow2[pad - 8].trig;
}

float LM101Panel::padVelocity (int pad) const
{
    if (pad < 8) return percussionMode ? padPerc[pad].vel : padDrums[pad].vel;
    return padRow2[pad - 8].vel;
}

int LM101Panel::padChannel (int pad) const
{
    const int t = padTrigger (pad);
    return t < 0 ? -1 : LM101Processor::slotForTrigger (t);
}

void LM101Panel::hitPad (int pad)
{
    const int t = padTrigger (pad);
    if (t < 0) { percussionMode = ! percussionMode; return; }
    proc.padHit (t, padVelocity (pad));
}

void LM101Panel::samplePopup (int slot, juce::Component* target)
{
    if (! juce::isPositiveAndBelow (slot, LM101Processor::kNumSlots)) return;
    const auto current = proc.getSlotSource (slot);
    const auto roms = proc.getRomNames();

    juce::PopupMenu m;
    m.addSectionHeader (LM101Processor::slotName (slot).toUpperCase() + "  -  " + proc.getSampleName (slot));
    juce::PopupMenu romMenu;
    for (int i = 0; i < roms.size(); ++i)
        romMenu.addItem (100 + i, roms[i], true, current == "rom:" + roms[i]);
    if (roms.size() > 0) m.addSubMenu ("LM 101 kit", romMenu);
    m.addItem (2, "Modelled sound", true, current == "synth");
    m.addItem (1, "Load sample from disk...", true, current.startsWith ("file:"));
    m.addSeparator();
    m.addItem (3, "Reset to default kit");

    juce::Component::SafePointer<LM101Panel> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [safe, slot, roms] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 1) safe->chooseSample (slot);
        else if (r == 2) safe->proc.assignSynth (slot);
        else if (r == 3) safe->proc.resetSample (slot);
        else if (r >= 100 && r - 100 < roms.size()) safe->proc.assignRom (slot, roms[r - 100]);
    });
}

void LM101Panel::chooseSample (int ch)
{
    chooser = std::make_unique<juce::FileChooser> ("Load sample for " + LM101Processor::slotName (ch),
                                                   juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    juce::Component::SafePointer<LM101Panel> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe, ch] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (safe != nullptr && f.existsAsFile()) safe->proc.loadUserSample (ch, f);
                          });
}

int LM101Panel::currentSong() const
{
    return juce::jlimit (1, lm::kNumSongs, (int) std::lround (proc.getParam ("songNum")));
}

void LM101Panel::selectPattern (int p)
{
    p = ((p % lm::kNumPatterns) + lm::kNumPatterns) % lm::kNumPatterns;
    proc.selectedPattern.store (p);
    if (! proc.isTransportMoving()) proc.playingPattern.store (p);
}

void LM101Panel::toggleParam (const juce::String& pid)
{
    proc.setParam (pid, proc.getParam (pid) > 0.5f ? 0.0f : 1.0f);
}

bool LM101Panel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3")) return true;
    return false;
}

void LM101Panel::filesDropped (const juce::StringArray& files, int x, int y)
{
    if (files.isEmpty()) return;
    const juce::File f (files[0]);
    int ch = -1;
    for (int i = 0; i < 16; ++i)
        if (pads[(size_t) i]->getBounds().contains (x, y)) ch = padChannel (i);
    if (ch < 0 && grid.getBounds().contains (x, y))
    {
        const int row = (y - grid.getY() - StepGrid::headerH) / StepGrid::rowH;
        if (juce::isPositiveAndBelow (row, lm::kNumTriggers)) ch = LM101Processor::slotForTrigger (row);
    }
    if (ch >= 0) proc.loadUserSample (ch, f);
}

//==============================================================================
void LM101Panel::timerCallback()
{
    ++blink;
    verifyFlash *= 0.95f;

    for (auto& l : leds) l->update();

    const int st = proc.playStep.load();
    stepDisplay.setText (st < 0 ? "--" : twoDigits (st + 1));
    const int shownPattern = proc.isTransportMoving() ? proc.playingPattern.load() : proc.selectedPattern.load();
    patternDisplay.setText (twoDigits (shownPattern + 1));
    bpmDisplay.setText (juce::String (juce::roundToInt (proc.displayBpm.load())));

    for (int t = 0; t < lm::kNumTriggers; ++t)
    {
        const uint32_t c = proc.triggerCount[(size_t) t].load();
        if (c != lastTrig[(size_t) t]) { lastTrig[(size_t) t] = c; trigFlash[(size_t) t] = 1.0f; }
        else trigFlash[(size_t) t] = trigFlash[(size_t) t] < 0.05f ? 0.0f : trigFlash[(size_t) t] * 0.78f;
    }
    for (int i = 0; i < 16; ++i)
    {
        const int t = padTrigger (i);
        pads[(size_t) i]->setFlash (t >= 0 ? trigFlash[(size_t) t] : 0.0f);
    }

    const auto now = juce::Time::getMillisecondCounter();
    if (eraseArmedAt != 0 && now - eraseArmedAt > 2500) eraseArmedAt = 0;
    eraseButton->setFlash (eraseArmedAt != 0 && (blink / 4) % 2 == 0 ? 1.0f : 0.0f);

    grid.refresh();
    pageButtons[0]->setFlash (grid.page == 0 ? 0.35f : 0.0f);
    pageButtons[1]->setFlash (grid.page == 1 ? 0.35f : 0.0f);

    // info line
    const int sel = proc.selectedPattern.load();
    const int timing = (int) std::lround (proc.getParam ("timing"));
    const int shuffle = (int) std::lround (proc.getParam ("shuffle"));
    juce::String info = "PATTERN " + twoDigits (sel + 1) + "   LENGTH " + juce::String (proc.bank.length[sel].load())
                      + "   TIMING " + lm::timingName (timing);
    if (lm::timingIsStraight (timing))
        info += "   SHUFFLE " + juce::String (lm::shuffleName (shuffle)) + " (" + juce::String ((int) lm::shufflePercent (shuffle)) + "%)";
    if (proc.getParam ("songMode") > 0.5f)
    {
        const int sp = proc.songPosition.load();
        info += "   SONG MODE" + (sp >= 0 ? "  STEP " + juce::String (sp + 1) : juce::String());
    }
    if (eraseArmedAt != 0) info = "PRESS ERASE AGAIN TO CLEAR PATTERN " + twoDigits (sel + 1);
    if (infoLabel.getText() != info) infoLabel.setText (info, juce::dontSendNotification);

    const juce::String sl = "SONG " + juce::String (currentSong());
    if (songLabel.getText() != sl) songLabel.setText (sl, juce::dontSendNotification);
    if (! songEdit.hasKeyboardFocus (true))
    {
        const auto chain = proc.songToString (currentSong() - 1);
        if (songEdit.getText() != chain) songEdit.setText (chain, false);
    }
}

//==============================================================================
void LM101Panel::buildStatic()
{
    const float scale = 2.0f;
    background = juce::Image (juce::Image::RGB, (int) (W * scale), (int) (H * scale), true);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (scale));
    paintStatic (g);
}

void LM101Panel::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat());
}

void LM101Panel::paintStatic (juce::Graphics& g)
{
    const float w = (float) W, h = (float) H;

    // wooden end cheeks
    auto wood = [&] (juce::Rectangle<float> r, int seed)
    {
        juce::ColourGradient gr (juce::Colour (0xff7c4f27), r.getX(), 0.0f, juce::Colour (0xff4e2f14), r.getRight(), 0.0f, false);
        gr.addColour (0.45, juce::Colour (0xff9a6837));
        g.setGradientFill (gr);
        g.fillRect (r);
        juce::Random rnd (seed);
        for (int i = 0; i < 70; ++i)
        {
            const float x = r.getX() + rnd.nextFloat() * r.getWidth();
            const float ph = rnd.nextFloat() * 6.28f, amp = 0.6f + rnd.nextFloat() * 1.6f;
            juce::Path p;
            p.startNewSubPath (x, 0.0f);
            for (float y = 0.0f; y <= h; y += 20.0f)
                p.lineTo (juce::jlimit (r.getX(), r.getRight(), x + std::sin (y * 0.012f + ph) * amp), y);
            g.setColour (juce::Colour (0xff2e1a0a).withAlpha (0.12f + 0.28f * rnd.nextFloat()));
            g.strokePath (p, juce::PathStrokeType (0.5f + rnd.nextFloat() * 1.1f));
        }
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawRect (r, 1.0f);
    };
    wood ({ 0.0f, 0.0f, 30.0f, h }, 3);
    wood ({ w - 30.0f, 0.0f, 30.0f, h }, 4);

    // black textured panel
    g.setColour (panelCol);
    g.fillRect (30.0f, 0.0f, w - 60.0f, h);
    juce::Random rnd (7);
    for (int i = 0; i < 14000; ++i)
    {
        const float x = 30.0f + rnd.nextFloat() * (w - 60.0f), y = rnd.nextFloat() * h;
        g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.02f + 0.05f * rnd.nextFloat()));
        g.fillRect (x, y, 1.3f, 1.3f);
    }
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.04f), 0.0f, 0.0f, juce::Colours::transparentBlack, 0.0f, h * 0.6f, false);
    g.setGradientFill (sheen);
    g.fillRect (30.0f, 0.0f, w - 60.0f, h);

    // logo: "LM" solid, "101" outlined - with pin-stripes either side
    {
        auto lf = makeFont ("Times New Roman", 66.0f, juce::Font::bold);
        juce::GlyphArrangement a, b;
        a.addLineOfText (lf, "LM", 0.0f, 0.0f);
        b.addLineOfText (lf, "101", 0.0f, 0.0f);
        const float wa = a.getBoundingBox (0, -1, true).getWidth();
        const float wb = b.getBoundingBox (0, -1, true).getWidth();
        const float gap = 14.0f, total = wa + gap + wb;
        const float x0 = w * 0.5f - total * 0.5f, base = 64.0f;
        juce::Path pa, pb;
        a.createPath (pa); b.createPath (pb);
        pa.applyTransform (juce::AffineTransform::translation (x0, base));
        pb.applyTransform (juce::AffineTransform::translation (x0 + wa + gap, base));

        g.setColour (orange);
        for (int k = 0; k < 3; ++k)
        {
            const float y = 36.0f + k * 9.0f;
            g.drawLine (60.0f, y, x0 - 18.0f, y, 1.1f);
            g.drawLine (x0 + total + 18.0f, y, w - 60.0f, y, 1.1f);
        }
        g.fillPath (pa);
        g.strokePath (pb, juce::PathStrokeType (1.6f));
    }

    // Norrsken badge (top right). Uses Resources/norrsken_logo.png if it was embedded at build time.
    {
        const juce::Rectangle<float> area (w - 300.0f, 10.0f, 252.0f, 44.0f);
        const auto& img = proc.getLogo();
        if (img.isValid())
        {
            g.drawImage (img, area, juce::RectanglePlacement::xRight | juce::RectanglePlacement::yMid
                                    | juce::RectanglePlacement::onlyReduceInSize);
        }
        else
        {
            // app tile: northern-lights waves built from equaliser bars
            const juce::Rectangle<float> tile (area.getRight() - 44.0f, area.getY(), 44.0f, 44.0f);
            g.setColour (juce::Colour (0xff1f1c19));
            g.fillRoundedRectangle (tile, 9.0f);
            g.setColour (orange.withAlpha (0.9f));
            g.drawRoundedRectangle (tile.reduced (0.6f), 9.0f, 1.2f);
            const int bars = 9;
            const float bw = (tile.getWidth() - 12.0f) / (float) bars;
            for (int b = 0; b < bars; ++b)
            {
                const float t = (float) b / (float) (bars - 1);
                const float hgt = 7.0f + 20.0f * (0.5f + 0.5f * std::sin (t * 5.2f + 0.6f)) * (0.55f + 0.45f * std::sin (t * 3.1416f));
                const float x = tile.getX() + 6.0f + b * bw;
                const float yb = tile.getBottom() - 8.0f - 4.0f * std::sin (t * 3.1416f);
                juce::ColourGradient bg (juce::Colour (0xffffc27a), x, yb - hgt, orange.withAlpha (0.35f), x, yb, false);
                g.setGradientFill (bg);
                g.fillRoundedRectangle (x + 0.8f, yb - hgt, bw - 1.6f, hgt, 1.2f);
            }
            // wordmark
            g.setColour (juce::Colours::white.withAlpha (0.92f));
            auto wf = makeFont ({}, 22.0f, juce::Font::bold);
            wf.setExtraKerningFactor (0.18f);
            g.setFont (wf);
            const juce::Rectangle<float> wordArea (area.getX(), area.getY() + 2.0f, area.getWidth() - 54.0f, 24.0f);
            g.drawText ("NORRSKEN", wordArea, juce::Justification::centredRight, false);
            g.setColour (orange);
            auto sf = font (9.5f);
            sf.setExtraKerningFactor (0.25f);
            g.setFont (sf);
            g.drawText ("INSTRUMENT SUITE", wordArea.translated (0.0f, 22.0f).withHeight (14.0f), juce::Justification::centredRight, false);
        }
    }

    // section boxes
    for (auto& bx : boxes)
    {
        g.setColour (orange);
        g.drawRoundedRectangle (bx.r, 5.0f, 1.3f);
        if (bx.title.isNotEmpty())
        {
            const auto f = font (14.0f);
            const float tw = textWidth (f, bx.title) + 14.0f;
            const float ty = bx.bottom ? bx.r.getBottom() : bx.r.getY();
            juce::Rectangle<float> tr (bx.r.getCentreX() - tw * 0.5f, ty - 8.0f, tw, 16.0f);
            g.setColour (panelCol);
            g.fillRect (tr);
            g.setColour (orange);
            g.setFont (f);
            g.drawText (bx.title, tr, juce::Justification::centred, false);
        }
    }

    // static labels
    g.setColour (orange);
    for (auto& t : texts)
    {
        g.setFont (font (t.size));
        g.drawText (t.s, t.r, t.j, false);
    }
}

//==============================================================================
LM101Editor::LM101Editor (LM101Processor& p) : AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (LM101Panel::W / 2, LM101Panel::H / 2, (LM101Panel::W * 3) / 2, (LM101Panel::H * 3) / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) LM101Panel::W / (double) LM101Panel::H);
    setSize ((int) (LM101Panel::W * 0.8), (int) (LM101Panel::H * 0.8));
}

void LM101Editor::resized()
{
    const float s = (float) getWidth() / (float) LM101Panel::W;
    panel.setTransform (juce::AffineTransform::scale (s));
}
