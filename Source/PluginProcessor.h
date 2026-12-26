#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <vector>

class VocalWeedChopAudioProcessor : public juce::AudioProcessor
{
public:
    VocalWeedChopAudioProcessor();
    ~VocalWeedChopAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Stickky Stutter"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Transport & buffer
    void setRecording (bool shouldRecord);
    bool isRecording() const noexcept { return recording.load(); }
    void setPlaying (bool shouldPlay);
    bool isPlaying() const noexcept { return playing.load(); }
    void stopAll();
    void clearCapture();
    bool hasCapturedAudio() const noexcept { return capturedLength.load() > 0; }

    const juce::AudioBuffer<float>& getCapturedBuffer() const noexcept { return captureBuffer; }
    int getCapturedLength() const noexcept { return capturedLength.load(); }
    double getPlayheadNorm() const noexcept;
    float getOutputEnergy() const noexcept { return outputEnergy.load(); }

    // BPM Sync (Auto = Host, Manual = User BPM)
    void setAutoSync (bool enabled) noexcept { autoSync.store (enabled); }
    bool isAutoSync() const noexcept { return autoSync.load(); }
    void setManualBpm (double bpm) noexcept { manualBpm.store (juce::jlimit (40.0, 300.0, bpm)); }
    double getManualBpm() const noexcept { return manualBpm.load(); }
    double getEffectiveBpm() const noexcept { return effectiveBpm.load(); }

    // Selection & mode (0 = USE ONLY, 1 = WITH BEAT, 2 = BEFORE / AFTER)
    void setSelection (double startNorm, double endNorm);
    double getSelStart() const noexcept { return selStartNorm.load(); }
    double getSelEnd() const noexcept { return selEndNorm.load(); }
    void setChopMode (int mode) noexcept { chopMode.store (juce::jlimit (0, 2, mode)); }
    int getChopMode() const noexcept { return chopMode.load(); }

    // Stutter params
    void setRepeats (int r) noexcept { repeats.store (juce::jlimit (1, 32, r)); }
    int getRepeats() const noexcept { return repeats.load(); }
    void setRateIndex (int idx) noexcept { rateIndex.store (juce::jlimit (0, 5, idx)); } // 1/4, 1/8, 1/16, 1/32, 1/64, 1/2
    int getRateIndex() const noexcept { return rateIndex.load(); }
    int getRateDenominator() const noexcept;
    void setFadeIn (float v) noexcept { fadeIn.store (juce::jlimit (0.0f, 1.0f, v)); }
    float getFadeIn() const noexcept { return fadeIn.load(); }
    void setPan (float v) noexcept { pan.store (juce::jlimit (-1.0f, 1.0f, v)); }
    float getPan() const noexcept { return pan.load(); }
    void setStutterAmount (float v) noexcept { stutterAmount.store (juce::jlimit (0.0f, 1.0f, v)); }
    float getStutterAmount() const noexcept { return stutterAmount.load(); }

    // Effects
    struct FxState
    {
        std::atomic<bool> enabled { false };
        std::atomic<float> p1 { 0.5f }; // Tone / Depth / Length
        std::atomic<float> p2 { 0.0f }; // Mix / Level
    };
    FxState phoneFx, chorusFx, reverseFx, tapeStopFx;

    // Export for DRAG TO DAW
    juce::File exportCaptureToTempWav();

private:
    double currentSampleRate = 44100.0;

    juce::AudioBuffer<float> captureBuffer;
    std::vector<float> captureWriteL, captureWriteR;
    std::atomic<int> capturedLength { 0 };
    std::atomic<bool> recording { false };
    std::atomic<bool> playing { false };
    std::atomic<bool> pendingFinalizeCapture { false };

    std::atomic<bool> autoSync { true };
    std::atomic<double> manualBpm { 142.0 };
    std::atomic<double> effectiveBpm { 142.0 };

    std::atomic<double> selStartNorm { 0.25 };
    std::atomic<double> selEndNorm { 0.50 };
    std::atomic<int> chopMode { 0 };

    std::atomic<int> repeats { 4 };
    std::atomic<int> rateIndex { 0 };
    std::atomic<float> fadeIn { 0.0f };
    std::atomic<float> pan { 0.0f };
    std::atomic<float> stutterAmount { 0.0f };

    // Playback & stutter state
    double playPosSamples = 0.0;
    double stutterPhaseSamples = 0.0;
    int stutterRepeatCount = 0;
    double tapeStopSpeed = 1.0;
    std::atomic<float> outputEnergy { 0.0f };

    // DSP states
    juce::dsp::StateVariableTPTFilter<float> phoneBpL, phoneBpR;
    juce::AudioBuffer<float> chorusDelayBuf;
    int chorusWriteIdx = 0;
    double chorusLfoPhase = 0.0;

    juce::AudioBuffer<float> revTailBuf;
    int revWriteIdx = 0;
    int revReadCounter = 0;

    void finalizeCaptureOnMessageOrAudio();
    double getStepSamples (double bpm) const noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalWeedChopAudioProcessor)
};
