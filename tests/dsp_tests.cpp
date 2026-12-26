// The engine's promises, measured.
#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <xmmintrin.h>
using namespace pluck;
using Sound = std::vector<double>;
static int failures = 0;
static void check (bool ok, const char* what, double v = 0) { std::printf ("%s  %s: %.4g\n", ok ? "ok  " : "FAIL", what, v); failures += ! ok; }
static double dB (double x) { return 20 * std::log10 (x + 1e-12); }
static double rms (const Sound& y, double from, double to, double rate = 48000) { double t = 0; const auto a = (size_t) (from * rate), b = std::min (y.size(), (size_t) (to * rate)); for (size_t i = a; i < b; ++i) t += y[i] * y[i]; return std::sqrt (t / (double) (b - a)); }
static double peak (const Sound& y) { double m = 0; for (double v : y) m = std::max (m, std::abs (v)); return m; }
static double at (const Sound& y, double hz, double from, double to, double rate = 48000)
{
    double c = 0, s = 0, n = 0; const auto a = (size_t) (from * rate), b = (size_t) (to * rate); for (size_t i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * (double) (i - a) / (double) (b - a)); c += w * y[i] * std::cos (2 * pi * hz * (double) i / rate); s += w * y[i] * std::sin (2 * pi * hz * (double) i / rate); n += w; }
    return 2 * std::sqrt (c * c + s * s) / n;
}
/** The strongest pitch between two. */
static double tone (const Sound& y, double lo, double hi, double from, double to) { double m = 0, f = 0; for (double x = lo; x < hi; x *= 1.0008) { const double v = at (y, x, from, to); if (v > m) { m = v; f = x; } } return f; }
static Sound run (double seconds, const Settings& s, const std::function<void (Engine&, double)>& hands, double rate = 48000, Engine* use = nullptr)
{
    Engine own; Engine& e = use != nullptr ? *use : own; if (use == nullptr) e.prepare (rate); Sound y; const int n = (int) (seconds * rate), every = (int) (rate / 100);
    for (int i = 0; i < n; ++i) { if (i % every == 0) hands (e, i / every * 0.01); y.push_back (e.next (s)); } return y;
}
static bool now (double t, double when) { return std::abs (t - when) < 0.001; }
static std::function<void (Engine&, double)> once (double note, const Settings& s, double hard = 0.8) { return [=] (Engine& e, double t) { if (now (t, 0)) e.on (note, hard, s); }; }
int main()
{
    _mm_setcsr (_mm_getcsr() | 0x8040); const Settings dry;
    check (peak (run (0.5, dry, [] (Engine&, double) {})) == 0, "silent until plucked");
    for (int k = 0; k < things; ++k)
    {
        Settings s; s.pluck.kind = k; s.pluck.place = thing (k).at; std::printf ("%s\n", thing (k).name); double least = 9, most = 0;
        for (bool tape : { true, false }) { s.pluck.tape = tape; double worst = 0; for (int n : { 26, 38, 50, 62 }) { const auto y = run (1.3, s, once (n, s)); const double f = hertz (n), got = tone (y, f * 0.94, f * 1.07, tape && k == 2 ? 0.7 : 0.3, tape && k == 2 ? 1.2 : 0.9); worst = std::max (worst, std::abs (1200 * std::log2 (got / f))); least = std::min (least, peak (y)); most = std::max (most, peak (y)); } check (worst < 6, tape ? "copied on tape, in tune, cents" : "plucked at its own pitch, in tune, cents", worst); }
        check (least > 0.2 && most < 0.95, "loud enough and not too loud, most", most); std::printf ("      least %.2f\n", least);
    }
    {   // The steel wire, as measured from the recording: the fourth harmonic is the loudest, and even ones outlast odd.
        const auto y = run (1, dry, once (69 + 12 * std::log2 (81.7 / 440), dry)); std::array<double, 21> h {}; for (int k = 1; k <= 20; ++k) h[(size_t) k] = dB (at (y, 81.7 * k * std::sqrt (1 + 2e-5 * k * k), 0.10, 0.35)); double top = -200; int which = 0; for (int k = 1; k <= 20; ++k) if (h[(size_t) k] > top) { top = h[(size_t) k]; which = k; }
        check (which == 4, "the wire's fourth harmonic is the loudest", which); double e = 0, o = 0; for (int k = 9; k <= 19; k += 2) { o += h[(size_t) k] / 6; e += h[(size_t) (k + 1)] / 6; } check (e > o + 8, "even ones stand out, dB", e - o);
        const double real[] = { -9, -9, -31, 0, -15, -13, -13, -8, -22, -13, -31, -30, -42, -19, -48, -16, -51, -20 }; double off = 0; for (int k = 1; k <= 18; ++k) off += std::abs (h[(size_t) k] - top - real[k - 1]) / 18; check (off < 6, "harmonics against the recording's, dB apart", off);
    }
    {   // Slowed tape is longer and darker; plucked at its own pitch it is not.
        const auto life = [&] (bool tape, double n) { Settings s; s.pluck.tape = tape; const auto y = run (1.5, s, once (n, s)); return dB (rms (y, 0.05, 0.15) / rms (y, 0.9, 1.1)); }; check (life (true, 64) > life (true, 40) + 4, "a slower copy lasts longer, dB", life (true, 64) - life (true, 40));
    }
    {   // Backwards is the same sound the other way round.
        Settings s; s.chop = 0.8; auto f = run (1, s, once (45, s)); s.over = true; auto b = run (1, s, once (45, s)); check (rms (b, 0.6, 0.78) > 2 * rms (b, 0.02, 0.2), "backwards, it swells, dB", dB (rms (b, 0.6, 0.78) / rms (b, 0.02, 0.2))); check (rms (b, 0.82, 1) < 1e-5, "and stops dead", rms (b, 0.82, 1));
        const size_t n = 38400; double left = 0, all = 0; for (int d = -40; d <= 40; ++d) { double l = 0, a = 0; for (size_t i = 6000; i < 34000; ++i) { const double r = b[(size_t) ((int) (n - i) + d)]; l += (f[i] - r) * (f[i] - r); a += f[i] * f[i]; } if (all == 0 || l < left) left = l; all = a; } check (left < 0.01 * all, "it is the pluck itself reversed, dB left", 10 * std::log10 (left / all));
    }
    {   // The blade.
        Settings s; s.chop = 0.2; const auto y = run (0.6, s, once (45, s)); check (rms (y, 0.1, 0.19) > 0.01 && peak (Sound (y.begin() + 9900, y.end())) < 1e-6, "chop cuts a note short"); s.chop = 0;
        const auto r = run (0.6, s, [&] (Engine& e, double t) { if (now (t, 0)) e.on (45, 0.8, s); if (now (t, 0.2)) e.off (45, s); }); check (peak (Sound (r.begin() + 9900, r.end())) < 1e-6, "and so does letting go of the key"); s.cutAtRelease = false;
        const auto k = run (0.6, s, [&] (Engine& e, double t) { if (now (t, 0)) e.on (45, 0.8, s); if (now (t, 0.2)) e.off (45, s); }); check (rms (k, 0.4, 0.6) > 0.005, "unless it is left to ring");
        double step = 0; for (size_t i = 9500; i < 9900; ++i) step = std::max (step, std::abs (r[i] - r[i - 1])); check (step < 0.12, "a cut does not click", step);
    }
    {   // One string: a slide with no new pluck.
        Settings s; s.one = true; s.glide = 0.15; s.pluck.kind = 1; const auto y = run (1, s, [&] (Engine& e, double t) { if (now (t, 0)) e.on (38, 0.8, s); if (now (t, 0.2)) e.on (45, 0.8, s); }); const double f = tone (y, 100, 125, 0.4, 0.8); check (std::abs (f / hertz (45) - 1) < 0.01, "held notes slide to the next pitch", f);
        Engine e; e.prepare (48000); e.on (38, 0.8, s); for (int i = 0; i < 4800; ++i) e.next (s); e.on (45, 0.8, s); for (int i = 0; i < 480; ++i) e.next (s); check (e.sounding() == 1, "on one string", e.sounding());
    }
    {   // Ring modulator: sum and difference.
        Settings s; s.ring.on = true; s.ring.follow = false; s.ring.hz = 187; const auto y = run (1, s, once (45, s)), p = run (1, dry, once (45, dry)); const double f = tone (p, 430, 450, 0.2, 0.8); check (at (y, f + 187, 0.2, 0.8) > 8 * at (p, f + 187, 0.2, 0.8) && at (y, f - 187, 0.2, 0.8) > 4 * at (p, f - 187, 0.2, 0.8), "a fixed ring modulator adds sum and difference", f);
        s.ring.follow = true; s.ring.ratio = 1.5; const auto a = run (1, s, once (45, s)); check (at (a, 110 * 0.5, 0.2, 0.8) > 10 * at (p, 55, 0.2, 0.8), "one that follows keeps in step with the note", dB (at (a, 55, 0.2, 0.8) / at (p, 55, 0.2, 0.8)));
    }
    {   // Filter, echo, plate.
        Settings s; s.filter.on = true; s.filter.high = 400; const auto y = run (1, s, once (45, s)), p = run (1, dry, once (45, dry)); check (at (y, 1540, 0, 0.3) < 0.15 * at (p, 1540, 0, 0.3), "the filter takes the top off"); s = {}; s.echo = 0.5; s.echoTime = 0.4; s.chop = 0.1; const auto e = run (1, s, once (45, s)); check (rms (e, 0.4, 0.5) > 0.01 && rms (e, 0.2, 0.38) < 1e-4, "the echo comes when it should", rms (e, 0.4, 0.5)); s.echo = 0; s.plate = 1; const auto r = run (3, s, once (45, s)); check (rms (r, 0.5, 1) > 1e-3 && rms (r, 2.5, 3) < rms (r, 0.5, 1) * 0.1, "the plate rings on", dB (rms (r, 0.5, 1)));
        s.again = 0.9; s.echo = 1; s.drive = 1; const auto l = run (6, s, [&] (Engine& g, double t) { if (std::abs (t * 5 - std::round (t * 5)) < 0.001) g.on (38 + (int) (t * 5) % 12, 1, s); }); check (peak (l) <= 1, "everything at once stays within bounds, peak", peak (l));
    }
    {   // Rates and repeats.
        Settings s; s.drive = 0.5; const auto a = run (1, s, once (40, s)), b = run (1, s, once (40, s)); check (a == b, "two goes are identical"); const auto c = run (1, s, once (40, s), 96000), d = run (1, s, once (40, s), 44100); check (std::abs (dB (rms (c, 0, 1, 96000) / rms (a, 0, 1))) < 0.5 && std::abs (dB (rms (d, 0, 1, 44100) / rms (a, 0, 1))) < 0.5, "44.1, 48 and 96 kHz agree, dB", dB (rms (c, 0, 1, 96000) / rms (a, 0, 1)));
        s.vary = 1; s.pluck.tape = false; const auto v = run (2, s, [&] (Engine& e, double t) { if (now (t, 0) || now (t, 1)) e.on (40, 0.8, s); }); check (std::vector<double> (v.begin(), v.begin() + 48000) != std::vector<double> (v.begin() + 48000, v.end()), "Vary makes each pluck differ");
    }
    { Settings s; s.pluck.buzz = 1; const auto y = run (1, s, once (40, s)), p = run (1, dry, once (40, dry)); check (at (y, 82.41 * 23, 0, 0.3) > 1.5 * at (p, 82.41 * 23, 0, 0.3) && peak (y) < 1, "buzz adds a rattle", dB (at (y, 82.41 * 23, 0, 0.3) / at (p, 82.41 * 23, 0, 0.3))); }
    { Engine e; e.prepare (48000); Settings s; s.cutAtRelease = false; e.on (28, 0.8, s); int n = 0; for (; n < 48000 * 60 && e.sounding(); ++n) e.next (s); check (n < 48000 * 60, "a pluck left alone comes to an end, seconds", n / 48000.0); }
    {   // Cost.
        Engine e; e.prepare (48000); Settings s; s.drive = s.wobble = s.echo = s.plate = 0.5; s.ring.on = s.filter.on = true; s.cutAtRelease = false; for (int i = 0; i < 8; ++i) e.on (28 + 3 * i, 1, s); const auto t0 = std::chrono::steady_clock::now(); double sum = 0; for (int i = 0; i < 48000 * 2; ++i) { s.bend = 1 + 1e-5 * (i % 1000); sum += e.next (s); } const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 2 * 100; check (t < 5 && std::isfinite (sum), "eight notes, everything on, sliding: % of one core", t);
    }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
