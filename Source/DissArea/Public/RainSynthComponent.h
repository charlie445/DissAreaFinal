// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "RainSynthComponent.generated.h"

// URainSynthComponent
// Synth component class which implements USynthComponent


UCLASS(ClassGroup = Synth, BlueprintType, meta = (BlueprintSpawnableComponent))
class DISSAREA_API URainSynthComponent : public USynthComponent
{
    GENERATED_BODY()

public:
    URainSynthComponent(const FObjectInitializer& ObjectInitializer);

    void SetRainIntensity(float Value);
    void SetWindLevel(float value);
    void SetDropRates(float SmallDropRate, float MedDropRate, float BigDropRate);

protected:
    virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
    float PreviousNoise;
    float RainIntensity;

    float WindLevel;
    float WindNoiseState;
    float WindGustState;

    float DropToneState;

    float SmallDropEnvelope;
    float SmallDropDecay;
    float MedDropEnvelope;
    float MedDropDecay;
    float BigDropEnvelope;
    float BigDropDecay;

    float SmallDropRate;
    float MedDropRate;
    float BigDropRate;

    float GenerateRainWash();
    float GenerateWindLayer();
    float GenerateDropletLayer();
    float GenerateDrop(float& Envelope, float& Decay, float TriggerChance,
        float MinAmp, float MaxAmp, float MinDecay, float MaxDecay, float Gain);
};