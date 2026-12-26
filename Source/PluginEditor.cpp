#include "PluginEditor.h"
#include <cmath>
VocalWeedChopAudioProcessorEditor::VocalWeedChopAudioProcessorEditor (VocalWeedChopAudioProcessor& p) : AudioProcessorEditor (&p), audioProcessor (p) { setSize (920, 580); startTimerHz (30); }
void VocalWeedChopAudioProcessorEditor::timerCallback() {
    const float target = audioProcessor.isPlaying() ? juce::jlimit (0.1f, 1.0f, (audioProcessor.getOutputLufsApprox() + 45.0f) / 45.0f) : 0.05f;
    smoothEnergy += (target - smoothEnergy) * 0.25f; repaint();
}
void VocalWeedChopAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced (14), rightCol = area.removeFromRight (255).reduced (6, 0);
    leafBayBounds = rightCol.removeFromTop (155).reduced (4); rightCol.removeFromTop (8);
    auto bottomHw = rightCol.removeFromBottom (66); const int hwW = bottomHw.getWidth() / 3;
    stutterBtnBounds = bottomHw.removeFromLeft (hwW).reduced (3); reverseBtnBounds = bottomHw.removeFromLeft (hwW).reduced (3); powerBtnBounds = bottomHw.reduced (3);
    dialBounds = rightCol.reduced (6); crtBounds = area.reduced (6);
    auto inner = crtBounds.reduced (26, 24), topBar = inner.removeFromTop (30);
    recPillBounds = topBar.removeFromLeft (86).reduced (2); playPillBounds = topBar.removeFromLeft (86).reduced (2); undoPillBounds = topBar.removeFromRight (74).reduced (2);
    inner.removeFromTop (10); auto midRow = inner.removeFromTop (185); midRow.removeFromLeft (180); midRow.removeFromTop (56); waveBounds = midRow.removeFromTop (96);
    inner.removeFromTop (16); auto gridArea = inner.removeFromTop (116); const int cw = gridArea.getWidth() / 6, rh = gridArea.getHeight() / 2;
    for (int r = 0; r < 2; ++r) for (int c = 0; c < 6; ++c) padBounds[r * 6 + c] = juce::Rectangle<int> (gridArea.getX() + c * cw, gridArea.getY() + r * rh, cw, rh).reduced (4);
}
juce::Path VocalWeedChopAudioProcessorEditor::makeWeedLeafPath (float cx, float cy, float s) {
    juce::Path p;
    const float anglesDeg[7] = { -90.0f, -55.0f, -125.0f, -25.0f, -155.0f, 5.0f, -175.0f };
    const float lengths[7] = { 1.00f, 0.84f, 0.84f, 0.62f, 0.62f, 0.40f, 0.40f };
    for (int i = 0; i < 7; ++i) {
        const float rad = juce::degreesToRadians (anglesDeg[i]), len = s * lengths[i], perp = rad + juce::MathConstants<float>::halfPi, w = s * 0.14f * lengths[i];
        juce::Path leaflet;
        leaflet.startNewSubPath (cx, cy);
        leaflet.quadraticTo (cx + std::cos (rad) * len * 0.52f + std::cos (perp) * w, cy + std::sin (rad) * len * 0.52f + std::sin (perp) * w, cx + std::cos (rad) * len, cy + std::sin (rad) * len);
        leaflet.quadraticTo (cx + std::cos (rad) * len * 0.52f - std::cos (perp) * w, cy + std::sin (rad) * len * 0.52f - std::sin (perp) * w, cx, cy);
        p.addPath (leaflet);
    }
    p.addRectangle (cx - s * 0.03f, cy, s * 0.06f, s * 0.25f);
    return p;
}
void VocalWeedChopAudioProcessorEditor::drawTransparentShell (juce::Graphics& g) {
    g.fillAll (juce::Colour (0xffcfd5dc)); g.setColour (juce::Colour (0xff9aa4b0));
    for (int y = 24; y < getHeight(); y += 44) g.drawHorizontalLine (y, 8.0f, (float) getWidth() - 8.0f);
    g.setColour (juce::Colours::white.withAlpha (0.55f)); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (3.0f), 18.0f, 3.0f);
    g.setColour (juce::Colour (0xffe3e7ec)); g.fillRoundedRectangle (14.0f, 4.0f, 220.0f, 22.0f, 4.0f);
    g.setColour (juce::Colour (0xff20252b)); g.setFont (juce::FontOptions (12.0f, juce::Font::bold)); g.drawText ("vocal weed chop", 24, 5, 200, 20, juce::Justification::centredLeft);
}
void VocalWeedChopAudioProcessorEditor::drawCrtScreen (juce::Graphics& g, juce::Rectangle<int> crt) {
    g.setColour (juce::Colour (0xffbcc4ce)); g.fillRoundedRectangle (crt.toFloat().expanded (8.0f), 32.0f);
    juce::ColourGradient pinkGrad (juce::Colour (0xffff38c8), (float) crt.getCentreX(), (float) crt.getY(), juce::Colour (0xffd4149f), (float) crt.getCentreX(), (float) crt.getBottom(), false);
    g.setGradientFill (pinkGrad); g.fillRoundedRectangle (crt.toFloat(), 26.0f);
    auto drawPill = [&] (juce::Rectangle<int> r, const juce::String& t, bool lit) {
        g.setColour (lit ? juce::Colours::white : juce::Colour (0xff260722)); g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (lit ? juce::Colour (0xffd4149f) : juce::Colours::white); g.setFont (juce::FontOptions (11.0f, juce::Font::bold)); g.drawText (t, r, juce::Justification::centred);
    };
    drawPill (recPillBounds, audioProcessor.isRecording() ? "RECING" : "CAPTURE", audioProcessor.isRecording());
    drawPill (playPillBounds, audioProcessor.isPlaying() ? "STOP" : "PLAY", audioProcessor.isPlaying());
    drawPill (undoPillBounds, "UNDO", false);
    juce::Rectangle<int> leafBox (crt.getX() + 26, crt.getY() + 66, 168, 185);
    g.setColour (juce::Colour (0xff2b0827).withAlpha (0.85f)); g.fillRoundedRectangle (leafBox.toFloat(), 10.0f);
    drawPixelWeedLeaf (g, leafBox.reduced (10), smoothEnergy);
    g.setColour (juce::Colour (0xff1a0518)); g.fillRoundedRectangle (waveBounds.toFloat(), 8.0f);
    const auto& buf = audioProcessor.getCapturedBuffer(); const int len = audioProcessor.getCapturedLength();
    if (len > 0) {
        const float midY = (float) waveBounds.getCentreY(), halfH = (float) waveBounds.getHeight() * 0.44f; const float* d = buf.getReadPointer (0);
        g.setColour (juce::Colour (0xffff7ce5));
        for (int x = 0; x < waveBounds.getWidth(); ++x) {
            const int s0 = (int) ((double) x / waveBounds.getWidth() * len), s1 = (int) ((double) (x + 1) / waveBounds.getWidth() * len);
            float peak = 0.0f; for (int i = s0; i < juce::jmin (s1 + 1, len); ++i) peak = juce::jmax (peak, std::abs (d[i]));
            g.drawVerticalLine (waveBounds.getX() + x, midY - peak * halfH, midY + peak * halfH);
        }
    }
    const int sx = waveBounds.getX() + (int) (selStart * waveBounds.getWidth()), ex = waveBounds.getX() + (int) (selEnd * waveBounds.getWidth());
    g.setColour (juce::Colour (0x5558ff6a)); g.fillRect (sx, waveBounds.getY(), juce::jmax (3, ex - sx), waveBounds.getHeight());
    static const char* padNames[12] = { "STUTTER", "REVERSE", "CHOP", "REV STUT", "GATE", "TAPE STOP", "1/4 STUT", "1/8 STUT", "1/16 STUT", "1/32 STUT", "FLIP", "CLEAR" };
    for (int i = 0; i < 12; ++i) {
        const auto r = padBounds[i].toFloat();
        g.setColour (i == activePad ? juce::Colours::white.withAlpha (0.28f) : juce::Colour (0xff2b0827).withAlpha (0.55f)); g.fillRoundedRectangle (r, 8.0f);
        g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (11.0f, juce::Font::bold)); g.drawText (padNames[i], padBounds[i], juce::Justification::centred);
    }
}
void VocalWeedChopAudioProcessorEditor::drawPixelWeedLeaf (juce::Graphics& g, juce::Rectangle<int> box, float energy) {
    const int cell = 7;
    auto leaf = makeWeedLeafPath ((float) (box.getWidth() / 2), (float) (box.getHeight() / 2) + 18.0f, juce::jmin (box.getWidth(), box.getHeight()) * 0.44f);
    for (int r = 0; r < box.getHeight() / cell; ++r) for (int c = 0; c < box.getWidth() / cell; ++c)
        if (leaf.contains ((float) (c * cell + cell / 2), (float) (r * cell + cell / 2))) {
            g.setColour (juce::Colour (0xffff66e0).withAlpha (juce::jlimit (0.4f, 1.0f, 0.55f + energy * 0.45f)));
            g.fillRect (box.getX() + c * cell, box.getY() + r * cell, cell - 1, cell - 1);
        }
}
void VocalWeedChopAudioProcessorEditor::drawGreenLeafBay (juce::Graphics& g, juce::Rectangle<int> bay, float energy) {
    g.setColour (juce::Colour (0xffdce3ea)); g.fillRoundedRectangle (bay.toFloat(), 10.0f);
    auto leaf = makeWeedLeafPath ((float) bay.getCentreX(), (float) bay.getCentreY() + 26.0f, juce::jmin (bay.getWidth(), bay.getHeight()) * (0.42f + energy * 0.05f));
    g.setColour (juce::Colour (0xff27b843)); g.fillPath (leaf);
}
void VocalWeedChopAudioProcessorEditor::drawRotaryDial (juce::Graphics& g, juce::Rectangle<int> area) {
    g.setColour (juce::Colour (0xffd5dbe2)); g.fillRoundedRectangle (area.toFloat(), 12.0f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.34f, cx = (float) area.getCentreX(), cy = (float) area.getCentreY() + 6.0f;
    g.setColour (juce::Colour (0xff7c8590)); g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    const float ang = juce::degreesToRadians (-135.0f + ((audioProcessor.getSpeedDial() - 1.0f) / 9.0f) * 270.0f);
    g.setColour (juce::Colour (0xff14181c)); g.drawLine (cx, cy, cx + std::sin (ang) * (radius * 0.85f), cy - std::cos (ang) * (radius * 0.85f), 4.0f);
}
void VocalWeedChopAudioProcessorEditor::drawHardwareButton (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& label, bool active, juce::Colour accent) {
    g.setColour (active ? accent : juce::Colour (0xffcfd5dc)); g.fillRoundedRectangle (r.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff2b3137)); g.drawRoundedRectangle (r.toFloat(), 6.0f, 2.0f);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold)); g.drawText (label, r, juce::Justification::centred);
}
void VocalWeedChopAudioProcessorEditor::paint (juce::Graphics& g) {
    drawTransparentShell (g); drawCrtScreen (g, crtBounds); drawGreenLeafBay (g, leafBayBounds, smoothEnergy); drawRotaryDial (g, dialBounds);
    drawHardwareButton (g, stutterBtnBounds, "STUTTER", false, juce::Colour (0xffff38c8));
    drawHardwareButton (g, reverseBtnBounds, "REVERSE", false, juce::Colour (0xffff38c8));
    drawHardwareButton (g, powerBtnBounds, "POWER", audioProcessor.isPowered(), juce::Colour (0xff58ff6a));
}
void VocalWeedChopAudioProcessorEditor::mouseDown (const juce::MouseEvent& e) {
    const auto pt = e.getPosition();
    if (powerBtnBounds.contains (pt)) { audioProcessor.setPowered (! audioProcessor.isPowered()); repaint(); return; }
    if (recPillBounds.contains (pt)) { audioProcessor.setRecording (! audioProcessor.isRecording()); repaint(); return; }
    if (playPillBounds.contains (pt)) { audioProcessor.setPlaying (! audioProcessor.isPlaying()); repaint(); return; }
    if (undoPillBounds.contains (pt)) { audioProcessor.undoLast(); repaint(); return; }
    if (stutterBtnBounds.contains (pt)) { audioProcessor.applyStutter (selStart, selEnd, audioProcessor.getDivisionFromDial(), false); return; }
    if (reverseBtnBounds.contains (pt)) { audioProcessor.applyReverse (selStart, selEnd); return; }
    for (int i = 0; i < 12; ++i) if (padBounds[i].contains (pt)) {
        activePad = i;
        switch (i) {
            case 0: audioProcessor.applyStutter (selStart, selEnd, audioProcessor.getDivisionFromDial(), false); break;
            case 1: audioProcessor.applyReverse (selStart, selEnd); break;
            case 2: audioProcessor.applyStutter (selStart, selEnd, 8, false); break;
            case 3: audioProcessor.applyStutter (selStart, selEnd, audioProcessor.getDivisionFromDial(), true); break;
            case 4: audioProcessor.applyGate (selStart, selEnd, audioProcessor.getDivisionFromDial()); break;
            case 5: audioProcessor.applyTapeStop (selStart, selEnd); break;
            case 6: audioProcessor.applyStutter (selStart, selEnd, 4, false); break;
            case 7: audioProcessor.applyStutter (selStart, selEnd, 8, false); break;
            case 8: audioProcessor.applyStutter (selStart, selEnd, 16, false); break;
            case 9: audioProcessor.applyStutter (selStart, selEnd, 32, false); break;
            case 10: audioProcessor.applyStutter (selStart, selEnd, 16, true); break;
            case 11: audioProcessor.clearBuffer(); break;
        }
        repaint(); return;
    }
    if (dialBounds.contains (pt)) { draggingDial = true; dialDragStartY = (float) e.y; dialDragStartVal = audioProcessor.getSpeedDial(); return; }
    if (waveBounds.contains (pt)) { draggingWave = true; dragAnchor = juce::jlimit (0.0, 1.0, (double) (e.x - waveBounds.getX()) / (double) waveBounds.getWidth()); selStart = selEnd = dragAnchor; repaint(); }
}
void VocalWeedChopAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e) {
    if (draggingDial) { audioProcessor.setSpeedDial (dialDragStartVal + (dialDragStartY - (float) e.y) * 0.06f); repaint(); return; }
    if (draggingWave) { const double cur = juce::jlimit (0.0, 1.0, (double) (e.x - waveBounds.getX()) / (double) waveBounds.getWidth()); selStart = juce::jmin (dragAnchor, cur); selEnd = juce::jmax (dragAnchor, cur); repaint(); }
}
void VocalWeedChopAudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) {
    if (dialBounds.contains (e.getPosition())) { audioProcessor.setSpeedDial (audioProcessor.getSpeedDial() + wheel.deltaY * 2.0f); repaint(); }
}
