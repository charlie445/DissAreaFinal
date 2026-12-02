#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "DSP/DspOscillator.h"
#include "GenerativeAmbientSynthComponent.generated.h"

//Generate musical tones in real time
//Stochastic note triggers / amplitude envelopes / constrained pitch selection

UCLASS(ClassGroup = Synth, BlueprintType, meta = (BlueprintSpawnableComponent))
class DISSAREA_API UGenerativeAmbientSynthComponent : public USynthComponent
{
    GENERATED_BODY()

public:

    UGenerativeAmbientSynthComponent(const FObjectInitializer& ObjectInitializer);

protected:

    virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:

    //Main pad
    FDspOscillator VoiceOscillator;
    //Slightly detuned oscillator used to thicken the pad
    FDspOscillator VoiceDetuneOscillator;
    //Very Slow LFO used to add movement to the pad
    FDspOscillator VoiceModulationLFO;
    //Current fundamental freq of pad voice
    float CurrentVoiceFrequency;
    //Audio Sample rate used by the synthesis system
    float SampleRate;
    //Current ampl of the note envelope
    float VoiceEnvelope;
    //Target peak ampl of the current note
    float VoicePeakAmplitude;
    //Amount added to the envelope during the attack stage
    float AttackIncrement;
    //Exponential decay coefficient applied after the attack
    float DecayCoefficient;
    //While envelope is in attack stage
    bool bVoiceAttacking;
    //Samples remaining before another note can be triggered
    int32 SamplesUntilNextNote;

    //Pick new pitch from note set
    float SelectRandomFrequency();
    //Start a mew note
    void TriggerNote();
    //Generate one sample of the musical voice
    float GenerateVoice();

    //Piano style synth
    FDspOscillator PianoFundamentals;
    FDspOscillator PianoSecondPartial;
    FDspOscillator PianoThirdPartial;

    float PianoEnvelope;
    float PianoPeakAmplitude;
    float PianoDecayCoefficient;
    int32 SamplesUntilNextPianoNote;

    float SelectRandomPianoFreq();
    void TriggerPianoNote();
    float GeneratePianoVoice();

    //High atmospheric synth
    FDspOscillator AtmosphereOscillator;
    FDspOscillator AtmosphereDetunedOscillator;
    FDspOscillator AtmosphereModulationLFO;

    float CurrentAtmosFrequency;
    float AtmosEnvelope;
    float AtmosPeakAmplitude;
    float AtmosAttackIncrement;
    float AtmosDecayCoefficient;
    bool bAtmosAttacking;
    int32 SamplesUntilNextAtmos;

    float SelectRandomAtmosFrequency();
    void TriggerAtmosNote();
    float GenerateAtmosVoice();

};