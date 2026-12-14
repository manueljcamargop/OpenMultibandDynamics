#pragma once

#include "BiquadFilter.h"
#include <array>

namespace OpenMultiband
{

/**
 * @brief Phase-coherent 5-Band Linkwitz-Riley 4th-Order (LR4) Crossover Network.
 *
 * Pedagogical Signal Flow (per channel):
 * --------------------------------------
 * Given 4 crossover frequencies f1 < f2 < f3 < f4:
 *
 *                        Input x
 *                           |
 *                    Split at f2 (LR4)
 *                   /                 \
 *            LP4(f2)                   HP4(f2)
 *               |                         |
 *        Split at f1 (LR4)             AP2(f1)  <-- phase-matches f1 split
 *         /            \                  |
 *     Band 0 (L)    Band 1 (LM)     Split at f3 (LR4)
 *        |              |            /              \
 *     AP2(f3)        AP2(f3)     LP4(f3)          HP4(f3)
 *        |              |           |                |
 *     AP2(f4)        AP2(f4)     AP2(f4)     Split at f4 (LR4)
 *        |              |           |          /            \
 *     [Band 0]       [Band 1]    [Band 2]  [Band 3]      [Band 4]
 *       (L)            (LM)        (M)       (HM)          (H)
 *
 * Mathematical Result:
 * When all 5 bands are summed with unity gain, the total transfer function is:
 *   H_total(s) = AP2(f1) * AP2(f2) * AP2(f3) * AP2(f4)
 * which has |H_total(jw)| = 1.000000 (0.000 dB) across all frequencies!
 */
class FiveBandCrossover
{
public:
    static constexpr int kNumBands = 5;
    static constexpr int kNumCrossovers = 4;

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        reset();
        updateCoefficients(true);
    }

    void reset() noexcept
    {
        lp_f2.reset();
        hp_f2.reset();
        lp_f1.reset();
        hp_f1.reset();
        ap_f1_high.reset();
        lp_f3.reset();
        hp_f3.reset();
        lp_f4.reset();
        hp_f4.reset();
        ap_f3_b0.reset();
        ap_f4_b0.reset();
        ap_f3_b1.reset();
        ap_f4_b1.reset();
        ap_f4_b2.reset();
    }

    void setCrossoverFrequencies(double f1, double f2, double f3, double f4) noexcept
    {
        // Enforce ordering and minimum spacing (1 octave where possible)
        f1 = std::clamp(f1, 20.0, 16000.0);
        f2 = std::clamp(f2, f1 * 1.25, 18000.0);
        f3 = std::clamp(f3, f2 * 1.25, 19000.0);
        f4 = std::clamp(f4, f3 * 1.25, 20000.0);

        if (std::abs(f1 - freqs[0]) > 1e-3 || std::abs(f2 - freqs[1]) > 1e-3 ||
            std::abs(f3 - freqs[2]) > 1e-3 || std::abs(f4 - freqs[3]) > 1e-3)
        {
            freqs = { f1, f2, f3, f4 };
            updateCoefficients(false);
        }
    }

    std::array<double, kNumCrossovers> getCrossoverFrequencies() const noexcept
    {
        return freqs;
    }

    /**
     * @brief Splits a single input sample into 5 phase-aligned frequency bands.
     */
    inline void processSample(double x, std::array<double, kNumBands>& outBands) noexcept
    {
        // Stage 1: Split at f2
        const double lowHalf  = lp_f2.processSample(x);
        const double highHalf = ap_f1_high.processSample(hp_f2.processSample(x));

        // Stage 2 (Low Half): Split at f1 -> L (0) and LM (1), then all-pass compensate for f3 & f4
        const double b0 = lp_f1.processSample(lowHalf);
        const double b1 = hp_f1.processSample(lowHalf);
        outBands[0] = ap_f4_b0.processSample(ap_f3_b0.processSample(b0));
        outBands[1] = ap_f4_b1.processSample(ap_f3_b1.processSample(b1));

        // Stage 3 (High Half): Split at f3 -> M (2) and Upper
        const double b2    = lp_f3.processSample(highHalf);
        const double upper = hp_f3.processSample(highHalf);
        outBands[2] = ap_f4_b2.processSample(b2);

        // Stage 4 (Upper): Split at f4 -> HM (3) and H (4)
        outBands[3] = lp_f4.processSample(upper);
        outBands[4] = hp_f4.processSample(upper);
    }

private:
    void updateCoefficients(bool force) noexcept
    {
        (void)force;
        const double f1 = freqs[0];
        const double f2 = freqs[1];
        const double f3 = freqs[2];
        const double f4 = freqs[3];

        lp_f2.setLowPass(sampleRate, f2);
        hp_f2.setHighPass(sampleRate, f2);

        lp_f1.setLowPass(sampleRate, f1);
        hp_f1.setHighPass(sampleRate, f1);
        ap_f1_high.setAllPassLinkwitzRiley(sampleRate, f1);

        lp_f3.setLowPass(sampleRate, f3);
        hp_f3.setHighPass(sampleRate, f3);

        lp_f4.setLowPass(sampleRate, f4);
        hp_f4.setHighPass(sampleRate, f4);

        ap_f3_b0.setAllPassLinkwitzRiley(sampleRate, f3);
        ap_f4_b0.setAllPassLinkwitzRiley(sampleRate, f4);
        ap_f3_b1.setAllPassLinkwitzRiley(sampleRate, f3);
        ap_f4_b1.setAllPassLinkwitzRiley(sampleRate, f4);
        ap_f4_b2.setAllPassLinkwitzRiley(sampleRate, f4);
    }

    double sampleRate = 48000.0;
    std::array<double, kNumCrossovers> freqs = { 120.0, 500.0, 2000.0, 8000.0 };

    LinkwitzRiley4Filter lp_f2, hp_f2;
    LinkwitzRiley4Filter lp_f1, hp_f1;
    BiquadFilter ap_f1_high;

    LinkwitzRiley4Filter lp_f3, hp_f3;
    LinkwitzRiley4Filter lp_f4, hp_f4;

    BiquadFilter ap_f3_b0, ap_f4_b0;
    BiquadFilter ap_f3_b1, ap_f4_b1;
    BiquadFilter ap_f4_b2;
};

} // namespace OpenMultiband
