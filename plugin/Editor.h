#pragma once
#include "Processor.h"

/** The string. Press on it, pull, and let go. A plain drawing until the graphics are made. */
class Bench : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit Bench (PluckProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    juce::Point<float> end (int) const;             // 0 is the left end of the string, 1 the right
    float place() const { return where; } bool pulled() const { return held; }
private:
    void timerCallback() override; int kind() const { return (int) processor.state.getRawParameterValue ("string")->load(); }
    PluckProcessor& processor; bool held = false; float where = 0.37f, pull = 0, swing = 0, shake = 0; int seen = 0;
};

class PluckEditor : public juce::AudioProcessorEditor
{
public:
    static constexpr int width = 1060, height = 640;
    explicit PluckEditor (PluckProcessor&); ~PluckEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override;
    Bench bench;
private:
    using State = juce::AudioProcessorValueTreeState;
    struct Control { std::unique_ptr<juce::Component> part; std::unique_ptr<juce::Label> label; std::unique_ptr<State::SliderAttachment> slider; std::unique_ptr<State::ButtonAttachment> button; std::unique_ptr<State::ComboBoxAttachment> box; };
    struct Group { juce::String title; juce::Rectangle<int> area; }; std::vector<Group> groups; std::vector<Control> controls;
    void add (juce::Rectangle<int>, const char* id, const char* label, const char* tip); void group (const char* title, juce::Rectangle<int>);
    PluckProcessor& processor; juce::ComboBox presets; juce::TooltipWindow tips { this, 600 }; juce::LookAndFeel_V4 look;
    struct Face; std::unique_ptr<juce::Component> back;
};
