#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class VocalWeedChopAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          public juce::Timer
{
public:
    explicit VocalWeedChopAudioProcessorEditor (VocalWeedChopAudioProcessor&);
    ~VocalWeedChopAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    VocalWeedChopAudioProcessor& audioProcessor;

    // Layout rects
    juce::Rectangle<int> bpmBoxBounds, syncToggleBounds;
    juce::Rectangle<int> inputLaneBounds, outputLaneBounds;
    juce::Rectangle<int> modeBtnBounds[3];
    juce::Rectangle<int> captureBtnBounds, stopBtnBounds, dragDawBtnBounds;
    juce::Rectangle<int> repeatsBoxBounds, rateBoxBounds;
    juce::Rectangle<int> fadeInKnobBounds, panKnobBounds, amountSliderBounds;

    struct FxCardRects
    {
        juce::Rectangle<int> card;
        juce::Rectangle<int> toggle;
        juce::Rectangle<int> knob1;
        juce::Rectangle<int> knob2;
    };
    FxCardRects phoneRect, chorusRect, reverseRect, tapeRect;

    // Drag state
    enum class DragTarget { None, Bpm, Selection, FadeIn, Pan, Amount, PhoneTone, PhoneMix, ChorusDepth, ChorusMix, RevLen, RevLvl, TapeDive };
    DragTarget dragTarget = DragTarget::None;
    float dragStartY = 0.0f;
    float dragStartX = 0.0f;
    double dragStartVal = 0.0;
    double selAnchor = 0.25;

    void drawKnob (juce::Graphics&, juce::Rectangle<int>, const juce::String& label,
                   const juce::String& valueText, float norm01, bool bipolar = false);
    void drawTogglePill (juce::Graphics&, juce::Rectangle<int>, bool on);
    void drawWaveformLane (juce::Graphics&, juce::Rectangle<int>, bool isOutput);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalWeedChopAudioProcessorEditor)
};
