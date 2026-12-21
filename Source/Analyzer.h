#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cstring>

// Jembatan lock-free audio thread -> UI thread (mono mix).
class AudioTap
{
public:
    static constexpr int capacity = 16384;

    AudioTap() : fifo (capacity) {}

    void push (const float* mono, int n) noexcept
    {
        int s1, z1, s2, z2;
        fifo.prepareToWrite (n, s1, z1, s2, z2);
        if (z1 > 0) std::memcpy (data.data() + s1, mono,      (size_t) z1 * sizeof (float));
        if (z2 > 0) std::memcpy (data.data() + s2, mono + z1, (size_t) z2 * sizeof (float));
        fifo.finishedWrite (z1 + z2);
    }

    int pull (float* dest, int maxN) noexcept
    {
        int s1, z1, s2, z2;
        fifo.prepareToRead (maxN, s1, z1, s2, z2);
        if (z1 > 0) std::memcpy (dest,      data.data() + s1, (size_t) z1 * sizeof (float));
        if (z2 > 0) std::memcpy (dest + z1, data.data() + s2, (size_t) z2 * sizeof (float));
        fifo.finishedRead (z1 + z2);
        return z1 + z2;
    }

private:
    juce::AbstractFifo fifo;
    std::array<float, capacity> data {};
};

// Analisis spektrum + deteksi ketukan (dijalankan di UI thread, ringan).
class SpectrumAnalyzer
{
public:
    static constexpr int order = 11, fftSize = 1 << order, numBands = 64;

    SpectrumAnalyzer()
        : fft (order),
          window ((size_t) fftSize, juce::dsp::WindowingFunction<float>::hann, false)
    {
        ring.fill (0.f);
        fftData.fill (0.f);
        bands.fill (0.f);
    }

    void update (AudioTap& tap, double sampleRate, bool active)
    {
        float tmp[4096];
        int got = 0;

        while (true)
        {
            const int n = tap.pull (tmp, 4096);
            if (n <= 0) break;
            got += n;
            const int k = juce::jmin (n, fftSize);
            std::memmove (ring.data(), ring.data() + k, (size_t) (fftSize - k) * sizeof (float));
            std::memcpy (ring.data() + (fftSize - k), tmp + (n - k), (size_t) k * sizeof (float));
        }

        if (got == 0 && ! active)
        {
            for (auto& b : bands) b *= 0.90f;
            pulse *= 0.80f;
            return;
        }

        std::copy (ring.begin(), ring.end(), fftData.begin());
        std::fill (fftData.begin() + fftSize, fftData.end(), 0.f);
        window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        const double nyq = sampleRate * 0.5;
        const float fMin = 30.f, fMax = (float) juce::jmin (18000.0, nyq * 0.95);
        float rawLow = 0.f;

        for (int b = 0; b < numBands; ++b)
        {
            const float f0 = fMin * std::pow (fMax / fMin, (float) b / numBands);
            const float f1 = fMin * std::pow (fMax / fMin, (float) (b + 1) / numBands);
            int i0 = (int) std::floor (f0 * fftSize / sampleRate);
            int i1 = (int) std::ceil  (f1 * fftSize / sampleRate);
            i0 = juce::jlimit (1, fftSize / 2 - 2, i0);
            i1 = juce::jlimit (i0 + 1, fftSize / 2 - 1, i1);

            float m = 0.f;
            for (int i = i0; i <= i1; ++i) m = juce::jmax (m, fftData[(size_t) i]);

            const float db   = juce::Decibels::gainToDecibels (m / (fftSize * 0.25f), -100.f);
            const float tilt = 14.f * (float) b / numBands;          // kompensasi tilt spektrum musik
            const float v    = juce::jlimit (0.f, 1.f, (db + tilt + 72.f) / 72.f);

            if (b < 10) rawLow += v;
            bands[(size_t) b] = juce::jmax (v, bands[(size_t) b] * 0.86f);
        }

        rawLow /= 10.f;
        lowAvg = lowAvg * 0.93f + rawLow * 0.07f;

        const double now = juce::Time::getMillisecondCounterHiRes();
        if (rawLow > lowAvg * 1.25f + 0.035f && now - lastBeatMs > 150.0 && active)
        {
            pulse = 1.f;
            lastBeatMs = now;
        }
        pulse *= 0.86f;
    }

    std::array<float, numBands> bands;
    float pulse = 0.f;

private:
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    std::array<float, fftSize> ring;
    std::array<float, fftSize * 2> fftData;
    float lowAvg = 0.f;
    double lastBeatMs = 0.0;
};
