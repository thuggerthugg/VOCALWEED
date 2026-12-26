#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
class VocalWeedChopAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit VocalWeedChopAudioProcessorEditor (VocalWeedChopAudioProcessor&);
    ~VocalWeedChopAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void timerCallback() override;
    void drawTransparentShell (juce::Graphics&);
    void drawCrtScreen (juce::Graphics&, juce::Rectangle<int> crt);
    void drawPixelWeedLeaf (juce::Graphics&, juce::Rectangle<int> box, float energy);
    void drawGreenLeafBay (juce::Graphics&, juce::Rectangle<int> bay, float energy);
    void drawRotaryDial (juce::Graphics&, juce::Rectangle<int> area);
    void drawHardwareButton (juce::Graphics&, juce::Rectangle<int> r, const juce::String& label, bool active, juce::Colour accent);
    static juce::Path makeWeedLeafPath (float cx, float cy, float scale);
    VocalWeedChopAudioProcessor& audioProcessor;
    juce::Rectangle<int> crtBounds, waveBounds, leafBayBounds, dialBounds, stutterBtnBounds, reverseBtnBounds, powerBtnBounds, padBounds[12], recPillBounds, playPillBounds, undoPillBounds;
    double selStart = 0.25, selEnd = 0.65, dragAnchor = 0.0;
    bool draggingWave = false, draggingDial = false;
    float dialDragStartY = 0.0f, dialDragStartVal = 5.0f, smoothEnergy = 0.0f;
    int activePad = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalWeedChopAudioProcessorEditor)
};
