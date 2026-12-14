#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>

namespace OpenMultiband
{

/**
 * @brief Parameters for a single dynamics band (matching Fender Studio Pro Multiband Dynamics).
 */
struct BandParameters
{
    double lowThresholdDb  = -40.0; // -60.0 dB to 0.0 dB
    double highThresholdDb = -12.0; // -60.0 dB to 0.0 dB (>= lowThresholdDb)
    double ratio           = 2.0;   // 0.1 (1:10 expansion/gating) to 20.0 (20:1 limiting)
    double gainDb          = 0.0;   // -36.0 dB to +36.0 dB
    double attackMs        = 10.0;  // 1.0 ms to 200.0 ms
    double releaseMs       = 80.0;  // 4.0 ms to 200.0 ms
    bool   mute            = false;
    bool   solo            = false;
    bool   bypass          = false;
};

/**
 * @brief Windowed Dual-Threshold Compressor/Expander for a single frequency band.
 *
 * Pedagogical Model:
 * ------------------
 * Unlike a standard single-threshold compressor, Fender Studio Pro's Multiband Dynamics
 * defines a *processing window* between [Low Threshold, High Threshold]:
 *
 *   1. Compression (Ratio > 1.0, e.g. 2:1 to 20:1):
 *      - Below Low Threshold: 1:1 linear (no dynamic gain reduction).
 *      - Between Low & High Threshold: signal above Low Threshold is compressed by 1/Ratio.
 *      - Above High Threshold: gain reduction saturates at the High Threshold amount,
 *        returning to a 1:1 linear slope (so ultra-loud peaks aren't over-squashed).
 *
 *   2. Expansion / Gating (Ratio < 1.0, e.g. 1:10 = 0.1):
 *      - Above High Threshold: 1:1 linear (no attenuation).
 *      - Between Low & High Threshold: signal dropping below High Threshold is attenuated
 *        downward with slope 1/Ratio (> 1).
 *      - Below Low Threshold: attenuation saturates, returning to 1:1 linear slope.
 *
 *   3. Output Gain (-36 dB to +36 dB):
 *      Added linearly after dynamic gain computation.
 */
class BandCompressor
{
public:
    static constexpr double kMinFloorDb = -120.0;
    static constexpr double kKneeDb     = 3.0; // Subtle soft knee for smooth transitions

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(1.0, newSampleRate);
        reset();
    }

    void reset() noexcept
    {
        envelopeLin = 0.0;
        prevEnvDb   = kMinFloorDb;
        smoothedGainLin = 1.0;
        meterInputDb.store(static_cast<float>(kMinFloorDb), std::memory_order_relaxed);
        meterOutputDb.store(static_cast<float>(kMinFloorDb), std::memory_order_relaxed);
        meterGainReductionDb.store(0.0f, std::memory_order_relaxed);
    }

    /**
     * @brief Pure static transfer function: maps an input level (dBFS) to output level (dBFS).
     * Shared between the audio DSP engine and the UI TransferCurveDisplay so the visual curve
     * is 100% mathematically identical to what the audio hears.
     */
    static double computeTransferDb(double inputDb, const BandParameters& p) noexcept
    {
        const double lowT  = std::min(p.lowThresholdDb, p.highThresholdDb);
        const double highT = std::max(p.lowThresholdDb, p.highThresholdDb);
        const double ratio = std::clamp(p.ratio, 0.1, 20.0);

        double dynamicDeltaDb = 0.0;

        if (std::abs(ratio - 1.0) > 1e-4 && (highT - lowT) > 1e-3)
        {
            const double slopeMinusOne = (1.0 / ratio) - 1.0;

            if (ratio > 1.0)
            {
                // Compression: active from lowT up to highT
                // Soft-clamped excess above lowT, capped at (highT - lowT)
                const double excess = softRamp(inputDb - lowT, kKneeDb)
                                    - softRamp(inputDb - highT, kKneeDb);
                dynamicDeltaDb = excess * slopeMinusOne;
            }
            else
            {
                // Expansion / Gating: active from highT down to lowT
                // Deficit below highT, capped at (highT - lowT)
                const double deficit = softRamp(highT - inputDb, kKneeDb)
                                     - softRamp(lowT - inputDb, kKneeDb);
                dynamicDeltaDb = -deficit * slopeMinusOne; // slopeMinusOne > 0, so negative attenuation
            }
        }

        return inputDb + dynamicDeltaDb + p.gainDb;
    }

    /**
     * @brief Processes a stereo sample pair for this band.
     * @param left   Left channel sample (modified in-place)
     * @param right  Right channel sample (modified in-place)
     * @param p      Band parameters
     * @param autoSpeed  If true, adapts attack/release times based on signal transients
     */
    inline void processStereo(double& left, double& right,
                              const BandParameters& p, bool autoSpeed) noexcept
    {
        const double inAbs = std::max(std::abs(left), std::abs(right));
        const double inDb  = linearToDb(inAbs);

        if (p.bypass)
        {
            meterInputDb.store(static_cast<float>(inDb), std::memory_order_relaxed);
            meterOutputDb.store(static_cast<float>(inDb), std::memory_order_relaxed);
            meterGainReductionDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        // 1. Envelope Follower (Peak detector with decoupled Attack / Release)
        double atkMs = std::clamp(p.attackMs, 1.0, 200.0);
        double relMs = std::clamp(p.releaseMs, 4.0, 200.0);

        if (autoSpeed)
        {
            // Adaptive Auto Speed: fast transients tighten attack & speed up release;
            // sustained signals lengthen release to prevent pumping.
            const double deltaDb = std::max(0.0, inDb - prevEnvDb);
            const double transientFactor = std::clamp(deltaDb / 18.0, 0.0, 1.0);
            atkMs = 15.0 - 13.0 * transientFactor;  // 15 ms -> 2 ms on sharp transients
            relMs = 140.0 - 100.0 * transientFactor; // 140 ms -> 40 ms on transients
        }

        const double atkCoeff = timeMsToCoeff(atkMs);
        const double relCoeff = timeMsToCoeff(relMs);

        if (inAbs > envelopeLin)
            envelopeLin = atkCoeff * envelopeLin + (1.0 - atkCoeff) * inAbs;
        else
            envelopeLin = relCoeff * envelopeLin + (1.0 - relCoeff) * inAbs;

        const double envDb = linearToDb(envelopeLin);
        prevEnvDb = envDb;

        // 2. Gain Computer (Windowed Dual-Threshold Transfer Curve)
        const double targetOutDb = computeTransferDb(envDb, p);
        const double totalGainDb = targetOutDb - envDb;
        const double dynamicGrDb = totalGainDb - p.gainDb; // Pure compression/expansion delta
        const double targetGainLin = dbToLinear(totalGainDb);

        // Smooth gain application to eliminate zipper noise
        constexpr double kGainSmooth = 0.995;
        smoothedGainLin = kGainSmooth * smoothedGainLin + (1.0 - kGainSmooth) * targetGainLin;

        left  *= smoothedGainLin;
        right *= smoothedGainLin;

        // 3. Update lock-free meters for UI
        const double outAbs = std::max(std::abs(left), std::abs(right));
        meterInputDb.store(static_cast<float>(inDb), std::memory_order_relaxed);
        meterOutputDb.store(static_cast<float>(linearToDb(outAbs)), std::memory_order_relaxed);
        meterGainReductionDb.store(static_cast<float>(dynamicGrDb), std::memory_order_relaxed);
    }

    float getMeterInputDb() const noexcept         { return meterInputDb.load(std::memory_order_relaxed); }
    float getMeterOutputDb() const noexcept        { return meterOutputDb.load(std::memory_order_relaxed); }
    float getMeterGainReductionDb() const noexcept { return meterGainReductionDb.load(std::memory_order_relaxed); }

    static inline double linearToDb(double lin) noexcept
    {
        return (lin > 1e-6) ? 20.0 * std::log10(lin) : kMinFloorDb;
    }

    static inline double dbToLinear(double db) noexcept
    {
        return std::pow(10.0, db * 0.05);
    }

private:
    // Smooth C1 ramp approximation of max(0, x) with knee width `w`
    static inline double softRamp(double x, double w) noexcept
    {
        if (x <= -w * 0.5)
            return 0.0;
        if (x >= w * 0.5)
            return x;
        const double t = x + w * 0.5;
        return (t * t) / (2.0 * w);
    }

    inline double timeMsToCoeff(double ms) const noexcept
    {
        return std::exp(-1.0 / (0.001 * ms * sampleRate));
    }

    double sampleRate = 48000.0;
    double envelopeLin = 0.0;
    double prevEnvDb = kMinFloorDb;
    double smoothedGainLin = 1.0;

    std::atomic<float> meterInputDb { -120.0f };
    std::atomic<float> meterOutputDb { -120.0f };
    std::atomic<float> meterGainReductionDb { 0.0f };
};

} // namespace OpenMultiband
