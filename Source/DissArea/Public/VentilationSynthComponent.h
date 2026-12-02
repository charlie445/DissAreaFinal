#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "DSP/DspOscillator.h"
#include "DSP/DspRandomWalk.h"
#include "DSP/DspParameterSmoother.h"
#include "VentilationSynthComponent.generated.h"

UCLASS(ClassGroup = Synth, BlueprintType, meta = (BlueprintSpawnableComponent))
class DISSAREA_API UVentilationSynthComponent : public USynthComponent
{
    GENERATED_BODY()

public:
    UVentilationSynthComponent(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category = "Ventilation DSP") void SetAirflowLevel(float Value);

protected:
    virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
    // Slow modulation source for pressure / airflow movement
    FDspOscillator AirflowLFO;

    //Detuned oscillators used to create rotating machinery
    FDspOscillator TurbineOscillatorA;
    FDspOscillator TurbineOscillatorB;
    FDspOscillator TurbineHarmonic;

    //Base operating frequency of the machinery
    float TurbineFrequency;

    //Generates the tonal rotating machinery layer
    float GenerateTurbineLayer();

    // Stochastic modulation used to stop the airflow being perfectly periodic
    FDspRandomWalk TurbulenceWalk;

    //Bounded stochastic variation of turbine speed
    FDspRandomWalk TurbineSpeedWalk;
    int32 TurbineSpeedCounter;
    int32 TurbineSpeedUpdateInterval;
    float CurrentTurbineSpeedOffset;

    // Smoothed high-level airflow control
    FDspParameterSmoother AirflowLevelSmoother;

    float AirflowLevel;

    // Recursive filter states
    float SlowNoiseState;
    float FastNoiseState;

    // Random-walk control timing
    int32 TurbulenceCounter;
    int32 TurbulenceUpdateInterval;
    float CurrentTurbulence;

    float GenerateAirflowLayer(float LfoValue);
};