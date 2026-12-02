#pragma once

#include "CoreMinimal.h"


/*Sample-by-sample sine oscillator using phase accumulation.
This is a plain C++ DSP class and is independent of UObject,
Blueprint and Actor functionality.*/

class DISSAREA_API FDspOscillator
{
public:
    FDspOscillator();

  
    //Configures the oscillator for a given sample rate.
    //The phase is reset when initialised.
     
    void Initialise(float InSampleRate);

    
    //Sets the oscillator frequency in Hertz.
    
    void SetFrequency(float InFrequencyHz);

    
    //Generates one sine-wave sample in the range [-1, 1].
    
    float GenerateSample();

    
    //Resets the oscillator phase in radians.
   
    void ResetPhase(double InPhaseRadians = 0.0);

    float GetFrequency() const;
    float GetSampleRate() const;

private:
    void UpdatePhaseIncrement();

    float SampleRate;
    float FrequencyHz;

    double Phase;
    double PhaseIncrement;
};