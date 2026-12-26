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
    void pluckNow (double hard) { asked = (float) hard; }

    juce::AudioProcessorValueTreeState state;
    // For the picture.
    std::atomic<float> level { 0 }, hertz { 0 }; std::atomic<int> plucks { 0 }, lastNote { 40 };
private:
    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }
    pluck::Settings settings() const;
    pluck::Engine engine; std::atomic<float> asked { -1 }; double tempo = 120, wheel = 0;
};
