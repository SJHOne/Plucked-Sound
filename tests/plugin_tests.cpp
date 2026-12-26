// The plugin's own code, plucked with pretend mouse events. Usage: plugin_tests [picture file.png [scale [other]]]
#include "../plugin/Editor.h"
#include <cstdio>
using namespace juce;
AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static int failures = 0;
static void check (bool ok, const String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); failures += ! ok; }
struct Rig
{
    std::unique_ptr<AudioProcessor> base { createPluginFilter() }; PluckProcessor& p = static_cast<PluckProcessor&> (*base); std::unique_ptr<AudioProcessorEditor> e; Bench& b; int block;
    explicit Rig (int size = 256) : e ((p.setRateAndBufferSizeDetails (48000, size), p.prepareToPlay (48000, size), p.createEditor())), b (dynamic_cast<PluckEditor&> (*e).bench), block (size) {}
    MouseEvent event (Point<float> at, bool held) { return { Desktop::getInstance().getMainMouseSource(), at, ModifierKeys (held ? ModifierKeys::leftButtonModifier : 0), MouseInputSource::defaultPressure, 0, 0, 0, 0, &b, &b, Time(), at, Time(), 1, true }; }
    std::vector<float> run (double seconds, MidiBuffer m = {}) { std::vector<float> y; AudioBuffer<float> a (2, block); for (int i = 0; i < seconds * 48000 / block; ++i) { a.clear(); p.processBlock (a, m); y.insert (y.end(), a.getReadPointer (0), a.getReadPointer (0) + block); } return y; }
    std::vector<float> key (int note, float velocity, double seconds) { MidiBuffer m; m.addEvent (MidiMessage::noteOn (1, note, velocity), 3); return run (seconds, m); }
    void pull (float where, float much, bool letGo = true) { const auto a = b.end (0), z = b.end (1); const Point<float> at { a.x + where * (z.x - a.x), a.y }; b.mouseDown (event (at, true)); b.mouseDrag (event (at.translated (0, much), true)); if (letGo) b.mouseUp (event (at.translated (0, much), false)); }
    void set (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); } float get (const char* id) { return p.state.getRawParameterValue (id)->load(); }
};
static float peak (const std::vector<float>& y, size_t from = 0) { float m = 0; for (size_t i = from; i < y.size(); ++i) m = jmax (m, std::abs (y[i])); return m; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc > 2)
    {
        Rig r; if (argc > 3) { const double s = String (argv[3]).getDoubleValue(); r.e->setSize (roundToInt (PluckEditor::width * s), roundToInt (PluckEditor::height * s)); } if (argc > 4) { r.p.usePreset (3); r.set ("string", 1); }
        r.pull (0.3f, 55, false); File f (File::getCurrentWorkingDirectory().getChildFile (String::fromUTF8 (argv[2]))); f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (r.e->createComponentSnapshot (r.e->getLocalBounds()), out); return 0;
    }
    { Rig r; check (peak (r.run (0.3)) == 0, "silent until plucked"); r.pull (0.75f, 70); check (std::abs (r.get ("place") - 0.25f) < 0.01f, "where it is pulled sets the place, from the nearer end: " + String (r.get ("place"), 2)); const auto hard = r.run (1); check (peak (hard) > 0.1f && peak (hard) < 1, "and letting go sounds, peak " + String (peak (hard), 2)); r.run (12); Rig q; q.pull (0.75f, 15); const auto soft = q.run (1); check (peak (soft) < 0.7f * peak (hard) && peak (soft) > 0.01f, "a small pull is softer, peak " + String (peak (soft), 2)); Rig t; t.pull (0.5f, 1); check (peak (t.run (0.3)) == 0, "a click without a pull does nothing"); }
    { float least = 1, most = 0; for (int k = 0; k < PluckProcessor::presetNames().size(); ++k) { Rig a; a.p.usePreset (k); const float v = peak (a.key (38, 0.8f, 1.5)); std::printf ("      %-38s peak %.2f\n", PluckProcessor::presetNames()[k].toRawUTF8(), v); least = jmin (least, v); most = jmax (most, v); } check (least > 0.15f && most < 1, "every preset sounds, and none is too loud"); }
    { Rig r; r.p.usePreset (6); MemoryBlock m; r.p.getStateInformation (m); Rig a; a.p.setStateInformation (m.getData(), (int) m.getSize()); check (a.get ("ringmod") == 1 && a.get ("ringway") == 1, "settings are saved and come back"); }
    { Rig r; r.p.usePreset (2); MidiBuffer m; m.addEvent (MidiMessage::noteOn (1, 38, 0.8f), 0); r.run (0.2, {}); AudioBuffer<float> b (2, 256); r.p.processBlock (b, m); r.run (0.1); MidiBuffer n; n.addEvent (MidiMessage::noteOn (1, 45, 0.8f), 0); r.p.processBlock (b, n); r.run (0.5); check (std::abs (r.p.hertz - 110) < 1, "the tea chest slides to a second key: " + String (r.p.hertz.load(), 1)); }
    { Rig r; MidiBuffer m; m.addEvent (MidiMessage::noteOn (1, 45, 0.8f), 0); m.addEvent (MidiMessage::pitchWheel (1, 16383), 1); AudioBuffer<float> b (2, 256); r.p.processBlock (b, m); r.run (0.3); check (std::abs (r.p.hertz - 123.5) < 1, "the pitch wheel bends it a tone: " + String (r.p.hertz.load(), 1)); }
    { struct Head : AudioPlayHead { Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (60); return i; } } h; Rig r; r.p.setPlayHead (&h); r.set ("chop", 1); r.set ("choplength", 4); r.set ("tape", 0); const auto y = r.key (45, 0.8f, 1); check (peak (y, 20000) > 0.01f && peak (y, 24600) < 1e-5f, "chop keeps the song's time"); r.p.setPlayHead (nullptr); }
    { Rig r; auto* c = r.p.state.getParameter ("place"); struct Seen : AudioProcessorParameter::Listener { int starts = 0, ends = 0; void parameterValueChanged (int, float) override {} void parameterGestureChanged (int, bool s) override { s ? ++starts : ++ends; } } seen; c->addListener (&seen); r.pull (0.2f, 40); c->removeListener (&seen); check (seen.starts == 1 && seen.ends == 1, "a pull can be recorded by a song"); }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
