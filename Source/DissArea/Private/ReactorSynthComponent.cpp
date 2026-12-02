#include "ReactorSynthComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UReactorSynthComponent::UReactorSynthComponent(
    const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{

    //Base line freq of reactor
    Frequency = 60.0f;
    //Gain of reactor
    OutputLevel = 0.08f;

    //Default reactor operating level
    PowerLevel = 0.5f;

    //Stores output of the low-pass filter for cooling noise
    CoolingNoiseState = 0.0f;
    //Gain level of cooling noise 
    CoolingLevel = 0.05f;

    //Implement bounded random walk between -2Hz and +2 Hz moving in maximum of 0.3Hz
    FrequencyDrift.Initialise(-2.0f, 2.0f, 0.3f);
    FrequencyDrift.Reset(0.0f);
    
    RandomWalkCounter = 0;

    //Update the random walk every 20ms at 48 kHz
    RandomWalkUpdateInterval = 960;
    //stores most recent freq offset of random walk
    CurrentFrequencyDrift = 0.0f;

    //Oscillators 
    constexpr float DefaultSampleRate = 48000.0f;

    //Low freq body of reactor
    FundamentalOscillator.Initialise(DefaultSampleRate);
    FundamentalOscillator.SetFrequency(Frequency);

    //One Octave above the fundamental
    SecondHarmonicOscillator.Initialise(DefaultSampleRate);
    SecondHarmonicOscillator.SetFrequency(Frequency * 2.0f);

    //Third harmonic for additional tonal complexity
    ThirdHarmonicOscillator.Initialise(DefaultSampleRate);
    ThirdHarmonicOscillator.SetFrequency(Frequency * 3.0f);
    
    //LFO use for slow amplitude modulation (0.3 Hz creates one mod cycle every 3.3 secs)
    PulseLFO.Initialise(DefaultSampleRate);
    PulseLFO.SetFrequency(0.3f);

    //Mechanical Oscillator
    MechanicalOscillator.Initialise(DefaultSampleRate);
    MechanicalOscillator.SetFrequency(55.0f);

    //Mechanical event variables
    MechanicalEnvelope = 0.0f;
    MechanicalDecay = 0.0f;
    MechanicalPeakAmplitude = 0.0f;
    MechanicalAttackIncrement = 0.0f;
    bMechanicalAttacking = false;

    //Per-sample trigger proabability
    MechanicalEventRate = 0.000005f;

    //Small noisy transient mixed with tonal impact
    MechanicalNoiseAmount = 0.03f;

    //Parameter smoothing
    //Smooth params over approx. 50ms to reduce clicks
    FrequencySmoother.Initialise(
        DefaultSampleRate,
        0.05f
    );

    OutputLevelSmoother.Initialise(
        DefaultSampleRate,
        0.05f
    );

    //Initialise the smoothers 
    FrequencySmoother.Reset(Frequency);
    OutputLevelSmoother.Reset(OutputLevel);
}

void UReactorSynthComponent::SetFrequency(float Value)
{
    //Clamp freq range to safe range
    Frequency = FMath::Clamp(Value, 20.0f, 2000.0f);

    //Set smoothing target
    FrequencySmoother.SetTarget(Frequency);
}

void UReactorSynthComponent::SetOutputLevel(float Value)
{
    //Limit output gain - reduces clipping with multiple layers
    OutputLevel = FMath::Clamp(Value, 0.0f, 0.25f);
    OutputLevelSmoother.SetTarget(OutputLevel);
}

void UReactorSynthComponent::SetPowerLevel(float Value)
{
    //High-Level control within ranges 0-1
    PowerLevel = FMath::Clamp(Value, 0.0f, 1.0f);

    //Increase the fundamental freq slightly as reactor activity rises
    const float TargetFrequency = FMath::Lerp(50.0f, 70.0f, PowerLevel);

    Frequency = TargetFrequency;
    FrequencySmoother.SetTarget(TargetFrequency);

    //Increase cooling-system intensity at higher levels
    CoolingLevel = FMath::Lerp(0.02f, 0.08f, PowerLevel);

    //Mechanical events become more frequent at higher levels
    MechanicalEventRate = FMath::Lerp(0.000005f, 0.00004f, PowerLevel);
}

float UReactorSynthComponent::GenerateCoreLayer(const float PulseValue)
{
    //Additive Synthesis
    //Combine all synth layers and have different levels to prevent all noises being equal
    const float FundamentalGain = 0.55f;

    const float SecondHarmonicGain = FMath::Lerp(0.15f, 0.35f, PowerLevel);

    const float ThirdHarmonicGain = FMath::Lerp(0.05f, 0.25f, PowerLevel);

    const float Fundamental = FundamentalOscillator.GenerateSample() * FundamentalGain;

    const float SecondHarmonic = SecondHarmonicOscillator.GenerateSample() * SecondHarmonicGain;

    const float ThirdHarmonic = ThirdHarmonicOscillator.GenerateSample() * ThirdHarmonicGain;

    //Control ampl modulation applied to the LFO
    const float PulseDepth = FMath::Lerp(0.03f, 0.12f, PowerLevel);

    //Convert LFO signal into a multiplier centered around 1 - create a breathing/pulse 
    const float AmplitudeModulation = 1.0f + (PulseValue * PulseDepth);

    //Add the oscillators together
    const float Core = Fundamental + SecondHarmonic + ThirdHarmonic;

    //Apply slow ampl modulation to the harmonic layer
    return Core * AmplitudeModulation;
}

float UReactorSynthComponent::GenerateCoolingLayer(const float PulseValue)
{
    //Generate random noise for machine layer
    const float WhiteNoise = FMath::FRandRange(-1.0f, 1.0f);

    //First-order recursive/IIR Low pass filter (removes harsh high-freqs)
    CoolingNoiseState = (CoolingNoiseState * 0.97f) + (WhiteNoise * 0.03f);

    //Reuse the reactor pulse LFO 
    const float CoolingModulation = 0.85f + (PulseValue * 0.15f);

    return CoolingNoiseState * CoolingLevel * CoolingModulation;
}

float UReactorSynthComponent::GenerateMechanicalLayer()
{
    //Trigger a new event once the previous event has finished
    if (MechanicalEnvelope <= 0.0001f &&
        !bMechanicalAttacking &&
        FMath::FRand() < MechanicalEventRate)
    {
        const float EventFrequency =
            FMath::FRandRange(45.0f, 80.0f);

        MechanicalOscillator.SetFrequency(EventFrequency);

        //Begin at a zero crossing to minimise discontinuities
        MechanicalOscillator.ResetPhase(0.0);

        //Randomise event strength.
        MechanicalPeakAmplitude =
            FMath::FRandRange(0.20f, 0.45f);

        MechanicalEnvelope = 0.0f;

        // Approximately 5 ms attack at 48 kHz
        MechanicalAttackIncrement =
            MechanicalPeakAmplitude / 240.0f;

        // Longer exponential decay produces a resonant mechanical thump
        MechanicalDecay =
            FMath::FRandRange(0.9997f, 0.9999f);

        bMechanicalAttacking = true;
    }

    if (bMechanicalAttacking)
    {
        MechanicalEnvelope += MechanicalAttackIncrement;

        if (MechanicalEnvelope >= MechanicalPeakAmplitude)
        {
            MechanicalEnvelope = MechanicalPeakAmplitude;
            bMechanicalAttacking = false;
        }
    }
    else if (MechanicalEnvelope > 0.0f)
    {
        MechanicalEnvelope *= MechanicalDecay;

        if (MechanicalEnvelope < 0.0001f)
        {
            MechanicalEnvelope = 0.0f;
        }
    }

    if (MechanicalEnvelope <= 0.0f)
    {
        return 0.0f;
    }

    const float Tone =
        MechanicalOscillator.GenerateSample();

    const float Noise =
        FMath::FRandRange(-1.0f, 1.0f) *
        MechanicalNoiseAmount;

    return (Tone + Noise) * MechanicalEnvelope;
}

int32 UReactorSynthComponent::OnGenerateAudio(
    float* OutAudio,
    int32 NumSamples)
{
    //Prevent processing invalid output buffer
    if (OutAudio == nullptr || NumSamples <= 0)
    {
        return 0;
    }

    //Profile the entire audio generation buffer
    TRACE_CPUPROFILER_EVENT_SCOPE(ReactorSynth_GenerateAudio);

    //Generate each sample in the output buffer individually
    for (int32 i = 0; i < NumSamples; i++)
    {
        //Stochastic mod
        RandomWalkCounter++;

        //Update random walk at a slower control rate rather than for every audio sample
        if (RandomWalkCounter >= RandomWalkUpdateInterval)
        {
            CurrentFrequencyDrift = FrequencyDrift.Process();

            RandomWalkCounter = 0;
        }

        //Parameter smoothing
        const float SmoothedFrequency =
            FrequencySmoother.Process();

        const float SmoothedOutputLevel =
            OutputLevelSmoother.Process();


        //Add stochastic offset to the user-controlled base freq
        const float DriftedFrequency = SmoothedFrequency + CurrentFrequencyDrift;

        FundamentalOscillator.SetFrequency(DriftedFrequency);

        SecondHarmonicOscillator.SetFrequency(DriftedFrequency * 2.0f);

        ThirdHarmonicOscillator.SetFrequency(DriftedFrequency * 3.0f);

        //Generate the LFO once per sample and share values with all layers
        const float PulseValue = PulseLFO.GenerateSample();

        const float Core = GenerateCoreLayer(PulseValue);

        const float Cooling = GenerateCoolingLayer(PulseValue);

        const float Mechanical = GenerateMechanicalLayer();

        //Combine tonal reactor core with the machinery noise and apply smoothing master level
        const float Sample =
            (Core + Cooling + Mechanical) * SmoothedOutputLevel;

        OutAudio[i] =
            FMath::Clamp(Sample, -1.0f, 1.0f);
    }

    return NumSamples;
}