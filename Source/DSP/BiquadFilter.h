#pragma once

#include <cmath>
#include <algorithm>

namespace OpenMultiband
{

/**
 * @brief Second-order IIR Biquad filter (Transposed Direct Form II).
 *
 * Pedagogical Note:
 * -----------------
 * A biquad filter implements the discrete-time transfer function:
 *
 *           b0 + b1*z^-1 + b2*z^-2
 *   H(z) = ------------------------
 *           1  + a1*z^-1 + a2*z^-2
 *
 * We use Transposed Direct Form II because it has superior numerical stability
 * in floating-point arithmetic, especially at low cutoff frequencies relative
 * to the sample rate (e.g., 40 Hz at 48 kHz or 96 kHz).
 */
class BiquadFilter
{
public:
    void reset() noexcept
    {
        z1 = 0.0;
        z2 = 0.0;
    }

    inline double processSample(double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    /**
     * @brief Configures a 2nd-order Butterworth Low-Pass filter (Q = 1/sqrt(2)).
     * Cascading two of these produces a 4th-order Linkwitz-Riley Low-Pass (-24 dB/oct).
     */
    void setButterworthLowPass(double sampleRate, double freqHz) noexcept
    {
        constexpr double kPi = 3.14159265358979323846;
        const double clampedFreq = std::clamp(freqHz, 10.0, sampleRate * 0.45);
        const double w0 = 2.0 * kPi * clampedFreq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / std::sqrt(2.0); // Q = 0.70710678...

        const double a0Inv = 1.0 / (1.0 + alpha);
        b0 = ((1.0 - cosW0) * 0.5) * a0Inv;
        b1 = (1.0 - cosW0) * a0Inv;
        b2 = b0;
        a1 = (-2.0 * cosW0) * a0Inv;
        a2 = (1.0 - alpha) * a0Inv;
    }

    /**
     * @brief Configures a 2nd-order Butterworth High-Pass filter (Q = 1/sqrt(2)).
     * Cascading two of these produces a 4th-order Linkwitz-Riley High-Pass (-24 dB/oct).
     */
    void setButterworthHighPass(double sampleRate, double freqHz) noexcept
    {
        constexpr double kPi = 3.14159265358979323846;
        const double clampedFreq = std::clamp(freqHz, 10.0, sampleRate * 0.45);
        const double w0 = 2.0 * kPi * clampedFreq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / std::sqrt(2.0); // Q = 0.70710678...

        const double a0Inv = 1.0 / (1.0 + alpha);
        b0 = ((1.0 + cosW0) * 0.5) * a0Inv;
        b1 = -(1.0 + cosW0) * a0Inv;
        b2 = b0;
        a1 = (-2.0 * cosW0) * a0Inv;
        a2 = (1.0 - alpha) * a0Inv;
    }

    /**
     * @brief Configures a 2nd-order All-Pass filter matching the phase response
     * of a 4th-order Linkwitz-Riley crossover at `freqHz`.
     *
     * Pedagogical Proof:
     *   H_LP4(s) + H_HP4(s) = (s^4 + w0^4) / (s^2 + sqrt(2)*w0*s + w0^2)^2
     *                       = (s^2 - sqrt(2)*w0*s + w0^2) / (s^2 + sqrt(2)*w0*s + w0^2)
     * which is a 2nd-order all-pass filter with Q = 1/sqrt(2)!
     * Using this on parallel branches ensures all 5 bands sum with 0.00 dB ripple.
     */
    void setAllPassLinkwitzRiley(double sampleRate, double freqHz) noexcept
    {
        constexpr double kPi = 3.14159265358979323846;
        const double clampedFreq = std::clamp(freqHz, 10.0, sampleRate * 0.45);
        const double w0 = 2.0 * kPi * clampedFreq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / std::sqrt(2.0);

        const double a0Inv = 1.0 / (1.0 + alpha);
        b0 = (1.0 - alpha) * a0Inv;
        b1 = (-2.0 * cosW0) * a0Inv;
        b2 = (1.0 + alpha) * a0Inv;
        a1 = b1;
        a2 = b0;
    }

private:
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;
};

/**
 * @brief 4th-order Linkwitz-Riley (LR4) filter: two cascaded 2nd-order Butterworth filters.
 * Gives -24 dB/octave slope and -6 dB at the crossover frequency, summing to 0 dB.
 */
class LinkwitzRiley4Filter
{
public:
    void reset() noexcept
    {
        stage1.reset();
        stage2.reset();
    }

    void setLowPass(double sampleRate, double freqHz) noexcept
    {
        stage1.setButterworthLowPass(sampleRate, freqHz);
        stage2.setButterworthLowPass(sampleRate, freqHz);
    }

    void setHighPass(double sampleRate, double freqHz) noexcept
    {
        stage1.setButterworthHighPass(sampleRate, freqHz);
        stage2.setButterworthHighPass(sampleRate, freqHz);
    }

    inline double processSample(double x) noexcept
    {
        return stage2.processSample(stage1.processSample(x));
    }

private:
    BiquadFilter stage1;
    BiquadFilter stage2;
};

} // namespace OpenMultiband
