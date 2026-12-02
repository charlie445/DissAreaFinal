// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RainSynthComponent.h"
#include "RainDSPActor.generated.h"

UCLASS(Blueprintable, BlueprintType)
class DISSAREA_API ARainDSPActor : public AActor
{
    GENERATED_BODY()

public:
    ARainDSPActor();

protected:
    virtual void BeginPlay() override;

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    URainSynthComponent* RainSynth;

    //Expose Rain Variables
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DSP Rain", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float RainIntensity = 0.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DSP Rain", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float WindLevel = 0.20f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DSP Rain|Droplets", meta = (ClampMin = "0.0", ClampMax = "0.01"))
    float SmallDropRate = 0.0008f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DSP Rain|Droplets", meta = (ClampMin = "0.0", ClampMax = "0.01"))
    float MedDropRate = 0.00035f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DSP Rain|Droplets", meta = (ClampMin = "0.0", ClampMax = "0.01"))
    float BigDropRate = 0.00008f;
};