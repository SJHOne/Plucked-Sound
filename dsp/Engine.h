#pragma once
#include "Voice.h"
#include "Treatment.h"

namespace pluck
{
struct Settings
{
    Pluck pluck; double vary = 0; bool one = false, cutAtRelease = true, over = false; double glide = 0.12;         // seconds, when one string slides
    double chop = 0;                                                                        // seconds; 0 is off
    struct { bool on = false, follow = true; double hz = 187, ratio = 1.5, much = 1, rough = 0; } ring;
    struct { bool on = false; double low = 30, high = 8000, lift = 0, liftHz = 330; } filter;
    double drive = 0, wobble = 0, echo = 0, echoTime = 0.387, again = 0.45, plate = 0, output = 1, bend = 1;
};

class Engine
{
public:
    static constexpr int voices = 12;
    void prepare (double r) { rate = r; reset(); }
    void reset()
    {
        for (auto& v : voice) v = {}; held.fill (-1); chance = {}; slide = 1; phase = 0; tick = 0; fresh = true; tape.prepare (rate); echo.prepare (rate); plate.prepare (rate); for (auto& f : filters) f.clear(); amount = {}; stack.clear(); stack.reserve (128); shown = 0;
    }
    /** note: may lie between keys. hard: 0 to 1, where 0.8 is as in the trials. ringing: left to die away, whatever the key does. */
    void on (double note, double hard, const Settings& s, bool ringing = false)
    {
        if (s.one)
        {
            stack.erase (std::remove (stack.begin(), stack.end(), (int) note), stack.end()); if (stack.size() < 127 && ! ringing) stack.push_back ((int) note);
            if (s.glide > 0 && stack.size() > 1 && current >= 0 && voice[(size_t) current].sounding() && ! voice[(size_t) current].cutting()) { goTo (note, s); held[(size_t) current] = (int) note; return; }
            for (auto& v : voice) v.cut();
        }
        int best = 0; double least = 1e9; for (int i = 0; i < voices; ++i) { const auto& v = voice[(size_t) i]; const double much = v.sounding() ? v.loudness() + 1 / (1 + v.agedSeconds()) : -1; if (much < least) { least = much; best = i; } }
        auto p = s.pluck; double cents = 0; p.hard = std::max (0.15, hard / 0.8) * p.hard; double loud = 0.25 + 0.75 * hard / 0.8;
        if (s.vary > 0) { if (! p.tape) { p.place = std::clamp (p.place * (1 + 0.25 * s.vary * chance.bell()), 0.02, 0.5); cents = 12 * s.vary * chance.bell(); p.hard *= 1 + 0.25 * s.vary * chance.bell(); } loud *= 1 + 0.12 * s.vary * chance.bell(); }
        const double hz = hertz (note + cents / 100), length = s.chop > 0 ? s.chop : 1.5; auto& v = voice[(size_t) best]; v.start (p, hz, 0.5 * loud, rate, s.over, length); held[(size_t) best] = ringing ? -1 : (int) note; left[(size_t) best] = s.chop > 0 && ! s.over ? s.chop * rate : -1; v.carrier = 0; current = best; from = to = hz; slide = 1; shown = p.place;
    }
    void off (int note, const Settings& s)
    {
        stack.erase (std::remove (stack.begin(), stack.end(), note), stack.end());
        if (s.one && ! stack.empty() && current >= 0 && held[(size_t) current] == note) { if (s.glide > 0) goTo (stack.back(), s); held[(size_t) current] = stack.back(); return; }
        for (int i = 0; i < voices; ++i) if (held[(size_t) i] == note) { held[(size_t) i] = -1; if (s.cutAtRelease) voice[(size_t) i].cut(); }
    }
    void allOff() { stack.clear(); for (auto& v : voice) v.cut(); held.fill (-1); }

    double next (const Settings& s)
    {
        if (tick == 0) control (s);
        tick = (tick + 1) % 16;
        if (slide < 1) { slide = std::min (1.0, slide + slideStep); const double e = slide * slide * (3 - 2 * slide); voice[(size_t) current].retune (from * std::pow (to / from, e)); }
        phase += fixedHz / rate; phase -= std::floor (phase); const double shared = wave (phase, s);
        double plain = 0, rung = 0;
        for (int i = 0; i < voices; ++i)
        {
            auto& v = voice[(size_t) i]; if (! v.sounding()) continue;
            if (left[(size_t) i] >= 0 && --left[(size_t) i] <= 0) { v.cut(); left[(size_t) i] = -1; }
            const double x = v.next (knocks, bend); plain += x; if (! s.ring.on && amount[0] < 1e-4) continue;
            double c = shared; if (s.ring.follow) { v.carrier += v.hertzNow() * s.ring.ratio / rate; v.carrier -= std::floor (v.carrier); c = wave (v.carrier, s); } rung += x * c;
        }
        double y = plain + amount[0] * (1.25 * rung - 0.75 * plain);
        if (amount[1] > 1e-4) { double f = y; for (auto& b : filters) f = b.next (f); y += amount[1] * (f - y); }
        { const double t = tape.next (y * 2, amount[7]); if (amount[2] > 1e-4) y += amount[2] * (0.5 * t * makeup - y); }
        const double dry = y; y += amount[3] * echo.next (dry, s.echoTime, s.again) + amount[4] * 0.16 * plate.next (dry); y *= amount[5];
        const double m = std::abs (y); return m < 0.7 ? y : std::copysign (0.7 + 0.3 * std::tanh ((m - 0.7) / 0.3), y);
    }
    int sounding() const { int n = 0; for (auto& v : voice) n += v.sounding(); return n; }
    double loudness() const { double m = 0; for (auto& v : voice) m = std::max (m, v.loudness()); return m; }
    double hertzNow() const { return current >= 0 && voice[(size_t) current].sounding() ? voice[(size_t) current].hertzNow() : 0; }
    double placeNow() const { return shown; }
private:
    static double wave (double turn, const Settings& s) { const double c = std::sin (2 * pi * turn); return s.ring.rough > 0 ? mix (c, std::tanh (4 * c), s.ring.rough) : c; }       // diodes switch it over
    void goTo (double note, const Settings& s) { auto& v = voice[(size_t) current]; const double e = slide * slide * (3 - 2 * slide); from = slide < 1 ? from * std::pow (to / from, e) : to; to = hertz (note); slide = 0; slideStep = 1 / std::max (1.0, s.glide * rate); v.retune (from); }
    void control (const Settings& s)
    {
        const double k = fresh ? 1 : towards (0.015, rate / 16), goal[] = { s.ring.on ? s.ring.much : 0.0, s.filter.on ? 1.0 : 0.0, s.drive > 0 || s.wobble > 0 ? 1.0 : 0.0, s.echo, s.plate, s.output, s.drive, s.wobble }; fresh = false;
        for (size_t i = 0; i < 8; ++i) amount[i] += k * (goal[i] - amount[i]);
        bend += k * (s.bend - bend); fixedHz = s.ring.hz;
        const double d = 0.3 + 2.4 * amount[6]; tape.set (d, mix (12000, 4200, std::min (1.0, amount[6]))); makeup = 1 + 1.3 * amount[6];
        if (s.filter.on || amount[1] > 1e-4) { const auto& f = s.filter; auto z = [] (Biquad& b, auto set) { const double a = b.z1, c = b.z2; set (b); b.z1 = a; b.z2 = c; }; z (filters[0], [&] (Biquad& b) { high (b, f.low); }); z (filters[1], [&] (Biquad& b) { b.low (f.high, rate); }); z (filters[2], [&] (Biquad& b) { b.peak (f.liftHz, f.lift, 1.6, rate); }); }
    }
    void high (Biquad& b, double f) const { const double w = 2 * pi * std::min (f, rate * 0.45) / rate, c = std::cos (w), a = std::sin (w) / 1.41421356; b.set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }

    Knocks knocks; std::array<Voice, voices> voice; std::array<int, voices> held {}; std::array<double, voices> left {}; std::vector<int> stack; Random chance; Tape tape; Echo echo; Plate plate; std::array<Biquad, 3> filters; std::array<double, 8> amount {};
    double rate = 48000, phase = 0, fixedHz = 187, bend = 1, makeup = 1, from = 82, to = 82, slide = 1, slideStep = 0, shown = 0.37; int tick = 0, current = -1; bool fresh = true;
};
}
