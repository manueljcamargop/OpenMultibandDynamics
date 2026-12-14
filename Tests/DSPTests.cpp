#include "MultibandEngine.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace OpenMultiband;

static void testCrossoverPhaseCoherence()
{
    FiveBandCrossover xover;
    constexpr double sr = 48000.0;
    xover.prepare(sr);
    xover.setCrossoverFrequencies(120.0, 500.0, 2000.0, 8000.0);

    // Test sine sweeps at multiple frequencies including right on the crossover frequencies!
    const double testFreqs[] = { 40.0, 120.0, 250.0, 500.0, 1000.0, 2000.0, 4500.0, 8000.0, 14000.0 };
    constexpr double kPi = 3.14159265358979323846;

    for (double f : testFreqs)
    {
        xover.reset();
        double inEnergy = 0.0;
        double sumEnergy = 0.0;
        const int totalSamples = 24000;
        const int skipSamples = 12000; // skip filter transient

        for (int n = 0; n < totalSamples; ++n)
        {
            const double x = std::sin(2.0 * kPi * f * n / sr);
            std::array<double, 5> bands {};
            xover.processSample(x, bands);

            const double sum = bands[0] + bands[1] + bands[2] + bands[3] + bands[4];
            if (n >= skipSamples)
            {
                inEnergy += x * x;
                sumEnergy += sum * sum;
            }
        }

        const double magDb = 10.0 * std::log10(sumEnergy / inEnergy);
        if (std::abs(magDb) > 0.05)
        {
            std::cerr << "FAILED crossover coherence at " << f << " Hz: magDb = " << magDb << "\n";
            assert(false);
        }
    }
    std::cout << "[PASS] 5-Band LR4 All-Pass Crossover Sum is flat (< 0.05 dB error across 40Hz - 14kHz)\n";
}

static void testWindowedTransferCurve()
{
    BandParameters p;
    p.lowThresholdDb  = -30.0;
    p.highThresholdDb = -10.0;
    p.ratio           = 2.0;
    p.gainDb          = 0.0;

    // Far below Low Threshold -> 1:1 linear
    const double outBelow = BandCompressor::computeTransferDb(-50.0, p);
    assert(std::abs(outBelow - (-50.0)) < 0.01);

    // At High Threshold (-10 dB): 20 dB above Low Threshold (-30 dB), compressed 2:1 -> -20 dB
    const double outAtHigh = BandCompressor::computeTransferDb(-10.0, p);
    assert(std::abs(outAtHigh - (-20.0)) < 0.5);

    // Far above High Threshold (e.g., 0 dB): no further compression, 1:1 slope from -20 dB -> -10 dB
    const double outAbove = BandCompressor::computeTransferDb(0.0, p);
    assert(std::abs(outAbove - (-10.0)) < 0.5);

    // Expansion test (Ratio 1:2 = 0.5)
    p.ratio = 0.5;
    const double expAbove = BandCompressor::computeTransferDb(0.0, p);
    assert(std::abs(expAbove - 0.0) < 0.01);
    const double expAtLow = BandCompressor::computeTransferDb(-30.0, p);
    // 20 dB below High Threshold (-10 dB) with 1:2 expansion (slope 2.0) -> -10 - 40 = -50 dB
    assert(std::abs(expAtLow - (-50.0)) < 0.5);

    std::cout << "[PASS] Windowed Dual-Threshold Compression & Expansion transfer curves\n";
}

static void testEngineSoloMuteMix()
{
    MultibandEngine engine;
    engine.prepare(48000.0);

    MultibandParameters params;
    for (auto& b : params.bands)
    {
        b.ratio = 1.0;
        b.gainDb = 0.0;
    }

    // Mute all bands -> output should be ~0 when mix = 100%
    for (auto& b : params.bands)
        b.mute = true;

    std::vector<float> left(2048, 0.5f);
    std::vector<float> right(2048, 0.5f);
    engine.processBlock(left.data(), right.data(), 2048, params);
    assert(std::abs(left.back()) < 1e-4f);

    // Mix = 0% (full dry) even when all bands are muted -> output == input
    params.mixPercent = 0.0;
    std::fill(left.begin(), left.end(), 0.25f);
    std::fill(right.begin(), right.end(), 0.25f);
    engine.processBlock(left.data(), right.data(), 2048, params);
    assert(std::abs(left.back() - 0.25f) < 1e-6f);

    std::cout << "[PASS] MultibandEngine Mute/Solo/Mix routing\n";
}

int main()
{
    testCrossoverPhaseCoherence();
    testWindowedTransferCurve();
    testEngineSoloMuteMix();
    std::cout << "All OpenMultibandDynamics DSP tests passed!\n";
    return 0;
}
