#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "DSP/DspOscillator.h"
#include "FootstepSynthComponent.generated.h"

//Determines which procedural footstep model is used
UENUM(BlueprintType)
enum class EFootstepSurface : uint8
{
    Metal   UMETA(DisplayName = "Metal"),
    Forest  UMETA(DisplayName = "Forest")
};

UCLASS(ClassGroup = Synth, meta = (BlueprintSpawnableComponent))
class DISSAREA_API UFootstepSynthComponent : public USynthComponent
{
    GENERATED_BODY()

public:
    UFootstepSynthComponent(
        const FObjectInitializer& ObjectInitializer);

    //Select the material that the player is walking on
    UFUNCTION(BlueprintCallable, Category = "Footstep Audio")
    void SetFootstepSurface(EFootstepSurface NewSurface);

    //Trigger one procedural footstep
    UFUNCTION(BlueprintCallable, Category = "Footstep Audio")
    void PlayFootstep();

protected:

    virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:

    float GenerateMetalFootstep();
    float GenerateForestFootstep();
    float SampleRate;

    EFootstepSurface CurrentSurface;

    //Footstep envelope params
    float StepPeakAmplitude;
    float StepAttackIncrement;
    bool bStepAttacking;
    float MetalNoiseState;

    //Shared envelope
    float StepEnvelope;
    float StepDecay;
    bool bStepActive;

    //Metal surface
    FDspOscillator MetalBodyOscillator;
    FDspOscillator MetalRingOscillator;
    
    //Forest surface
    float ForestNoiseState;
    float ForestCrunchState;
    float ForestVariationState;
    float ForestTextureEnvelope;
    float ForestEnvelope;
    float ForestAttackIncrement;
};