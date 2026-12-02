// Fill out your copyright notice in the Description page of Project Settings.


#include "RainAudioActor.h"

// Sets default values
ARainAudioActor::ARainAudioActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	RainAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("RainAudio"));
	RootComponent = RainAudio;

	RainAudio->bAutoActivate = true;
}

// Called when the game starts or when spawned
void ARainAudioActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (RainAudio)
	{
		RainAudio->Play();
	}
}



