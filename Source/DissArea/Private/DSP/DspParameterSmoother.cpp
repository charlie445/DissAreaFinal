#include "DSP/DspParameterSmoother.h"

FDspParameterSmoother::FDspParameterSmoother()
    : SampleRate(48000.0f)
    , SmoothingTimeSeconds(0.05f)
    , CurrentValue(0.0f)
    , TargetValue(0.0f)
    , Coefficient(0.0f)
{
    UpdateCoefficient();
}

//Configure the smoother using audio sample rate and desired smoothing time
void FDspParameterSmoother::Initialise(
    const float InSampleRate,
    const float InSmoothingTimeSeconds)
{
    //Prevent invalid sample rates
    SampleRate = FMath::Max(InSampleRate, 1.0f);

    //Prevent zero or negative smoothing times
    SmoothingTimeSeconds = FMath::Max(
        InSmoothingTimeSeconds,
        0.0001f
    );

    UpdateCoefficient();
}

//Reset the smoother without introducing a transition
void FDspParameterSmoother::Reset(const float InitialValue)
{
    //Set both values equally so no smoothing is initially required.
    CurrentValue = InitialValue;
    TargetValue = InitialValue;
}

//Set new target value for smoother to approach
void FDspParameterSmoother::SetTarget(const float NewTarget)
{
    //Current value will move towards this target
    TargetValue = NewTarget;
}

//Process one smoothing step - once per audio sample
float FDspParameterSmoother::Process()
{
    //Apply first-order exponential smoothing filter
    //The current value retains part of its prev state and moves gradually to the target value
    CurrentValue =
        Coefficient * CurrentValue +
        (1.0f - Coefficient) * TargetValue;

    return CurrentValue;
}

//Return current smoothed param value
float FDspParameterSmoother::GetCurrentValue() const
{
    return CurrentValue;
}

//Return the target value that the smoother is approaching
float FDspParameterSmoother::GetTargetValue() const
{
    return TargetValue;
}

//Calculate the coefficient controlling the smoothing speed
void FDspParameterSmoother::UpdateCoefficient()
{
    //Exponential coefficient based on sample rate and smoothing time
    //Larger smoothing times produce slower parameter transitions
    //Smaller smoothing times produce faster parameter transitions
    Coefficient = FMath::Exp(
        -1.0f /
        (SmoothingTimeSeconds * SampleRate)
    );
}