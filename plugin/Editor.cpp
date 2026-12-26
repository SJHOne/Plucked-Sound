#include "Editor.h"
using namespace juce;
static const Colour ink (0xffe9e2d0), dim (0xff9c9686), panel (0xff3a3d3b), dark (0xff232524), brass (0xffd2a24a);

Bench::Bench (PluckProcessor& p) : processor (p) { setTooltip ("Press on the string, pull it, and let go. Where you hold it and how far you pull are the sound. Keys pluck it at the same place."); setMouseCursor (MouseCursor::PointingHandCursor); setTitle ("The string"); startTimerHz (40); }
Point<float> Bench::end (int i) const { return { i == 0 ? 90.0f : (float) getWidth() - 90.0f, (float) getHeight() * 0.5f }; }
void Bench::timerCallback()
{
    if (const int n = processor.plucks; n != seen) { seen = n; swing = 1; } const float l = processor.level; const float was = swing; swing = jmin (1.0f, l * 2.2f); shake += 1.9f; if (! held) where = processor.state.getRawParameterValue ("place")->load();
    if (held || was > 0.002f || swing > 0.002f) repaint();
}
void Bench::mouseDown (const MouseEvent& e) { const auto a = end (0), b = end (1); if (e.position.x < a.x || e.position.x > b.x || std::abs (e.position.y - a.y) > 60) return; held = true; where = (e.position.x - a.x) / (b.x - a.x); pull = 0; mouseDrag (e); }
void Bench::mouseDrag (const MouseEvent& e) { if (! held) return; pull = jlimit (-90.0f, 90.0f, e.position.y - end (0).y); repaint(); }
void Bench::mouseUp (const MouseEvent&)
{
    if (! held) return; held = false; const float much = std::abs (pull) / 90; pull = 0; repaint(); if (much < 0.04f) return;
    // The two halves of a string are alike, so the place counts from the nearer end.
    auto* p = processor.state.getParameter ("place"); const float near = jlimit (0.02f, 0.5f, jmin (where, 1 - where)); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (near)); p->endChangeGesture(); processor.pluckNow (jlimit (0.1f, 1.0f, much));
}
void Bench::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.setColour (Colour (0xff6b5136)); g.fillRoundedRectangle (r, 6); const auto a = end (0), b = end (1); const int k = kind();
    if (k == 0) { g.setColour (Colour (0xff8d9391)); g.fillRect (Rectangle<float> (a.x - 26, a.y - 56, b.x - a.x + 52, 112)); g.setColour (Colour (0xffb4bab7)); g.fillRect (Rectangle<float> (a.x - 26, a.y - 56, b.x - a.x + 52, 9)); g.fillRect (Rectangle<float> (a.x - 26, a.y + 47, b.x - a.x + 52, 9)); g.fillRect (Rectangle<float> (a.x - 26, a.y - 56, 9, 112)); g.fillRect (Rectangle<float> (b.x + 17, a.y - 56, 9, 112)); }
    else if (k == 1) { g.setColour (Colour (0xffb58d58)); g.fillRect (Rectangle<float> (a.x - 40, a.y - 84, 190, 168)); g.setColour (Colour (0xffd8c9a4)); g.drawRect (Rectangle<float> (a.x - 40, a.y - 84, 190, 168), 7); g.setColour (Colour (0xffc79a5b)); g.fillRoundedRectangle (Rectangle<float> (b.x - 6, a.y - 88, 13, 176), 6); }
    else { g.setColour (Colour (0xff9a7a4e)); g.fillRoundedRectangle (Rectangle<float> (a.x - 16, a.y - 46, b.x - a.x + 32, 92), 8); g.setColour (Colour (0xff4e3a22)); g.fillRoundedRectangle (Rectangle<float> (a.x + 24, a.y - 32, b.x - a.x - 48, 64), 6); }
    const Colour c = k == 0 ? Colour (0xfff2f4f3) : k == 1 ? Colour (0xffe8d9b0) : Colour (0xffc9553a); const float thick = k == 0 ? 2.2f : k == 1 ? 4.5f : 7.0f;
    auto draw = [&] (float bow, float alpha) { Path p; p.startNewSubPath (a); if (held) p.lineTo (a.x + where * (b.x - a.x), a.y + pull); else for (int i = 1; i < 40; ++i) { const float t = (float) i / 40; p.lineTo (a.x + t * (b.x - a.x), a.y + bow * std::sin (t * MathConstants<float>::pi)); } p.lineTo (b); g.setColour (c.withAlpha (alpha)); g.strokePath (p, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded)); };
    if (held || swing < 0.01f) draw (0, 1); else { const float w = 26 * swing; for (int i = 0; i < 7; ++i) draw (w * std::sin (shake + (float) i * 0.9f), 0.24f); }
    if (! held) for (float t : { where, 1 - where }) { const float x = a.x + t * (b.x - a.x); g.setColour (brass.withAlpha (0.85f)); Path m; m.addTriangle (x - 6, a.y + 74, x + 6, a.y + 74, x, a.y + 63); g.fillPath (m); }
    g.setColour (ink.withAlpha (0.9f)); g.setFont (FontOptions (13)); g.drawText (held ? String (roundToInt (100 * std::abs (pull) / 90)) + "% pulled" : MidiMessage::getMidiNoteName (processor.lastNote, true, true, 3) + "   pull the string and let go", getLocalBounds().reduced (10, 6), Justification::bottomRight);
}

struct PluckEditor::Face : Component
{
    PluckEditor& e; explicit Face (PluckEditor& o) : e (o) {}
    void paint (Graphics& g) override
    {
        g.fillAll (dark); g.setColour (ink); g.setFont (FontOptions (24, Font::bold)); g.drawText ("Plucked Sound", 20, 10, 300, 30, Justification::centredLeft);
        for (auto& x : e.groups) { g.setColour (panel); g.fillRoundedRectangle (x.area.toFloat(), 5); g.setColour (brass); g.setFont (FontOptions (13, Font::bold)); g.drawText (x.title, x.area.reduced (10, 5).removeFromTop (18), Justification::centredLeft); }
    }
};
void PluckEditor::group (const char* title, Rectangle<int> r) { groups.push_back ({ title, r }); }
void PluckEditor::add (Rectangle<int> r, const char* id, const char* text, const char* tip)
{
    Control c; auto* p = processor.state.getParameter (id); auto common = [&] (auto& x) { x.setTitle (p->getName (64)); x.setTooltip (tip); back->addAndMakeVisible (x); };
    if (dynamic_cast<AudioParameterBool*> (p) != nullptr) { auto b = std::make_unique<ToggleButton> (text); b->setBounds (r); common (*b); c.button = std::make_unique<State::ButtonAttachment> (processor.state, id, *b); c.part = std::move (b); }
    else
    {
        c.label = std::make_unique<Label> (String(), text); c.label->setFont (FontOptions (12)); c.label->setColour (Label::textColourId, dim); c.label->setJustificationType (Justification::centred); c.label->setInterceptsMouseClicks (false, false); c.label->setBounds (r.removeFromTop (16).expanded (6, 0)); back->addAndMakeVisible (*c.label);
        if (auto* choice = dynamic_cast<AudioParameterChoice*> (p)) { auto b = std::make_unique<ComboBox>(); b->addItemList (choice->choices, 1); b->setBounds (r.withHeight (24)); common (*b); c.box = std::make_unique<State::ComboBoxAttachment> (processor.state, id, *b); c.part = std::move (b); }
        else { auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, r.getWidth(), 16); s->setBounds (r); common (*s); c.slider = std::make_unique<State::SliderAttachment> (processor.state, id, *s); s->setTextValueSuffix (p->getLabel() == "c/s" || p->getLabel() == "ms" || p->getLabel() == "dB" ? " " + p->getLabel() : String()); s->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); c.part = std::move (s); }
    }
    controls.push_back (std::move (c));
}

PluckEditor::PluckEditor (PluckProcessor& p) : AudioProcessorEditor (p), bench (p), processor (p)
{
    look.setColour (Slider::rotarySliderFillColourId, brass); look.setColour (Slider::thumbColourId, ink); look.setColour (Slider::rotarySliderOutlineColourId, dark); look.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); look.setColour (Slider::textBoxTextColourId, ink); look.setColour (ComboBox::backgroundColourId, dark); look.setColour (ComboBox::outlineColourId, dim.withAlpha (0.4f)); look.setColour (ToggleButton::tickColourId, brass); setLookAndFeel (&look);
    back = std::make_unique<Face> (*this); addAndMakeVisible (*back); back->setBounds (0, 0, width, height); back->addAndMakeVisible (bench); bench.setBounds (20, 50, width - 40, 200);
    presets.addItemList (PluckProcessor::presetNames(), 1); presets.setTextWhenNothingSelected ("Presets"); presets.setTitle ("Presets"); presets.setBounds (width - 340, 14, 320, 26); presets.onChange = [this] { processor.usePreset (presets.getSelectedItemIndex()); }; back->addAndMakeVisible (presets);
    const int k = 62, h = 86; int y = 260; auto knob = [&] (int x, int row, const char* id, const char* text, const char* tip) { add ({ x, row, k, h }, id, text, tip); };
    group ("The pluck", { 20, y, 700, 126 }); add ({ 32, y + 28, 120, 44 }, "string", "String", "What is plucked"); add ({ 32, y + 74, 120, 44 }, "way", "Notes", "Copied on tape: one pluck, at another speed for each key. Plucked afresh: each key at its own pitch"); int x = 166;
    for (auto& c : { std::array<const char*, 3> { "place", "Place", "Where it is plucked: the middle is 0.5. Pulling the string sets this too" }, { "pick", "Pick", "From the ball of the thumb to a hard plectrum" }, { "ring", "Ring", "How long it rings" }, { "body", "Body", "How much of the plate, chest or tin is heard" }, { "slack", "Slack", "How far the pitch falls as the string settles" }, { "buzz", "Buzz", "The string rattles against what holds it" }, { "recorded", "Recorded", "For notes copied on tape: how much higher or lower the first pluck was recorded, in semitones. Higher makes slower, darker copies" }, { "vary", "Vary", "How much one pluck differs from the next" } }) { knob (x, y + 28, c[0], c[1], c[2]); x += 68; }
    group ("The hand", { 730, y, 310, 126 }); add ({ 742, y + 28, 130, 24 }, "one", "One string", "One note at a time. A key pressed while another is held slides the string to it"); add ({ 742, y + 56, 130, 24 }, "release", "Cut at release", "Letting go of a key cuts the tape. Off, each note rings until it dies"); knob (880, y + 28, "slide", "Slide", "How long a slide takes. At 0 each key plucks again"); knob (960, y + 28, "output", "Output", "Loudness");
    y = 396; group ("Ring modulator", { 20, y, 408, 126 }); add ({ 32, y + 28, 90, 24 }, "ringmod", "On", "Multiplies the pluck by another tone"); add ({ 32, y + 74, 120, 44 }, "ringway", "Its pitch", "In step with each key, or always the same"); x = 162; for (auto& c : { std::array<const char*, 3> { "ringratio", "Ratio", "When it follows the key: its pitch against the note's" }, { "ringhz", "Fixed at", "When it is fixed: its pitch" }, { "ringmuch", "Amount", "How much is changed" }, { "ringrough", "Rough", "From a clean multiplier to hard-switching diodes" } }) { knob (x, y + 28, c[0], c[1], c[2]); x += 65; }
    group ("Filter", { 438, y, 346, 126 }); add ({ 450, y + 28, 50, 24 }, "filter", "On", "Takes away, or lifts, part of the sound"); x = 512; for (auto& c : { std::array<const char*, 3> { "lowcut", "Low cut", "Takes away what is below" }, { "highcut", "High cut", "Takes away what is above" }, { "lift", "Lift", "Raises one part" }, { "lifthz", "Lift at", "Which part is raised" } }) { knob (x, y + 28, c[0], c[1], c[2]); x += 66; }
    group ("Tape", { 794, y, 246, 126 }); add ({ 806, y + 28, 50, 24 }, "tape", "On", "Recorded on tape"); knob (880, y + 28, "drive", "Drive", "How far it is recorded too loud"); knob (960, y + 28, "wobble", "Wobble", "An unsteady machine");
    y = 532; group ("Razor blade", { 20, y, 250, 98 }); add ({ 32, y + 28, 100, 24 }, "over", "Turn over", "Each note backwards. Chop sets how long it is"); add ({ 32, y + 58, 80, 24 }, "chop", "Chop", "Cuts each note to a length, in time with the song"); add ({ 140, y + 44, 118, 44 }, "choplength", "Length", "The length of each piece of tape");
    group ("Echo", { 280, y, 500, 98 }); add ({ 292, y + 28, 50, 24 }, "echo", "On", "Repeats off tape"); add ({ 352, y + 28, 120, 44 }, "echosync", "Step", "In time with the song, or free"); x = 490; for (auto& c : { std::array<const char*, 3> { "echotime", "Time", "When it is free: the time between repeats" }, { "again", "Repeats", "How much goes round again" }, { "echomuch", "Amount", "How loud the repeats are" } }) { add ({ x, y + 8, 66, 86 }, c[0], c[1], c[2]); x += 92; }
    group ("Plate", { 790, y, 250, 98 }); add ({ 802, y + 28, 60, 24 }, "plate", "On", "A big metal plate, for reverberation"); add ({ 900, y + 8, 66, 86 }, "platemuch", "Amount", "How loud it is");
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); getConstrainer()->setSizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height);
}
void PluckEditor::paint (Graphics& g) { g.fillAll (dark); }
void PluckEditor::resized() { back->setTransform (AffineTransform::scale ((float) getWidth() / width)); }
