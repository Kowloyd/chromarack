#pragma once
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

// Small, allocation-free (after prepare) DSP building blocks used by all modules.
namespace chroma::dsp
{
    inline constexpr float pi    = 3.14159265358979f;
    inline constexpr float twoPi = 6.28318530717959f;

    inline float softClip (float x) noexcept
    {
        x = std::clamp (x, -3.0f, 3.0f);
        return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
    }
    inline float dbToGain (float db) noexcept           { return std::pow (10.0f, db * 0.05f); }
    inline float gainToDb (float g) noexcept            { return 20.0f * std::log10 (std::max (g, 1.0e-6f)); }
    inline float semitonesToRatio (float st) noexcept   { return std::exp2 (st / 12.0f); }
    inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }
    inline float coefFromMs (float ms, float sr) noexcept { return 1.0f - std::exp (-1.0f / std::max (1.0e-4f, ms * 0.001f * sr)); }

    // xorshift32 — deterministic, lock-free, audio-thread safe.
    struct Rng
    {
        explicit Rng (uint32_t seed = 0x9E3779B9u) : state (seed ? seed : 1u) {}
        inline uint32_t next() noexcept { state ^= state << 13; state ^= state >> 17; state ^= state << 5; return state; }
        inline float uni() noexcept     { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
        inline float bi() noexcept      { return uni() * 2.0f - 1.0f; }
        uint32_t state;
    };

    // Smoothed random walk (used for drift / instability).
    struct SmoothRandom
    {
        void setRate (float hz, float sr) noexcept { step = hz / sr; coef = coefFromMs (1000.0f / std::max (hz, 0.01f) * 0.5f, sr); }
        inline float next (Rng& rng) noexcept
        {
            phase += step;
            if (phase >= 1.0f) { phase -= 1.0f; target = rng.bi(); }
            value += coef * (target - value);
            return value;
        }
        float phase = 0, step = 0.0001f, target = 0, value = 0, coef = 0.001f;
    };

    // Circular delay line with 4-point Hermite interpolation.
    class DelayLine
    {
    public:
        void prepare (int maxDelaySamples)
        {
            int size = 1;
            while (size < maxDelaySamples + 8) size <<= 1;
            buffer.assign ((size_t) size, 0.0f);
            mask = size - 1;
            writePos = 0;
        }
        void reset() noexcept { std::fill (buffer.begin(), buffer.end(), 0.0f); writePos = 0; }
        int maxDelay() const noexcept { return mask - 4; }

        inline void push (float x) noexcept { buffer[(size_t) writePos] = x; writePos = (writePos + 1) & mask; }

        // delay in samples, measured from the most recently pushed sample (>= 2).
        inline float read (float delay) const noexcept
        {
            delay = std::clamp (delay, 2.0f, (float) (mask - 4));
            const float pos = (float) writePos - delay;
            const float fl  = std::floor (pos);
            const int   i   = (int) fl;
            const float f   = pos - fl;
            const float xm1 = buffer[(size_t) ((i - 1) & mask)];
            const float x0  = buffer[(size_t) (i & mask)];
            const float x1  = buffer[(size_t) ((i + 1) & mask)];
            const float x2  = buffer[(size_t) ((i + 2) & mask)];
            const float c1 = 0.5f * (x1 - xm1);
            const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
            const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
            return ((c3 * f + c2) * f + c1) * f + x0;
        }
    private:
        std::vector<float> buffer;
        int mask = 0, writePos = 0;
    };

    struct OnePole
    {
        void setCutoff (float hz, float sr) noexcept { b = 1.0f - std::exp (-twoPi * std::min (hz, sr * 0.49f) / sr); }
        void setTimeMs (float ms, float sr) noexcept { b = coefFromMs (ms, sr); }
        inline float process (float x) noexcept      { z += b * (x - z); return z; }
        void reset (float v = 0.0f) noexcept         { z = v; }
        float b = 1.0f, z = 0.0f;
    };

    // Topology-preserving state-variable filter (Zavalishin / Simper).
    struct Svf
    {
        struct Out { float lp, bp, hp; };
        void set (float hz, float q, float sr) noexcept
        {
            hz = std::clamp (hz, 10.0f, sr * 0.49f);
            g = std::tan (pi * hz / sr);
            k = 1.0f / std::max (q, 0.05f);
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }
        inline Out process (float v0) noexcept
        {
            const float v3 = v0 - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return { v2, v1, v0 - k * v1 - v2 };
        }
        void reset() noexcept { ic1 = ic2 = 0.0f; }
        float g = 0, k = 1.414f, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    };

    // RBJ peaking biquad (transposed direct form II).
    struct Biquad
    {
        void setPeak (float hz, float q, float gainDb, float sr) noexcept
        {
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float w = twoPi * std::clamp (hz, 10.0f, sr * 0.45f) / sr;
            const float alpha = std::sin (w) / (2.0f * q);
            const float cs = std::cos (w);
            const float a0 = 1.0f + alpha / A;
            b0 = (1.0f + alpha * A) / a0;
            b1 = -2.0f * cs / a0;
            b2 = (1.0f - alpha * A) / a0;
            a1 = -2.0f * cs / a0;
            a2 = (1.0f - alpha / A) / a0;
        }
        inline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
        void reset() noexcept { z1 = z2 = 0.0f; }
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    };

    class Allpass
    {
    public:
        void prepare (int length) { buffer.assign ((size_t) std::max (1, length), 0.0f); index = 0; }
        void reset() noexcept     { std::fill (buffer.begin(), buffer.end(), 0.0f); index = 0; }
        inline float process (float x, float g) noexcept
        {
            const float d = buffer[(size_t) index];
            const float y = -g * x + d;
            buffer[(size_t) index] = x + g * y;
            if (++index >= (int) buffer.size()) index = 0;
            return y;
        }
    private:
        std::vector<float> buffer;
        int index = 0;
    };

    struct EnvelopeFollower
    {
        void set (float attackMs, float releaseMs, float sr) noexcept { att = coefFromMs (attackMs, sr); rel = coefFromMs (releaseMs, sr); }
        inline float process (float x) noexcept { x = std::abs (x); env += (x > env ? att : rel) * (x - env); return env; }
        void reset() noexcept { env = 0.0f; }
        float att = 0.01f, rel = 0.001f, env = 0.0f;
    };

    struct DcBlocker
    {
        inline float process (float x) noexcept { const float y = x - x1 + 0.995f * y1; x1 = x; y1 = y; return y; }
        void reset() noexcept { x1 = y1 = 0.0f; }
        float x1 = 0, y1 = 0;
    };

    // Two-tap, Hann-crossfaded delay pitch shifter.
    class PitchShifter
    {
    public:
        void prepare (float sampleRate)
        {
            window = std::max (256.0f, sampleRate * 0.06f);
            line.prepare ((int) window * 2 + 16);
            phase = 0.0f;
        }
        void reset() noexcept { line.reset(); phase = 0.0f; }
        inline float process (float x, float ratio) noexcept
        {
            line.push (x);
            phase += (1.0f - ratio) / window;
            phase -= std::floor (phase);
            float p2 = phase + 0.5f;
            p2 -= std::floor (p2);
            const float s1 = std::sin (pi * phase), s2 = std::sin (pi * p2);
            return line.read (3.0f + phase * window) * s1 * s1
                 + line.read (3.0f + p2 * window) * s2 * s2;
        }
    private:
        DelayLine line;
        float window = 2048.0f, phase = 0.0f;
    };
}
