#pragma once
#include "Processor.h"
#include "Art.h"

/** The string. Press on it, pull, and let go. */
class Bench : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Bench (PluckProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { near = false; repaint(); }
    juce::Point<float> end (int) const;             // 0 is the left end of the string, 1 the right
    /** Looks at what is sounding. */
    void look(); float moving() const { return swing; } bool pulled() const { return held; } int percent() const { return juce::roundToInt (std::abs (pull) / most * 100); }
    static constexpr float top = 44, middle = 137, most = 88;
private:
    int kind() const { return (int) processor.state.getRawParameterValue ("string")->load(); } void strand (juce::Graphics&, const juce::Path&, float alpha) const;
    PluckProcessor& processor; art::Backdrop chest; bool held = false, near = false; float where = 0.37f, pull = 0, swing = 0, shake = 0; int shown = -1;
};

/** One of the eight stores: a card with a small picture of its sound. */
class Card : public juce::Component, public juce::SettableTooltipClient
{
public:
    Card (PluckProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh();
    void choose (int);              // 1 keep, 2 clear, 3 use and play
private: PluckProcessor& processor; const int index;
};

/** Drag it out of the window to take the sound along as a WAV file. */
class Handle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { dragging = false; } std::function<juce::File()> make;
private: bool dragging = false;
};

class Tag : public juce::Button
{
public:
    explicit Tag (const juce::String& t, bool onPaper = false) : juce::Button (t), paper (onPaper) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paintButton (juce::Graphics&, bool, bool) override;
private: const bool paper;
};

class About : public juce::Component
{
public:
    About(); void show(); void close() { setVisible (false); } void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.position)) close(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
    Tag done { "Close", true };
private: juce::Rectangle<float> card() const { return getLocalBounds().toFloat().withSizeKeepingCentre (580, 340); }
};

class PluckEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1100, height = 790;
    explicit PluckEditor (PluckProcessor&); ~PluckEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    /** The PDF: inside the plugin's own folder, or beside the program that runs alone. A program is given to test this. */
    static juce::File manualFor (const juce::File& program);
    Bench bench; juce::OwnedArray<Card> cards; Tag help { "Help" }, about { "About" }; About card;
private:
    using State = juce::AudioProcessorValueTreeState;
    struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<State::SliderAttachment> slider; std::unique_ptr<State::ButtonAttachment> button; std::unique_ptr<State::ComboBoxAttachment> box; };
    struct Group { juce::String title; juce::Rectangle<int> area; }; std::vector<Group> groups; std::vector<Control> controls;
    void knob (int x, int y, const char* id, const char* label, const char* tip); void lever (int x, int y, int w, const char* id, const char* label, const char* tip); void choice (int x, int y, int w, const char* id, const char* label, const char* tip); void common (juce::Component&, juce::SettableTooltipClient&, const char* id, const char* tip);
    void openManual(); void save(); juce::File inDocuments() const;
    PluckProcessor& processor; art::Look style; art::Backdrop backdrop; juce::Component content; juce::ComboBox presets; juce::TextButton again { "Play again" }, keeper { "Keep this sound" }, saver { "Save as WAV..." }; Handle handle; std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this, 700 }; int seen = -1, bar = -1; juce::String said;
};
