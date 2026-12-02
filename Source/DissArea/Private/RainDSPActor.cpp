// Fill out your copyright notice in the Description page of Project Settings.


#include "RainDSPActor.h"

// Sets default values
ARainDSPActor::ARainDSPActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	RainSynth = CreateDefaultSubobject<URainSynthComponent>(TEXT("RainSynth"));
	RootComponent = RainSynth;

    RainSynth->bAutoActivate = true;

}

// Called when the game starts or when spawned
void ARainDSPActor::BeginPlay()
{
    Super::BeginPlay();

    if (RainSynth)
    {
        RainSynth->SetRainIntensity(RainIntensity);
        RainSynth->SetWindLevel(WindLevel);
        RainSynth->SetDropRates(SmallDropRate, MedDropRate, BigDropRate);

        RainSynth->SetVolumeMultiplier(1.0f);
        RainSynth->Start();

        UE_LOG(LogTemp, Warning, TEXT("DSP Rain Synth Started"));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("RAINSYNTH IS NULL"));
    }
}

