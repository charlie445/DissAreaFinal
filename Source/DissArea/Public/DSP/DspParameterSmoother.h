#pragma once

#include "CoreMinimal.h"

//First order exponential smoother
//Used to prevent param changes from causing clicks 

class DISSAREA_API FDspParameterSmoother
{
public:
	FDspParameterSmoother();

	//Configs the smoother.
	//Audio sample rate in Hz and Smoothing time in seconds
	void Initialise(
		float InSampleRate,
		float InSmoothingTimeSeconds
	);

	//Set both current and target value
	void Reset(float InitialValue);

	//Change destination value without changing current value
	void SetTarget(float NewTarget);

	//Process one sample and return the smoothed value
	float Process();

	float GetCurrentValue() const;
	float GetTargetValue() const;

private:
	void UpdateCoefficient();

	float SampleRate;
	float SmoothingTimeSeconds;

	float CurrentValue;
	float TargetValue;

	float Coefficient;
};
