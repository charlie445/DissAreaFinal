#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "DSP/DspOscillator.h"
#include "DSP/DspParameterSmoother.h"
#include "DSP/DspRandomWalk.h"
#include "ReactorSynthComponent.generated.h"

UCLASS(ClassGroup = Synth, BlueprintType, meta = (BlueprintSpawnableComponent))
class DISSAREA_API UReactorSynthComponent : public USynthComponent
{
    GENERATED_BODY()

public:
    UReactorSynthComponent(const FObjectInitializer& ObjectInitializer);

    void SetFrequency(float Value);
    void SetOutputLevel(float Value);

    UFUNCTION(BlueprintCallable, Category = "Reactor DSP")
    void SetPowerLevel(float Value);

protected:
    virtual int32 OnGenerateAudio(
        float* OutAudio,
        int32 NumSamples
    ) override;

private:
    FDspOscillator FundamentalOscillator;
    FDspOscillator SecondHarmonicOscillator;
    FDspOscillator ThirdHarmonicOscillator;
    FDspOscillator PulseLFO;

    // Mechanical event oscillator
    FDspOscillator MechanicalOscillator;

    FDspParameterSmoother FrequencySmoother;
    FDspParameterSmoother OutputLevelSmoother;

    FDspRandomWalk FrequencyDrift;

    float Frequency;
    float OutputLevel;

    //Cooling / machine layer
    float CoolingNoiseState;
    float CoolingLevel;

    int32 RandomWalkCounter;
    int32 RandomWalkUpdateInterval;
    float CurrentFrequencyDrift;

    // Mechanical event state
    float MechanicalEnvelope;
    float MechanicalDecay;
    float MechanicalEventRate;
    float MechanicalNoiseAmount;

    float MechanicalPeakAmplitude;
    float MechanicalAttackIncrement;
    bool bMechanicalAttacking;

    //High-Level control of reactor (0-1)
    float PowerLevel;

    float GenerateCoreLayer(float PulseValue);
    float GenerateCoolingLayer(float PulseValue);
    float GenerateMechanicalLayer();
};