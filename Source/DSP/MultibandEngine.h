#pragma once

#include "FiveBandCrossover.h"
#include "BandCompressor.h"
#include <array>

namespace OpenMultiband
{

struct MultibandParameters
{
    std::array<double, FiveBandCrossover::kNumCrossovers> crossoverHz = { 120.0, 500.0, 2000.0, 8000.0 };
    std::array<BandParameters, FiveBandCrossover::kNumBands> bands;
    double mixPercent = 100.0; // 0% (dry) to 100% (wet)
    bool   autoSpeed  = false;
};

/**
 * @brief Complete 5-Band Multiband Dynamics DSP Engine.
 *
 * Signal Flow:
 *   Input (L/R)
 *     ├──> Dry Path ──────────────────────────────────────┐
 *     └──> 5-Band LR4 Phase-Coherent Crossover            │
 *            ├── Band 0 (L)  -> BandCompressor[0] ──┐     │
 *            ├── Band 1 (LM) -> BandCompressor[1] ──┤     │
 *            ├── Band 2 (M)  -> BandCompressor[2] ──┼─> Sum (Mute/Solo) -> Wet/Dry Mix -> Output (L/R)
 *            ├── Band 3 (HM) -> BandCompressor[3] ──┤
 *            └── Band 4 (H)  -> BandCompressor[4] ──┘
 */
class MultibandEngine
{
public:
    static constexpr int kNumBands = FiveBandCrossover::kNumBands;

    void prepare(double sampleRate) noexcept
    {
        crossoverL.prepare(sampleRate);
        crossoverR.prepare(sampleRate);
        for (auto& comp : compressors)
            comp.prepare(sampleRate);
    }

    void reset() noexcept
    {
        crossoverL.reset();
        crossoverR.reset();
        for (auto& comp : compressors)
            comp.reset();
    }

    void processBlock(float* leftChannel, float* rightChannel, int numSamples,
                      const MultibandParameters& params) noexcept
    {
        crossoverL.setCrossoverFrequencies(params.crossoverHz[0], params.crossoverHz[1],
                                           params.crossoverHz[2], params.crossoverHz[3]);
        crossoverR.setCrossoverFrequencies(params.crossoverHz[0], params.crossoverHz[1],
                                           params.crossoverHz[2], params.crossoverHz[3]);

        bool anySolo = false;
        for (int b = 0; b < kNumBands; ++b)
        {
            if (params.bands[b].solo)
            {
                anySolo = true;
                break;
            }
        }

        const double wetMix = std::clamp(params.mixPercent, 0.0, 100.0) * 0.01;
        const double dryMix = 1.0 - wetMix;

        std::array<double, kNumBands> bandsL {};
        std::array<double, kNumBands> bandsR {};

        for (int i = 0; i < numSamples; ++i)
        {
            const double inL = static_cast<double>(leftChannel[i]);
            const double inR = (rightChannel != nullptr) ? static_cast<double>(rightChannel[i]) : inL;

            crossoverL.processSample(inL, bandsL);
            crossoverR.processSample(inR, bandsR);

            double wetL = 0.0;
            double wetR = 0.0;

            for (int b = 0; b < kNumBands; ++b)
            {
                const auto& bp = params.bands[b];
                compressors[b].processStereo(bandsL[b], bandsR[b], bp, params.autoSpeed);

                const bool isMuted = bp.mute || (anySolo && !bp.solo);
                if (!isMuted)
                {
                    wetL += bandsL[b];
                    wetR += bandsR[b];
                }
            }

            leftChannel[i] = static_cast<float>(dryMix * inL + wetMix * wetL);
            if (rightChannel != nullptr)
                rightChannel[i] = static_cast<float>(dryMix * inR + wetMix * wetR);
        }
    }

    const BandCompressor& getBandCompressor(int bandIndex) const noexcept
    {
        return compressors[static_cast<size_t>(std::clamp(bandIndex, 0, kNumBands - 1))];
    }

private:
    FiveBandCrossover crossoverL;
    FiveBandCrossover crossoverR;
    std::array<BandCompressor, kNumBands> compressors;
};

} // namespace OpenMultiband
