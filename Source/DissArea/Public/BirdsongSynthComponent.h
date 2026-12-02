#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "DSP/DspOscillator.h"
#include "BirdsongSynthComponent.generated.h"


UCLASS(ClassGroup = Synth, meta = (BlueprintSpawnableComponent))
class DISSAREA_API UBirdsongSynthComponent : public USynthComponent
{
    GENERATED_BODY()

public:
    UBirdsongSynthComponent(const FObjectInitializer& ObjectInitializer);

protected:
    virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
    void StartPhrase();
    void StartChirp();
    float GenerateChirp();

    float SampleRate;

    FDspOscillator BirdOscillator;

    float ChirpEnvelope;
    float ChirpPhase;
    float ChirpDurationSamples;
    bool bChirping;

    float StartFrequency;
    float PeakFrequency;
    float EndFrequency;

    float TrillPhase;
    float TrillRate;
    float TrillDepth;

    int32 ChirpSampleIndex;
    int32 SamplesUntilNextEvent;
    int32 ChirpsRemainingInPhrase;

};