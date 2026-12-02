#include "FootstepSynthComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UFootstepSynthComponent::UFootstepSynthComponent(
    const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SampleRate = 48000.0f;

    CurrentSurface = EFootstepSurface::Metal;

    StepEnvelope = 0.0f;
    StepDecay = 0.0f;
    bStepActive = false;

    StepPeakAmplitude = 0.0f;
    StepAttackIncrement = 0.0f;
    bStepAttacking = false;
    MetalNoiseState = 0.0f;

    //Low resonant body of a metal footstep
    MetalBodyOscillator.Initialise(SampleRate);
    MetalBodyOscillator.SetFrequency(180.0f);
    //Higher metalic resonsnace
    MetalRingOscillator.Initialise(SampleRate);
    MetalRingOscillator.SetFrequency(1250.0f);

    //Forest surface
    ForestNoiseState = 0.0f;
    ForestCrunchState = 0.0f;
    ForestVariationState = 0.0f;
    ForestTextureEnvelope = 0.0f;
    ForestEnvelope = 0.0f;
    ForestAttackIncrement = 0.0f;
}

void UFootstepSynthComponent::SetFootstepSurface(EFootstepSurface NewSurface)
{
    CurrentSurface = NewSurface;
}

void UFootstepSynthComponent::PlayFootstep()
{
    //Each step has slightly different strength
    StepPeakAmplitude = FMath::FRandRange(0.80f, 1.0f);

    StepEnvelope = 0.0f;

    //Very short attack approx. 1ms at 48 kHz
    StepAttackIncrement = StepPeakAmplitude / 48.0f;

    bStepAttacking = true;

    if (CurrentSurface == EFootstepSurface::Metal)
    {
        //Randomise resonant frequencies slightly for each impact
        const float BodyFrequency = FMath::FRandRange(50.0f, 75.0f);

        const float RingFrequency = FMath::FRandRange(280.0f, 420.0f);

        MetalBodyOscillator.SetFrequency(BodyFrequency);

        MetalRingOscillator.SetFrequency(RingFrequency);

        //Begin both resonances at a zero crossing
        MetalBodyOscillator.ResetPhase(0.0);
        MetalRingOscillator.ResetPhase(0.0);

        MetalNoiseState = 0.0f;

        //Short decay gives the sound an impact-like character
        StepDecay = FMath::FRandRange(0.9985f, 0.9990f);
    }
    else
    {
        ForestNoiseState = 0.0f;
        ForestCrunchState = 0.0f;

        ForestVariationState = FMath::FRandRange(0.5f, 0.8f);

        ForestEnvelope = 0.0f;

        //Appox. 8 ms attack at 48 kHz
        ForestAttackIncrement = 1.0f / 384.0f;

        StepAttackIncrement = StepPeakAmplitude / 384.0f;

        ForestTextureEnvelope = FMath::FRandRange(0.8f, 1.0f);

        StepDecay = 0.9994f;
    }

    bStepActive = true;
}

float UFootstepSynthComponent::GenerateMetalFootstep()
{
    //Low-Freq weight of boot on floor
    const float Body = MetalBodyOscillator.GenerateSample();
    //Metalic resonance
    const float Ring = MetalRingOscillator.GenerateSample();
    //Connect of boot and floot
    const float WhiteNoise = FMath::FRandRange(-1.0f, 1.0f);
    //Smooth noise to dampen sound
    MetalNoiseState = (MetalNoiseState * 0.82f) + (WhiteNoise * 0.18f);

    //Physical impact
    //The resonant components only colour the transient
    const float MetalStep = (Body * 0.65f) + (Ring * 0.10f) + (MetalNoiseState * 0.25f);

    return MetalStep;
}

float UFootstepSynthComponent::GenerateForestFootstep()
{
    //Small random movement 
    const float RandomStep = FMath::FRandRange(-0.08f, 0.08f);

    ForestNoiseState += RandomStep;

    ForestNoiseState = FMath::Clamp(ForestNoiseState, -1.0f, 1.0f);

    //Smoothed version of the random movement
    ForestCrunchState = (ForestCrunchState * 0.92f) + (ForestNoiseState * 0.08f);

    //Difference between the two signals to provide the rougher leaf/crunch texture
    const float RoughTexture = ForestNoiseState - ForestCrunchState;

    //Slowly changing irregularity
    const float RandomTarget = FMath::FRandRange(0.4f, 1.0f);

    ForestVariationState = (ForestVariationState * 0.997f) + (RandomTarget * 0.003f);

    if (bStepAttacking)
    {
        //Softer onset than the metal footstep
        ForestEnvelope += ForestAttackIncrement;

        if (ForestEnvelope > 1.0f)
        {
            ForestEnvelope = 1.0f;
        }
    }
    else
    {
        //Longer rustling decay
        ForestEnvelope *= 0.9996f;
    }


    //Leaf texture is strongest near the beginning
    ForestTextureEnvelope *= 0.9993f;

    const float Ground = ForestNoiseState * 0.40f;

    const float Leaves = RoughTexture * ForestVariationState * ForestTextureEnvelope * 0.60f;

    const float ForestStep = (Ground + Leaves) * ForestEnvelope;

    return ForestStep;
}

int32 UFootstepSynthComponent::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
    if (OutAudio == nullptr || NumSamples <= 0)
    {
        return 0;
    }

    //Profile the entire audio generation buffer
    TRACE_CPUPROFILER_EVENT_SCOPE(FootstepSynth_GenerateAudio);

    for (int32 i = 0; i < NumSamples; i++)
    {
        if (!bStepActive)
        {
            OutAudio[i] = 0.0f;
            continue;
        }

        float Footstep = 0.0f;

        if (CurrentSurface == EFootstepSurface::Metal)
        {
            Footstep = GenerateMetalFootstep();
        }
        else
        {
            Footstep = GenerateForestFootstep();
        }

        float Sample = 0.0f;

        if (CurrentSurface == EFootstepSurface::Metal)
        {
            Sample = Footstep * StepEnvelope * 0.14f;

        }
        else 
        {
            Sample = Footstep * 0.14f;
        }

        //Clamp to the valid digital audio range
        OutAudio[i] = FMath::Clamp(Sample, -1.0f, 1.0f);

        //Very short attack prevents the waveform from jumping instantly from silence to full amplitude
        if (bStepAttacking)
        {
            StepEnvelope += StepAttackIncrement;

            if (StepEnvelope >= StepPeakAmplitude)
            {
                StepEnvelope = StepPeakAmplitude;
                bStepAttacking = false;
            }
        }
        else
        {
            //Exponential decay after the initial attack
            StepEnvelope *= StepDecay;

            if (StepEnvelope < 0.001f)
            {
                StepEnvelope = 0.0f;
                bStepActive = false;
            }
        }
    }

    return NumSamples;
}