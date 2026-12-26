// The eleven approved trials, as the engine plays them, to be compared with trial/. Usage: trial folder
#include "Engine.h"
#include <cstdio>
#include <string>
#include <xmmintrin.h>
using namespace pluck;
struct Note { double at, note, length; };
static std::vector<float> play (const Settings& s, const std::vector<Note>& notes, double seconds, bool ringing = false)
{
    Engine e; e.prepare (44100); std::vector<float> y; size_t next = 0; std::vector<std::pair<int, int>> ends;
    for (int i = 0; i < (int) (seconds * 44100); ++i)
    {
        for (auto& x : ends) if (x.first == i) e.off (x.second, s);
        while (next < notes.size() && i >= (int) (notes[next].at * 44100)) { e.on (notes[next].note, 0.8, s, ringing); ends.push_back ({ (int) ((notes[next].at + notes[next].length) * 44100), (int) notes[next].note }); ++next; }
        y.push_back ((float) e.next (s));
    }
    return y;
}
static void save (const std::string& f, const std::vector<float>& y)
{
    FILE* o = nullptr; if (fopen_s (&o, f.c_str(), "wb") || o == nullptr) { std::printf ("cannot write %s\n", f.c_str()); return; }
    const uint32_t n = (uint32_t) y.size() * 4, head[] = { 0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00010003, 44100, 176400, 0x00200004, 0x61746164, n }; std::fwrite (head, 4, 11, o); std::fwrite (y.data(), 4, y.size(), o); std::fclose (o);
    float m = 0; for (float v : y) m = std::max (m, std::abs (v)); std::printf ("%s peak %.2f\n", f.substr (f.find_last_of ("/\\") + 1).c_str(), m);
}
int main (int argc, char** argv)
{
    _mm_setcsr (_mm_getcsr() | 0x8040); const std::string d = (argc > 1 ? argv[1] : ".") + std::string ("/"); const double B = 60.0 / 116 / 4;
    const double raw[][3] = { {0,38,3},{3,38,1},{4,45,2},{6,41,2},{8,38,3},{11,36,1},{12,38,4},{16,34,3},{19,34,1},{20,41,2},{22,38,2},{24,36,3},{27,36,1},{28,33,4},{32,38,3},{35,38,1},{36,45,2},{38,48,2},{40,46,3},{43,45,1},{44,41,4},{48,43,3},{51,43,1},{52,41,2},{54,40,2},{56,38,8} };
    std::vector<Note> line; for (auto& r : raw) line.push_back ({ 0.2 + r[0] * B, r[1], r[2] * B });
    const auto singles = [] (std::vector<double> n, double gap) { std::vector<Note> x; for (size_t i = 0; i < n.size(); ++i) x.push_back ({ 0.1 + (double) i * gap, n[i], gap - 0.05 }); return x; };
    Settings s; s.pluck.kind = 0; save (d + "1.wav", play (s, singles ({ 28, 33, 38, 45, 52 }, 1.5), 8.9));
    s.pluck.kind = 1; s.pluck.place = 0.22; save (d + "2.wav", play (s, singles ({ 26, 31, 35, 38 }, 1.5), 7.4)); s.pluck.kind = 2; s.pluck.place = 0.13; save (d + "3.wav", play (s, singles ({ 31, 38, 43, 50, 55 }, 1.1), 6.9));
    s = {}; save (d + "4.wav", play (s, line, 10.2)); auto t = s; t.drive = 1; save (d + "5.wav", play (t, line, 10.2));
    t = s; t.drive = 0.5; t.pluck.kind = 1; t.pluck.place = 0.22; save (d + "6.wav", play (t, line, 10.2)); t.pluck.kind = 2; t.pluck.place = 0.13; save (d + "7.wav", play (t, line, 10.2));
    t = s; t.drive = 0.5; t.plate = 0.4; t.ring.on = true; save (d + "8.wav", play (t, line, 11.8)); t.ring.follow = false; save (d + "9.wav", play (t, line, 11.8));
    t = s; t.drive = 0.7; t.plate = 0.35; t.echo = 0.45; t.echoTime = 3 * B; save (d + "10.wav", play (t, line, 14.3)); t = s; t.over = true; t.chop = 1.4; t.plate = 1; save (d + "11.wav", play (t, singles ({ 38, 50, 45, 40 }, 1.5), 9.9, true));
}
