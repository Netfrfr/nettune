// Offline tests for the Nets Tune DSP engine.  Build: g++ -O2 -std=c++17 dsp_test.cpp -o dsp_test
#include "../Source/NetDSP.h"
#include <cstdio>
#include <cstdlib>
#include <string>

static std::vector<float> voice (double sr, double seconds, double (*f0)(double), float amp = 0.3f)
{
    std::vector<float> x ((size_t) (sr * seconds));
    double ph = 0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / sr;
        ph += 2 * M_PI * f0 (t) / sr;
        double s = 0;
        for (int h = 1; h <= 12; ++h) s += std::sin (h * ph) / (h * 1.2);   // buzzy, voice-like
        x[i] = (float) (amp * s * 0.6);
    }
    return x;
}

// autocorrelation pitch estimate on a segment (reference, independent of YIN)
static double measurePitch (const std::vector<float>& x, double sr, size_t start, size_t len)
{
    int minLag = (int) (sr / 1000), maxLag = (int) (sr / 60);
    double best = -1; int bestLag = 0;
    std::vector<double> r ((size_t) maxLag + 2, 0.0);
    for (int lag = minLag; lag <= maxLag + 1; ++lag)
    {
        double s = 0, e1 = 0, e2 = 0;
        for (size_t i = start; i < start + len; ++i) { s += x[i] * x[i + lag]; e1 += x[i] * x[i]; e2 += x[i + lag] * x[i + lag]; }
        r[(size_t) lag] = s / std::sqrt (e1 * e2 + 1e-12);
    }
    for (int lag = minLag + 1; lag <= maxLag; ++lag)
        if (r[(size_t) lag] > best && r[(size_t) lag] >= r[(size_t) lag - 1] && r[(size_t) lag] >= r[(size_t) lag + 1]) { best = r[(size_t) lag]; bestLag = lag; }
    // first peak within 0.9 of max (avoid octave errors)
    for (int lag = minLag + 1; lag <= maxLag; ++lag)
        if (r[(size_t) lag] > 0.9 * best && r[(size_t) lag] >= r[(size_t) lag - 1] && r[(size_t) lag] >= r[(size_t) lag + 1]) { bestLag = lag; break; }
    const double a = r[(size_t) bestLag - 1], b = r[(size_t) bestLag], c = r[(size_t) bestLag + 1];
    const double off = 0.5 * (a - c) / (a - 2 * b + c);
    return sr / (bestLag + off);
}

static double cents (double f, double ref) { return 1200.0 * std::log2 (f / ref); }

static nets::Params tuneOnly()
{
    nets::Params p;
    p.cleanOn = p.eqOn = p.compOn = p.enhanceOn = p.sootheOn = p.widthOn = p.fxOn = false;
    p.retuneMs = 0; p.humanize = 0; p.tuneAmount = 1;
    return p;
}

static int failures = 0;
static void check (bool ok, const std::string& what) { std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str()); if (! ok) ++failures; }

static void runSteady (double sr, double f, double expected, int key, int scale, const char* label)
{
    nets::Engine e; e.prepare (sr);
    auto p = tuneOnly(); p.key = key; p.scale = scale; e.setParams (p);
    static double F; F = f;
    auto x = voice (sr, 1.5, [] (double) { return F; });
    e.process (x.data(), nullptr, (int) x.size());
    const double out = measurePitch (x, sr, (size_t) (sr * 0.8), (size_t) (sr * 0.3));
    const double err = cents (out, expected);
    char buf[200];
    std::snprintf (buf, sizeof buf, "%s @%.0fHz sr: in %.2f Hz -> out %.2f Hz (target %.2f, err %+.1f cents)", label, sr, f, out, expected, err);
    check (std::abs (err) < 6.0, buf);
}

int main()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        runSteady (sr, 452.0, 440.0, 0, 0, "Chromatic, sharp A4");
        runSteady (sr, 216.0, 220.0, 0, 0, "Chromatic, flat A3");
        runSteady (sr, 213.0, 207.6523, 0, 0, "Chromatic, 213Hz is nearer G#3");
        runSteady (sr, 130.0, 130.8128, 0, 1, "C major, low C3");
        runSteady (sr, 315.0, 329.6276, 0, 1, "C major, D#4-ish snaps to nearest in-key E4");
        runSteady (sr, 182.0, 174.6141, 9, 2, "A minor, F#3-ish snaps to F3"); // A minor: F is in, F# isn't (closest in-scale)
    }

    // ---- click / discontinuity test on a glide (lots of splices)
    {
        const double sr = 44100;
        nets::Engine e; e.prepare (sr);
        auto p = tuneOnly(); e.setParams (p);
        auto x = voice (sr, 3.0, [] (double t) { return 180.0 * std::pow (2.0, t / 3.0 * 1.5); }); // slide up 1.5 oct
        auto ref = x;
        e.process (x.data(), nullptr, (int) x.size());
        double maxJumpIn = 0, maxJumpOut = 0;
        for (size_t i = (size_t) sr / 4; i + 1 < x.size(); ++i)
        {
            maxJumpIn  = std::max (maxJumpIn,  (double) std::abs (ref[i + 1] - ref[i]));
            maxJumpOut = std::max (maxJumpOut, (double) std::abs (x[i + 1] - x[i]));
        }
        char buf[200];
        std::snprintf (buf, sizeof buf, "Glide splice smoothness: max step in %.3f, out %.3f", maxJumpIn, maxJumpOut);
        check (maxJumpOut < maxJumpIn * 1.6, buf);
    }

    // ---- latency test: impulse-like onset should come out within a few ms
    {
        const double sr = 48000;
        nets::Engine e; e.prepare (sr);
        auto p = tuneOnly(); e.setParams (p);
        std::vector<float> x ((size_t) sr, 0.0f);
        for (size_t i = 24000; i < x.size(); ++i) x[i] = 0.3f * (float) std::sin (2 * M_PI * 200 * (i - 24000) / sr);
        e.process (x.data(), nullptr, (int) x.size());
        size_t first = 0;
        for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i]) > 0.01f) { first = i; break; }
        const double ms = (double) (first - 24000) / sr * 1000.0;
        char buf[200]; std::snprintf (buf, sizeof buf, "Onset delay through tuner: %.2f ms", ms);
        check (ms < 3.0, buf);
    }

    // ---- full chain sanity: no NaNs, stays under 0 dBFS, stereo width is mono-safe
    {
        const double sr = 44100;
        nets::Engine e; e.prepare (sr);
        nets::Params p; p.comp = 1; p.enhance = 1; p.grit = 1; p.soothe = 1; p.deess = 1; p.width = 2; p.airDb = 10; p.outputDb = 6;
        e.setParams (p);
        auto l = voice (sr, 2.0, [] (double t) { return 200.0 + 30 * std::sin (t * 5); }, 0.9f);
        // add some hiss to exercise gate/de-ess
        for (auto& s : l) s += 0.02f * ((float) std::rand() / RAND_MAX - 0.5f);
        auto r = l;
        e.process (l.data(), r.data(), (int) l.size());
        bool finite = true; float peak = 0; double monoDiff = 0;
        for (size_t i = 0; i < l.size(); ++i)
        {
            finite &= std::isfinite (l[i]) && std::isfinite (r[i]);
            peak = std::max ({ peak, std::abs (l[i]), std::abs (r[i]) });
            monoDiff += std::abs (l[i] - r[i]);
        }
        check (finite, "Full chain: all samples finite");
        char buf[200]; std::snprintf (buf, sizeof buf, "Full chain: peak %.3f (ceiling < 1.0)", peak);
        check (peak <= 1.0f, buf);
        check (monoDiff > 1.0, "Width > 100% creates a stereo side signal");
    }


    // ---- v2: pitch knob +2 semis stays in key (C major), 0 semis A minor etc.
    {
        const double sr = 48000;
        nets::Engine e; e.prepare (sr);
        auto p = tuneOnly(); p.scale = 1; p.pitchSemis = 2; e.setParams (p);
        auto x = voice (sr, 1.5, [] (double) { return 196.0; }); // G3 -> +2 = A3 (in C major)
        e.process (x.data(), nullptr, (int) x.size());
        const double out = measurePitch (x, sr, (size_t) (sr * 0.8), (size_t) (sr * 0.3));
        char buf[200]; std::snprintf (buf, sizeof buf, "Pitch +2 st: G3 196 Hz -> %.2f Hz (A3 220, err %+.1f ct)", out, cents (out, 220.0));
        check (std::abs (cents (out, 220.0)) < 6.0, buf);
    }
    {
        const double sr = 48000;
        nets::Engine e; e.prepare (sr);
        auto p = tuneOnly(); p.scale = 1; p.pitchSemis = 1; e.setParams (p);
        auto x = voice (sr, 1.5, [] (double) { return 196.0; }); // G3 +1 = G#3, not in C major -> snaps
        e.process (x.data(), nullptr, (int) x.size());
        const double out = measurePitch (x, sr, (size_t) (sr * 0.8), (size_t) (sr * 0.3));
        const double eA = std::abs (cents (out, 220.0)), eG = std::abs (cents (out, 196.0));
        char buf[200]; std::snprintf (buf, sizeof buf, "Pitch +1 st in C major lands on a scale note: %.2f Hz", out);
        check (std::min (eA, eG) < 6.0, buf);
    }
    // ---- v2: pro EQ magnitude helper matches design
    {
        nets::Biquad f; nets::Engine::designBand (f, 3, 48000, 1500, 6, 1);
        const double m = f.magnitudeDb (1500, 48000);
        char buf[200]; std::snprintf (buf, sizeof buf, "EQ bell +6 dB @1.5k measures %.2f dB", m);
        check (std::abs (m - 6.0) < 0.05, buf);
        nets::Engine::designBand (f, 0, 48000, 120, 0, 0.71f);
        check (f.magnitudeDb (40, 48000) < -15.0 && std::abs (f.magnitudeDb (2000, 48000)) < 0.1, "Low cut removes 40 Hz, leaves 2 kHz flat");
    }
    // ---- v2: all FX maxed, no NaN, under ceiling, at every sample rate
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        nets::Engine e; e.prepare (sr);
        nets::Params p; p.comp = 1; p.grit = 1; p.chorus = 1; p.flange = 1; p.flangeFb = 0.9f; p.space = 1; p.spaceSize = 1;
        p.width = 2; p.pitchSemis = 12; p.outputDb = 12; for (int b = 0; b < nets::kNumEqBands; ++b) { p.eqBandOn[b] = true; p.eqGain[b] = 18; }
        e.setParams (p);
        auto l = voice (sr, 3.0, [] (double t) { return 150.0 + 80 * std::sin (t * 3); }, 0.9f);
        auto r = l;
        e.process (l.data(), r.data(), (int) l.size());
        // also change size mid-stream
        p.spaceSize = 0; e.setParams (p);
        e.process (l.data(), r.data(), (int) l.size());
        bool ok = true; for (size_t i = 0; i < l.size(); ++i) ok &= std::isfinite (l[i]) && std::isfinite (r[i]) && std::abs (l[i]) <= 1.0f && std::abs (r[i]) <= 1.0f;
        char buf[100]; std::snprintf (buf, sizeof buf, "Everything maxed @%.0f: finite and under 0 dBFS", sr);
        check (ok, buf);
    }
    // ---- v2: reverb tail decays (no runaway feedback)
    {
        const double sr = 48000;
        nets::Engine e; e.prepare (sr);
        nets::Params p; p.cleanOn = p.compOn = p.tuneOn = false; p.space = 1; p.spaceSize = 1; p.flange = 0.5f; p.flangeFb = 0.9f; e.setParams (p);
        std::vector<float> l ((size_t) sr * 10, 0.0f), r;
        for (int i = 0; i < 2000; ++i) l[(size_t) i] = 0.5f * (float) std::sin (i * 0.05);
        r = l;
        e.process (l.data(), r.data(), (int) l.size());
        float tail = 0; for (size_t i = l.size() - (size_t) sr; i < l.size(); ++i) tail = std::max (tail, std::abs (l[i]));
        char buf[100]; std::snprintf (buf, sizeof buf, "Space tail after 9 s: %.6f (decays)", tail);
        check (tail < 0.001f, buf);
    }

    std::printf (failures ? "\n%d FAILURE(S)\n" : "\nALL TESTS PASSED\n", failures);
    return failures ? 1 : 0;
}
