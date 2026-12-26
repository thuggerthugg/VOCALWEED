#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>
class VocalWeedChopAudioProcessor : public juce::AudioProcessor {
public:
    VocalWeedChopAudioProcessor();
    ~VocalWeedChopAudioProcessor() override = default;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    void setPowered (bool on) { powered.store (on); }
    bool isPowered() const { return powered.load(); }
    void setRecording (bool shouldRecord);
    bool isRecording() const { return recording.load(); }
    void setPlaying (bool shouldPlay);
    bool isPlaying() const { return playing.load(); }
    void clearBuffer();
    void applyReverse (double startNorm, double endNorm);
    void applyStutter (double startNorm, double endNorm, int division, bool alsoReverse);
    void applyTapeStop (double startNorm, double endNorm);
    void applyGate (double startNorm, double endNorm, int division);
    void undoLast();
    void setSpeedDial (float v) { speedDial.store (juce::jlimit (1.0f, 10.0f, v)); }
    float getSpeedDial() const { return speedDial.load(); }
    int getDivisionFromDial() const;
    const juce::AudioBuffer<float>& getCapturedBuffer() const { return captureBuffer; }
    int getCapturedLength() const { return capturedSamples; }
    double getHostBpm() const { return hostBpm.load(); }
    float getInputDb() const { return inputDb.load(); }
    float getOutputLufsApprox() const { return outputLufs.load(); }
    float getPlayheadNorm() const { return capturedSamples > 0 ? (float) playPos / (float) capturedSamples : 0.0f; }
private:
    static constexpr int maxSeconds = 16;
    double currentSampleRate = 44100.0;
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<float> speedDial { 5.0f };
    std::atomic<bool> powered { true }, recording { false }, playing { false };
    std::atomic<float> inputDb { -60.0f }, outputLufs { -60.0f };
    juce::AudioBuffer<float> captureBuffer, undoBuffer;
    int undoSamples = 0, capturedSamples = 0, writePos = 0, playPos = 0;
    juce::CriticalSection bufferLock;
    void snapshotForUndo();
    void applyEdgeFade (int startSample, int endSample, int fadeSamples = 64);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalWeedChopAudioProcessor)
};
