// KASURE — physical modelling core
//
//   brush (bristles, friction, fibre noise)  ──►  resonators (modal bank + bowed waveguide)
//
// "Naesse" (wetness) is the central control:
//   wet  : bristles are bound by ink, they move together, the friction is smooth and
//          continuous -> a saturated, sustained, bowed tone
//   dry  : bristles separate, each one sticks and slips on its own, loses contact with
//          the paper, the whole brush skips -> brittle, scratchy, fraying, with dropouts
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace ks
{
constexpr int maxVoices   = 12;
constexpr int maxBristles = 24;
constexpr int maxModes    = 24;
constexpr float twoPi = juce::MathConstants<float>::twoPi;

//==============================================================================
struct Rng
{
    uint32_t s = 0x9e3779b9u;
    void seed (uint32_t v) { s = v ? v : 0x1234567u; }
    inline uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    inline float uni() { return (float) (u() >> 8) * (1.0f / 16777216.0f); }       // 0..1
    inline float bip() { return uni() * 2.0f - 1.0f; }                             // -1..1
};

struct OnePole   // lowpass, y += a (x - y)
{
    float y = 0.0f, a = 1.0f;
    void setHz (float hz, float sr) { a = 1.0f - std::exp (-twoPi * juce::jlimit (5.0f, sr * 0.45f, hz) / sr); }
    inline float lp (float x) { y += a * (x - y); return y; }
    inline float hp (float x) { return x - lp (x); }
    void reset() { y = 0.0f; }
};

//==============================================================================
// Materials: mode ratios, mode amplitudes, decay and waveguide behaviour
struct Material
{
    std::array<float, maxModes> ratio {}, amp {};
    float t60 = 1.0f;        // seconds at the fundamental (Daempfung 50 %)
    float dampLaw = 0.5f;    // higher modes die faster: T60 * ratio^-dampLaw
    float detune = 0.0f;     // irregularity of the body (paper is crumpled)
    float wgT60 = 1.0f;      // waveguide decay at the fundamental
    float wgBright = 0.3f;   // loss filter: 0 bright .. 1 dull
    float wgDisp = 0.3f;     // stiffness of the string (dispersion)
    float level = 1.0f;      // loudness match between materials (modal bank)
    float wgLevel = 0.6f;    // loudness match for the string
};

inline const Material& materialDef (int index)
{
    static const std::array<Material, 4> m = []
    {
        std::array<Material, 4> t {};
        // Holz: free-free bar modes, plus a faint harmonic "grain" of the wood body
        {
            auto& w = t[0];
            int k = 0;
            for (int n = 1; n <= 8; ++n, ++k)
            {
                const float r = std::pow ((2.0f * n + 1.0f) / 3.0f, 2.0f);
                w.ratio[(size_t) k] = r; w.amp[(size_t) k] = 1.0f / std::sqrt ((float) n);
            }
            for (int h = 2; k < maxModes; ++h, ++k)
            {
                w.ratio[(size_t) k] = (float) h * 1.003f; w.amp[(size_t) k] = 0.32f / std::pow ((float) h, 0.7f);
            }
            w.t60 = 0.7f; w.dampLaw = 1.1f; w.detune = 0.004f;
            w.wgT60 = 0.9f; w.wgBright = 0.55f; w.wgDisp = 0.15f; w.level = 1.6f; w.wgLevel = 0.6f;
        }
        // Papier: circular membrane (Bessel zeros), very damped and irregular -> rustling drum
        {
            auto& p = t[1];
            const float bessel[maxModes] = { 1.000f, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f,
                                             3.600f, 3.652f, 4.060f, 4.154f, 4.601f, 4.832f, 4.903f, 5.131f,
                                             5.412f, 5.540f, 5.652f, 5.976f, 6.153f, 6.209f, 6.528f, 6.746f };
            for (int k = 0; k < maxModes; ++k) { p.ratio[(size_t) k] = bessel[k]; p.amp[(size_t) k] = 1.0f / (1.0f + 0.12f * (float) k); }
            p.t60 = 0.16f; p.dampLaw = 0.35f; p.detune = 0.03f;
            p.wgT60 = 0.18f; p.wgBright = 0.7f; p.wgDisp = 0.6f; p.level = 0.5f; p.wgLevel = 0.8f;
        }
        // Metall: stiff string / wire, long and singing
        {
            auto& s = t[2];
            for (int k = 0; k < maxModes; ++k) { s.ratio[(size_t) k] = (float) (k + 1); s.amp[(size_t) k] = 1.0f / std::pow ((float) (k + 1), 0.8f); }
            s.t60 = 3.5f; s.dampLaw = 0.7f; s.detune = 0.0f;
            s.wgT60 = 4.0f; s.wgBright = 0.18f; s.wgDisp = 0.45f; s.level = 1.6f; s.wgLevel = 0.6f;
        }
        // Glas: sparse bowl modes, each split into a beating pair
        {
            auto& g = t[3];
            for (int k = 0; k < maxModes / 2; ++k)
            {
                const float r = 1.0f + 1.32f * std::pow ((float) k, 1.45f);
                const float a = 1.0f / std::pow ((float) (k + 1), 0.6f);
                g.ratio[(size_t) (2 * k)] = r * 0.9978f;     g.amp[(size_t) (2 * k)] = a;
                g.ratio[(size_t) (2 * k + 1)] = r * 1.0022f; g.amp[(size_t) (2 * k + 1)] = a * 0.8f;
            }
            g.t60 = 5.0f; g.dampLaw = 0.45f; g.detune = 0.001f;
            g.wgT60 = 6.0f; g.wgBright = 0.06f; g.wgDisp = 1.0f; g.level = 1.4f; g.wgLevel = 0.7f;
        }
        return t;
    }();
    return m[(size_t) juce::jlimit (0, 3, index)];
}

//==============================================================================
struct Settings
{
    // brush
    float wet = 0.55f, press = 0.6f, speed = 0.45f, fiber = 0.3f;
    int bristles = 9;
    // stroke
    float att = 0.04f, accent = 0.35f, pull = 0.0f, rel = 0.35f;
    bool dryOn = false; float dryTime = 6.0f;
    // resonator
    float model = 0.0f; int material = 2; float damp = 0.5f, inharm = 0.2f, pos = 0.3f;
    // play
    float velWet = 0.6f, atWet = 0.5f, mwWet = 0.7f, bendRange = 2.0f;
};

// What the editor reads to paint the strokes (written once per block)
struct VoiceView
{
    std::atomic<int> note { -1 };          // -1 = silent
    std::atomic<int> serial { 0 };         // increments with every new stroke
    std::atomic<float> wet { 0 }, press { 0 }, level { 0 }, speed { 0 };
    std::atomic<uint32_t> contact { 0 };   // one bit per bristle
    std::atomic<int> bristles { 1 };
    std::atomic<bool> lifting { false };
};

//==============================================================================
struct Delay
{
    std::vector<float> buf;
    int mask = 0, w = 0;
    void init (int sizePow2) { buf.assign ((size_t) sizePow2, 0.0f); mask = sizePow2 - 1; w = 0; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    inline float read (float d) const   // d >= 1: the sample written d samples ago
    {
        const float rp = (float) w - d;
        const int i0 = (int) std::floor (rp);
        const float fr = rp - (float) i0;
        const float a = buf[(size_t) (i0 & mask)], b = buf[(size_t) ((i0 + 1) & mask)];
        return a + fr * (b - a);
    }
    inline void write (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
};

//==============================================================================
class Voice
{
public:
    enum class Phase { Off, Set, Pull, Lift };

    void prepare (double sampleRate, uint32_t seed)
    {
        sr = (float) sampleRate;
        rng.seed (seed);
        neck.init (32768); bridge.init (32768);
        reset();
    }

    void reset()
    {
        phase = Phase::Off; active = false;
        for (auto& m : modes) m = {};
        neck.clear(); bridge.clear();
        loss.reset(); dcL = dcR = 0; dcxL = dcxR = 0;
        for (auto& b : bristle) b = {};
        excWet.reset(); excDryHp.reset(); excDryLp.reset(); fiberHpL.reset(); fiberHpR.reset(); commonLp.reset(); bowNoise.reset();
        ap1 = ap2 = apx1 = apx2 = 0.0f;
        level = 0; quietSamples = 0; pressure = 0; wetNow = 0;
    }

    bool isActive() const { return active; }
    bool isLifting() const { return phase == Phase::Lift || phase == Phase::Off; }
    int getNote() const { return note; }
    float getLevel() const { return level; }
    uint64_t age = 0;

    void start (int midiNote, float velocity, const Settings& s, uint64_t stamp)
    {
        const bool wasActive = active;
        note = midiNote; vel = velocity; age = stamp;
        polyAT = 0.0f;
        phase = Phase::Set; tPhase = 0.0f; tHeld = 0.0f;
        active = true; quietSamples = 0;
        if (! wasActive) { pressure = 0.0f; level = 0.0f; }
        // bristles: individual stiffness and rest positions; all touch the paper at the start
        for (int i = 0; i < maxBristles; ++i)
        {
            auto& b = bristle[(size_t) i];
            b.rate = 0.65f + 0.7f * rng.uni();
            b.phase = rng.uni();
            b.contact = true;
        }
        gap = 0;
        // per stroke body irregularity
        for (int k = 0; k < maxModes; ++k) detuneRand[(size_t) k] = rng.bip();
        lastF0 = -1.0f;
        if (! wasActive) wetNow = juce::jlimit (0.0f, 1.0f, s.wet + s.velWet * (velocity - 0.55f) * 1.3f);
    }

    void stop()
    {
        if (phase != Phase::Off && phase != Phase::Lift)
        {
            phase = Phase::Lift; tPhase = 0.0f; liftFrom = pressure;
        }
    }

    void setPolyPressure (float v) { polyAT = v; }

    // --- per block --------------------------------------------------------------
    void prepareBlock (const Settings& s, float bendSemis, float channelAT, float modWheel)
    {
        const float f0 = (float) juce::MidiMessage::getMidiNoteInHertz (note) * std::pow (2.0f, bendSemis / 12.0f);
        const auto& m = materialDef (s.material);
        const bool changed = std::abs (f0 - lastF0) > 0.01f || s.material != lastMat || ! juce::exactlyEqual (s.damp, lastDamp)
                             || ! juce::exactlyEqual (s.inharm, lastInh) || ! juce::exactlyEqual (s.pos, lastPos);
        if (changed)
        {
            lastF0 = f0; lastMat = s.material; lastDamp = s.damp; lastInh = s.inharm; lastPos = s.pos;
            const float dampScale = std::pow (2.0f, (0.5f - s.damp) * 6.0f);    // x8 .. x1/8
            const float p = 0.03f + 0.47f * s.pos;
            numModes = 0;
            for (int k = 0; k < maxModes; ++k) modes[(size_t) k].pan = ((k % 2) ? 1.0f : -1.0f) * (0.3f + 0.7f * std::abs (detuneRand[(size_t) ((k + 5) % maxModes)]));
            for (int k = 0; k < maxModes; ++k)
            {
                float r = m.ratio[(size_t) k];
                if (s.material == 2)   // stiff string: n * sqrt(1 + B n^2)
                    r *= std::sqrt (1.0f + s.inharm * 0.0025f * r * r);
                else
                    r = std::pow (r, 1.0f + 0.12f * s.inharm);
                r *= 1.0f + (m.detune + s.inharm * 0.015f) * detuneRand[(size_t) k];
                const float f = f0 * r;
                auto& md = modes[(size_t) k];
                if (f > sr * 0.45f || f < 15.0f) { md.on = false; continue; }
                md.on = true; numModes = k + 1;
                const float t60 = juce::jmax (0.01f, m.t60 * dampScale * std::pow (r, -m.dampLaw));
                const float rad = std::exp (-6.9078f / (t60 * sr));
                const float w = twoPi * f / sr;
                md.c1 = 2.0f * rad * std::cos (w);
                md.c2 = -rad * rad;
                // normalised for continuous friction: every mode takes the same power from white noise,
                // whatever its decay time (output power ~ b^2 / (4 (1-r) sin^2 w))
                const float posAmp = 0.25f + 0.75f * std::abs (std::sin (juce::MathConstants<float>::pi * (float) (k + 1) * p));
                md.gain = m.amp[(size_t) k] * posAmp * 2.0f * std::sqrt (1.0f - rad) * std::sin (w);
                md.panL = std::sqrt (0.5f - 0.35f * md.pan); md.panR = std::sqrt (0.5f + 0.35f * md.pan);
            }

            // waveguide: total loop delay = sr/f0 minus filter delays; decay set per round trip
            const float wgT60 = juce::jmax (0.02f, m.wgT60 * dampScale);
            loopGain = std::exp (-6.9078f / (f0 * wgT60));
            const float bright = juce::jlimit (0.0f, 0.95f, m.wgBright + 0.25f * (s.damp - 0.5f));
            loss.a = 1.0f - bright;
            apC = -juce::jlimit (0.0f, 0.7f, s.inharm * m.wgDisp * 0.7f);
            const float lpDelay = bright / juce::jmax (0.05f, 1.0f - bright);
            const float apDelay = 2.0f * (1.0f - apC) / (1.0f + apC);
            const float total = juce::jlimit (4.0f, 32000.0f, sr / f0 - lpDelay - apDelay);
            const float beta = 0.06f + 0.4f * s.pos;
            dBridge = juce::jmax (1.0f, total * beta);
            dNeck = juce::jmax (1.0f, total - dBridge);
        }

        // target wetness: base + velocity + aftertouch + mod wheel, drying out while held
        const float at = juce::jmax (channelAT, polyAT);
        float w = s.wet + s.velWet * (vel - 0.55f) * 1.3f + s.atWet * at * 0.8f + s.mwWet * modWheel * 0.8f;
        w = juce::jlimit (0.0f, 1.0f, w);
        if (s.dryOn) w *= std::exp (-3.0f * tHeld / juce::jmax (0.1f, s.dryTime));
        if (phase == Phase::Lift) w *= 0.3f + 0.7f * juce::jlimit (0.0f, 1.0f, pressure / juce::jmax (0.001f, liftFrom));
        wetTarget = w;

        // stroke timing
        attS = juce::jmax (0.001f, s.att); relS = juce::jmax (0.005f, s.rel);
        accent = s.accent; pull = s.pull;
        bristles = juce::jlimit (1, maxBristles, s.bristles);
        pressParam = s.press * (1.0f + 0.5f * at);
        speedParam = s.speed;
        fiberParam = s.fiber;
        modelMix = s.model;
        matLevel = m.level; wgLevel = m.wgLevel;
        keyGain = std::pow (juce::jlimit (0.25f, 8.0f, f0 / 261.6f), 0.35f);
        wgKey = std::pow (juce::jlimit (0.25f, 8.0f, f0 / 261.6f), 0.45f);

        excWet.setHz (juce::jmax (220.0f + 3800.0f * s.speed * s.speed + 600.0f * s.press, f0 * (1.5f + 3.0f * s.speed)), sr);
        excDryHp.setHz (450.0f, sr);
        excDryLp.setHz (2500.0f + 12000.0f * s.speed, sr);
        fiberHpL.setHz (2500.0f, sr); fiberHpR.setHz (2600.0f, sr);
        commonLp.setHz (900.0f + 3000.0f * s.speed, sr);
        bowNoise.setHz (60.0f + 300.0f * s.speed, sr);
    }

    // --- per sample ---------------------------------------------------------------
    inline void render (float* L, float* R, int n)
    {
        const float dt = 1.0f / sr;
        const float wetSm = 1.0f - std::exp (-dt / 0.025f);
        const float pressSm = 1.0f - std::exp (-dt / 0.004f);
        const float relCoef = std::exp (-dt / (relS * 0.35f));
        const float levelSm = 1.0f - std::exp (-dt / 0.05f);
        const float wM = std::cos (modelMix * juce::MathConstants<float>::halfPi);
        const float wW = std::sin (modelMix * juce::MathConstants<float>::halfPi);
        const float slipBase = 25.0f + 520.0f * speedParam * speedParam;   // stick-slip events per bristle (Hz)

        for (int i = 0; i < n; ++i)
        {
            // ---- stroke envelope: Ansetzen -> Ziehen -> Abheben -------------------
            float target = 0.0f;
            switch (phase)
            {
                case Phase::Set:
                {
                    const float x = tPhase / attS;
                    if (x >= 1.0f) { phase = Phase::Pull; tPhase = 0.0f; target = 1.0f + accent; }
                    else target = std::sqrt (x) * (1.0f + accent);
                    pressure += pressSm * (target - pressure);
                    break;
                }
                case Phase::Pull:
                {
                    const float acc = accent * std::exp (-tPhase / 0.12f);
                    const float drift = 1.0f + pull * 0.75f * (1.0f - std::exp (-tPhase / 1.6f));
                    target = juce::jlimit (0.1f, 1.8f, drift) + acc;
                    pressure += pressSm * (target - pressure);
                    break;
                }
                case Phase::Lift:
                    pressure *= relCoef;
                    if (pressure < 0.0015f) { phase = Phase::Off; pressure = 0.0f; }
                    break;
                case Phase::Off: break;
            }
            tPhase += dt;
            if (phase != Phase::Off && phase != Phase::Lift) tHeld += dt;

            wetNow += wetSm * (wetTarget - wetNow);
            const float wet = wetNow, dry = 1.0f - wet;
            const float p = pressure * (0.15f + 0.85f * pressParam);
            const bool touching = p > 0.0005f;

            // ---- bristle contact (control rate) ----------------------------------
            if (--ctrlCount <= 0)
            {
                ctrlCount = 32;
                const float cdt = 32.0f * dt;
                const float offRate = 28.0f * std::pow (dry, 2.5f) * (1.3f - 0.5f * juce::jmin (1.0f, p));
                const float onRate = 70.0f * (1.0f - 0.85f * dry) + 25.0f * p;
                contactMask = 0; int touchingCount = 0;
                for (int b = 0; b < bristles; ++b)
                {
                    auto& br = bristle[(size_t) b];
                    if (br.contact) { if (rng.uni() < offRate * cdt) br.contact = false; }
                    else if (rng.uni() < onRate * cdt) br.contact = true;
                    if (br.contact && gap <= 0) { contactMask |= (1u << b); ++touchingCount; }
                }
                contactMean = (float) touchingCount / (float) bristles;
                // whole brush skips over the paper when it is very dry
                if (gap > 0) gap -= 32;
                else if (dry > 0.55f && touching && rng.uni() < (dry - 0.55f) * 9.0f * cdt)
                    gap = (int) (sr * (0.012f + 0.11f * dry * rng.uni()));
            }

            // ---- friction excitation ------------------------------------------------
            const float common = commonLp.lp (rng.bip()) * 2.5f;   // ink binds the bristles: shared motion
            float wetBus = 0.0f, dryBus = 0.0f;
            for (int b = 0; b < bristles; ++b)
            {
                auto& br = bristle[(size_t) b];
                const float target01 = (contactMask >> b) & 1u ? 1.0f : 0.0f;
                br.g += (target01 - br.g) * (0.004f + 0.05f * dry);
                if (br.g < 1.0e-4f) continue;
                // wet: continuous friction, correlated across bristles
                const float own = rng.bip();
                wetBus += br.g * (wet * common + (1.0f - wet) * own);
                // dry: stick-slip clicks, irregular intervals
                br.phase += slipBase * br.rate * dt * (1.0f + dry * 1.5f * rng.uni());
                if (br.phase >= 1.0f)
                {
                    br.phase -= 1.0f + dry * 0.8f * rng.uni();
                    if (br.phase < 0.0f) br.phase = 0.0f;
                    const float r = rng.uni();
                    const float imp = br.g * (0.4f + 0.6f * r) * (1.0f + 2.5f * dry * r * r * r) * (rng.uni() < 0.5f ? -1.0f : 1.0f);
                    dryBus += imp;
                }
            }
            const float norm = 1.0f / (wet * (float) bristles + (1.0f - wet) * std::sqrt ((float) bristles) + 0.5f);
            const float vS = 0.25f + 0.75f * std::sqrt (speedParam);
            float exc = excWet.lp (wetBus * norm) * std::pow (wet, 0.7f) * 0.11f * vS
                      + excDryLp.lp (excDryHp.hp (dryBus * norm)) * std::pow (dry, 0.8f) * 3.2f * (0.4f + speedParam);
            exc *= p;

            // fibre noise: the paper's fibres catching the dry bristles (stereo, mostly direct)
            const float fz = fiberParam * p * vS * (0.25f + 0.75f * dry) * contactMean * 0.22f;
            float nl = rng.bip(), nr = rng.bip();
            nl = fiberHpL.hp (nl * nl * nl * 2.0f) * fz; nr = fiberHpR.hp (nr * nr * nr * 2.0f) * fz;
            exc += 0.25f * (nl + nr);

            // ---- resonators -------------------------------------------------------------
            float outL = 0.0f, outR = 0.0f;
            if (wM > 0.001f)
            {
                float mL = 0.0f, mR = 0.0f;
                for (int k = 0; k < numModes; ++k)
                {
                    auto& md = modes[(size_t) k];
                    if (! md.on) continue;
                    const float y = md.gain * exc + md.c1 * md.y1 + md.c2 * md.y2;
                    md.y2 = md.y1; md.y1 = y;
                    mL += y * md.panL; mR += y * md.panR;
                }
                outL += mL * wM * 2.8f * matLevel * keyGain; outR += mR * wM * 2.8f * matLevel * keyGain;
            }
            if (wW > 0.001f)
            {
                // bowed string (friction junction after Smith / STK), driven by the brush
                const float bowN = bowNoise.lp (rng.bip());
                float bowVel = (0.03f + 0.2f * speedParam) * juce::jmin (1.6f, p * 1.3f) * (0.15f + 0.85f * contactMean);
                bowVel *= 1.0f + dry * 2.2f * bowN;
                if (gap > 0) bowVel = 0.0f;
                const float slope = 5.0f - 4.0f * juce::jlimit (0.0f, 1.0f, 0.25f + p * 0.6f * (0.6f + 0.4f * wet));
                const float bOut = bridge.read (dBridge);
                float refl = loss.lp (bOut) * loopGain;
                // dispersion: two first-order allpasses
                float a1 = apC * refl + apx1 - apC * ap1; apx1 = refl; ap1 = a1;
                float a2 = apC * a1 + apx2 - apC * ap2; apx2 = a1; ap2 = a2;
                const float bridgeRefl = -a2;
                const float nutRefl = -neck.read (dNeck);
                const float stringVel = bridgeRefl + nutRefl;
                const float diff = bowVel - stringVel;
                float t = std::abs ((diff + 0.001f) * slope) + 0.75f;
                t *= t;
                const float newVel = diff * juce::jmin (1.0f, 1.0f / (t * t)) + exc * 0.08f;
                neck.write (bridgeRefl + newVel);
                bridge.write (nutRefl + newVel);
                const float s = bOut * 2.2f * wW * wgLevel * wgKey;
                outL += s; outR += s;
            }

            const float gL = panL * 0.6f, gR = panR * 0.6f;
            float yl = outL * gL + nl * (0.8f + 0.3f * wW);
            float yr = outR * gR + nr * (0.8f + 0.3f * wW);
            // dc blocker
            const float ol = yl - dcxL + 0.9995f * dcL; dcxL = yl; dcL = ol;
            const float orr = yr - dcxR + 0.9995f * dcR; dcxR = yr; dcR = orr;

            if (! std::isfinite (ol) || ! std::isfinite (orr)) { reset(); return; }
            L[i] += ol; R[i] += orr;
            level += levelSm * (std::abs (ol) + std::abs (orr) - level);
        }

        // voice ends after the brush is lifted and the body has rung out
        if (phase == Phase::Off)
        {
            if (level < 2.0e-5f) quietSamples += n; else quietSamples = 0;
            if (quietSamples > (int) (sr * 0.05f)) { active = false; reset(); }
        }
    }

    void setPan (float pan)   // -1..1
    {
        const float a = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        panL = std::cos (a) * 1.4142f; panR = std::sin (a) * 1.4142f;
    }

    void writeView (VoiceView& v) const
    {
        if (! active) { v.note.store (-1); return; }
        v.note.store (note);
        v.wet.store (wetNow); v.press.store (pressure * (0.15f + 0.85f * pressParam));
        v.level.store (level); v.speed.store (speedParam);
        v.contact.store (phase == Phase::Off ? 0u : contactMask);
        v.bristles.store (bristles);
        v.lifting.store (phase == Phase::Lift || phase == Phase::Off);
    }

private:
    struct Mode { float c1 = 0, c2 = 0, gain = 0, y1 = 0, y2 = 0, pan = 0, panL = 0.7f, panR = 0.7f; bool on = false; };
    struct Bristle { float rate = 1, phase = 0, g = 0; bool contact = true; };

    float sr = 48000.0f;
    Rng rng;
    Phase phase = Phase::Off;
    bool active = false;
    int note = 60; float vel = 0.8f, polyAT = 0.0f;
    float tPhase = 0, tHeld = 0, liftFrom = 1, pressure = 0;
    float attS = 0.04f, relS = 0.3f, accent = 0.3f, pull = 0;
    float wetTarget = 0.5f, wetNow = 0.5f;
    float pressParam = 0.6f, speedParam = 0.45f, fiberParam = 0.3f, modelMix = 0, matLevel = 1, wgLevel = 0.6f, keyGain = 1, wgKey = 1;
    int bristles = 9, ctrlCount = 0, gap = 0;
    uint32_t contactMask = 0; float contactMean = 1.0f;
    std::array<Bristle, maxBristles> bristle {};
    std::array<Mode, maxModes> modes {};
    std::array<float, maxModes> detuneRand {};
    int numModes = 0;
    float lastF0 = -1, lastDamp = -1, lastInh = -1, lastPos = -1; int lastMat = -1;
    // waveguide
    Delay neck, bridge;
    OnePole loss;
    float loopGain = 0.99f, dNeck = 50, dBridge = 10, apC = 0, ap1 = 0, ap2 = 0, apx1 = 0, apx2 = 0;
    // filters
    OnePole excWet, excDryHp, excDryLp, fiberHpL, fiberHpR, commonLp, bowNoise;
    float dcL = 0, dcR = 0, dcxL = 0, dcxR = 0, panL = 1, panR = 1;
    float level = 0; int quietSamples = 0;
};

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate)
    {
        for (int v = 0; v < maxVoices; ++v) voices[(size_t) v].prepare (sampleRate, 0x51ed270bu * (uint32_t) (v + 1));
        bend = 0; channelAT = 0; modWheel = 0;
    }

    void allNotesOff() { for (auto& v : voices) v.stop(); }

    void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const Settings& s)
    {
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        const int n = buffer.getNumSamples();
        if (R == nullptr) { scratch.setSize (1, n, false, false, true); scratch.clear(); R = scratch.getWritePointer (0); }

        int pos = 0;
        for (const auto meta : midi)
        {
            const int at = juce::jlimit (0, n, meta.samplePosition);
            if (at > pos) { renderSpan (L + pos, R + pos, at - pos, s); pos = at; }
            handle (meta.getMessage(), s);
        }
        if (pos < n) renderSpan (L + pos, R + pos, n - pos, s);

        if (buffer.getNumChannels() == 1)   // mono host: fold
            for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);

        for (int v = 0; v < maxVoices; ++v) voices[(size_t) v].writeView (views[(size_t) v]);
    }

    std::array<VoiceView, maxVoices> views;
    std::atomic<float> wheelView { 0 }, pressureView { 0 };

private:
    void renderSpan (float* L, float* R, int n, const Settings& s)
    {
        for (auto& v : voices)
            if (v.isActive())
            {
                v.prepareBlock (s, bend * s.bendRange, channelAT, modWheel);
                v.render (L, R, n);
            }
    }

    void handle (const juce::MidiMessage& m, const Settings& s)
    {
        if (m.isNoteOn())
        {
            const int note = m.getNoteNumber();
            auto& v = pickVoice (note);
            v.setPan (juce::jlimit (-0.6f, 0.6f, (float) (note - 60) / 40.0f));
            v.start (note, m.getFloatVelocity(), s, ++stamp);
            views[(size_t) (&v - voices.data())].serial.fetch_add (1);
        }
        else if (m.isNoteOff())
        {
            for (auto& v : voices) if (v.isActive() && ! v.isLifting() && v.getNote() == m.getNoteNumber()) v.stop();
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff();
        else if (m.isPitchWheel()) bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isChannelPressure()) { channelAT = (float) m.getChannelPressureValue() / 127.0f; pressureView.store (channelAT); }
        else if (m.isAftertouch())
        {
            for (auto& v : voices) if (v.isActive() && v.getNote() == m.getNoteNumber()) v.setPolyPressure ((float) m.getAfterTouchValue() / 127.0f);
        }
        else if (m.isControllerOfType (1)) { modWheel = (float) m.getControllerValue() / 127.0f; wheelView.store (modWheel); }
    }

    Voice& pickVoice (int note)
    {
        // same key again: the brush goes back onto the same, still ringing body
        for (auto& v : voices) if (v.isActive() && v.getNote() == note) return v;
        for (auto& v : voices) if (! v.isActive()) return v;
        // steal: quietest lifted voice, otherwise the oldest
        Voice* best = nullptr;
        for (auto& v : voices) if (v.isLifting() && (best == nullptr || v.getLevel() < best->getLevel())) best = &v;
        if (best == nullptr) for (auto& v : voices) if (best == nullptr || v.age < best->age) best = &v;
        best->reset();
        return *best;
    }

    std::array<Voice, maxVoices> voices;
    juce::AudioBuffer<float> scratch;
    float bend = 0, channelAT = 0, modWheel = 0;
    uint64_t stamp = 0;
};
}
