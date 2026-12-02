#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "DSP/DspOscillator.h"
#include "DoorSynthComponent.generated.h"

UCLASS(ClassGroup = Synth, meta = (BlueprintSpawnableComponent))
class DISSAREA_API UDoorSynthComponent : public USynthComponent
{
    GENERATED_BODY()

public:

    UDoorSynthComponent(
        const FObjectInitializer& ObjectInitializer);

    //Called when the sliding door begins opening
    UFUNCTION(BlueprintCallable, Category = "Door Audio")
    void PlayOpenSound();

    //Called when the sliding door begins closing
    UFUNCTION(BlueprintCallable, Category = "Door Audio")
    void PlayCloseSound();

    //Called when the door reaches the end of its movement
    UFUNCTION(BlueprintCallable, Category = "Door Audio")
    void PlayStopSound();

protected:

    virtual int32 OnGenerateAudio(
        float* OutAudio,
        int32 NumSamples) override;

private:

    //Generates the motor and sliding friction
    float GenerateMovementSound();

    //Generates the short mechanical end impact
    float GenerateImpactSound();

    float SampleRate;

    // Motor
    FDspOscillator MotorOscillator;
    FDspOscillator MotorHarmonic;
    float CurrentMotorFrequency;
    float MotorFrequencyIncrement;
    float MotorEnvelope;
    bool bMotorActive;

    // Sliding texture
    float SlideNoiseState;

    // Mechanical impact
    FDspOscillator ImpactOscillator;
    float ImpactEnvelope;
    float ImpactDecay;
    bool bImpactActive;
};