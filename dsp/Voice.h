#pragma once
#include "Common.h"
#include <xmmintrin.h>

namespace pluck
{
struct Mode { double hz, width, much; };
/** What is plucked. die: dB a second that a harmonic loses, and how much more for each 1000 c/s. fall: how far sharp a hard pluck starts, and for how long. */
struct Thing { const char* name; double base, stiff, floor, slope, dieLow, dieHigh, fall, fallTime, thud, thudLow, thudHigh, thudTime, at; bool tug; double level; std::array<Mode, 8> modes; };
constexpr int things = 3;
inline const Thing& thing (int i)
{
    static const Thing all[things] {
        { "Steel wire", 81.7, 2e-5, 0.09, 0.35, 4, 36, 0.004, 0.030, 0.25, 900, 3500, 0.004, 0.37, true, 1,
          { { { 326, 45, 2.6 }, { 490, 60, 0.55 }, { 655, 50, 4.2 }, { 820, 60, 1.2 }, { 1145, 70, 0.8 }, { 1310, 80, 1.7 }, { 1475, 90, 1.1 }, { 1800, 300, 0.5 } } } },
        { "Tea chest", 61.7, 0, 0.12, 1.0, 26, 75, 0.03, 0.050, 0.6, 70, 240, 0.018, 0.22, false, 1.15, { { { 98, 45, 2.2 }, { 178, 70, 1.5 }, { 290, 110, 0.8 }, { 430, 200, 0.4 }, {}, {}, {}, {} } } },
        { "Rubber band", 98, 0, 0.35, 0.75, 20, 30, 0.10, 0.070, 0.18, 400, 2500, 0.006, 0.13, false, 1, { { { 240, 120, 1.2 }, { 520, 160, 1.6 }, { 980, 260, 1.3 }, { 1900, 500, 0.6 }, {}, {}, {}, {} } } } };
    return all[std::clamp (i, 0, things - 1)];
}

/** How it is plucked. The middle of each amount, 1, is as in the trials. */
struct Pluck
{
    int kind = 0; double place = 0.37, pick = 1, hard = 1, ring = 1, body = 1, slack = 1, buzz = 0;
    bool tape = true;               // one recording at another speed for each note; otherwise each note is plucked at its own pitch
    double recorded = 1;            // the pitch of that recording, against the thing's own
};

/** The knock of the thumb: a burst of noise for each thing, at 48000 samples a second. */
struct Knocks
{
    static constexpr int length = 9600;
    std::array<std::vector<float>, things> noise;
    Knocks()
    {
        for (int k = 0; k < things; ++k)
        {
            const auto& t = thing (k); Random r; r.s = 1963u + (uint32_t) k; auto& n = noise[(size_t) k]; n.resize (length + 2); double a = 0, b = 0, c = 0, d = 0, most = 0; const double up = 1 - std::exp (-2 * pi * t.thudHigh / 48000), low = 1 - std::exp (-2 * pi * t.thudLow / 48000);
            for (int i = 0; i < length; ++i) { a += up * (r.bell() - a); b += up * (a - b); c += low * (b - c); d += low * (b - c - d); const double v = (b - c - d) * std::exp (-i / (t.thudTime * 48000)); n[(size_t) i] = (float) v; most = std::max (most, std::abs (v)); }
            for (auto& v : n) v = (float) (v / most);
        }
    }
};

/** One pluck, kept as its harmonics. Time inside it can run at any speed, and backwards. */
class Voice
{
public:
    static constexpr int most = 72;
    void start (const Pluck& p, double hz, double loud, double sampleRate, bool backwards, double seconds)
    {
        const auto& t = thing (p.kind); kind = p.kind; rate = sampleRate; over = backwards; base = p.tape ? t.base * p.recorded : hz; pitch = hz; speed = hz / base; gone = false; fading = -1; age = 0; count = 0; tick = 0; peak = 0; carrier = 0; rattle = p.buzz; level = loud;
        fall = p.hard * t.fall * p.slack; fallTime = t.fallTime; last = -1;
        double sum = 0; Random chance; chance.s = 77u + 13u * (uint32_t) p.kind; const double top = (2600 + 1800 * p.hard) * p.pick;
        for (int k = 1; k <= most; ++k)
        {
            const double f = k * base * std::sqrt (1 + t.stiff * k * k), luck = std::exp (0.18 * chance.bell()), turn = k > 1 ? 2 * pi * chance.even() : 0; if (f > 9000 || f * speed > rate * 0.42) break;
            double r = 0; for (auto& m : t.modes) if (m.width > 0) { const double off = (f - m.hz) / (m.width / 2); r += m.much / std::sqrt (1 + off * off); }
            // The plate sounds the tug on the wire's ends, which comes twice a turn, so the odd harmonics are weaker and soon gone.
            const double tug = t.tug && k % 2 == 1 && k > 1 ? (k == 3 ? 8 : k < 8 ? 3 : k < 11 ? 13 : 18) : 0;
            const double a = (std::abs (std::sin (k * pi * p.place)) + 0.12) / std::pow (k, t.slope) * (t.floor + p.body * r) * std::exp (-f / top) * luck * gain (-0.35 * tug);
            hzs[(size_t) count] = f; die[(size_t) count] = ((t.dieLow + t.dieHigh * f / 1000) + tug * 0.65 / 0.2) / p.ring * 0.115129; amp[(size_t) count] = a; phase[(size_t) count] = turn; sum += a * a / 2; ++count;
        }
        while (count % 4) { hzs[(size_t) count] = 0; die[(size_t) count] = 1; amp[(size_t) count] = 0; phase[(size_t) count] = 0; ++count; }
        scale = t.level * loud / (3.1 * std::sqrt (sum) + 1e-9); knock = t.thud * loud * 0.8 * std::sqrt (p.pick);
        const double T = over ? std::max (0.02, seconds) * speed : 0; now = T;
        for (int i = 0; i < count; ++i) { const auto n = (size_t) i; const double w = phase[n] + 2 * pi * hzs[n] * (T + fall * fallTime * (1 - std::exp (-T / fallTime))), a = amp[n] * scale * std::exp (-die[n] * T); x[n] = (float) (a * std::sin (w)); y[n] = (float) (a * std::cos (w)); }
    }
    bool sounding() const { return ! gone; }
    /** The blade: a few thousandths of a second, however long the note had to go. */
    void cut (double seconds = 0.004) { if (! gone && fading < 0) { fading = 1; fade = 1 / std::max (1.0, seconds * rate); } }
    bool cutting() const { return fading >= 0; }
    void retune (double hz) { pitch = hz; }
    double loudness() const { return gone ? 0 : peak; }
    double hertzNow() const { return pitch * bent; }
    double agedSeconds() const { return age / rate; }
    int kindOf() const { return kind; }

    double next (const Knocks& knocks, double bend)
    {
        if (gone) return 0;
        if (tick == 0) control (bend);
        tick = (tick + 1) % 16; ++age;
        __m128 all = _mm_setzero_ps();
        for (int i = 0; i < count; i += 4)
        {
            const __m128 X = _mm_loadu_ps (&x[(size_t) i]), Y = _mm_loadu_ps (&y[(size_t) i]), C = _mm_loadu_ps (&c[(size_t) i]), S = _mm_loadu_ps (&s[(size_t) i]);
            const __m128 nx = _mm_add_ps (_mm_mul_ps (X, C), _mm_mul_ps (Y, S)); _mm_storeu_ps (&y[(size_t) i], _mm_sub_ps (_mm_mul_ps (Y, C), _mm_mul_ps (X, S))); _mm_storeu_ps (&x[(size_t) i], nx); all = _mm_add_ps (all, nx);
        }
        alignas (16) float four[4]; _mm_store_ps (four, all); double v = four[0] + four[1] + four[2] + four[3];
        v *= 0.72 + 0.56 * early; early *= earlyStep;
        const double at = now * 48000; if (at >= 0 && at < Knocks::length) { const auto& n = knocks.noise[(size_t) kind]; const auto i = (size_t) at; v += knock * (n[i] + (at - (double) i) * (n[i + 1] - n[i])); }
        if (rattle > 0) { const double edge = 0.35 * level * (1 - 0.75 * rattle); if (v < -edge) { const double past = -edge - v; v = -edge + rattle * 1.4 * past; } }      // the wire strikes the plate, and is thrown back
        if (now < 0.0012) v *= std::max (0.0, now / 0.0012);
        now += (over ? -1 : 1) * step; if (over && now <= 0) gone = true;
        if (fading >= 0) { v *= fading; fading -= fade; if (fading <= 0) gone = true; }
        peak = std::max (std::abs (v), peak * 0.9995); return v;
    }
    double carrier = 0;             // the turn of a ring modulator that follows this note
private:
    void control (double bend)
    {
        bent = bend; const double go = pitch / base * bend; step = go / rate; early = std::exp (-now / 0.05); earlyStep = std::exp ((over ? 1 : -1) * step / 0.05);
        const double sharp = 1 + fall * std::exp (-now / fallTime), want = go * sharp;
        if (std::abs (want / last - 1) > 1e-6)
        {
            last = want; const double way = over ? -1 : 1;
            for (int i = 0; i < count; ++i) { const auto n = (size_t) i; const double w = 2 * pi * hzs[n] * want / rate; if (w > 2.9) { c[n] = s[n] = 0; continue; } const double q = std::exp (-way * die[n] * step); c[n] = (float) (q * std::cos (w)); s[n] = (float) (way * q * std::sin (w)); }
        }
        if (++rest >= 32 && ! over)
        {
            rest = 0; const auto quiet = [&] (int i) { const auto n = (size_t) i; return std::abs (x[n]) + std::abs (y[n]) < 2e-5f; };
            while (count > 0 && quiet (count - 1) && quiet (count - 2) && quiet (count - 3) && quiet (count - 4)) count -= 4;
            if (count == 0 && now > 0.2) gone = true;
        }
    }
    std::array<float, most + 4> x {}, y {}, c {}, s {}; std::array<double, most + 4> hzs {}, die {}, amp {}, phase {};
    int count = 0, kind = 0, tick = 0, rest = 0; bool gone = true, over = false; double rate = 48000, base = 82, pitch = 82, speed = 1, bent = 1, step = 0, now = 0, early = 0, earlyStep = 1, fall = 0, fallTime = 0.03, last = -1, scale = 1, knock = 0, level = 1, rattle = 0, fading = -1, fade = 0, peak = 0, age = 0;
};
}
