#include "DSP/DSPRandomWalk.h"

FDspRandomWalk::FDspRandomWalk()
    : Minimum(-1.0f)
    , Maximum(1.0f)
    , StepSize(0.01f)
    , CurrentValue(0.0f)
{
}

void FDspRandomWalk::Initialise(const float InMin, const float InMax, const float InStepSize)
{
    Minimum = FMath::Min(InMin, InMax);
    Maximum = FMath::Max(InMin, InMax);

    StepSize = FMath::Abs(InStepSize);

    CurrentValue = FMath::Clamp(CurrentValue, Minimum, Maximum);
}

void FDspRandomWalk::Reset(const float InitialValue)
{
    CurrentValue = FMath::Clamp(InitialValue, Minimum, Maximum);
}

float FDspRandomWalk::Process()
{
    const float RandomStep = FMath::FRandRange(-StepSize, StepSize);

    CurrentValue += RandomStep;

    CurrentValue = FMath::Clamp(CurrentValue, Minimum, Maximum);

    return CurrentValue;
}

float FDspRandomWalk::GetCurrentValue() const
{
    return CurrentValue;
}