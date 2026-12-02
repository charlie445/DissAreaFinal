#include "DoorSynthComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UDoorSynthComponent::UDoorSynthComponent(
    const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SampleRate = 48000.0f;

    // Door motor
    MotorOscillator.Initialise(SampleRate);
    MotorOscillator.SetFrequency(180.0f);

    MotorHarmonic.Initialise(SampleRate);
    MotorHarmonic.SetFrequency(360.0f);

    CurrentMotorFrequency = 180.0f;
    MotorFrequencyIncrement = 0.0f;
    MotorEnvelope = 0.0f;

    bMotorActive = false;

    // Sliding texture
    SlideNoiseState = 0.0f;

    // Mechanical impact
    ImpactOscillator.Initialise(SampleRate);
    ImpactOscillator.SetFrequency(95.0f);

    ImpactEnvelope = 0.0f;
    ImpactDecay = 0.9995f;

    bImpactActive = false;
}

void UDoorSynthComponent::PlayOpenSound()
{
    //Start from low motor speed
    CurrentMotorFrequency = 165.0f;

    //slowly increase motor freq when opening
    MotorFrequencyIncrement = 0.00002f;

    MotorOscillator.ResetPhase(0.0);
    MotorHarmonic.ResetPhase(0.0);

    MotorEnvelope = 1.0f;

    bMotorActive = true;
}

void UDoorSynthComponent::PlayCloseSound()
{
    //Start from higher motor speed
    CurrentMotorFrequency = 168.0f;

    //Slowly reduce motor freq when closing
    MotorFrequencyIncrement = -0.00002f;

    MotorOscillator.ResetPhase(0.0);
    MotorHarmonic.ResetPhase(0.0);

    MotorEnvelope = 1.0f;

    bMotorActive = true;
}

float UDoorSynthComponent::GenerateMovementSound()
{
    if (!bMotorActive)
    {
        return 0.0f;
    }

    //Change motor speed while door moves
    CurrentMotorFrequency += MotorFrequencyIncrement;

    //Keep the Sweep in sensible range
    CurrentMotorFrequency = FMath::Clamp(CurrentMotorFrequency, 150.0f, 180.0f);

    MotorOscillator.SetFrequency(CurrentMotorFrequency);

    MotorHarmonic.SetFrequency(CurrentMotorFrequency * 2.03f);

    //Main motor components
    const float Motor = MotorOscillator.GenerateSample();

    const float Harmonic = MotorHarmonic.GenerateSample();

    //Generate small friction noise
    const float WhiteNoise = FMath::FRandRange(-1.0f, 1.0f);

    SlideNoiseState = (SlideNoiseState * 0.96f) + (WhiteNoise * 0.04f);

    //Tonal Motor
    const float Movement = (SlideNoiseState * 0.80f) + (Motor * 0.16f) + (Harmonic * 0.04f);

    return Movement * MotorEnvelope;
}

void UDoorSynthComponent::PlayStopSound()
{
    //Stop continuous motor
    bMotorActive = false;

    MotorEnvelope = 0.0f;

    //Trigger mechanical end impact
    ImpactOscillator.ResetPhase(0.0);
    ImpactEnvelope = 0.40f;
    bImpactActive = true;
} 

float UDoorSynthComponent::GenerateImpactSound()
{
    if (!bImpactActive)
    {
        return 0.0f;
    }

    const float ImpactTone = ImpactOscillator.GenerateSample();

    //Small noise component for impact 
    const float ImpactNoise = FMath::FRandRange(-1.0f, 1.0f);

    const float Impact = (ImpactTone * 0.80f) + (ImpactNoise * 0.20f);

    const float Output = Impact * ImpactEnvelope;

    //Fast decay
    ImpactEnvelope *= ImpactDecay;


    if (ImpactEnvelope < 0.001f)
    {
        ImpactEnvelope = 0.0f;
        bImpactActive = false;
    }

    return Output;
}

int32 UDoorSynthComponent::OnGenerateAudio(
    float* OutAudio,
    int32 NumSamples)
{
    //Profile the entire audio generation buffer
    TRACE_CPUPROFILER_EVENT_SCOPE(DoorSynth_GenerateAudio);

    if (OutAudio == nullptr || NumSamples <= 0)
    {
        return 0;
    }

    for (int32 i = 0; i < NumSamples; i++)
    {
        const float Movement = GenerateMovementSound();

        const float Impact = GenerateImpactSound();

        const float Sample = (Movement * 0.08f) + (Impact * 0.12f);

        OutAudio[i] = FMath::Clamp(Sample, -1.0f, 1.0f
            );
    }

    return NumSamples;
}