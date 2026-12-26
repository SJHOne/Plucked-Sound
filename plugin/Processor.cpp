#include "Processor.h"
#include "Editor.h"
using namespace juce;

const StringArray& PluckProcessor::steps() { static const StringArray s { "1/32", "1/16 triplet", "1/16", "1/8 triplet", "1/8", "1/8 dotted", "1/4", "1/2" }; return s; }
double PluckProcessor::stepBeats (int i) { static const double b[] = { 0.125, 1 / 6.0, 0.25, 1 / 3.0, 0.5, 0.75, 1, 2 }; return b[jlimit (0, 7, i)]; }

static AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto number = [&] (const char* id, const char* name, float lo, float hi, float def, const char* unit, int places, float middle = 0)
    {
        NormalisableRange<float> range (lo, hi); if (middle > 0) range.setSkewForCentre (middle);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID (id, 1), name, range, def, AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([places] (float v, int) { return places > 0 ? String (v, places) : String (roundToInt (v)); })));
    };
    auto toggle = [&] (const char* id, const char* name, bool on) { layout.add (std::make_unique<AudioParameterBool> (ParameterID (id, 1), name, on)); };
    auto choice = [&] (const char* id, const char* name, StringArray of, int def) { layout.add (std::make_unique<AudioParameterChoice> (ParameterID (id, 1), name, of, def)); };
    choice ("string", "String", { "Steel wire", "Tea chest", "Rubber band" }, 0);
    choice ("way", "Notes", { "Copied on tape", "Plucked afresh" }, 0);
    number ("place", "Place", 0.02f, 0.5f, 0.37f, "", 2); number ("pick", "Pick", 0, 10, 5, "", 1); number ("ring", "Ring", 0, 10, 5, "", 1); number ("body", "Body", 0, 10, 5, "", 1); number ("slack", "Slack", 0, 10, 5, "", 1); number ("buzz", "Buzz", 0, 10, 0, "", 1);
    number ("recorded", "Recorded At", -24, 24, 0, "semitones", 0); number ("vary", "Vary", 0, 10, 0, "", 1); toggle ("one", "One String", false); number ("slide", "Slide", 0, 1000, 120, "ms", 0, 200); toggle ("release", "Cut At Release", true);
    toggle ("over", "Turn Over", false); toggle ("chop", "Chop", false); choice ("choplength", "Chop Length", PluckProcessor::steps(), 2);
    toggle ("ringmod", "Ring Modulator", false); choice ("ringway", "Ring Pitch", { "Follows the key", "Fixed" }, 0); number ("ringratio", "Ring Ratio", 0.25f, 4, 1.5f, "", 2, 1.2f); number ("ringhz", "Ring Frequency", 1, 4000, 187, "c/s", 0, 250); number ("ringmuch", "Ring Amount", 0, 10, 10, "", 1); number ("ringrough", "Ring Roughness", 0, 10, 0, "", 1);
    toggle ("filter", "Filter", false); number ("lowcut", "Low Cut", 20, 2000, 30, "c/s", 0, 200); number ("highcut", "High Cut", 100, 16000, 8000, "c/s", 0, 1500); number ("lift", "Lift", 0, 18, 0, "dB", 1); number ("lifthz", "Lift Frequency", 60, 4000, 330, "c/s", 0, 500);
    toggle ("tape", "Tape", true); number ("drive", "Tape Drive", 0, 10, 3, "", 1); number ("wobble", "Wobble", 0, 10, 0, "", 1);
    toggle ("echo", "Echo", false); choice ("echosync", "Echo Step", [] { auto s = PluckProcessor::steps(); s.insert (0, "Free"); return s; }(), 0); number ("echotime", "Echo Time", 20, 2000, 390, "ms", 0, 350); number ("again", "Echo Repeats", 0, 10, 4.5f, "", 1); number ("echomuch", "Echo Amount", 0, 10, 4.5f, "", 1);
    toggle ("plate", "Plate", false); number ("platemuch", "Plate Amount", 0, 10, 3.5f, "", 1);
    number ("output", "Output", -24, 12, 0, "dB", 1);
    return layout;
}
PluckProcessor::PluckProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo())), state (*this, nullptr, "PluckedSound", makeParameters()) {}
bool PluckProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto& s = l.getMainOutputChannelSet(); return l.inputBuses.isEmpty() && (s == AudioChannelSet::mono() || s == AudioChannelSet::stereo()); }
void PluckProcessor::prepareToPlay (double sampleRate, int) { engine.prepare (sampleRate); asked = -1; wheel = 0; }

pluck::Settings PluckProcessor::settings (bool still) const
{
    pluck::Settings s; auto& p = s.pluck; p.kind = (int) value ("string"); p.tape = value ("way") < 0.5f; p.place = value ("place"); p.pick = std::pow (2.0, (value ("pick") - 5) / 2.5); p.ring = std::pow (2.0, (value ("ring") - 5) / 1.7); p.body = value ("body") / 5; p.slack = value ("slack") <= 5 ? value ("slack") / 5 : 1 + (value ("slack") - 5) * 0.8; p.buzz = value ("buzz") / 10; p.recorded = std::pow (2.0, value ("recorded") / 12);
    s.vary = value ("vary") / 10; s.one = value ("one") > 0.5f; s.glide = value ("slide") / 1000; s.cutAtRelease = value ("release") > 0.5f; s.over = value ("over") > 0.5f; s.bend = still ? 1 : std::pow (2.0, wheel / 12);
    const auto beats = [&] (int i) { return stepBeats (i) * 60 / tempo; }; s.chop = value ("chop") > 0.5f ? beats ((int) value ("choplength")) : 0;
    s.ring = { value ("ringmod") > 0.5f, value ("ringway") < 0.5f, value ("ringhz"), value ("ringratio"), value ("ringmuch") / 10, value ("ringrough") / 10 };
    s.filter = { value ("filter") > 0.5f, value ("lowcut"), value ("highcut"), value ("lift"), value ("lifthz") };
    if (value ("tape") > 0.5f) { s.drive = jmax (0.001, value ("drive") / 10.0); s.wobble = value ("wobble") / 5; }
    if (value ("echo") > 0.5f) s.echo = value ("echomuch") / 10; const int step = (int) value ("echosync"); s.echoTime = step == 0 ? value ("echotime") / 1000 : beats (step - 1); s.again = value ("again") / 10;
    if (value ("plate") > 0.5f) s.plate = value ("platemuch") / 10; s.output = Decibels::decibelsToGain (value ("output")); return s;
}

void PluckProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& messages)
{
    ScopedNoDenormals noDenormals; const int total = buffer.getNumSamples(); if (total == 0) return;
    if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) if (const auto b = p->getBpm()) if (*b > 1) tempo = *b;
    auto s = settings(); auto* out = buffer.getWritePointer (0); auto next = messages.begin(); float peak = 0;
    if (const float hard = asked.exchange (-1); hard >= 0) { engine.on (lastNote, hard, s, true); ++plucks; }
    for (int i = 0; i < total; ++i)
    {
        for (; next != messages.end() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage();
            if (m.isNoteOn()) { engine.on (m.getNoteNumber(), m.getFloatVelocity(), s); lastNote = m.getNoteNumber(); lastHard = m.getFloatVelocity(); ++plucks; } else if (m.isNoteOff()) engine.off (m.getNoteNumber(), s);
            else if (m.isPitchWheel()) { wheel = 2.0 * (m.getPitchWheelValue() - 8192) / 8192; s.bend = std::pow (2.0, wheel / 12); } else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
        }
        out[i] = (float) engine.next (s); peak = jmax (peak, std::abs (out[i]));
    }
    messages.clear(); for (int ch = 1; ch < buffer.getNumChannels(); ++ch) buffer.copyFrom (ch, 0, buffer, 0, 0, total);
    level = (float) engine.loudness(); hertz = (float) engine.hertzNow();
}

// Stores.
bool PluckProcessor::kept (int i) const { return isPositiveAndBelow (i, (int) stores) && store[(size_t) i].isValid(); }
void PluckProcessor::keep (int i)
{
    if (! isPositiveAndBelow (i, (int) stores)) return; ValueTree t ("STORE"); t.setProperty ("place", i, nullptr); t.setProperty ("note", lastNote.load(), nullptr);
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (p->getParameterID() != "output") t.setProperty ("p_" + p->getParameterID(), p->convertFrom0to1 (p->getValue()), nullptr);
    store[(size_t) i] = t; ++changes;
}
void PluckProcessor::recall (int i)
{
    if (! kept (i)) return; const auto& t = store[(size_t) i]; lastNote = jlimit (0, 127, (int) t["note"]);
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (const Identifier id ("p_" + p->getParameterID()); t.hasProperty (id)) if (const float v = p->convertTo0to1 ((float) t[id]); std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
}
void PluckProcessor::clear (int i) { if (kept (i)) { store[(size_t) i] = {}; ++changes; } }
float PluckProcessor::stored (int i, const char* id) const { return kept (i) ? (float) store[(size_t) i].getProperty (Identifier ("p_" + String (id)), 0.0f) : 0; }
int PluckProcessor::storedKind (int i) const { return jlimit (0, pluck::things - 1, roundToInt (stored (i, "string"))); }
float PluckProcessor::storedPlace (int i) const { return stored (i, "place"); }
int PluckProcessor::storedNote (int i) const { return kept (i) ? (int) store[(size_t) i]["note"] : 0; }
String PluckProcessor::describe (int i) const
{
    if (! kept (i)) return "Empty"; StringArray s { pluck::thing (storedKind (i)).name }; for (auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> { { "over", "turned over" }, { "chop", "chopped" }, { "ringmod", "ring modulator" }, { "filter", "filter" }, { "echo", "echo" }, { "plate", "plate" } }) if (stored (i, id) > 0.5f) s.add (name); return s.joinIntoString (", ");
}
std::vector<float> PluckProcessor::rendered (double rate) const
{
    auto e = std::make_unique<pluck::Engine>(); e->prepare (rate); const auto s = settings (true); e->on (lastNote, lastHard, s, true); std::vector<float> y; const int most = (int) (rate * 15), least = (int) (rate * 0.25), wait = (int) (rate * 1.5); int quiet = 0;
    // Until it has died away, echoes and all; the longest gap between echoes is 2 seconds.
    const int patience = s.echo > 0 ? (int) (rate * (s.echoTime + 0.3)) : s.plate > 0 ? wait / 2 : least; for (int i = 0; i < most && (e->sounding() > 0 || quiet < patience); ++i) { y.push_back ((float) e->next (s)); quiet = std::abs (y.back()) < 0.0003f ? quiet + 1 : 0; if (quiet > rate * 3) break; }
    y.resize (y.size() - (size_t) jmax (0, quiet - (int) (rate * 0.02))); const int fade = jmin ((int) y.size(), (int) (rate * 0.05)); for (int i = 0; i < fade; ++i) y[y.size() - 1 - (size_t) i] *= (float) i / (float) fade; return y;
}
bool PluckProcessor::writeWav (const File& f) const
{
    const auto y = rendered (48000); if (y.empty() || ! f.getParentDirectory().createDirectory() || ! f.deleteFile()) return false; std::unique_ptr<OutputStream> out = f.createOutputStream(); if (out == nullptr) return false;
    WavAudioFormat wav; auto w = wav.createWriterFor (out, AudioFormatWriterOptions().withSampleRate (48000).withNumChannels (1).withBitsPerSample (24)); if (w == nullptr) return false; const float* const data[] = { y.data() }; return w->writeFromFloatArrays (data, 1, (int) y.size());
}

void PluckProcessor::getStateInformation (MemoryBlock& block)
{
    auto t = state.copyState(); t.setProperty ("lastnote", lastNote.load(), nullptr); for (auto& s : store) if (s.isValid()) t.appendChild (s.createCopy(), nullptr); if (auto xml = t.createXml()) copyXmlToBinary (*xml, block);
}
void PluckProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return; auto t = ValueTree::fromXml (*xml);
    for (auto& s : store) s = {}; for (int i = t.getNumChildren(); --i >= 0;) if (auto c = t.getChild (i); c.hasType ("STORE")) { t.removeChild (i, nullptr); if (const int at = c["place"]; isPositiveAndBelow (at, (int) stores)) store[(size_t) at] = c; }
    lastNote = jlimit (0, 127, (int) t.getProperty ("lastnote", 40)); state.replaceState (t); ++changes;
}

// Each lists only what differs from the standard settings, which are the steel wire copied on tape. In the order of the trials.
struct Preset { const char* name; std::vector<std::pair<const char*, double>> values; };
static const std::vector<Preset>& presets()
{
    static const std::vector<Preset> all {
        { "Steel wire, dry", { { "tape", 0 } } }, { "Tea-chest bass", { { "string", 1 }, { "place", 0.22 }, { "drive", 5 } } }, { "Tea chest, leaning on the broomstick", { { "string", 1 }, { "place", 0.22 }, { "one", 1 }, { "slide", 250 }, { "drive", 5 } } }, { "Rubber band", { { "string", 2 }, { "place", 0.13 }, { "drive", 5 } } },
        { "Steel wire, tape pushed hard", { { "drive", 10 } } }, { "Ring modulator, following the key", { { "drive", 5 }, { "ringmod", 1 }, { "plate", 1 } } }, { "Ring modulator, fixed", { { "drive", 5 }, { "ringmod", 1 }, { "ringway", 1 }, { "plate", 1 } } },
        { "Tape echo and plate", { { "drive", 7 }, { "echo", 1 }, { "echosync", 6 }, { "plate", 1 } } }, { "Backwards, through the plate", { { "tape", 0 }, { "over", 1 }, { "chop", 1 }, { "choplength", 7 }, { "release", 0 }, { "plate", 1 }, { "platemuch", 10 } } } };
    return all;
}
StringArray PluckProcessor::presetNames() { StringArray n; for (auto& p : presets()) n.add (p.name); return n; }
void PluckProcessor::usePreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw))
    {
        if (p->getParameterID() == "output") continue; float v = p->getDefaultValue(); for (auto& [id, plain] : presets()[(size_t) index].values) if (p->getParameterID() == id) v = p->convertTo0to1 ((float) plain);
        if (std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
    }
}
AudioProcessorEditor* PluckProcessor::createEditor() { return new PluckEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PluckProcessor(); }
