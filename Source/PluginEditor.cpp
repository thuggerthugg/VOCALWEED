#include "PluginEditor.h"
#include <cmath>

VocalWeedChopAudioProcessorEditor::VocalWeedChopAudioProcessorEditor (VocalWeedChopAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (1024, 680);
    startTimerHz (30);
}

void VocalWeedChopAudioProcessorEditor::timerCallback()
{
    repaint();
}

void VocalWeedChopAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (18);

    // Top bar: BPM / SYNC boxes on right
    auto header = r.removeFromTop (84);
    auto bpmCol = header.removeFromRight (160).reduced (4, 8);
    bpmBoxBounds     = bpmCol.removeFromTop (34);
    bpmCol.removeFromTop (4);
    syncToggleBounds = bpmCol.removeFromTop (28);

    r.removeFromTop (8);

    // Waveform panel (INPUT + OUTPUT + mode pills)
    auto wavePanel = r.removeFromTop (205);
    auto waveInner = wavePanel.reduced (18, 14);
    inputLaneBounds  = waveInner.removeFromTop (66);
    waveInner.removeFromTop (12);
    outputLaneBounds = waveInner.removeFromTop (66);
    waveInner.removeFromTop (10);
    auto modeRow = waveInner.removeFromLeft (340);
    for (int i = 0; i < 3; ++i)
        modeBtnBounds[i] = modeRow.removeFromLeft (110).reduced (2, 0);

    r.removeFromTop (14);

    // Transport row
    auto transport = r.removeFromTop (46);
    captureBtnBounds = transport.removeFromLeft (190).reduced (0, 2);
    transport.removeFromLeft (14);
    stopBtnBounds    = transport.removeFromLeft (190).reduced (0, 2);
    dragDawBtnBounds = transport.removeFromRight (250).reduced (0, 2);

    r.removeFromTop (18);

    // STUTTER section
    auto stutterSec = r.removeFromTop (132);
    stutterSec.removeFromTop (28);
    auto sRow = stutterSec;
    auto selectors = sRow.removeFromLeft (300);
    repeatsBoxBounds = selectors.removeFromLeft (130).reduced (0, 24);
    selectors.removeFromLeft (20);
    rateBoxBounds    = selectors.removeFromLeft (130).reduced (0, 24);

    amountSliderBounds = sRow.removeFromRight (190).reduced (8, 42);
    fadeInKnobBounds   = sRow.removeFromLeft (150).reduced (10, 4);
    panKnobBounds      = sRow.removeFromLeft (150).reduced (10, 4);

    r.removeFromTop (14);

    // EFFECTS rack
    auto fxSec = r;
    fxSec.removeFromTop (28);
    const int gap = 12;
    const int w = (fxSec.getWidth() - gap * 3) / 4;

    auto makeCard = [&] (juce::Rectangle<int> c, bool twoKnobs) -> FxCardRects
    {
        FxCardRects out;
        out.card = c;
        auto inner = c.reduced (12, 10);
        auto top = inner.removeFromTop (28);
        out.toggle = top.removeFromRight (46).reduced (0, 4);
        inner.removeFromTop (8);
        if (twoKnobs)
        {
            out.knob1 = inner.removeFromLeft (inner.getWidth() / 2);
            out.knob2 = inner;
        }
        else
        {
            out.knob1 = inner;
        }
        return out;
    };

    phoneRect  = makeCard (fxSec.removeFromLeft (w), true);  fxSec.removeFromLeft (gap);
    chorusRect = makeCard (fxSec.removeFromLeft (w), true);  fxSec.removeFromLeft (gap);
    reverseRect= makeCard (fxSec.removeFromLeft (w), true);  fxSec.removeFromLeft (gap);
    tapeRect   = makeCard (fxSec,                    false);
}

void VocalWeedChopAudioProcessorEditor::drawTogglePill (juce::Graphics& g, juce::Rectangle<int> r, bool on)
{
    auto rf = r.toFloat();
    g.setColour (on ? juce::Colour (0xff39e58c).withAlpha (0.35f) : juce::Colour (0xff1a222b));
    g.fillRoundedRectangle (rf, rf.getHeight() * 0.5f);
    g.setColour (on ? juce::Colour (0xff58ff9a) : juce::Colour (0xff4e5b68));
    g.drawRoundedRectangle (rf, rf.getHeight() * 0.5f, 1.5f);

    const float d = rf.getHeight() - 6.0f;
    const float x = on ? rf.getRight() - d - 3.0f : rf.getX() + 3.0f;
    g.setColour (on ? juce::Colour (0xff7dffb0) : juce::Colour (0xff9aa7b4));
    g.fillEllipse (x, rf.getY() + 3.0f, d, d);
}

void VocalWeedChopAudioProcessorEditor::drawKnob (juce::Graphics& g, juce::Rectangle<int> area,
                                                const juce::String& label, const juce::String& valueText,
                                                float norm01, bool bipolar)
{
    g.setColour (juce::Colour (0xff9ab3b0));
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText (label, area.getX(), area.getY(), area.getWidth(), 16, juce::Justification::centred);

    const float rad = juce::jmin (area.getWidth(), area.getHeight() - 36) * 0.36f;
    const float cx = (float) area.getCentreX();
    const float cy = (float) area.getY() + 20.0f + rad;

    juce::Path bgArc, valArc;
    const float startA = juce::degreesToRadians (-225.0f);
    const float endA   = juce::degreesToRadians (45.0f);
    bgArc.addCentredArc (cx, cy, rad + 6.0f, rad + 6.0f, 0.0f, startA, endA, true);
    g.setColour (juce::Colour (0xff23313b));
    g.strokePath (bgArc, juce::PathStrokeType (3.5f));

    const float a0 = bipolar ? juce::degreesToRadians (-90.0f) : startA;
    const float a1 = startA + (endA - startA) * juce::jlimit (0.0f, 1.0f, norm01);
    valArc.addCentredArc (cx, cy, rad + 6.0f, rad + 6.0f, 0.0f, juce::jmin (a0, a1), juce::jmax (a0, a1), true);
    g.setColour (juce::Colour (0xff49f59d));
    g.strokePath (valArc, juce::PathStrokeType (3.5f));

    juce::ColourGradient kg (juce::Colour (0xff313c47), cx - rad, cy - rad,
                             juce::Colour (0xff12171d), cx + rad, cy + rad, true);
    g.setGradientFill (kg);
    g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
    g.setColour (juce::Colour (0xff5c6f7d));
    g.drawEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 1.2f);

    const float ang = startA + (endA - startA) * juce::jlimit (0.0f, 1.0f, norm01);
    g.setColour (juce::Colour (0xff7dffb0));
    g.drawLine (cx + std::cos (ang) * (rad * 0.25f), cy + std::sin (ang) * (rad * 0.25f),
                cx + std::cos (ang) * (rad * 0.88f), cy + std::sin (ang) * (rad * 0.88f), 2.5f);

    g.setColour (juce::Colour (0xffd7ebe6));
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (valueText, area.getX(), area.getBottom() - 20, area.getWidth(), 18, juce::Justification::centred);
}

void VocalWeedChopAudioProcessorEditor::drawWaveformLane (juce::Graphics& g, juce::Rectangle<int> lane, bool isOutput)
{
    g.setColour (juce::Colour (0xff071318));
    g.fillRoundedRectangle (lane.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff1b333a));
    g.drawHorizontalLine (lane.getCentreY(), (float) lane.getX() + 6.0f, (float) lane.getRight() - 6.0f);

    const int len = audioProcessor.getCapturedLength();
    if (len <= 0)
    {
        if (isOutput)
        {
            g.setColour (juce::Colour (0xff6d868e));
            g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawText ("NO AUDIO CAPTURED  •  CLICK CAPTURE TO RECORD", lane, juce::Justification::centred);
        }
        return;
    }

    const auto& buf = audioProcessor.getCapturedBuffer();
    const auto* d = buf.getReadPointer (0);
    const float midY = (float) lane.getCentreY();
    const float h = (float) lane.getHeight() * 0.42f;
    g.setColour (isOutput ? juce::Colour (0xff49f59d) : juce::Colour (0xffb7d7d4));

    for (int x = 0; x < lane.getWidth(); ++x)
    {
        const int i0 = (int) ((double) x / lane.getWidth() * len);
        const int i1 = juce::jmin (len, (int) ((double) (x + 1) / lane.getWidth() * len) + 1);
        float pk = 0.0f;
        for (int i = i0; i < i1; ++i)
            pk = juce::jmax (pk, std::abs (d[i]));
        g.drawVerticalLine (lane.getX() + x, midY - pk * h, midY + pk * h);
    }

    const int sx = lane.getX() + (int) (audioProcessor.getSelStart() * lane.getWidth());
    const int ex = lane.getX() + (int) (audioProcessor.getSelEnd()   * lane.getWidth());
    g.setColour (juce::Colour (0x3349f59d));
    g.fillRect (sx, lane.getY() + 2, juce::jmax (4, ex - sx), lane.getHeight() - 4);
    g.setColour (juce::Colour (0xff6dffb4));
    g.drawRect (sx, lane.getY() + 2, juce::jmax (4, ex - sx), lane.getHeight() - 4, 1.5f);

    if (audioProcessor.isPlaying())
    {
        const int px = lane.getX() + (int) (audioProcessor.getPlayheadNorm() * lane.getWidth());
        g.setColour (juce::Colours::white);
        g.drawVerticalLine (px, (float) lane.getY(), (float) lane.getBottom());
    }
}

void VocalWeedChopAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // Dark purple-teal glass background
    juce::ColourGradient bg (juce::Colour (0xff141c24), 0.0f, 0.0f,
                             juce::Colour (0xff24132d), b.getWidth(), b.getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();

    g.setColour (juce::Colour (0xff38f2a2).withAlpha (0.45f));
    g.drawRoundedRectangle (b.reduced (6.0f), 18.0f, 2.0f);

    // Title
    g.setColour (juce::Colour (0xff6df5a8));
    g.setFont (juce::FontOptions (44.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("stickky", 34, 16, 260, 48, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff97f7c2));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("STUTTER", 132, 46, 120, 20, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff8ea5b2));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("STICKKY VOCAL CHOPPER ON THE GRID", 34, 68, 320, 18, juce::Justification::centredLeft);

    // Neon emblem placeholder
    const float cx = b.getCentreX();
    g.setColour (juce::Colour (0xffff4fd8).withAlpha (0.85f));
    g.drawEllipse (cx - 26.0f, 20.0f, 52.0f, 52.0f, 2.2f);
    g.setColour (juce::Colour (0xff58ff9a));
    g.fillEllipse (cx - 8.0f, 38.0f, 16.0f, 16.0f);

    // BPM + AUTO/MANUAL SYNC box
    g.setColour (juce::Colour (0xff0c141c));
    g.fillRoundedRectangle (bpmBoxBounds.toFloat(), 8.0f);
    g.setColour (juce::Colour (0xff35515e));
    g.drawRoundedRectangle (bpmBoxBounds.toFloat(), 8.0f, 1.2f);

    const bool autoSync = audioProcessor.isAutoSync();
    const double bpmVal = audioProcessor.getEffectiveBpm();
    const juce::String bpmStr = (autoSync && ! audioProcessor.isPlaying() && bpmVal <= 0.0)
                                ? "BPM: ---"
                                : "BPM: " + juce::String ((int) std::round (bpmVal));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (bpmStr, bpmBoxBounds, juce::Justification::centred);

    g.setColour (autoSync ? juce::Colour (0xff193b33) : juce::Colour (0xff2b1f38));
    g.fillRoundedRectangle (syncToggleBounds.toFloat(), 8.0f);
    g.setColour (autoSync ? juce::Colour (0xff58ff9a) : juce::Colour (0xffff6ee6));
    g.drawRoundedRectangle (syncToggleBounds.toFloat(), 8.0f, 1.2f);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (autoSync ? "SYNC: AUTO" : "SYNC: MANUAL", syncToggleBounds, juce::Justification::centred);

    // Waveform frame
    auto wfFrame = inputLaneBounds.getUnion (outputLaneBounds).getUnion (modeBtnBounds[0].getUnion (modeBtnBounds[2])).expanded (14, 12);
    g.setColour (juce::Colour (0xff091319).withAlpha (0.92f));
    g.fillRoundedRectangle (wfFrame.toFloat(), 14.0f);
    g.setColour (juce::Colour (0xff4de8a4).withAlpha (0.55f));
    g.drawRoundedRectangle (wfFrame.toFloat(), 14.0f, 1.5f);

    g.setColour (juce::Colour (0xff97b2bc));
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("INPUT",  inputLaneBounds.getX() + 6,  inputLaneBounds.getY() - 16, 80, 16, juce::Justification::left);
    g.drawText ("OUTPUT", outputLaneBounds.getX() + 6, outputLaneBounds.getY() - 16, 80, 16, juce::Justification::left);
    g.drawText ("SLIDE A WORD - DRAG TO YOUR DAW", wfFrame.getX(), wfFrame.getY() + 4, wfFrame.getWidth(), 16, juce::Justification::centred);

    drawWaveformLane (g, inputLaneBounds, false);
    drawWaveformLane (g, outputLaneBounds, true);

    static const char* modeLabels[3] = { "USE ONLY", "WITH BEAT", "BEFORE / AFTER" };
    for (int i = 0; i < 3; ++i)
    {
        const bool active = (audioProcessor.getChopMode() == i);
        g.setColour (active ? juce::Colour (0xff275443) : juce::Colour (0xff122029));
        g.fillRoundedRectangle (modeBtnBounds[i].toFloat(), 12.0f);
        g.setColour (active ? juce::Colour (0xff58ff9a) : juce::Colour (0xff435866));
        g.drawRoundedRectangle (modeBtnBounds[i].toFloat(), 12.0f, 1.2f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText (modeLabels[i], modeBtnBounds[i], juce::Justification::centred);
    }

    // Transport buttons
    const bool rec = audioProcessor.isRecording();
    g.setColour (rec ? juce::Colour (0xffff4d6d) : juce::Colour (0xff6ef7b5));
    g.fillRoundedRectangle (captureBtnBounds.toFloat(), 10.0f);
    g.setColour (juce::Colour (0xff0b1419));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (rec ? "● RECORDING..." : "● CAPTURE", captureBtnBounds, juce::Justification::centred);

    g.setColour (juce::Colour (0xff283542));
    g.fillRoundedRectangle (stopBtnBounds.toFloat(), 10.0f);
    g.setColour (juce::Colours::white);
    g.drawText ("■ STOP", stopBtnBounds, juce::Justification::centred);

    g.setColour (juce::Colour (0xff1f2733));
    g.fillRoundedRectangle (dragDawBtnBounds.toFloat(), 10.0f);
    g.setColour (juce::Colour (0xff667887));
    g.drawRoundedRectangle (dragDawBtnBounds.toFloat(), 10.0f, 1.2f);
    g.setColour (audioProcessor.hasCapturedAudio() ? juce::Colour (0xff7dffb0) : juce::Colour (0xff9aaab5));
    g.drawText ("↓ DRAG TO DAW", dragDawBtnBounds, juce::Justification::centred);

    // STUTTER section
    g.setColour (juce::Colour (0xff49f59d));
    g.drawHorizontalLine (repeatsBoxBounds.getY() - 34, 24.0f, (float) getWidth() - 24.0f);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("STUTTER", 24, repeatsBoxBounds.getY() - 52, 120, 18, juce::Justification::left);

    auto drawSelector = [&] (juce::Rectangle<int> box, const juce::String& title, const juce::String& val)
    {
        g.setColour (juce::Colour (0xff9ab3b0));
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText (title, box.getX(), box.getY() - 20, box.getWidth(), 18, juce::Justification::centred);
        g.setColour (juce::Colour (0xff0e161f));
        g.fillRoundedRectangle (box.toFloat(), 8.0f);
        g.setColour (juce::Colour (0xff415666));
        g.drawRoundedRectangle (box.toFloat(), 8.0f, 1.2f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (val, box, juce::Justification::centred);
    };
    drawSelector (repeatsBoxBounds, "REPEATS", juce::String (audioProcessor.getRepeats()));
    drawSelector (rateBoxBounds, "RATE", "1/" + juce::String (audioProcessor.getRateDenominator()));

    drawKnob (g, fadeInKnobBounds, "FADE IN",
              juce::String ((int) std::round (audioProcessor.getFadeIn() * 100.0f)) + " %",
              audioProcessor.getFadeIn(), false);

    const float panVal = audioProcessor.getPan();
    const juce::String panTxt = std::abs (panVal) < 0.04f ? "CENTER"
                              : (panVal < 0.0f ? juce::String ((int) std::round (-panVal * 100.0f)) + "% L"
                                               : juce::String ((int) std::round (panVal * 100.0f)) + "% R");
    drawKnob (g, panKnobBounds, "PAN", panTxt, (panVal + 1.0f) * 0.5f, true);

    // Amount slider
    g.setColour (juce::Colour (0xff9ab3b0));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("STUTTER AMOUNT / LENGTH", amountSliderBounds.getX() - 20, amountSliderBounds.getY() - 28,
                amountSliderBounds.getWidth() + 40, 24, juce::Justification::centred);
    g.setColour (juce::Colour (0xff263540));
    g.fillRoundedRectangle (amountSliderBounds.toFloat(), 4.0f);
    const float amt = audioProcessor.getStutterAmount();
    const float thumbX = amountSliderBounds.getX() + amt * amountSliderBounds.getWidth();
    g.setColour (juce::Colour (0xff58ff9a));
    g.fillRoundedRectangle ((float) amountSliderBounds.getX(), (float) amountSliderBounds.getY(),
                            juce::jmax (8.0f, thumbX - amountSliderBounds.getX()), (float) amountSliderBounds.getHeight(), 4.0f);
    g.setColour (juce::Colours::white);
    g.fillRoundedRectangle (thumbX - 6.0f, (float) amountSliderBounds.getY() - 6.0f, 12.0f, (float) amountSliderBounds.getHeight() + 12.0f, 4.0f);

    // EFFECTS rack
    g.setColour (juce::Colour (0xff49f59d));
    g.drawHorizontalLine (phoneRect.card.getY() - 16, 24.0f, (float) getWidth() - 24.0f);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("EFFECTS", 24, phoneRect.card.getY() - 34, 120, 18, juce::Justification::left);

    auto drawFxCard = [&] (const FxCardRects& fx, const juce::String& name,
                           VocalWeedChopAudioProcessor::FxState& st,
                           const juce::String& l1, const juce::String& l2, bool twoKnobs)
    {
        const bool on = st.enabled.load();
        g.setColour (juce::Colour (0xff121b24));
        g.fillRoundedRectangle (fx.card.toFloat(), 12.0f);
        g.setColour (on ? juce::Colour (0xff4df59d) : juce::Colour (0xff3c4c59));
        g.drawRoundedRectangle (fx.card.toFloat(), 12.0f, on ? 1.8f : 1.2f);

        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (name, fx.card.getX() + 14, fx.card.getY() + 10, 140, 22, juce::Justification::left);
        drawTogglePill (g, fx.toggle, on);

        const float v1 = st.p1.load();
        const float v2 = st.p2.load();
        drawKnob (g, fx.knob1, l1, juce::String ((int) std::round (v1 * 100.0f)) + " %", v1, false);
        if (twoKnobs)
            drawKnob (g, fx.knob2, l2, juce::String ((int) std::round (v2 * 100.0f)) + " %", v2, false);
    };

    drawFxCard (phoneRect,   "PHONE",     audioProcessor.phoneFx,    "TONE",       "MIX",   true);
    drawFxCard (chorusRect,  "CHORUS",    audioProcessor.chorusFx,   "DEPTH",      "MIX",   true);
    drawFxCard (reverseRect, "REVERSE",   audioProcessor.reverseFx,  "LENGTH",     "LEVEL", true);
    drawFxCard (tapeRect,    "TAPE STOP", audioProcessor.tapeStopFx, "SPEED-DIVE", "",      false);
}

void VocalWeedChopAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto pt = e.getPosition();
    dragStartX = (float) e.x;
    dragStartY = (float) e.y;

    if (syncToggleBounds.contains (pt))
    {
        audioProcessor.setAutoSync (! audioProcessor.isAutoSync());
        repaint();
        return;
    }
    if (bpmBoxBounds.contains (pt))
    {
        audioProcessor.setAutoSync (false);
        dragTarget = DragTarget::Bpm;
        dragStartVal = audioProcessor.getManualBpm();
        return;
    }

    for (int i = 0; i < 3; ++i)
        if (modeBtnBounds[i].contains (pt)) { audioProcessor.setChopMode (i); repaint(); return; }

    if (captureBtnBounds.contains (pt)) { audioProcessor.setRecording (! audioProcessor.isRecording()); repaint(); return; }
    if (stopBtnBounds.contains (pt))    { audioProcessor.stopAll(); repaint(); return; }
    if (dragDawBtnBounds.contains (pt))
    {
        auto file = audioProcessor.exportCaptureToTempWav();
        if (file.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
        return;
    }

    if (repeatsBoxBounds.contains (pt)) { audioProcessor.setRepeats (audioProcessor.getRepeats() % 16 + 1); repaint(); return; }
    if (rateBoxBounds.contains (pt))    { audioProcessor.setRateIndex ((audioProcessor.getRateIndex() + 1) % 6); repaint(); return; }

    if (fadeInKnobBounds.contains (pt)) { dragTarget = DragTarget::FadeIn; dragStartVal = audioProcessor.getFadeIn(); return; }
    if (panKnobBounds.contains (pt))    { dragTarget = DragTarget::Pan;    dragStartVal = audioProcessor.getPan(); return; }
    if (amountSliderBounds.contains (pt))
    {
        dragTarget = DragTarget::Amount;
        audioProcessor.setStutterAmount ((float) (e.x - amountSliderBounds.getX()) / (float) amountSliderBounds.getWidth());
        repaint();
        return;
    }

    auto checkFx = [&] (const FxCardRects& fx, VocalWeedChopAudioProcessor::FxState& st,
                        DragTarget t1, DragTarget t2, bool twoKnobs) -> bool
    {
        if (fx.toggle.contains (pt)) { st.enabled.store (! st.enabled.load()); repaint(); return true; }
        if (fx.knob1.contains (pt))  { dragTarget = t1; dragStartVal = st.p1.load(); return true; }
        if (twoKnobs && fx.knob2.contains (pt)) { dragTarget = t2; dragStartVal = st.p2.load(); return true; }
        return false;
    };

    if (checkFx (phoneRect,   audioProcessor.phoneFx,    DragTarget::PhoneTone,   DragTarget::PhoneMix, true)) return;
    if (checkFx (chorusRect,  audioProcessor.chorusFx,   DragTarget::ChorusDepth, DragTarget::ChorusMix, true)) return;
    if (checkFx (reverseRect, audioProcessor.reverseFx,  DragTarget::RevLen,      DragTarget::RevLvl, true)) return;
    if (checkFx (tapeRect,    audioProcessor.tapeStopFx, DragTarget::TapeDive,    DragTarget::TapeDive, false)) return;

    if (inputLaneBounds.contains (pt) || outputLaneBounds.contains (pt))
    {
        const auto lane = inputLaneBounds.contains (pt) ? inputLaneBounds : outputLaneBounds;
        selAnchor = juce::jlimit (0.0, 1.0, (double) (e.x - lane.getX()) / (double) lane.getWidth());
        audioProcessor.setSelection (selAnchor, selAnchor + 0.15);
        dragTarget = DragTarget::Selection;
        repaint();
    }
}

void VocalWeedChopAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    const float dy = dragStartY - (float) e.y;
    switch (dragTarget)
    {
        case DragTarget::Bpm:         audioProcessor.setManualBpm (dragStartVal + dy * 0.6); break;
        case DragTarget::FadeIn:      audioProcessor.setFadeIn ((float) dragStartVal + dy * 0.005f); break;
        case DragTarget::Pan:         audioProcessor.setPan ((float) dragStartVal + dy * 0.008f); break;
        case DragTarget::Amount:      audioProcessor.setStutterAmount ((float) (e.x - amountSliderBounds.getX()) / (float) amountSliderBounds.getWidth()); break;
        case DragTarget::PhoneTone:   audioProcessor.phoneFx.p1.store (juce::jlimit (0.0f, 1.0f, (float) dragStartVal + dy * 0.005f)); break;
        case DragTarget::PhoneMix:    audioProcessor.phoneFx.p2.store (juce::jlimit (0.0f, 1.0f, (float) dragStartVal + dy * 0.005f)); break;
        case DragTarget::ChorusDepth: audioProcessor.chorusFx.p1.store (juce::jlimit (0.0f, 1.0f, (float) dragStartVal + dy * 0.005f)); break;
        case DragTarget::ChorusMix:   audioProcessor.chorusFx.p2.store (juce::jlimit (0.0f, 1.0f, (float) dragStartVal + dy * 0.005f)); break;
        case DragTarget::RevLen:      audioProcessor.reverseFx.p1.store (juce::jlimit (0.0f, 1.0f, (float) dragStartVal + dy * 0.005f)); break;
        case DragTarget::RevLvl:      audioProcessor.reverseFx.p2.store (juce::jlimit (0.0f, 1.0f, (float) dragStartVal + dy * 0.005f)); break;
        case DragTarget::TapeDive:    audioProcessor.tapeStopFx.p1.store (juce::jlimit (0.0f, 1.0f, (float) dragStartVal + dy * 0.005f));
                                      audioProcessor.tapeStopFx.p2.store (audioProcessor.tapeStopFx.p1.load() > 0.01f ? 1.0f : 0.0f); break;
        case DragTarget::Selection:
        {
            const double cur = juce::jlimit (0.0, 1.0, (double) (e.x - inputLaneBounds.getX()) / (double) inputLaneBounds.getWidth());
            audioProcessor.setSelection (selAnchor, cur);
            break;
        }
        default: break;
    }
    repaint();
}

void VocalWeedChopAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    dragTarget = DragTarget::None;
}

void VocalWeedChopAudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const auto pt = e.getPosition();
    const int step = wheel.deltaY > 0.0f ? 1 : -1;
    if (bpmBoxBounds.contains (pt))
    {
        audioProcessor.setAutoSync (false);
        audioProcessor.setManualBpm (audioProcessor.getManualBpm() + step);
        repaint();
    }
    else if (repeatsBoxBounds.contains (pt))
    {
        audioProcessor.setRepeats (audioProcessor.getRepeats() + step);
        repaint();
    }
    else if (rateBoxBounds.contains (pt))
    {
        audioProcessor.setRateIndex (audioProcessor.getRateIndex() + step);
        repaint();
    }
}
