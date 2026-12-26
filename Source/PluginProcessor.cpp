#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
VocalWeedChopAudioProcessor::VocalWeedChopAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}
void VocalWeedChopAudioProcessor::prepareToPlay (double sampleRate, int) {
    currentSampleRate = sampleRate;
    const juce::ScopedLock sl (bufferLock);
    const int maxSamples = (int) (sampleRate * maxSeconds);
    captureBuffer.setSize (2, maxSamples); undoBuffer.setSize (2, maxSamples);
    captureBuffer.clear(); undoBuffer.clear();
    capturedSamples = undoSamples = writePos = playPos = 0;
}
bool VocalWeedChopAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && out == layouts.getMainInputChannelSet();
}
int VocalWeedChopAudioProcessor::getDivisionFromDial() const {
    static constexpr int divs[10] = { 2, 4, 4, 8, 8, 16, 16, 32, 32, 64 };
    return divs[juce::jlimit (0, 9, (int) std::round (speedDial.load()) - 1)];
}
void VocalWeedChopAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    if (! powered.load()) return;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto bpm = pos->getBpm()) hostBpm.store (*bpm);
    const int numSamples = buffer.getNumSamples(), numChannels = juce::jmin (2, buffer.getNumChannels());
    float inPeak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch) inPeak = juce::jmax (inPeak, buffer.getMagnitude (ch, 0, numSamples));
    inputDb.store (inPeak > 1e-6f ? juce::Decibels::gainToDecibels (inPeak) : -60.0f);
    const juce::ScopedLock sl (bufferLock);
    if (recording.load()) {
        const int maxSamples = captureBuffer.getNumSamples();
        for (int i = 0; i < numSamples; ++i) {
            if (writePos < maxSamples) {
                for (int ch = 0; ch < numChannels; ++ch) captureBuffer.setSample (ch, writePos, buffer.getSample (ch, i));
                capturedSamples = ++writePos;
            } else { recording.store (false); break; }
        }
    } else if (playing.load() && capturedSamples > 0) {
        for (int i = 0; i < numSamples; ++i) {
            for (int ch = 0; ch < numChannels; ++ch) buffer.setSample (ch, i, captureBuffer.getSample (ch, playPos));
            if (++playPos >= capturedSamples) playPos = 0;
        }
    }
    double sumSq = 0.0;
    for (int ch = 0; ch < numChannels; ++ch) {
        const float* d = buffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i) sumSq += (double) d[i] * (double) d[i];
    }
    const double rms = std::sqrt (sumSq / juce::jmax (1, numSamples * numChannels));
    outputLufs.store (juce::jlimit (-60.0f, 0.0f, rms > 1e-6 ? (float) (20.0 * std::log10 (rms) - 0.691) : -60.0f));
}
void VocalWeedChopAudioProcessor::setRecording (bool shouldRecord) {
    const juce::ScopedLock sl (bufferLock);
    if (shouldRecord) { captureBuffer.clear(); undoSamples = writePos = capturedSamples = playPos = 0; playing.store (false); }
    recording.store (shouldRecord);
}
void VocalWeedChopAudioProcessor::setPlaying (bool shouldPlay) {
    if (shouldPlay && capturedSamples == 0) return;
    recording.store (false); playing.store (shouldPlay);
}
void VocalWeedChopAudioProcessor::clearBuffer() {
    const juce::ScopedLock sl (bufferLock);
    recording.store (false); playing.store (false); captureBuffer.clear();
    undoSamples = writePos = capturedSamples = playPos = 0;
}
void VocalWeedChopAudioProcessor::snapshotForUndo() {
    if (capturedSamples <= 0) return;
    undoSamples = capturedSamples;
    for (int ch = 0; ch < 2; ++ch) undoBuffer.copyFrom (ch, 0, captureBuffer, ch, 0, capturedSamples);
}
void VocalWeedChopAudioProcessor::undoLast() {
    const juce::ScopedLock sl (bufferLock);
    if (undoSamples <= 0) return;
    capturedSamples = undoSamples;
    for (int ch = 0; ch < 2; ++ch) captureBuffer.copyFrom (ch, 0, undoBuffer, ch, 0, capturedSamples);
}
void VocalWeedChopAudioProcessor::applyEdgeFade (int startSample, int endSample, int fadeSamples) {
    const int f = juce::jmin (fadeSamples, (endSample - startSample) / 2);
    if (f <= 0) return;
    for (int ch = 0; ch < captureBuffer.getNumChannels(); ++ch) {
        float* data = captureBuffer.getWritePointer (ch);
        for (int i = 0; i < f; ++i) { float g = (float) i / (float) f; data[startSample + i] *= g; data[endSample - 1 - i] *= g; }
    }
}
void VocalWeedChopAudioProcessor::applyReverse (double startNorm, double endNorm) {
    const juce::ScopedLock sl (bufferLock);
    if (capturedSamples <= 1) return; snapshotForUndo();
    const int s0 = juce::jlimit (0, capturedSamples - 1, (int) (startNorm * capturedSamples));
    const int s1 = juce::jlimit (s0 + 1, capturedSamples, (int) (endNorm * capturedSamples));
    for (int ch = 0; ch < captureBuffer.getNumChannels(); ++ch) std::reverse (captureBuffer.getWritePointer (ch) + s0, captureBuffer.getWritePointer (ch) + s1);
    applyEdgeFade (s0, s1);
}
void VocalWeedChopAudioProcessor::applyStutter (double startNorm, double endNorm, int division, bool alsoReverse) {
    const juce::ScopedLock sl (bufferLock);
    if (capturedSamples <= 1) return; snapshotForUndo();
    const int s0 = juce::jlimit (0, capturedSamples - 1, (int) (startNorm * capturedSamples));
    const int s1 = juce::jlimit (s0 + 1, capturedSamples, (int) (endNorm * capturedSamples));
    const int regionLen = s1 - s0;
    const double sliceSeconds = (4.0 / (double) juce::jmax (1, division)) / juce::jmax (0.5, hostBpm.load() / 60.0);
    int sliceLen = juce::jlimit (128, regionLen, (int) (sliceSeconds * currentSampleRate));
    for (int ch = 0; ch < captureBuffer.getNumChannels(); ++ch) {
        float* data = captureBuffer.getWritePointer (ch);
        std::vector<float> slice (sliceLen);
        for (int i = 0; i < sliceLen; ++i) slice[i] = data[s0 + (alsoReverse ? (sliceLen - 1 - i) : i)];
        const int fade = juce::jmin (32, sliceLen / 4);
        for (int i = 0; i < fade; ++i) { float g = (float) i / (float) fade; slice[i] *= g; slice[sliceLen - 1 - i] *= g; }
        for (int i = 0; i < regionLen; ++i) data[s0 + i] = slice[i % sliceLen];
    }
    applyEdgeFade (s0, s1);
}
void VocalWeedChopAudioProcessor::applyTapeStop (double startNorm, double endNorm) {
    const juce::ScopedLock sl (bufferLock);
    if (capturedSamples <= 1) return; snapshotForUndo();
    const int s0 = juce::jlimit (0, capturedSamples - 1, (int) (startNorm * capturedSamples));
    const int s1 = juce::jlimit (s0 + 1, capturedSamples, (int) (endNorm * capturedSamples));
    const int regionLen = s1 - s0;
    for (int ch = 0; ch < captureBuffer.getNumChannels(); ++ch) {
        float* data = captureBuffer.getWritePointer (ch);
        std::vector<float> copy (data + s0, data + s1);
        double readIdx = 0.0;
        for (int i = 0; i < regionLen; ++i) {
            const double t = (double) i / (double) regionLen;
            data[s0 + i] = copy[juce::jlimit (0, regionLen - 1, (int) readIdx)] * (float) (1.0 - t * 0.85);
            readIdx += (1.0 - t) * (1.0 - t);
        }
    }
}
void VocalWeedChopAudioProcessor::applyGate (double startNorm, double endNorm, int division) {
    const juce::ScopedLock sl (bufferLock);
    if (capturedSamples <= 1) return; snapshotForUndo();
    const int s0 = juce::jlimit (0, capturedSamples - 1, (int) (startNorm * capturedSamples));
    const int s1 = juce::jlimit (s0 + 1, capturedSamples, (int) (endNorm * capturedSamples));
    const int stepLen = juce::jmax (64, (int) (((4.0 / (double) juce::jmax (1, division)) / juce::jmax (0.5, hostBpm.load() / 60.0)) * currentSampleRate));
    for (int ch = 0; ch < captureBuffer.getNumChannels(); ++ch) {
        float* data = captureBuffer.getWritePointer (ch);
        for (int i = s0; i < s1; ++i) data[i] *= (((i - s0) % stepLen) < stepLen / 2) ? 1.0f : 0.0f;
    }
    applyEdgeFade (s0, s1);
}
void VocalWeedChopAudioProcessor::getStateInformation (juce::MemoryBlock& destData) {
    juce::MemoryOutputStream stream (destData, true);
    stream.writeBool (powered.load()); stream.writeFloat (speedDial.load());
}
void VocalWeedChopAudioProcessor::setStateInformation (const void* data, int sizeInBytes) {
    juce::MemoryInputStream stream (data, (size_t) sizeInBytes, false);
    if (stream.getNumBytesRemaining() >= (int) (sizeof (bool) + sizeof (float))) {
        powered.store (stream.readBool()); speedDial.store (stream.readFloat());
    }
}
juce::AudioProcessorEditor* VocalWeedChopAudioProcessor::createEditor() { return new VocalWeedChopAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalWeedChopAudioProcessor(); }
