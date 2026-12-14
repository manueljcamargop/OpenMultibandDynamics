#include "PluginProcessor.h"
#include "PluginEditor.h"

const std::array<juce::String, OpenMultibandDynamicsProcessor::kNumBands>
OpenMultibandDynamicsProcessor::kBandNames = {
    "Low (L)", "Low-Mid (LM)", "Mid (M)", "High-Mid (HM)", "High (H)"
};

const std::array<juce::String, OpenMultibandDynamicsProcessor::kNumBands>
OpenMultibandDynamicsProcessor::kBandShortNames = {
    "L", "LM", "M", "HM", "H"
};

OpenMultibandDynamicsProcessor::OpenMultibandDynamicsProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "OpenMultibandDynamicsState", createParameterLayout())
{
    for (int i = 0; i < kNumCrossovers; ++i)
        xoverParams[static_cast<size_t>(i)] = apvts.getRawParameterValue(xoverParamId(i));

    for (int b = 0; b < kNumBands; ++b)
    {
        auto& bp = bandParams[static_cast<size_t>(b)];
        bp.lowThresh  = apvts.getRawParameterValue(bandParamId(b, "low_thresh"));
        bp.highThresh = apvts.getRawParameterValue(bandParamId(b, "high_thresh"));
        bp.ratio      = apvts.getRawParameterValue(bandParamId(b, "ratio"));
        bp.gain       = apvts.getRawParameterValue(bandParamId(b, "gain"));
        bp.attack     = apvts.getRawParameterValue(bandParamId(b, "attack"));
        bp.release    = apvts.getRawParameterValue(bandParamId(b, "release"));
        bp.mute       = apvts.getRawParameterValue(bandParamId(b, "mute"));
        bp.solo       = apvts.getRawParameterValue(bandParamId(b, "solo"));
        bp.bypass     = apvts.getRawParameterValue(bandParamId(b, "bypass"));
    }

    mixParam             = apvts.getRawParameterValue("mix");
    autoSpeedParam       = apvts.getRawParameterValue("auto_speed");
    editAllRelativeParam = apvts.getRawParameterValue("edit_all_relative");
    meteringOnParam      = apvts.getRawParameterValue("metering_on");
    meterRangeLowParam   = apvts.getRawParameterValue("meter_range_low");
    meterRangeHighParam  = apvts.getRawParameterValue("meter_range_high");
}

juce::AudioProcessorValueTreeState::ParameterLayout
OpenMultibandDynamicsProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // 4 Crossover frequencies (logarithmic skew for musical frequency control)
    const std::array<float, kNumCrossovers> defaultCrossovers = { 120.0f, 500.0f, 2000.0f, 8000.0f };
    for (int i = 0; i < kNumCrossovers; ++i)
    {
        juce::NormalisableRange<float> range(20.0f, 20000.0f, 0.1f, 0.25f);
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { xoverParamId(i), 1 },
            "Crossover " + juce::String(i + 1),
            range,
            defaultCrossovers[static_cast<size_t>(i)],
            juce::AudioParameterFloatAttributes().withLabel("Hz")
        ));
    }

    // Ratio formatter: < 1.0 displays as "1:X.X" (expansion/gating), >= 1.0 as "X.X:1" (compression)
    auto ratioToString = [](float v, int) -> juce::String
    {
        if (v < 0.995f)
            return "1:" + juce::String(1.0f / std::max(0.05f, v), 1);
        return juce::String(v, 1) + ":1";
    };

    // 5 Independent Bands (L, LM, M, HM, H)
    for (int b = 0; b < kNumBands; ++b)
    {
        const juce::String prefix = kBandShortNames[static_cast<size_t>(b)] + " ";

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParamId(b, "low_thresh"), 1 },
            prefix + "Low Threshold",
            juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
            -40.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")
        ));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParamId(b, "high_thresh"), 1 },
            prefix + "High Threshold",
            juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
            -12.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")
        ));

        // Ratio from 0.1 (1:10 gating) to 20.0 (20:1 limiting), centered around 1.0
        juce::NormalisableRange<float> ratioRange(0.1f, 20.0f, 0.01f);
        ratioRange.setSkewForCentre(1.0f);
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParamId(b, "ratio"), 1 },
            prefix + "Ratio",
            ratioRange,
            2.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction(ratioToString)
        ));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParamId(b, "gain"), 1 },
            prefix + "Gain",
            juce::NormalisableRange<float>(-36.0f, 36.0f, 0.1f),
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")
        ));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParamId(b, "attack"), 1 },
            prefix + "Attack",
            juce::NormalisableRange<float>(1.0f, 200.0f, 0.1f, 0.5f),
            10.0f,
            juce::AudioParameterFloatAttributes().withLabel("ms")
        ));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParamId(b, "release"), 1 },
            prefix + "Release",
            juce::NormalisableRange<float>(4.0f, 200.0f, 0.1f, 0.5f),
            80.0f,
            juce::AudioParameterFloatAttributes().withLabel("ms")
        ));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { bandParamId(b, "mute"), 1 }, prefix + "Mute", false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { bandParamId(b, "solo"), 1 }, prefix + "Solo", false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { bandParamId(b, "bypass"), 1 }, prefix + "Bypass", false));
    }

    // Global Controls
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "mix", 1 },
        "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "auto_speed", 1 }, "Auto Speed", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "edit_all_relative", 1 }, "Edit All Relative", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "metering_on", 1 }, "Metering", true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "meter_range_low", 1 },
        "Meter Range Low",
        juce::StringArray { "-120 dB", "-80 dB", "-48 dB", "-24 dB", "-12 dB" },
        1)); // default -80 dB

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "meter_range_high", 1 },
        "Meter Range High",
        juce::StringArray { "+12 dB", "0 dB", "-12 dB", "-24 dB", "-48 dB" },
        1)); // default 0 dB

    return { params.begin(), params.end() };
}

void OpenMultibandDynamicsProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine.prepare(sampleRate);
}

void OpenMultibandDynamicsProcessor::releaseResources()
{
    engine.reset();
}

bool OpenMultibandDynamicsProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == mainOut;
}

OpenMultiband::MultibandParameters OpenMultibandDynamicsProcessor::readParametersFromAPVTS() const noexcept
{
    OpenMultiband::MultibandParameters p;
    for (int i = 0; i < kNumCrossovers; ++i)
        p.crossoverHz[static_cast<size_t>(i)] = static_cast<double>(xoverParams[static_cast<size_t>(i)]->load());

    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& bp = bandParams[static_cast<size_t>(b)];
        auto& out = p.bands[static_cast<size_t>(b)];
        const double lt = static_cast<double>(bp.lowThresh->load());
        const double ht = static_cast<double>(bp.highThresh->load());
        out.lowThresholdDb  = std::min(lt, ht);
        out.highThresholdDb = std::max(lt, ht);
        out.ratio           = static_cast<double>(bp.ratio->load());
        out.gainDb          = static_cast<double>(bp.gain->load());
        out.attackMs        = static_cast<double>(bp.attack->load());
        out.releaseMs       = static_cast<double>(bp.release->load());
        out.mute            = bp.mute->load() > 0.5f;
        out.solo            = bp.solo->load() > 0.5f;
        out.bypass          = bp.bypass->load() > 0.5f;
    }

    p.mixPercent = static_cast<double>(mixParam->load());
    p.autoSpeed  = autoSpeedParam->load() > 0.5f;
    return p;
}

void OpenMultibandDynamicsProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const auto params = readParametersFromAPVTS();
    float* left  = buffer.getWritePointer(0);
    float* right = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    engine.processBlock(left, right, numSamples, params);
}

void OpenMultibandDynamicsProcessor::applyRelativeDeltaIfEnabled(int sourceBand,
                                                                 const juce::String& suffix,
                                                                 float delta)
{
    if (editAllRelativeParam->load() < 0.5f || std::abs(delta) < 1e-5f)
        return;

    for (int b = 0; b < kNumBands; ++b)
    {
        if (b == sourceBand)
            continue;

        if (auto* param = apvts.getParameter(bandParamId(b, suffix)))
        {
            const float currentReal = param->convertFrom0to1(param->getValue());
            const float newNorm = param->convertTo0to1(currentReal + delta);
            param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, newNorm));
        }
    }
}

float OpenMultibandDynamicsProcessor::getMeterRangeLowDb() const noexcept
{
    static constexpr float vals[] = { -120.0f, -80.0f, -48.0f, -24.0f, -12.0f };
    const int idx = juce::jlimit(0, 4, static_cast<int>(meterRangeLowParam->load()));
    return vals[idx];
}

float OpenMultibandDynamicsProcessor::getMeterRangeHighDb() const noexcept
{
    static constexpr float vals[] = { 12.0f, 0.0f, -12.0f, -24.0f, -48.0f };
    const int idx = juce::jlimit(0, 4, static_cast<int>(meterRangeHighParam->load()));
    return vals[idx];
}

bool OpenMultibandDynamicsProcessor::isMeteringEnabled() const noexcept
{
    return meteringOnParam->load() > 0.5f;
}

// ==============================================================================
// Pedagogical Factory Presets
// ==============================================================================
int OpenMultibandDynamicsProcessor::getNumPrograms() { return 5; }
int OpenMultibandDynamicsProcessor::getCurrentProgram() { return currentProgramIndex; }

const juce::String OpenMultibandDynamicsProcessor::getProgramName(int index)
{
    switch (index)
    {
        case 0: return "Default (5-Band Clean)";
        case 1: return "Mastering Glue (Gentle)";
        case 2: return "Bass Control & Punch";
        case 3: return "Vocal Presence & De-Ess";
        case 4: return "Noise Gate / Expander Demo";
        default: return "Default";
    }
}

void OpenMultibandDynamicsProcessor::changeProgramName(int, const juce::String&) {}

void OpenMultibandDynamicsProcessor::setCurrentProgram(int index)
{
    currentProgramIndex = juce::jlimit(0, getNumPrograms() - 1, index);

    auto setParam = [this](const juce::String& id, float realVal)
    {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(realVal));
    };

    // Reset globals
    setParam("mix", 100.0f);
    setParam("auto_speed", 0.0f);

    const std::array<float, 4> xovers = { 120.0f, 500.0f, 2000.0f, 8000.0f };
    for (int i = 0; i < 4; ++i)
        setParam(xoverParamId(i), xovers[static_cast<size_t>(i)]);

    for (int b = 0; b < kNumBands; ++b)
    {
        setParam(bandParamId(b, "mute"), 0.0f);
        setParam(bandParamId(b, "solo"), 0.0f);
        setParam(bandParamId(b, "bypass"), 0.0f);
        setParam(bandParamId(b, "low_thresh"), -40.0f);
        setParam(bandParamId(b, "high_thresh"), -12.0f);
        setParam(bandParamId(b, "ratio"), 2.0f);
        setParam(bandParamId(b, "gain"), 0.0f);
        setParam(bandParamId(b, "attack"), 10.0f);
        setParam(bandParamId(b, "release"), 80.0f);
    }

    if (currentProgramIndex == 1) // Mastering Glue
    {
        setParam("auto_speed", 1.0f);
        for (int b = 0; b < kNumBands; ++b)
        {
            setParam(bandParamId(b, "low_thresh"), -24.0f);
            setParam(bandParamId(b, "high_thresh"), -4.0f);
            setParam(bandParamId(b, "ratio"), 1.5f);
            setParam(bandParamId(b, "gain"), 1.0f);
            setParam(bandParamId(b, "attack"), 25.0f);
            setParam(bandParamId(b, "release"), 120.0f);
        }
    }
    else if (currentProgramIndex == 2) // Bass Control & Punch
    {
        setParam(xoverParamId(0), 100.0f);
        setParam(bandParamId(0, "low_thresh"), -28.0f);
        setParam(bandParamId(0, "high_thresh"), -6.0f);
        setParam(bandParamId(0, "ratio"), 4.0f);
        setParam(bandParamId(0, "attack"), 18.0f);
        setParam(bandParamId(0, "release"), 90.0f);
        setParam(bandParamId(0, "gain"), 2.0f);
    }
    else if (currentProgramIndex == 3) // Vocal Presence & De-Ess
    {
        setParam(xoverParamId(2), 3500.0f);
        setParam(xoverParamId(3), 9000.0f);
        setParam(bandParamId(3, "low_thresh"), -32.0f);
        setParam(bandParamId(3, "high_thresh"), -8.0f);
        setParam(bandParamId(3, "ratio"), 6.0f);
        setParam(bandParamId(3, "attack"), 2.0f);
        setParam(bandParamId(3, "release"), 40.0f);
    }
    else if (currentProgramIndex == 4) // Noise Gate / Expander Demo
    {
        for (int b = 0; b < kNumBands; ++b)
        {
            setParam(bandParamId(b, "low_thresh"), -55.0f);
            setParam(bandParamId(b, "high_thresh"), -30.0f);
            setParam(bandParamId(b, "ratio"), 0.25f); // 1:4 expansion
            setParam(bandParamId(b, "attack"), 2.0f);
            setParam(bandParamId(b, "release"), 120.0f);
        }
    }
}

void OpenMultibandDynamicsProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void OpenMultibandDynamicsProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* OpenMultibandDynamicsProcessor::createEditor()
{
    return new OpenMultibandDynamicsEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OpenMultibandDynamicsProcessor();
}
