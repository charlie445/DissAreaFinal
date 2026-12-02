#include "BirdsongSynthComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UBirdsongSynthComponent::UBirdsongSynthComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SampleRate = 48000.0f;

    //Initialise the oscillator for tonal sound
    BirdOscillator.Initialise(SampleRate);
    BirdOscillator.SetFrequency(2200.0f);

    //initialise the Chirps
    ChirpEnvelope = 0.0f;
    ChirpPhase = 0.0f;
    ChirpDurationSamples = 0.0f;

    //Default freq for bird's rising and falling pitch
    StartFrequency = 2200.0f;
    PeakFrequency = 3200.0f;
    EndFrequency = 2600.0f;

    //Default freq for modulation params for trill effect
    TrillPhase = 0.0f;
    TrillRate = 24.0f;

    TrillDepth = 180.0f;
    //Initialise timing and phrase scheduling
    ChirpSampleIndex = 0;
    SamplesUntilNextEvent = static_cast<int32>(SampleRate * 2.0f);
    ChirpsRemainingInPhrase = 0;

    bChirping = false;
}

//Phrase for Chirps - random between 1 - 4 per phrase
void UBirdsongSynthComponent::StartPhrase()
{
    ChirpsRemainingInPhrase = FMath::RandRange(1, 4);

    StartChirp();
}

void UBirdsongSynthComponent::StartChirp()
{
    //Randomise the freq contour to avoid repeated chirps
    StartFrequency = FMath::FRandRange(1800.0f, 2600.0f);
    PeakFrequency = FMath::FRandRange(3000.0f, 4200.0f);
    EndFrequency = FMath::FRandRange(2200.0f, 3200.0f);

    //Randomise depth and pitch of modulation
    TrillRate = FMath::FRandRange(18.0f, 30.0f);
    TrillDepth = FMath::FRandRange(100.0f, 240.0f);

    //Set a random chirp duration between 100 - 180ms
    const float ChirpDurationSeconds = FMath::FRandRange(0.10f, 0.18f);

    //Convert the duration fomr seconds into audio samples
    ChirpDurationSamples = ChirpDurationSeconds * SampleRate;

    //Reset the params
    ChirpSampleIndex = 0;
    ChirpEnvelope = 0.0f;
    ChirpPhase = 0.0f;
    TrillPhase = 0.0f;

    BirdOscillator.ResetPhase(0.0);

    bChirping = true;
}

//Generate one audio sample of the current bird chirp
float UBirdsongSynthComponent::GenerateChirp()
{
    //Normalised position through the chirp 
    const float Progress = static_cast<float>(ChirpSampleIndex) / ChirpDurationSamples;

    float CurrentFrequency = 0.0f;

    //Shape the pitch into a curved rise followed by a fall
    if (Progress < 0.45f)
    {
        //First 45% of chirp - rise towards the peak freq
        const float RiseProgress = Progress / 0.45f;

        CurrentFrequency = FMath::Lerp(StartFrequency, PeakFrequency, FMath::Pow(RiseProgress, 0.65f));
    }
    else
    {
        //Remaining % fall towards end freq
        const float FallProgress = (Progress - 0.45f) / 0.55f;

        CurrentFrequency = FMath::Lerp(PeakFrequency, EndFrequency, FMath::Pow(FallProgress, 1.3f));
    }

    //Advance the phrase of sinusodial freq modulation
    TrillPhase += (2.0f * PI * TrillRate) / SampleRate;

    // Wrap the phrase to keep within one complete cycle
    if (TrillPhase > 2.0f * PI)
    {
        TrillPhase -= 2.0f * PI;
    }

    //Apply rapid freq variation to imitate bird trill
    const float Trill = FMath::Sin(TrillPhase) * TrillDepth;

    CurrentFrequency += Trill;

    //Update oscillator freq and generate tonal sample
    BirdOscillator.SetFrequency(CurrentFrequency);

    const float Tone = BirdOscillator.GenerateSample();

    const float AttackLength = 0.15f;
    const float ReleaseStart = 0.55f;

    //Apply an amplitude env to avoid abrupt starts and stops
    if (Progress < AttackLength)
    {
        ChirpEnvelope = Progress / AttackLength;
    }
    else if (Progress < ReleaseStart)
    {
        ChirpEnvelope = 1.0f;
    }
    else
    {
        const float ReleaseProgress = (Progress - ReleaseStart) / (1.0f - ReleaseStart);

        ChirpEnvelope = 1.0f - ReleaseProgress;
    }

    //Keep env within the valid ampl range
    ChirpEnvelope = FMath::Clamp(ChirpEnvelope, 0.0f, 1.0f);

    //Apply amplitude env to the oscillator output
    const float Output = Tone * ChirpEnvelope;

    ChirpSampleIndex++;

    //Check if current chirp is finished
    if (ChirpSampleIndex >= static_cast<int32>(ChirpDurationSamples))
    {
        bChirping = false;

        ChirpsRemainingInPhrase--;

        if (ChirpsRemainingInPhrase > 0)
        {
            //Short random pausee between chirps in the same phrase
            SamplesUntilNextEvent = FMath::RandRange(static_cast<int32>(SampleRate * 0.08f), static_cast<int32>(SampleRate * 0.18f));
        }
        else
        {
            //Longer random pause between complete birdsong phrase
            SamplesUntilNextEvent = FMath::RandRange(static_cast<int32>(SampleRate * 2.0f), static_cast<int32>(SampleRate * 6.0f));
        }
    }

    return Output;
}

int32 UBirdsongSynthComponent::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
    //Validate the output buffer before generating audio
    if (OutAudio == nullptr || NumSamples <= 0)
    {
        return 0;
    }

    //Profile the entire audio generation buffer
    TRACE_CPUPROFILER_EVENT_SCOPE(BirdsongSynth_GenerateAudio);

    //Generate each audio sample in the requested buffer
    for (int32 i = 0; i < NumSamples; i++)
    {
        float Sample = 0.0f;

        if (bChirping)
        {
            //Continue synthesising the current chirp
            Sample = GenerateChirp();
        }
        else
        {
            //count down until next chirp or phrase begins
            SamplesUntilNextEvent--;

            if (SamplesUntilNextEvent <= 0)
            {
                if (ChirpsRemainingInPhrase > 0)
                {
                    StartChirp();
                }
                else
                {
                    StartPhrase();
                }
            }
        }

        OutAudio[i] = FMath::Clamp(Sample * 0.04f, -1.0f, 1.0f);
    }

    return NumSamples;
}