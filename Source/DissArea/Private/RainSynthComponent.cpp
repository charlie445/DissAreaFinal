// Fill out your copyright notice in the Description page of Project Settings.


#include "RainSynthComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

URainSynthComponent::URainSynthComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    //Wash variables
    PreviousNoise = 0.0f;
    RainIntensity = 0.15f;

    //Wind Variables
    WindLevel = 0.10f;
    WindNoiseState = 0.0f;
    WindGustState = 0.0f;

    //Droplet Variables
    DropToneState = 0.0f;

    //Droplet Sizes
    SmallDropEnvelope = 0.0f;
    SmallDropDecay = 0.0f;
    MedDropEnvelope = 0.0f;
    MedDropDecay = 0.0f;
    BigDropEnvelope = 0.0f;
    BigDropDecay = 0.0f;

    //Drop Rates
    SmallDropRate = 0.0008f;
    MedDropRate = 0.00035f;
    BigDropRate = 0.00008f;

}

void URainSynthComponent::SetRainIntensity(float Value)
{
    RainIntensity = FMath::Clamp(Value, 0.0f, 1.0f);
}

void URainSynthComponent::SetWindLevel(float Value)
{
    WindLevel = FMath::Clamp(Value, 0.0f, 1.0f);
}

void URainSynthComponent::SetDropRates(float SmallRate, float MedRate, float BigRate)
{
    SmallDropRate = FMath::Clamp(SmallRate, 0.0f, 0.01f);
    MedDropRate = FMath::Clamp(MedRate, 0.0f, 0.01f);
    BigDropRate = FMath::Clamp(BigRate, 0.0f, 0.01f);
}

int32 URainSynthComponent::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
    //Profile the entire audio generation buffer
    TRACE_CPUPROFILER_EVENT_SCOPE(RainSynth_GenerateAudio);

    //Generate every audio sample in the current output buffer
    for (int32 i = 0; i < NumSamples; i++)
    {
      
        //Generate each layer
        float RainWash = GenerateRainWash();
        float Wind = GenerateWindLayer();
        float Droplets = GenerateDropletLayer();

        //Mix the layers
        float Sample = RainWash + Wind + Droplets;

        //Clamp final signal to prevent clipping
        OutAudio[i] = FMath::Clamp(Sample, -1.0f, 1.0f);
    }

    return NumSamples;
}

float URainSynthComponent::GenerateRainWash()
{
    //Generate White Noise for the 'Wash' tone
    float WhiteNoise = FMath::FRandRange(-1.0f, 1.0f);

    //Apply Low-pass to soften the noise + scale
    PreviousNoise = (PreviousNoise * 0.98f) + (WhiteNoise * 0.02f);

    return PreviousNoise * RainIntensity;
}

float URainSynthComponent::GenerateWindLayer()
{
    //Generate random signal for wind
    float WindNoise = FMath::FRandRange(-1.0f, 1.0f);

    //Slow moving for wind direction
    WindNoiseState = (WindNoiseState * 0.9995f) + (WindNoise * 0.0005f);
    //Faster for 'Gusts' of wind
    WindGustState = (WindGustState * 0.995f) + (WindNoise * 0.005f);

    return (WindNoiseState * 0.6f + WindGustState * 0.4f) * WindLevel;
}

float URainSynthComponent::GenerateDropletLayer()
{
    //Generate filtered noise to use for each droplet
    float DropNoise = FMath::FRandRange(-1.0f, 1.0f);
    DropToneState = (DropToneState * 0.97f) + (DropNoise * 0.03f);

    float SmallDrop = GenerateDrop(SmallDropEnvelope, SmallDropDecay, SmallDropRate, 0.01f, 0.04f, 0.96f, 0.99f, 0.6f);
    float MedDrop = GenerateDrop(MedDropEnvelope, MedDropDecay, MedDropRate, 0.10f, 0.25f, 0.97f, 0.99f, 0.7f);
    float BigDrop = GenerateDrop(BigDropEnvelope, BigDropDecay, BigDropRate, 0.25f, 0.45f, 0.98f, 0.997f, 0.8f);

    return SmallDrop + MedDrop + BigDrop;
}

//Generate 3 Different Droplet sizes
float URainSynthComponent::GenerateDrop(
    float& Envelope,
    float& Decay,
    float TriggerChance,
    float MinAmp,
    float MaxAmp,
    float MinDecay,
    float MaxDecay,
    float Gain)
{
    //Trigger new droplet once last has finished
    if (FMath::FRand() < TriggerChance && Envelope <= 0.001f)
    {
        Envelope = FMath::FRandRange(MinAmp, MaxAmp);
        Decay = FMath::FRandRange(MinDecay, MaxDecay);
    }

    //Apply Amp Envelope to the filtered drop noise
    float Drop = DropToneState * Envelope * Gain;

    //Fade the droplet
    Envelope *= Decay;

    //Reset if too quiet
    if (Envelope < 0.0001f)
    {
        Envelope = 0.0f;
    }

    return Drop;
}