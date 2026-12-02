#include "DSP/DspOscillator.h"

namespace
{
    constexpr double TwoPi = 6.28318530717958647692;
}

FDspOscillator::FDspOscillator()
    : SampleRate(48000.0f)
    , FrequencyHz(440.0f)
    , Phase(0.0)
    , PhaseIncrement(0.0)
{
    UpdatePhaseIncrement();
}

void FDspOscillator::Initialise(const float InSampleRate)
{
    SampleRate = FMath::Max(InSampleRate, 1.0f);
    Phase = 0.0;

    UpdatePhaseIncrement();
}

void FDspOscillator::SetFrequency(const float InFrequencyHz)
{
    // Sine waves do not alias in the same way as discontinuous
    // waveforms, but limiting the frequency below Nyquist remains
    // a sensible defensive constraint.
    const float NyquistFrequency = SampleRate * 0.5f;

    FrequencyHz = FMath::Clamp(
        InFrequencyHz,
        0.0f,
        NyquistFrequency
    );

    UpdatePhaseIncrement();
}

float FDspOscillator::GenerateSample()
{
    const float OutputSample =
        FMath::Sin(static_cast<float>(Phase));

    Phase += PhaseIncrement;

    // Using a loop also handles unusually large phase increments safely.
    while (Phase >= TwoPi)
    {
        Phase -= TwoPi;
    }

    while (Phase < 0.0)
    {
        Phase += TwoPi;
    }

    return OutputSample;
}

void FDspOscillator::ResetPhase(
    const double InPhaseRadians)
{
    Phase = FMath::Fmod(InPhaseRadians, TwoPi);

    if (Phase < 0.0)
    {
        Phase += TwoPi;
    }
}

float FDspOscillator::GetFrequency() const
{
    return FrequencyHz;
}

float FDspOscillator::GetSampleRate() const
{
    return SampleRate;
}

void FDspOscillator::UpdatePhaseIncrement()
{
    PhaseIncrement =
        TwoPi *
        static_cast<double>(FrequencyHz) /
        static_cast<double>(SampleRate);
}