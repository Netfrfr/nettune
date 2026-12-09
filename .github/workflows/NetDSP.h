// =============================================================================
//  Net Tune v2 - DSP engine
//  Brought to you by netbtw on IG
//
//  Zero-latency vocal chain:
//   Clean -> NT1 fix + Pro EQ -> Tune/Pitch -> Comp -> Enhance/Grit
//   -> Soothe/De-ess -> Flange -> Width + Chorus + Space -> Output ceiling
//
//  Nothing here uses look-ahead, so the plugin reports 0 samples of latency.
//  (The pitch shifter reads a few ms behind the input; that is inherent to
//   any real-time tuner, similar to "low latency" modes in other tuners.)
// =============================================================================
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace nets
{
constexpr float  kPi  = 3.14159265358979f;
constexpr double kPiD = 3.14159265358979323846;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float onePoleCoeff (float ms, double sr)
{
    if (ms <= 0.0f) return 1.0f;
    return 1.0f - std::exp (-1.0f / (float) (ms * 0.001 * sr));
}

// -----------------------------------------------------------------------------
//  Biquad (RBJ cookbook, transposed direct form II)
// -----------------------------------------------------------------------------
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }

    inline float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void set (double nb0, double nb1, double nb2, double a0, double na1, double na2)
    {
        b0 = (float) (nb0 / a0); b1 = (float) (nb1 / a0); b2 = (float) (nb2 / a0);
        a1 = (float) (na1 / a0); a2 = (float) (na2 / a0);
    }

    static double clampF (double f, double sr) { return std::clamp (f, 10.0, sr * 0.45); }

    void lowPass (double sr, double f, double q)
    {
        const double w = 2.0 * kPiD * clampF (f, sr) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double sr, double f, double q)
    {
        const double w = 2.0 * kPiD * clampF (f, sr) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandPass (double sr, double f, double q) // 0 dB peak gain
    {
        const double w = 2.0 * kPiD * clampF (f, sr) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peak (double sr, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPiD * clampF (f, sr) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double sr, double f, double gainDb, double S = 1.0)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPiD * clampF (f, sr) / sr, c = std::cos (w), s = std::sin (w);
        const double al = s / 2.0 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
             (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void highShelf (double sr, double f, double gainDb, double S = 1.0)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPiD * clampF (f, sr) / sr, c = std::cos (w), s = std::sin (w);
        const double al = s / 2.0 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
             (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
    // magnitude response in dB at a frequency (for drawing EQ curves)
    double magnitudeDb (double freq, double sr) const
    {
        const double w = 2.0 * kPiD * freq / sr;
        const double c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
        const double nr = b0 + b1 * c1 + b2 * c2, ni = -(b1 * s1 + b2 * s2);
        const double dr = 1 + a1 * c1 + a2 * c2, di = -(a1 * s1 + a2 * s2);
        const double m = (nr * nr + ni * ni) / std::max (dr * dr + di * di, 1e-20);
        return 10.0 * std::log10 (std::max (m, 1e-20));
    }
};


// -----------------------------------------------------------------------------
//  Parameters (plain values, set once per block by the plugin)
// -----------------------------------------------------------------------------
constexpr int kNumEqBands = 6; // 0 = low cut, 1 = low shelf, 2..4 = bells, 5 = high shelf

struct Params
{
    // Tune
    bool  tuneOn     = true;
    int   key        = 0;      // 0 = C ... 11 = B
    int   scale      = 0;      // see Scales
    float retuneMs   = 20.0f;  // 0 = hard / robotic
    float humanize   = 0.3f;   // 0..1, leaves natural vibrato alone
    float tuneAmount = 1.0f;   // 0..1
    float pitchSemis = 0.0f;   // -12..+12 voice pitch (stays in key)

    // Clean (isolation)
    bool  cleanOn    = true;
    float isolate    = 0.4f;

    // EQ (quick)
    bool  eqOn       = true;
    bool  nt1Fix     = true;
    float bodyDb     = 0.0f;
    float airDb      = 2.0f;

    // EQ (pro, 6 bands)
    bool  eqBandOn[kNumEqBands]   = { false, true, true, true, true, true };
    float eqFreq[kNumEqBands]     = { 90.0f, 120.0f, 300.0f, 1500.0f, 4000.0f, 10000.0f };
    float eqGain[kNumEqBands]     = { 0, 0, 0, 0, 0, 0 };
    float eqQ[kNumEqBands]        = { 0.71f, 0.71f, 1.0f, 1.0f, 1.0f, 0.71f };

    // Comp
    bool  compOn     = true;
    float comp       = 0.4f;

    // Enhance
    bool  enhanceOn  = true;
    float enhance    = 0.35f;
    float grit       = 0.0f;

    // Soothe
    bool  sootheOn   = true;
    float soothe     = 0.4f;
    float deess      = 0.4f;

    // FX
    bool  fxOn        = true;
    float chorus      = 0.0f;   // 0..1 mix
    float chorusRate  = 0.8f;   // Hz
    float flange      = 0.0f;   // 0..1 mix
    float flangeRate  = 0.25f;  // Hz
    float flangeFb    = 0.5f;   // 0..0.9
    float space       = 0.0f;   // 0..1 reverb mix
    float spaceSize   = 0.5f;   // 0..1

    // Width
    bool  widthOn    = true;
    float width      = 1.0f;

    // Output
    float outputDb   = 0.0f;
};

// -----------------------------------------------------------------------------
//  Scales
// -----------------------------------------------------------------------------
struct Scales
{
    static constexpr int count = 6;
    static const char* name (int i)
    {
        static const char* n[count] = { "Chromatic", "Major", "Minor", "Harmonic Minor", "Minor Pentatonic", "Major Pentatonic" };
        return n[std::clamp (i, 0, count - 1)];
    }
    // 12-bit mask relative to the key
    static uint16_t mask (int i)
    {
        auto m = [] (std::initializer_list<int> d) { uint16_t r = 0; for (int x : d) r |= (uint16_t) (1u << x); return r; };
        switch (i)
        {
            case 1:  return m ({ 0, 2, 4, 5, 7, 9, 11 });
            case 2:  return m ({ 0, 2, 3, 5, 7, 8, 10 });
            case 3:  return m ({ 0, 2, 3, 5, 7, 8, 11 });
            case 4:  return m ({ 0, 3, 5, 7, 10 });
            case 5:  return m ({ 0, 2, 4, 7, 9 });
            default: return 0x0FFF;
        }
    }
};

// -----------------------------------------------------------------------------
//  YIN pitch detector working on a decimated copy of the past input.
//  Uses only samples that already happened -> no added latency.
// -----------------------------------------------------------------------------
class PitchDetector
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        decim = std::max (1, (int) std::round (sr / 22050.0));
        dsr = sr / decim;
        const double lp = std::min (1400.0, 0.4 * dsr);
        lp1.lowPass (sr, lp, 0.54); lp2.lowPass (sr, lp, 1.31);
        W      = (int) std::round (0.020 * dsr);
        tauMin = std::max (2, (int) (dsr / 1100.0));
        tauMax = (int) (dsr / 65.0);
        hop    = std::max (16, W / 4);
        ring.assign ((size_t) (W + tauMax + 4), 0.0f);
        frame.assign (ring.size(), 0.0f);
        diff.assign ((size_t) tauMax + 2, 0.0f);
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        lp1.reset(); lp2.reset();
        writePos = 0; decCount = 0; hopCount = 0;
        periodSamples = 0; voiced = false;
    }

    // returns true when a new estimate was produced
    bool push (float x)
    {
        const float y = lp2.process (lp1.process (x));
        if (++decCount < decim) return false;
        decCount = 0;
        ring[(size_t) writePos] = y;
        writePos = (writePos + 1) % (int) ring.size();
        if (++hopCount < hop) return false;
        hopCount = 0;
        analyse();
        return true;
    }

    bool   isVoiced() const       { return voiced; }
    float  getPeriod() const      { return periodSamples; } // in ORIGINAL samples
    float  getFrequency() const   { return voiced ? (float) (sr / periodSamples) : 0.0f; }

private:
    void analyse()
    {
        const int N = (int) ring.size();
        for (int i = 0; i < N; ++i)
            frame[(size_t) i] = ring[(size_t) ((writePos + i) % N)];

        // level check
        double e = 0;
        for (int j = N - W; j < N; ++j) e += frame[(size_t) j] * frame[(size_t) j];
        const float rms = (float) std::sqrt (e / W);
        if (rms < 0.0025f) { voiced = false; return; } // ~ -52 dBFS

        const float* x = frame.data() + (N - W - tauMax); // analysis start
        diff[0] = 1.0f;
        double running = 0.0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            double d = 0.0;
            for (int j = 0; j < W; ++j)
            {
                const float t = x[j] - x[j + tau];
                d += t * t;
            }
            running += d;
            diff[(size_t) tau] = running > 0 ? (float) (d * tau / running) : 1.0f;
        }

        int best = -1;
        const float thr = 0.15f;
        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (diff[(size_t) tau] < thr)
            {
                while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        }
        if (best < 0) { voiced = false; return; }

        // parabolic interpolation
        float t = (float) best;
        if (best > 1 && best < tauMax)
        {
            const float s0 = diff[(size_t) best - 1], s1 = diff[(size_t) best], s2 = diff[(size_t) best + 1];
            const float den = s0 - 2 * s1 + s2;
            if (std::abs (den) > 1e-9f) t += 0.5f * (s0 - s2) / den;
        }
        periodSamples = t * (float) decim;
        voiced = true;
    }

    double sr = 44100, dsr = 22050;
    int decim = 2, W = 441, tauMin = 20, tauMax = 340, hop = 110;
    int writePos = 0, decCount = 0, hopCount = 0;
    Biquad lp1, lp2;
    std::vector<float> ring, frame, diff;
    float periodSamples = 0;
    bool voiced = false;
};

// -----------------------------------------------------------------------------
//  Zero-latency pitch shifter: a moving read head on a short delay line.
//  When the head drifts out of range it splices (crossfades) to a new head
//  exactly N pitch periods away, so the splice is phase-aligned and clean.
// -----------------------------------------------------------------------------
class PitchShifter
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        int size = 1;
        while (size < (int) (sr * 0.12)) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1;
        dMin  = std::max (4.0f, (float) (0.0008 * sr));
        xLen  = std::max (32, (int) (0.006 * sr));
        reset();
    }

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        w = 0; dA = dMin; dB = dMin; xPos = -1;
    }

    // ratio: playback pitch ratio, period: detected period in samples (0 if unvoiced)
    inline float process (float in, float ratio, float period)
    {
        buf[(size_t) w] = in;

        const float step = 1.0f - ratio; // change of delay per sample
        dA += step;
        if (xPos >= 0) dB += step;

        if (xPos < 0)
        {
            const float jBase = period > 0 ? period : (float) (0.010 * sr);
            const float need  = std::abs (step) * (float) xLen * 1.25f + 2.0f;
            const float target = std::max ((float) (0.010 * sr), need);
            float J = jBase * std::max (1.0f, std::round (target / jBase));
            while (J < need) J += jBase;

            if (step < 0.0f && dA + step * (float) xLen < dMin)
                startSplice (dA + J);
            else if (step > 0.0f && dA > dMin + J + step * (float) xLen)
                startSplice (dA - J);
            else if (period <= 0.0f && std::abs (step) < 1.0e-4f && dA > dMin + (float) (0.004 * sr))
                startSplice (dMin); // recentre during silence / unvoiced to keep delay tiny
        }

        float out = read (dA);
        if (xPos >= 0)
        {
            const float g = 0.5f - 0.5f * std::cos (kPi * (float) xPos / (float) xLen);
            out = out * (1.0f - g) + read (dB) * g;
            if (++xPos >= xLen) { dA = dB; xPos = -1; }
        }

        w = (w + 1) & mask;
        return out;
    }

    float currentDelay() const { return dA; }

private:
    void startSplice (float newDelay)
    {
        const float maxD = (float) (mask - 8);
        dB = std::clamp (newDelay, dMin, maxD);
        xPos = 0;
    }

    inline float at (int i) const { return buf[(size_t) (i & mask)]; }

    inline float read (float d) const
    {
        d = std::max (d, 2.0f);
        const float pos = (float) w - d;
        const float fl  = std::floor (pos);
        const int   i   = (int) fl;
        const float f   = pos - fl;
        const float xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
        // 4-point Hermite
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }

    double sr = 44100;
    std::vector<float> buf;
    int mask = 0, w = 0, xLen = 256, xPos = -1;
    float dA = 4, dB = 4, dMin = 4;
};

// -----------------------------------------------------------------------------
//  Small modulated delay line (shared by chorus / flanger / space)
// -----------------------------------------------------------------------------
class DelayLine
{
public:
    void prepare (int maxSamples)
    {
        int size = 1;
        while (size < maxSamples + 4) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1; w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // delay in samples (>= 1), linear interpolation; 1 = most recent sample pushed
    inline float read (float d) const
    {
        d = std::clamp (d, 1.0f, (float) (mask - 2));
        const float pos = (float) w - d;
        const float fl = std::floor (pos);
        const int i = (int) fl;
        const float f = pos - fl;
        const float a = buf[(size_t) (i & mask)], b = buf[(size_t) ((i + 1) & mask)];
        return a + f * (b - a);
    }
private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

// -----------------------------------------------------------------------------
//  Space: compact 4-line feedback delay network reverb (no look-ahead)
// -----------------------------------------------------------------------------
class Space
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& d : lines) d.prepare ((int) (0.11 * sr));
        pre.prepare ((int) (0.03 * sr));
        inHp.highPass (sr, 280.0, 0.707);
        inLp.lowPass (sr, 7500.0, 0.707);
        reset();
    }
    void reset()
    {
        for (auto& d : lines) d.reset();
        pre.reset(); inHp.reset(); inLp.reset();
        for (auto& z : damp) z = 0.0f;
        for (int i = 0; i < 4; ++i) len[i] = baseMs[i] * 0.001f * (float) sr;
    }

    inline void process (float x, float size, float& outL, float& outR)
    {
        pre.push (inLp.process (inHp.process (x)));
        const float in = pre.read ((float) (0.012 * sr));

        const float scale = 0.55f + size * 0.95f;
        const float rt60  = 0.35f + size * 2.6f;
        const float dampC = 0.25f + 0.35f * (1.0f - size);
        float y[4];
        for (int i = 0; i < 4; ++i)
        {
            const float target = baseMs[i] * 0.001f * (float) sr * scale;
            len[i] += 0.0005f * (target - len[i]);
            const float g = std::pow (10.0f, -3.0f * len[i] / (rt60 * (float) sr));
            float v = lines[(size_t) i].read (len[i]);
            damp[i] += dampC * (v - damp[i]);   // high damping in the loop
            y[i] = damp[i] * g;
        }
        // Hadamard mix
        const float a = y[0] + y[1], b = y[0] - y[1], c = y[2] + y[3], d = y[2] - y[3];
        const float m[4] = { 0.5f * (a + c), 0.5f * (b + d), 0.5f * (a - c), 0.5f * (b - d) };
        for (int i = 0; i < 4; ++i) lines[(size_t) i].push (m[i] + in * 0.5f);
        outL = (y[0] + y[2]) * 0.6f;
        outR = (y[1] + y[3]) * 0.6f;
    }
private:
    double sr = 44100;
    std::array<DelayLine, 4> lines;
    DelayLine pre;
    Biquad inHp, inLp;
    float damp[4] {}, len[4] {};
    const float baseMs[4] = { 29.7f, 37.1f, 41.1f, 47.3f };
};

// -----------------------------------------------------------------------------
//  The full chain
// -----------------------------------------------------------------------------
class Engine
{
public:
    static constexpr int numSootheBands = 8;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        detector.prepare (sr);
        shifter.prepare (sr);

        gateHp.highPass (sr, 120.0, 0.707);
        hp80.highPass (sr, 80.0, 0.707);
        hp80b.highPass (sr, 80.0, 0.707);
        widthHp.highPass (sr, 300.0, 0.707);
        exHp1.highPass (sr, 3000.0, 0.707);
        exHp2.highPass (sr, 5000.0, 0.707);
        deessDet.highPass (sr, 5500.0, 0.707);
        chorusHpL.highPass (sr, 220.0, 0.707);
        chorusHpR.highPass (sr, 220.0, 0.707);

        const float fc[numSootheBands] = { 2000, 2600, 3300, 4200, 5300, 6700, 8500, 10800 };
        for (int b = 0; b < numSootheBands; ++b)
        {
            sFreq[(size_t) b] = std::min (fc[b], (float) (sr * 0.42));
            sDet[(size_t) b].bandPass (sr, sFreq[(size_t) b], 3.0);
        }

        widthDel.prepare ((int) (0.03 * sr));
        widthDelay = (float) (0.013 * sr);
        chorusDel.prepare ((int) (0.04 * sr));
        flangeDel.prepare ((int) (0.012 * sr));
        space.prepare (sr);

        staticDirty = true;
        reset();
    }

    void reset()
    {
        detector.reset(); shifter.reset(); space.reset();
        for (auto* f : { &gateHp, &hp80, &hp80b, &nt1Mud, &nt1Harsh, &nt1Fizz, &bodyEq, &airEq,
                         &presence, &enhAir, &exHp1, &exHp2, &deessDet, &deessShelf, &widthHp,
                         &chorusHpL, &chorusHpR })
            f->reset();
        for (auto& f : peq) f.reset();
        for (int b = 0; b < numSootheBands; ++b) { sDet[(size_t) b].reset(); sEq[(size_t) b].reset(); sEnv[(size_t) b] = 0; sGr[(size_t) b] = 0; }
        gateEnv = 0; gateGainDb = 0; compEnv = 0; compGrDb = 0; compSlow = 0;
        hfEnv = 0; fullEnv = 0; deessGr = 0;
        shiftSemis = 0; desiredShift = 0; targetNote = -1; period = 0; voiced = false;
        detectedHz = 0; correctionCents = 0; sootheCounter = 0;
        widthDel.reset(); chorusDel.reset(); flangeDel.reset();
        chorusPh = 0; flangePh = 0; flangeFbState = 0;
    }

    void setParams (const Params& p)
    {
        const bool changed = staticDirty || p.bodyDb != prm.bodyDb || p.airDb != prm.airDb || p.enhance != prm.enhance;
        bool eqChanged = staticDirty;
        for (int b = 0; b < kNumEqBands; ++b)
            eqChanged = eqChanged || p.eqFreq[b] != prm.eqFreq[b] || p.eqGain[b] != prm.eqGain[b] || p.eqQ[b] != prm.eqQ[b];
        prm = p;
        if (changed) updateStaticFilters (p);
        if (eqChanged) updateParamEq (p);
        staticDirty = false;
    }

    // Coefficients for one pro-EQ band, also used by the UI to draw the curve.
    static void designBand (Biquad& f, int band, double sr, float freq, float gain, float q)
    {
        switch (band)
        {
            case 0:  f.highPass (sr, freq, 0.71); break;
            case 1:  f.lowShelf (sr, freq, gain, std::clamp ((double) q, 0.3, 1.5)); break;
            case kNumEqBands - 1: f.highShelf (sr, freq, gain, std::clamp ((double) q, 0.3, 1.5)); break;
            default: f.peak (sr, freq, q, gain); break;
        }
    }

    void process (float* left, float* right, int n)
    {
        const Params& p = prm;

        const float gateThrDb   = -72.0f + p.isolate * 42.0f;
        const float gateRatio   = 1.0f + p.isolate * 5.0f;
        const float gateRange   = 10.0f + p.isolate * 40.0f;
        const float gAtt = onePoleCoeff (1.5f, sr), gRel = onePoleCoeff (90.0f, sr);
        const float gEnvA = onePoleCoeff (0.5f, sr), gEnvR = onePoleCoeff (60.0f, sr);

        const float cThr   = -8.0f - p.comp * 24.0f;
        const float cRatio = 1.8f + p.comp * 4.7f;
        const float cKnee  = 8.0f;
        const float cMakeup = -cThr * (1.0f - 1.0f / cRatio) * 0.55f;
        const float cEnvA = onePoleCoeff (2.0f, sr), cEnvR = onePoleCoeff (40.0f, sr);
        const float cGrA  = onePoleCoeff (9.0f, sr);
        const float cSlowC = onePoleCoeff (1500.0f, sr);

        const float exMix  = p.enhance * 0.35f;
        const float drive  = 1.0f + p.grit * 14.0f;
        const float driveNorm = 1.0f / (1.0f + 0.22f * (drive - 1.0f));

        const float sEnvA = onePoleCoeff (1.5f, sr), sEnvR = onePoleCoeff (35.0f, sr);
        const float sGrA = onePoleCoeff (2.0f, sr), sGrR = onePoleCoeff (60.0f, sr);
        const float hfA = onePoleCoeff (1.0f, sr), hfR = onePoleCoeff (50.0f, sr);

        const float retuneC = onePoleCoeff (std::max (0.6f, p.retuneMs * 0.5f), sr);
        const float relaxC  = onePoleCoeff (25.0f, sr);
        const float outGain = dbToGain (p.outputDb);
        const uint16_t scaleMask = Scales::mask (p.scale);

        const float twoPi = 2.0f * kPi;
        const float chorusInc = twoPi * p.chorusRate / (float) sr;
        const float flangeInc = twoPi * p.flangeRate / (float) sr;
        const float msToS = (float) (0.001 * sr);
        const bool  fx = p.fxOn;

        for (int i = 0; i < n; ++i)
        {
            float x = right != nullptr ? 0.5f * (left[i] + right[i]) : left[i];

            // ================= CLEAN =================
            if (p.cleanOn)
            {
                const float sc = std::abs (gateHp.process (x));
                gateEnv += (sc > gateEnv ? gEnvA : gEnvR) * (sc - gateEnv);
                const float lvl = gainToDb (gateEnv);
                float target = 0.0f;
                if (lvl < gateThrDb)
                    target = std::max (-gateRange, (lvl - gateThrDb) * (gateRatio - 1.0f));
                gateGainDb += (target > gateGainDb ? gAtt : gRel) * (target - gateGainDb);
                x *= dbToGain (gateGainDb);
            }

            // ================= EQ =================
            if (p.eqOn)
            {
                if (p.nt1Fix)
                {
                    x = hp80b.process (hp80.process (x));
                    x = nt1Mud.process (x);
                    x = nt1Harsh.process (x);
                    x = nt1Fizz.process (x);
                }
                for (int b = 0; b < kNumEqBands; ++b)
                    if (p.eqBandOn[b]) x = peq[(size_t) b].process (x);
                x = bodyEq.process (x);
                x = airEq.process (x);
            }

            // ================= TUNE =================
            if (detector.push (x))
            {
                voiced = detector.isVoiced();
                if (voiced)
                {
                    period = detector.getPeriod();
                    detectedHz = detector.getFrequency();
                    const float midi = 69.0f + 12.0f * std::log2 (detectedHz / 440.0f) + p.pitchSemis;
                    const int note = nearestNote (midi, p.key, scaleMask);
                    if (targetNote < 0 || std::abs (midi - (float) targetNote) > std::abs (midi - (float) note) + 0.12f)
                        targetNote = note;
                    float dev = (float) targetNote - midi;
                    correctionCents = dev * 100.0f;
                    const float flex = p.humanize * 0.35f;
                    dev = dev - std::clamp (dev, -flex, flex);
                    desiredShift = std::clamp (p.pitchSemis + dev * p.tuneAmount, -14.0f, 14.0f);
                }
                else
                {
                    period = 0; detectedHz = 0; correctionCents = 0;
                    desiredShift = p.pitchSemis; targetNote = -1;
                }
            }
            if (p.tuneOn)
            {
                shiftSemis += (voiced ? retuneC : relaxC) * (desiredShift - shiftSemis);
                const float ratio = std::exp2 (shiftSemis / 12.0f);
                x = shifter.process (x, ratio, voiced ? period : 0.0f);
            }
            else shiftSemis = 0;

            // ================= COMP =================
            if (p.compOn && p.comp > 0.001f)
            {
                const float a = std::abs (x);
                compEnv += (a > compEnv ? cEnvA : cEnvR) * (a - compEnv);
                const float over = gainToDb (compEnv) - cThr;
                float gr = 0.0f;
                if (over > cKnee * 0.5f)       gr = over * (1.0f - 1.0f / cRatio);
                else if (over > -cKnee * 0.5f) { const float k = over + cKnee * 0.5f; gr = (1.0f - 1.0f / cRatio) * k * k / (2.0f * cKnee); }
                compSlow += cSlowC * (gr - compSlow);
                const float relMs = 60.0f + std::min (compSlow, 12.0f) * 45.0f;
                compGrDb += (gr > compGrDb ? cGrA : onePoleCoeff (relMs, sr)) * (gr - compGrDb);
                x *= dbToGain (cMakeup - compGrDb);
            }
            else compGrDb = 0.0f;

            // ================= ENHANCE + GRIT =================
            if (p.enhanceOn)
            {
                x = presence.process (x);
                x = enhAir.process (x);
                if (exMix > 0.0f)
                {
                    const float h = exHp1.process (x);
                    const float sat = std::tanh (3.0f * h) * 0.33f + 0.4f * h * std::abs (h);
                    x += exMix * exHp2.process (sat);
                }
                if (p.grit > 0.001f)
                {
                    const float wet = std::tanh (drive * x + 0.08f * p.grit * x * x * drive) * driveNorm;
                    x = x + p.grit * (wet - x);
                }
            }

            // ================= SOOTHE + DE-ESS =================
            if (p.sootheOn)
            {
                float meanDb = 0.0f;
                for (size_t b = 0; b < numSootheBands; ++b)
                {
                    const float d = sDet[b].process (x);
                    const float e = d * d;
                    sEnv[b] += (e > sEnv[b] ? sEnvA : sEnvR) * (e - sEnv[b]);
                    meanDb += 10.0f * std::log10 (sEnv[b] + 1e-12f);
                }
                meanDb /= (float) numSootheBands;
                for (size_t b = 0; b < numSootheBands; ++b)
                {
                    const float bandDb = 10.0f * std::log10 (sEnv[b] + 1e-12f);
                    const float excess = bandDb - meanDb - 4.0f;
                    const float target = (bandDb > -60.0f && excess > 0.0f)
                                         ? std::min (excess * p.soothe * 0.9f, 3.0f + 9.0f * p.soothe) : 0.0f;
                    sGr[b] += (target > sGr[b] ? sGrA : sGrR) * (target - sGr[b]);
                }
                const float hf = deessDet.process (x);
                const float ah = std::abs (hf), af = std::abs (x);
                hfEnv   += (ah > hfEnv ? hfA : hfR) * (ah - hfEnv);
                fullEnv += (af > fullEnv ? hfA : hfR) * (af - fullEnv);
                const float ex = (gainToDb (hfEnv) - gainToDb (fullEnv)) + 9.0f;
                const float dTarget = (gainToDb (hfEnv) > -50.0f && ex > 0.0f) ? std::min (ex * p.deess * 1.6f, 16.0f * p.deess) : 0.0f;
                deessGr += (dTarget > deessGr ? sGrA : sGrR) * (dTarget - deessGr);
                if (++sootheCounter >= 16)
                {
                    sootheCounter = 0;
                    for (size_t b = 0; b < numSootheBands; ++b) sEq[b].peak (sr, sFreq[b], 3.0, -sGr[b]);
                    deessShelf.highShelf (sr, 5000.0, -deessGr, 0.8);
                }
                for (auto& f : sEq) x = f.process (x);
                x = deessShelf.process (x);
            }

            // ================= FLANGE (mono texture) =================
            if (fx && p.flange > 0.001f)
            {
                flangePh += flangeInc; if (flangePh > twoPi) flangePh -= twoPi;
                const float d = (0.35f + 3.2f * (0.5f + 0.5f * std::sin (flangePh))) * msToS;
                const float wet = flangeDel.read (d);
                flangeDel.push (x + p.flangeFb * wet);
                x = (x + p.flange * wet) / (1.0f + 0.5f * p.flange);
            }
            else flangeDel.push (x);

            // ================= STEREO: width + chorus + space =================
            float mid = x, side = 0.0f;
            widthDel.push (x);
            if (p.widthOn && p.width > 1.0f)
                side += (p.width - 1.0f) * 0.38f * widthHp.process (widthDel.read (widthDelay));

            chorusDel.push (x);
            if (fx && p.chorus > 0.001f)
            {
                chorusPh += chorusInc; if (chorusPh > twoPi) chorusPh -= twoPi;
                const float base = 13.0f * msToS, depth = 2.6f * msToS;
                const float cl = chorusHpL.process (chorusDel.read (base + depth * std::sin (chorusPh)));
                const float cr = chorusHpR.process (chorusDel.read (base * 1.31f + depth * std::sin (chorusPh + 1.7f)));
                // mostly in the sides: adds presence/width without washing out the centre
                mid  += p.chorus * 0.22f * (cl + cr) * 0.5f;
                side += p.chorus * 0.75f * (cl - cr) * 0.5f;
            }

            float l = mid + side, r = mid - side;
            if (fx && p.space > 0.001f)
            {
                float rl, rr;
                space.process (x, p.spaceSize, rl, rr);
                l += p.space * 0.8f * rl;
                r += p.space * 0.8f * rr;
            }

            l = ceiling (l * outGain);
            r = ceiling (r * outGain);
            if (right != nullptr) { left[i] = l; right[i] = r; }
            else                    left[i] = 0.5f * (l + r);
        }
    }

    float getDetectedHz() const      { return detectedHz; }
    float getCorrectionCents() const { return correctionCents; }
    int   getTargetNote() const      { return targetNote; }
    float getShiftSemis() const      { return shiftSemis; }
    float getCompGrDb() const        { return compGrDb; }

    static int nearestNote (float midi, int key, uint16_t mask)
    {
        const int base = (int) std::floor (midi);
        int best = base; float bestD = 1e9f;
        for (int c = base - 7; c <= base + 7; ++c)
        {
            const int pc = ((c - key) % 12 + 12) % 12;
            if (! (mask & (1u << pc))) continue;
            const float d = std::abs (midi - (float) c);
            if (d < bestD) { bestD = d; best = c; }
        }
        return best;
    }

private:
    static inline float ceiling (float x)
    {
        const float k = 0.89f, a = std::abs (x);
        if (a <= k) return x;
        return std::copysign (k + (1.0f - k) * std::tanh ((a - k) / (1.0f - k)), x);
    }

    void updateStaticFilters (const Params& p)
    {
        nt1Mud.peak   (sr, 280.0, 1.0, -2.5);
        nt1Harsh.peak (sr, 6500.0, 2.5, -1.8);
        nt1Fizz.peak  (sr, 12000.0, 1.8, -1.5);
        bodyEq.peak   (sr, 220.0, 0.8, p.bodyDb);
        airEq.highShelf (sr, 10000.0, p.airDb, 0.9);
        presence.peak (sr, 3200.0, 0.9, p.enhance * 4.0);
        enhAir.highShelf (sr, 12500.0, p.enhance * 3.0, 0.9);
    }

    void updateParamEq (const Params& p)
    {
        for (int b = 0; b < kNumEqBands; ++b)
            designBand (peq[(size_t) b], b, sr, p.eqFreq[b], p.eqGain[b], p.eqQ[b]);
    }

    double sr = 44100;
    Params prm;
    bool staticDirty = true;
    PitchDetector detector;
    PitchShifter shifter;

    Biquad gateHp, hp80, hp80b, nt1Mud, nt1Harsh, nt1Fizz, bodyEq, airEq,
           presence, enhAir, exHp1, exHp2, deessDet, deessShelf, widthHp, chorusHpL, chorusHpR;
    std::array<Biquad, kNumEqBands> peq;
    std::array<Biquad, numSootheBands> sDet, sEq;
    std::array<float, numSootheBands> sFreq {}, sEnv {}, sGr {};

    float gateEnv = 0, gateGainDb = 0;
    float compEnv = 0, compGrDb = 0, compSlow = 0;
    float hfEnv = 0, fullEnv = 0, deessGr = 0;
    int   sootheCounter = 0;

    float shiftSemis = 0, desiredShift = 0, period = 0;
    int   targetNote = -1;
    bool  voiced = false;
    float detectedHz = 0, correctionCents = 0;

    DelayLine widthDel, chorusDel, flangeDel;
    float widthDelay = 0, chorusPh = 0, flangePh = 0, flangeFbState = 0;
    Space space;
};

} // namespace nets
