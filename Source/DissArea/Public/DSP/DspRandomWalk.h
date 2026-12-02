#pragma once

#include "CoreMinimal.h"

//Random Walk Generator
//Makes slow evolving stochastic values for proecedural modulation

class DISSAREA_API FDspRandomWalk
{
public:
	FDspRandomWalk();

	void Initialise(float InMin, float InMax, float InStepSize);

	void Reset(float InitialValue);

	float Process();

	float GetCurrentValue() const;

private:
	float Minimum;
	float Maximum;
	float StepSize;
	float CurrentValue;
};