#include "Editor.h"
using namespace juce;

// The string.
Bench::Bench (PluckProcessor& p) : processor (p) { setTooltip ("Press on the string, pull it, and let go. Where you hold it and how far you pull are the sound. Keys pluck it at the same place"); setTitle ("The string"); }
Point<float> Bench::end (int i) const { static const float x[3][2] { { 125, 975 }, { 158, 954 }, { 150, 950 } }; return { x[jlimit (0, 2, kind())][i], middle }; }
void Bench::look()
{
    const float was = swing, at = where; swing = jmin (1.0f, processor.level * 2.2f); if (swing < 0.004f) swing = 0; shake += 1.9f; if (! held) where = processor.state.getRawParameterValue ("place")->load();
    if (held || was > 0 || swing > 0 || std::abs (at - where) > 1e-4f || shown != kind()) { shown = kind(); repaint(); }
}
void Bench::mouseMove (const MouseEvent& e) { const auto a = end (0), b = end (1); const bool n = e.position.x > a.x && e.position.x < b.x && std::abs (e.position.y - middle) < 40; setMouseCursor (n ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); if (n != near) { near = n; repaint(); } }
void Bench::mouseDown (const MouseEvent& e) { const auto a = end (0), b = end (1); if (e.position.x < a.x + 5 || e.position.x > b.x - 5 || std::abs (e.position.y - middle) > 40) return; held = true; where = (e.position.x - a.x) / (b.x - a.x); mouseDrag (e); }
void Bench::mouseDrag (const MouseEvent& e) { if (! held) return; pull = jlimit (-most, most, e.position.y - middle); repaint(); }
void Bench::mouseUp (const MouseEvent&)
{
    if (! held) return; held = false; const float much = std::abs (pull) / most; pull = 0; repaint(); if (much < 0.04f) return;
    // The two halves of a string are alike, so the place counts from the nearer end.
    auto* p = processor.state.getParameter ("place"); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (jlimit (0.02f, 0.5f, jmin (where, 1 - where)))); p->endChangeGesture(); processor.pluckNow (jlimit (0.1f, 1.0f, much));
}
void Bench::strand (Graphics& g, const Path& p, float alpha) const
{
    auto stroke = [&] (Colour c, float w, float down = 0, float across = 0) { g.setColour (c.withMultipliedAlpha (alpha)); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (across, down)); };
    const int k = kind(); const float w = k == 0 ? 2.4f : k == 1 ? 5.0f : 6.0f, high = k == 0 ? 9.0f : 7.0f; const bool still = alpha >= 1;       // a string that is a blur needs no fine detail
    if (still) for (int i = 0; i < 3; ++i) stroke (Colours::black.withAlpha (0.13f), w + 1.6f * (float) i, high, high * 0.6f);
    if (k == 0) { stroke (Colour (0xff4b5054), 2.4f); stroke (Colour (0xffb9c0c4), 1.5f, -0.3f); if (still) stroke (Colours::white, 0.6f, -0.6f); }
    else if (k == 1) { stroke (Colour (0xff6f5630), 5); stroke (Colour (0xffb99b63), 3.6f, -0.4f); if (! still) return; Path d; const float dash[] = { 2.4f, 2.6f }; PathStrokeType (2.4f).createDashedStroke (d, p, dash, 2, AffineTransform::translation (0, -0.7f), 2); g.setColour (Colour (0xffe0c892).withMultipliedAlpha (alpha)); g.fillPath (d); }
    else { stroke (Colour (0xff6d2317), 6); stroke (Colour (0xffb5452f), 4.6f, -0.4f); if (still) stroke (Colour (0xffe08a70), 1.3f, -1.5f); }
}
void Bench::paint (Graphics& g)
{
    if (kind() > 0) { g.setImageResamplingQuality (Graphics::mediumResamplingQuality); chest.draw (g, kind()); }
    const auto a = end (0), b = end (1); const bool band = kind() == 2;
    auto shape = [&] (float bow, float side) { Path p; const float y = middle + side; p.startNewSubPath (a.x, y); if (held && side <= 0) p.lineTo (a.x + where * (b.x - a.x), y + pull); else if (bow != 0) for (int i = 1; i < 20; ++i) { const float t = (float) i / 20; p.lineTo (a.x + t * (b.x - a.x), y + bow * std::sin (t * MathConstants<float>::pi)); } p.lineTo (b.x, y); return p; };
    auto draw = [&] (float bow, float alpha)
    {
        if (! band) { strand (g, shape (bow, 0), alpha); return; }
        // A band goes round both pegs and comes back.
        auto p = shape (bow, -8.5f); p.addCentredArc (b.x, middle, 8.5f, 8.5f, 0, 0, MathConstants<float>::pi); auto q = shape (bow * 0.35f, 8.5f); q.addCentredArc (a.x, middle, 8.5f, 8.5f, 0, MathConstants<float>::pi, MathConstants<float>::twoPi, true); strand (g, q, alpha); strand (g, p, alpha);
    };
    if (held || swing <= 0) draw (0, 1); else { const float w = (kind() == 0 ? 15.0f : 24.0f) * swing; for (int i = 0; i < 5; ++i) draw (w * std::sin (shake + (float) i * 1.26f), kind() == 0 ? 0.55f : 0.36f); }
    if (! held) for (float t : { where, 1 - where })          // chalk, where the keys pluck it
    { const float x = a.x + t * (b.x - a.x), y = 246; g.setColour (Colours::white.withAlpha (near ? 0.85f : 0.6f)); Path m; m.startNewSubPath (x - 6, y + 9); m.lineTo (x, y); m.lineTo (x + 6, y + 9); g.strokePath (m, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded)); if (where > 0.49f) break; }
}

// The cards.
Card::Card (PluckProcessor& p, int i) : processor (p), index (i) { setMouseCursor (MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (true); refresh(); }
void Card::refresh() { setTitle ("Store " + String (index + 1) + ": " + processor.describe (index)); setTooltip (processor.kept (index) ? processor.describe (index) + ". Click to bring it back and hear it. Right-click to replace or clear it" : "Empty. Click to keep the present sound here"); repaint(); }
void Card::choose (int what) { if (what == 1) processor.keep (index); else if (what == 2) processor.clear (index); else if (what == 3) { processor.recall (index); processor.playAgain(); } }
void Card::mouseDown (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return; PopupMenu m; const bool full = processor.kept (index); m.addItem (3, "Use and play", full); m.addItem (1, full ? "Replace with the present sound" : "Keep the present sound here"); m.addItem (2, "Clear", full);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Card> (this)] (int r) { if (safe != nullptr) safe->choose (r); });
}
void Card::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition())) choose (processor.kept (index) ? 3 : 1); }
void Card::paint (Graphics& g)
{
    // Laid down by hand: never quite straight.
    const float turned[] = { -0.7f, 0.8f, -0.3f, 0.6f, -0.9f, 0.3f, 0.9f, -0.5f }; const auto r = getLocalBounds().toFloat().reduced (3, 2.5f); g.addTransform (AffineTransform::rotation (degreesToRadians (turned[index]), r.getCentreX(), r.getCentreY()));
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (r.translated (0.6f * (float) k, 0.8f * (float) k), 1.5f); }
    const bool full = processor.kept (index); g.setColour (isMouseOver() ? Colour (0xfffbf2d8) : Colour (0xffe6dcc2)); g.fillRect (r); g.setColour (Colour (0x507896aa)); for (int k = 0; k < 3; ++k) g.fillRect (r.getX(), r.getY() + 26 + 13 * (float) k, r.getWidth(), 0.7f);
    g.setFont (art::face (12, true)); g.setColour (full ? art::red : art::ink.withAlpha (0.5f)); g.drawText (String (index + 1), r.reduced (5, 3).removeFromTop (15), Justification::left); if (! full) return;
    g.setFont (art::face (11)); g.setColour (art::pencil); g.drawText (MidiMessage::getMidiNoteName (processor.storedNote (index), true, true, 3), r.reduced (5, 3).removeFromTop (15), Justification::right);
    // The string being pulled, in the place where it was.
    const int kind = processor.storedKind (index); const auto a = r.reduced (9, 0).withTop (r.getY() + 27).withHeight (16); const float x = a.getX() + a.getWidth() * processor.storedPlace (index); Path p; p.startNewSubPath (a.getX(), a.getY()); p.lineTo (x, a.getBottom()); p.lineTo (a.getRight(), a.getY()); g.setColour (kind == 0 ? art::pencil : kind == 1 ? Colour (0xff8a6a35) : Colour (0xffa83c28)); g.strokePath (p, PathStrokeType (kind == 0 ? 1.4f : kind == 1 ? 2.4f : 3.2f, PathStrokeType::curved, PathStrokeType::rounded)); for (float e : { a.getX(), a.getRight() }) g.fillEllipse (Rectangle<float> (5, 5).withCentre ({ e, a.getY() }));
    g.setFont (art::face (8.5f, false, true)); g.setColour (art::pencil); const auto words = StringArray::fromTokens (processor.describe (index), ",", ""); g.drawFittedText (words.size() > 1 ? words[1].trim() + (words.size() > 2 ? " +" + String (words.size() - 2) : String()) : words[0], r.reduced (4, 2).removeFromBottom (13).toNearestInt(), Justification::centred, 1, 0.8f);
}

void Handle::paint (Graphics& g)
{
    // A luggage label.
    g.addTransform (AffineTransform::rotation (-0.008f, (float) getWidth() / 2, (float) getHeight() / 2)); const auto r = getLocalBounds().toFloat().reduced (2, 2.5f); Path p; p.startNewSubPath (r.getX() + 11, r.getY()); p.lineTo (r.getTopRight()); p.lineTo (r.getBottomRight()); p.lineTo (r.getX() + 11, r.getBottom()); p.lineTo (r.getX(), r.getBottom() - 8); p.lineTo (r.getX(), r.getY() + 8); p.closeSubPath();
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillPath (p, AffineTransform::translation (0.6f * (float) k, 0.7f * (float) k)); } g.setColour (Colour (isMouseOver() ? 0xffdcb87c : 0xffceaa70)); g.fillPath (p);
    const Point<float> eye (r.getX() + 13, r.getCentreY()); g.setColour (art::red); g.fillEllipse (Rectangle<float> (10, 10).withCentre (eye)); g.setColour (Colour (0xff1e140e)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (eye)); g.setColour (art::ink); g.setFont (art::face (12.5f)); g.drawText ("Drag as WAV", r, Justification::centred);
}
void Handle::mouseDrag (const MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || make == nullptr) return;
    dragging = true; if (const auto f = make(); f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void Tag::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (1); g.setColour (paper ? Colour (over ? 0xffd9c9a0 : 0xffe6dcc2) : Colours::black.withAlpha (over ? 0.2f : 0.45f)); g.fillRoundedRectangle (r, 4); g.setColour (paper ? art::red : art::gilt.withAlpha (over ? 1.0f : 0.75f)); g.drawRoundedRectangle (r, 4, hasKeyboardFocus (true) ? 2.0f : 1.0f);
    g.setFont (art::face (12)); const auto t = r.translated (0, down ? 1.0f : 0.0f); if (paper) { g.setColour (art::ink); g.drawText (getButtonText(), t, Justification::centred); } else art::gold (g, getButtonText(), t, Justification::centred);
}

About::About() { setTitle ("About Plucked Sound"); setDescription ("Inspired by the plucked strings of Delia Derbyshire and Dick Mills at the BBC Radiophonic Workshop."); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer); addAndMakeVisible (done); done.onClick = [this] { close(); }; }
void About::show() { setVisible (true); toFront (false); if (isShowing()) done.grabKeyboardFocus(); }
bool About::keyPressed (const KeyPress& k) { if (k == KeyPress::escapeKey) close(); return true; }
void About::resized() { done.setBounds (card().toNearestInt().removeFromBottom (84).withSizeKeepingCentre (96, 28)); }
void About::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.62f)); auto r = card(); for (int k = 6; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.1f)); g.fillRoundedRectangle (r.translated (0, 1.5f * (float) k).expanded ((float) k), 5); }
    g.setColour (Colour (0xfff6ecd2)); g.fillRoundedRectangle (r, 3); g.setColour (art::red); g.drawRect (r.reduced (10), 1.5f); g.drawRect (r.reduced (14), 0.6f); r = r.reduced (56, 30); auto line = [&] (const String& t, float high, Font f, Colour c) { g.setFont (f); g.setColour (c); g.drawFittedText (t, r.removeFromTop (high).toNearestInt(), Justification::centred, 5, 1.0f); };
    line ("Plucked Sound", 40, art::face (27, true), art::ink); line ("Version " JucePlugin_VersionString, 20, art::face (11.5f), art::pencil); r.removeFromTop (18); line ("Inspired by the plucked strings of Delia Derbyshire and Dick Mills at the BBC Radiophonic Workshop", 50, art::face (15, false, true), art::ink); r.removeFromTop (14);
    line (String::fromUTF8 ("Copyright \xc2\xa9 2026 Stephen Hobley.\nFree software, with no warranty, under the GNU Affero General Public License, version 3.\nAn independent project, not made or endorsed by the BBC."), 48, art::face (10.5f), art::pencil);
}

// The window.
File PluckEditor::inDocuments() const { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Plucked Sound").getNonexistentChildFile ("Pluck " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav"); }
File PluckEditor::manualFor (const File& program)
{
    const String name ("Plucked Sound Manual.pdf"); for (auto& f : { program.getSiblingFile (name), program.getParentDirectory().getSiblingFile ("Resources").getChildFile (name) }) if (f.existsAsFile()) return f;
    return {};
}
void PluckEditor::openManual()
{
    const auto f = manualFor (File::getSpecialLocation (File::currentExecutableFile));
    if (f == File() || ! f.startAsProcess()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Plucked Sound", "The manual could not be opened. It is \"Plucked Sound Manual.pdf\", which came with the plugin.");
}
void PluckEditor::save()
{
    chooser = std::make_unique<FileChooser> ("Save this pluck", inDocuments(), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { const auto f = c.getResult(); if (f != File() && ! processor.writeWav (f.withFileExtension ("wav"))) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Plucked Sound", "That file could not be written."); });
}
void PluckEditor::common (Component& c, SettableTooltipClient& t, const char* id, const char* tip) { c.setTitle (processor.state.getParameter (id)->getName (64)); t.setTooltip (tip); content.addAndMakeVisible (c); }
void PluckEditor::knob (int x, int y, const char* id, const char* text, const char* tip)
{
    Control c; auto* p = processor.state.getParameter (id); auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, 66, 15); s->setColour (Slider::textBoxTextColourId, Colour (0xff15171a)); s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); s->setBounds (x - 33, y + 34, 66, 73); common (*s, *s, id, tip); c.slider = std::make_unique<State::SliderAttachment> (processor.state, id, *s);
    const auto unit = p->getLabel(); if (unit == "c/s" || unit == "ms" || unit == "dB") s->setTextValueSuffix (" " + unit); s->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); c.label = text; c.part = std::move (s); controls.push_back (std::move (c));
}
void PluckEditor::lever (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ToggleButton> (text); b->setBounds (x - 9, y - 6, w + 9, 46); common (*b, *b, id, tip); c.button = std::make_unique<State::ButtonAttachment> (processor.state, id, *b); c.part = std::move (b); controls.push_back (std::move (c)); }
void PluckEditor::choice (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ComboBox>(); b->addItemList (dynamic_cast<AudioParameterChoice*> (processor.state.getParameter (id))->choices, 1); b->setBounds (x, y, w, 24); common (*b, *b, id, tip); c.box = std::make_unique<State::ComboBoxAttachment> (processor.state, id, *b); c.label = text; c.part = std::move (b); controls.push_back (std::move (c)); }

PluckEditor::PluckEditor (PluckProcessor& p) : AudioProcessorEditor (p), bench (p), processor (p)
{
    setLookAndFeel (&style); addAndMakeVisible (content); content.setInterceptsMouseClicks (false, true); content.addAndMakeVisible (bench); bench.setBounds (0, (int) Bench::top, width, 274);
    for (int i = 0; i < PluckProcessor::stores; ++i) { auto* c = cards.add (new Card (p, i)); content.addAndMakeVisible (c); c->setBounds (18 + 85 * i, 326, 82, 72); }
    content.addAndMakeVisible (again); again.setBounds (706, 330, 116, 28); again.setTooltip ("Plucks the string as it was plucked last, with the settings as they are now"); again.onClick = [this] { processor.playAgain(); };
    content.addAndMakeVisible (keeper); keeper.setBounds (706, 366, 116, 28); keeper.setTooltip ("Puts everything you have set on the first empty card. It is saved with the song"); keeper.onClick = [this] { for (int i = 0; i < PluckProcessor::stores; ++i) if (! processor.kept (i)) { processor.keep (i); break; } };
    content.addAndMakeVisible (handle); handle.setBounds (834, 327, 244, 34); handle.setMouseCursor (MouseCursor::DraggingHandCursor); handle.setRepaintsOnMouseActivity (true); handle.setTooltip ("Drag from here to a track, a folder or the Studio's window. The file is kept in Documents, Plucked Sound"); handle.make = [this] { const auto f = inDocuments(); return processor.writeWav (f) ? f : File(); };
    content.addAndMakeVisible (saver); saver.setBounds (836, 366, 240, 28); saver.onClick = [this] { save(); };
    presets.getProperties().set ("framed", true); presets.addItemList (PluckProcessor::presetNames(), 1); presets.setTextWhenNothingSelected ("Choose a sound"); presets.setTitle ("Presets"); content.addAndMakeVisible (presets); presets.setBounds (190, 9, 230, 24); presets.onChange = [this] { processor.usePreset (presets.getSelectedItemIndex()); };

    int y = 404; groups.push_back ({ "The pluck", { 14, y, 732, 122 } }); choice (28, y + 38, 122, "string", "", "What is plucked"); choice (28, y + 86, 122, "way", "Notes", "Copied on tape: one pluck, at another speed for each key. Plucked afresh: each key at its own pitch");
    struct K { const char *id, *name, *help; }; int x = 196;
    for (const K& k : { K { "place", "Place", "Where it is plucked: the middle is 0.5. Pulling the string sets this too" }, { "pick", "Pick", "From the ball of the thumb to a hard plectrum" }, { "ring", "Ring", "How long it rings" }, { "body", "Body", "How much of the plate, chest or box is heard" }, { "slack", "Slack", "How far the pitch falls as the string settles" }, { "buzz", "Buzz", "The string rattles against what holds it" }, { "recorded", "Recorded", "For notes copied on tape: how much higher or lower the first pluck was recorded, in semitones. Higher makes slower, darker copies" }, { "vary", "Vary", "How much one pluck differs from the next" } }) { knob (x, y, k.id, k.name, k.help); x += 71; }
    groups.push_back ({ "The hand", { 754, y, 332, 122 } }); lever (768, y + 34, 140, "one", "One string", "One note at a time. A key pressed while another is held slides the string to it"); lever (768, y + 74, 140, "release", "Cut at release", "Letting go of a key cuts the tape. Off, each note rings until it dies"); knob (960, y, "slide", "Slide", "How long a slide takes. At 0 each key plucks again"); knob (1040, y, "output", "Output", "Loudness");
    y = 534; groups.push_back ({ "Ring modulator", { 14, y, 416, 122 } }); lever (28, y + 30, 70, "ringmod", "On", "Multiplies the pluck by another tone"); choice (28, y + 86, 116, "ringway", "Its pitch", "In step with each key, or always the same"); x = 190; for (const K& k : { K { "ringratio", "Ratio", "When it follows the key: its pitch against the note's" }, { "ringhz", "Fixed at", "When it is fixed: its pitch" }, { "ringmuch", "Amount", "How much is changed" }, { "ringrough", "Rough", "From a clean multiplier to hard-switching diodes" } }) { knob (x, y, k.id, k.name, k.help); x += 67; }
    groups.push_back ({ "Filter", { 438, y, 368, 122 } }); lever (452, y + 50, 62, "filter", "On", "Takes away, or lifts, part of the sound"); x = 556; for (const K& k : { K { "lowcut", "Low cut", "Takes away what is below" }, { "highcut", "High cut", "Takes away what is above" }, { "lift", "Lift", "Raises one part" }, { "lifthz", "Lift at", "Which part is raised" } }) { knob (x, y, k.id, k.name, k.help); x += 70; }
    groups.push_back ({ "Tape", { 814, y, 272, 122 } }); lever (828, y + 50, 62, "tape", "On", "Recorded on tape"); knob (960, y, "drive", "Drive", "How far it is recorded too loud"); knob (1040, y, "wobble", "Wobble", "An unsteady machine");
    y = 664; groups.push_back ({ "Razor blade", { 14, y, 286, 118 } }); lever (28, y + 32, 110, "over", "Turn over", "Each note backwards. Chop sets how long it is"); lever (28, y + 72, 90, "chop", "Chop", "Cuts each note to a length, in time with the song"); choice (160, y + 77, 122, "choplength", "Length", "The length of each piece of tape");
    groups.push_back ({ "Echo", { 308, y, 498, 118 } }); lever (322, y + 50, 62, "echo", "On", "Repeats off tape"); choice (400, y + 55, 122, "echosync", "Step", "In time with the song, or free"); x = 590; for (const K& k : { K { "echotime", "Time", "When it is free: the time between repeats" }, { "again", "Repeats", "How much goes round again" }, { "echomuch", "Amount", "How loud the repeats are" } }) { knob (x, y, k.id, k.name, k.help); x += 80; }
    groups.push_back ({ "Plate", { 814, y, 272, 118 } }); lever (828, y + 50, 62, "plate", "On", "A big metal plate, for reverberation"); knob (1040, y, "platemuch", "Amount", "How loud it is");
    content.addAndMakeVisible (help); help.setBounds (802, 9, 48, 25); help.setTooltip ("Opens the manual, a PDF"); help.onClick = [this] { openManual(); };
    content.addAndMakeVisible (about); about.setBounds (856, 9, 52, 25); about.setTooltip ("What this is"); about.onClick = [this] { card.show(); }; content.addChildComponent (card); card.setBounds (0, 0, width, height);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); timerCallback(); startTimerHz (40);
}
void PluckEditor::timerCallback()
{
    bench.look(); if (const int n = processor.changes; n != seen) { seen = n; bool room = false; for (auto* c : cards) c->refresh(); for (int i = 0; i < PluckProcessor::stores; ++i) room |= ! processor.kept (i); keeper.setEnabled (room); }
    const float db = Decibels::gainToDecibels (processor.level.load(), -50.0f); const int now = roundToInt (136 * jlimit (0.0f, 1.0f, (db + 50) / 50)); const auto say = bench.pulled() ? String (bench.percent()) + "% pulled" : MidiMessage::getMidiNoteName (processor.lastNote, true, true, 3) + ", pull the string and let go"; if (now != bar || say != said) { bar = now; said = say; repaint (0, 0, getWidth(), getHeight() * 44 / height); }
}
void PluckEditor::paint (Graphics& g)
{
    g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); backdrop.draw (g, 0);
    g.setFont (art::face (18.5f, true)); art::gold (g, "Plucked Sound", { 30, 6, 156, 30 }, Justification::centredLeft); g.setFont (art::face (12, false, true)); art::gold (g, said, { 440, 7, 350, 28 }, Justification::centredLeft); g.setColour (bar > 128 ? Colour (0xffe04a30) : Colour (0xffe2a03c)); g.fillRoundedRectangle (922.0f, 19.0f, (float) bar, 5.0f, 2);
    g.setFont (art::face (12.5f, true)); for (auto& x : groups) art::engraved (g, x.title, x.area.toFloat().withTrimmedLeft (22).withTrimmedTop (4).withHeight (18), Justification::centredLeft);
    g.setFont (art::face (11)); for (auto& c : controls) if (c.label.isNotEmpty()) { const auto r = c.part->getBounds().toFloat(); art::engraved (g, c.label, { r.getX() - (c.slider ? 6.0f : -2.0f), r.getY() - (c.slider ? 14.0f : 17.0f), r.getWidth() + 12, 15 }, c.slider ? Justification::centred : Justification::centredLeft); }
}
void PluckEditor::resized() { content.setBounds (0, 0, width, height); content.setTransform (AffineTransform::scale ((float) getWidth() / width)); }
