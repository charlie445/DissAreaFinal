#include "VentilationSynthComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UVentilationSynthComponent::UVentilationSynthComponent(
    const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    constexpr float DefaultSampleRate = 48000.0f;

    //Normal Operating airflow level
    AirflowLevel = 0.25f;

    //Filter state
    SlowNoiseState = 0.0f;
    FastNoiseState = 0.0f;

    //Very Slow deterministic modulation
    AirflowLFO.Initialise(DefaultSampleRate);
    AirflowLFO.SetFrequency(0.07f);

    //Rotating machine oscillators
    TurbineFrequency = 135.0f;

    TurbineOscillatorA.Initialise(DefaultSampleRate);
    TurbineOscillatorA.SetFrequency(TurbineFrequency);

    TurbineOscillatorB.Initialise(DefaultSampleRate);
    TurbineOscillatorB.SetFrequency(TurbineFrequency + 2.0f);

    TurbineHarmonic.Initialise(DefaultSampleRate);
    TurbineHarmonic.SetFrequency(TurbineFrequency * 2.0f);

    //Bounded stochastic variation
    TurbulenceWalk.Initialise(-0.25, 0.25, 0.04);
    TurbulenceWalk.Reset(0.0f);

    TurbulenceCounter = 0;

    //Approx 50ms at 48 kHz
    TurbulenceUpdateInterval = 2400;

    CurrentTurbulence = 0.0f;

    //Vary Turbine operating speed
    TurbineSpeedWalk.Initialise(-5.0f, 5.0f, 0.5f);
    TurbineSpeedWalk.Reset(0.0f);

    TurbineSpeedCounter = 0;

    //Approx. 100ms at 48 kHz
    TurbineSpeedUpdateInterval = 4800;

    CurrentTurbineSpeedOffset = 0.0f;

    //Smooth Runtime airflow changes
    AirflowLevelSmoother.Initialise(DefaultSampleRate, 0.10f);
    AirflowLevelSmoother.Reset(AirflowLevel);
   
}

//Sets air flow levels
void UVentilationSynthComponent::SetAirflowLevel(float Value)
{
    AirflowLevel = FMath::Clamp(Value, 0.0f, 1.0f);
    AirflowLevelSmoother.SetTarget(AirflowLevel);
}

float UVentilationSynthComponent::GenerateAirflowLayer(const float LfoValue)
{
    //Broadband source signal
    const float WhiteNoise = FMath::FRandRange(-1.0f, 1.0f);

    //Slow moving low-freq component
    SlowNoiseState = (SlowNoiseState * 0.995f) + (WhiteNoise * 0.005f);

    //Faster component retaining more texture
    FastNoiseState = (FastNoiseState * 0.97f) + (WhiteNoise * 0.03f);

    //Blend freq regions 
    const float AirflowNoise = (SlowNoiseState * 0.70f) + (FastNoiseState * 0.30f);

    //Gust Amount
    const float GustAmount = FMath::Clamp(0.75 + (LfoValue * 0.15f) + (CurrentTurbulence * 0.35f), 0.35f, 1.20f);

    return AirflowNoise * GustAmount;
}

float UVentilationSynthComponent::GenerateTurbineLayer()
{
    //Generate detuned tones
    const float TurbineA = TurbineOscillatorA.GenerateSample();
    const float TurbineB = TurbineOscillatorB.GenerateSample();

    //Harmonic oscillator to add a mechanical character
    const float Harmonic = TurbineHarmonic.GenerateSample();

    //Combine the two to produce a vibrating / rotating machine
    const float Turbine = (TurbineA * 0.40f) + (TurbineB * 0.40f) + (Harmonic * 0.20f);

    return Turbine;
}

int32 UVentilationSynthComponent::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
    if (OutAudio == nullptr || NumSamples <= 0)
    {
        return 0;
    }

    //Profile the entire audio generation buffer
    TRACE_CPUPROFILER_EVENT_SCOPE(VentilationSynth_GenerateAudio);

    for (int32 i = 0; i < NumSamples; i++)
    {
        //update stochastic turbulance at a control rate
        TurbulenceCounter++;

        if (TurbulenceCounter >= TurbulenceUpdateInterval)
        {
            CurrentTurbulence = TurbulenceWalk.Process();

            TurbulenceCounter = 0;
        }

        //Update Turbine speed at a slower control rate
        TurbineSpeedCounter++; 

        if (TurbineSpeedCounter >= TurbineSpeedUpdateInterval)
        {
            CurrentTurbineSpeedOffset = TurbineSpeedWalk.Process();

            TurbineSpeedCounter = 0;
        }

        const float SmoothAirflowLevel = AirflowLevelSmoother.Process();

        //Turbine controls
        const float CurrentTurbineFreq = TurbineFrequency + CurrentTurbineSpeedOffset;
        TurbineOscillatorA.SetFrequency(CurrentTurbineFreq);
        TurbineOscillatorB.SetFrequency(CurrentTurbineFreq + 2.0f);
        TurbineHarmonic.SetFrequency(CurrentTurbineFreq * 2.0f);

        //Generate LFO once per sample
        const float AirflowLfoValue = AirflowLFO.GenerateSample();

        const float Airflow = GenerateAirflowLayer(AirflowLfoValue);
        const float Turbine = GenerateTurbineLayer();

        const float Sample = ((Turbine * 0.35f) + (Airflow * 0.65f)) * SmoothAirflowLevel;

        OutAudio[i] = FMath::Clamp(Sample, -1.0f, 1.0f);
    }

    return NumSamples;
}