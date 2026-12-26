#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class PluckProcessor : public juce::AudioProcessor
{
public:
    PluckProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    /** The mouse can start a sound when nothing is playing, so a host must never put it to sleep. */
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::StringArray presetNames();
    void usePreset (int);
    static const juce::StringArray& steps();        // lengths of note, for chop and echo
    static double stepBeats (int);

    /** From the window: the string is let go. hard: 0 to 1. It plays the last key played, or E below the bass clef. */
    void pluckNow (double hard) { lastHard = (float) hard; asked = (float) hard; }
    void playAgain() { asked = lastHard.load(); }

    // Eight stores, each a whole sound with the key it was heard on. From the message thread only.
    static constexpr int stores = 8;
    bool kept (int) const; void keep (int); void recall (int); void clear (int);
    /** What a store sounds like, for its card. */
    juce::String describe (int) const; int storedKind (int) const; float storedPlace (int) const; int storedNote (int) const;
    /** One pluck with the present settings on the last key, left to die away, as a WAV file. */
    bool writeWav (const juce::File&) const;
    std::vector<float> rendered (double rate) const;
    std::atomic<int> changes { 0 };

    juce::AudioProcessorValueTreeState state;
    // For the picture.
    std::atomic<float> level { 0 }, hertz { 0 }; std::atomic<int> plucks { 0 }, lastNote { 40 }; std::atomic<float> lastHard { 0.8f };
private:
    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }
    pluck::Settings settings (bool still = false) const; std::array<juce::ValueTree, stores> store; float stored (int, const char* id) const;
    pluck::Engine engine; std::atomic<float> asked { -1 }; std::atomic<double> tempo { 120 }; double wheel = 0;
};
