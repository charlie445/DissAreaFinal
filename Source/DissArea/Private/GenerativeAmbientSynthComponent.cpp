#include "GenerativeAmbientSynthComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UGenerativeAmbientSynthComponent::UGenerativeAmbientSynthComponent(
    const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SampleRate = 48000.0f;

    //Initialise the musical oscillator
    VoiceOscillator.Initialise(SampleRate);
    VoiceOscillator.SetFrequency(220.0f);

    VoiceDetuneOscillator.Initialise(SampleRate);
    VoiceDetuneOscillator.SetFrequency(220.3f); 

    VoiceModulationLFO.Initialise(SampleRate);
    //Approx. one mod cycle/20 sec
    VoiceModulationLFO.SetFrequency(0.05f);

    CurrentVoiceFrequency = 220.0f;

    // Initialise envelope state.
    VoiceEnvelope = 0.0f;
    VoicePeakAmplitude = 0.0f;
    AttackIncrement = 0.0f;
    DecayCoefficient = 0.9998f;
    bVoiceAttacking = false;

    //Trigger the first note immediately
    SamplesUntilNextNote = 0;

    //Initialise piano 
    PianoFundamentals.Initialise(SampleRate);
    PianoSecondPartial.Initialise(SampleRate);
    PianoThirdPartial.Initialise(SampleRate);

    // Initialise envelope state.
    PianoEnvelope = 0.0f;
    PianoPeakAmplitude = 0.0f;
    PianoDecayCoefficient = 0;

    //Trigger the first note immediately
    SamplesUntilNextPianoNote = 0;

    //Initialise high atmospheric voice
    AtmosphereOscillator.Initialise(SampleRate);
    AtmosphereOscillator.SetFrequency(440.0f);
    AtmosphereDetunedOscillator.Initialise(SampleRate);

    AtmosphereModulationLFO.Initialise(SampleRate);
    //Slightly faster than pad modulation
    AtmosphereModulationLFO.SetFrequency(0.08f);

    CurrentAtmosFrequency = 440.0f;

    // Initialise envelope state.
    AtmosEnvelope = 0.0f;
    AtmosPeakAmplitude = 0.0f;
    AtmosAttackIncrement = 0.0f;
    AtmosDecayCoefficient = 0.9997f;
    bAtmosAttacking = false;

    //Trigger the first note immediately
    SamplesUntilNextAtmos = 0;


}

float UGenerativeAmbientSynthComponent::SelectRandomFrequency()
{
    //Freq from A minor pentatonic - keep stochastic selection whilst still in key
    static const float Frequencies[] =
    {
        164.81f, // E3
        196.00f, // G3
        220.00f, // A3
        261.63f, // C4
        293.66f, // D4
        329.63f  // E4
    };

    constexpr int32 NumFrequencies = sizeof(Frequencies) / sizeof(Frequencies[0]);

    const int32 Index = FMath::RandRange(0, NumFrequencies - 1);

    return Frequencies[Index];
}

void UGenerativeAmbientSynthComponent::TriggerNote()
{
    //Select new pitch from musical pitch set
    const float NewFrequency = SelectRandomFrequency();

    VoiceOscillator.SetFrequency(NewFrequency);

    //Slight Detune for slow beating between oscillators
    VoiceDetuneOscillator.SetFrequency(CurrentVoiceFrequency * 1.002f);

    //Reset Oscillator phase so the note begins consistantly
    VoiceOscillator.ResetPhase(0.0);
    VoiceDetuneOscillator.ResetPhase(0.0f);

    //Randomise the ampl so successive notes do not have identical dynamics
    VoicePeakAmplitude = FMath::FRandRange(0.15f, 0.30f);

    VoiceEnvelope = 0.0f;

    //Approx. 500ms attack at 48 kHz
    const float AttackTimeSeconds = 1.5f;

    AttackIncrement = VoicePeakAmplitude / (AttackTimeSeconds * SampleRate);

    //Long exponential decay
    DecayCoefficient = 0.99997f;

    bVoiceAttacking = true;

    //Wait 2-5 secs before next note
    const float DelaySeconds = FMath::FRandRange(2.0f, 5.0f);

    SamplesUntilNextNote = static_cast<int32>(DelaySeconds * SampleRate);

}

float UGenerativeAmbientSynthComponent::GenerateVoice()
{
    //Begin another note when stochastic decay has elapsed and previous note decayed
    if (SamplesUntilNextNote <= 0 && VoiceEnvelope <= 0.001f)
    {
        TriggerNote();
    }

    if (SamplesUntilNextNote > 0)
    {
        SamplesUntilNextNote--;
    }

    //Attack stage
    if (bVoiceAttacking)
    {
        VoiceEnvelope += AttackIncrement;

        if (VoiceEnvelope >= VoicePeakAmplitude)
        {
            VoiceEnvelope = VoicePeakAmplitude;
            bVoiceAttacking = false;
        }
    }

    //Exponential decay stage
    else if (VoiceEnvelope > 0.0f)
    {
        VoiceEnvelope *= DecayCoefficient;

        if (VoiceEnvelope < 0.0001f)
        {
            VoiceEnvelope = 0.0f;
        }
    }

    const float MainTone = VoiceOscillator.GenerateSample();
    const float DetunedNote = VoiceDetuneOscillator.GenerateSample();
    
    //Blend oscilators together
    const float PadTone = (MainTone * 0.65f) + (DetunedNote * 0.35f);

    //Slow Amplitude movement
    const float Modulation = 0.92f + (VoiceModulationLFO.GenerateSample() * 0.08f);

    //Apply sound effects to oscillator
    return PadTone * VoiceEnvelope * Modulation;
}

//Select Frequencies (higher than pad sound)
float UGenerativeAmbientSynthComponent::SelectRandomPianoFreq()
{
    static const float Frequencies[] =
    {
        261.63f, // C4
        293.66f, // D4
        329.63f, // E4
        392.00f, // G4
        440.00f, // A4
        523.25f  // C5
    };

    constexpr int32 NumFrequencies = sizeof(Frequencies) / sizeof(Frequencies[0]);

    return Frequencies[FMath::RandRange(0, NumFrequencies - 1)];
}

//Trigger the piano note and its timings
void UGenerativeAmbientSynthComponent::TriggerPianoNote()
{
    //Select new pitch from musical pitch set
    const float Frequency = SelectRandomPianoFreq();

    PianoFundamentals.SetFrequency(Frequency);
    PianoSecondPartial.SetFrequency(Frequency * 2.0f);
    PianoThirdPartial.SetFrequency(Frequency * 3.0f);

    //Reset Oscillator phase so the note begins consistantly
    PianoFundamentals.ResetPhase(0.0);
    PianoSecondPartial.ResetPhase(0.0);
    PianoThirdPartial.ResetPhase(0.0);

    //Randomise the ampl so successive notes do not have identical dynamics
    PianoPeakAmplitude = FMath::FRandRange(0.08f, 0.16f);

    PianoEnvelope = PianoPeakAmplitude;

    //Long Exponential Decay
    PianoDecayCoefficient = FMath::FRandRange(0.99992f, 0.99997f);

    //Sparse events evey 4-10 secs approx.
    const float DelaySeconds = FMath::FRandRange(4.0f, 10.0f);

    SamplesUntilNextPianoNote = static_cast<int32>(DelaySeconds * SampleRate);
}

float UGenerativeAmbientSynthComponent::GeneratePianoVoice()
{
    //Begin another note when stochastic decay has elapsed and previous note decayed
    if (SamplesUntilNextPianoNote <= 0 && PianoEnvelope <= 0.00001f)
    {
        TriggerPianoNote();
    }

    if (SamplesUntilNextPianoNote > 0)
    {
        SamplesUntilNextPianoNote--;
    }

    //Exponential decay stage
    if (PianoEnvelope <= 0.0f)
    {
        return 0.0f;
    }

    const float Fundamental = PianoFundamentals.GenerateSample() * 0.65f;

    const float SecondPartial = PianoSecondPartial.GenerateSample() * 0.25f;

    const float ThirdPartial = PianoThirdPartial.GenerateSample() * 0.10f;

    const float Tone = Fundamental + SecondPartial + ThirdPartial;

    const float Output = Tone * PianoEnvelope;

    PianoEnvelope *= PianoDecayCoefficient;

    if (PianoEnvelope < 0.0001f)
    {
        PianoEnvelope = 0.0f;
    }

    return Output;
}

//Select even higher frequencies than piano
float UGenerativeAmbientSynthComponent::SelectRandomAtmosFrequency()
{
    //Higher octave of A minor Pentatonic
    static const float Frequencies[] =
    {
        440.00f, // A4
        523.25f, // C5
        587.33f, // D5
        659.25f, // E5
        783.99f, // G5
        880.00f  // A5
    };

    constexpr int32 NumFrequencies = sizeof(Frequencies) / sizeof(Frequencies[0]);

    return Frequencies[FMath::RandRange(0, NumFrequencies - 1)];
}

//Trigger the atmosphere note and its timings
void UGenerativeAmbientSynthComponent::TriggerAtmosNote()
{
    //Select new pitch from musical pitch set
    const float Frequency = SelectRandomAtmosFrequency();

    AtmosphereOscillator.SetFrequency(Frequency);

    //Slightly greater detuning than the main pad - shimmer effect
    AtmosphereDetunedOscillator.SetFrequency(CurrentAtmosFrequency * 1.003f);

    //Reset Oscillator phase so the note begins consistantly
    AtmosphereOscillator.ResetPhase(0.0);
    AtmosphereDetunedOscillator.ResetPhase(0.0);

    //Keep layer quieter than main pad
    AtmosPeakAmplitude = FMath::FRandRange(0.04f, 0.10f);

    AtmosEnvelope = 0.0f;

    //Slow fade in
    const float AttackTimeSecs = FMath::FRandRange(2.0f, 4.0f);

    AtmosAttackIncrement = AtmosPeakAmplitude / (AttackTimeSecs * SampleRate);

    //Long Decay
    AtmosDecayCoefficient = FMath::FRandRange(0.99996f, 0.999985f);

    bAtmosAttacking = true;

    //Less Freq than main pad
    const float DelaySeconds = FMath::FRandRange(5.0f, 12.0f);

    SamplesUntilNextAtmos = static_cast<int32>(DelaySeconds * SampleRate);
}

float UGenerativeAmbientSynthComponent::GenerateAtmosVoice()
{
    if (SamplesUntilNextAtmos <= 0 &&
        AtmosEnvelope <= 0.001f)
    {
        TriggerAtmosNote();
    }

    if (SamplesUntilNextAtmos > 0)
    {
        SamplesUntilNextAtmos--;
    }

    //Slow attack
    if (bAtmosAttacking)
    {
        AtmosEnvelope += AtmosAttackIncrement;

        if (AtmosEnvelope >= AtmosPeakAmplitude)
        {
            AtmosEnvelope = AtmosPeakAmplitude;
            bAtmosAttacking = false;
        }
    }
    //Long exponential decay
    else if (AtmosEnvelope > 0.0f)
    {
        AtmosEnvelope *= AtmosDecayCoefficient;

        if (AtmosEnvelope < 0.0001f)
        {
            AtmosEnvelope = 0.0f;
        }
    }

    const float MainTone = AtmosphereOscillator.GenerateSample();
    const float DetunedTone = AtmosphereDetunedOscillator.GenerateSample();

    const float AtmosphereTone = (MainTone * 0.60f) + (DetunedTone * 0.40f);

    //Very slow movement 
    const float Modulation = 0.90f + (AtmosphereModulationLFO.GenerateSample() * 0.10f);

    //Add all components together
    return AtmosphereTone * AtmosEnvelope * Modulation;
}


int32 UGenerativeAmbientSynthComponent::OnGenerateAudio(
    float* OutAudio,
    int32 NumSamples)
{
    //Profile the entire audio generation buffer
    TRACE_CPUPROFILER_EVENT_SCOPE(GenerativeAmbientSynth_GenerateAudio);

    if (OutAudio == nullptr || NumSamples <= 0)
    {
        return 0;
    }

    // Generate each sample in the current audio buffer.
    for (int32 i = 0; i < NumSamples; i++)
    {

        const float PadVoice = GenerateVoice();
        const float PianoVoice = GeneratePianoVoice();
        const float AtmosVoice = GenerateAtmosVoice();
        const float Sample = (PadVoice + PianoVoice + AtmosVoice);

        // Keep the generated signal within the valid audio range.
        OutAudio[i] =
            FMath::Clamp(Sample, -1.0f, 1.0f) * 0.5f;
    }

    return NumSamples;
}
