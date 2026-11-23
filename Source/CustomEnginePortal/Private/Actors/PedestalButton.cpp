// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/PedestalButton.h"
#include "Actors/InteractableActor.h"
#include "Components/AudioComponent.h"

APedestalButton::APedestalButton()
{
	PrimaryActorTick.bCanEverTick = true;

	ButtonFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonFrameMesh"));
	ButtonFrameMesh->SetCollisionProfileName(TEXT("InteractableActor"));
	RootComponent = ButtonFrameMesh;

	ButtonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonMesh"));
	ButtonMesh->SetCollisionProfileName(TEXT("NoCollision"));
	ButtonMesh->SetupAttachment(RootComponent);

	AudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AudioComponent"));
	AudioComponent->SetupAttachment(RootComponent);
	AudioComponent->SetAutoActivate(false);
}

void APedestalButton::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void APedestalButton::PressButton()
{
	if (TargetActor.IsValid())
	{
		TargetActor->Interact();

		if (IsValid(AudioComponent))
		{
			if (AudioComponent->IsPlaying())
			{
				AudioComponent->Stop();
			}

			AudioComponent->Play();
		}
	}
}

void APedestalButton::AnimateButtonPress(float DeltaTime)
{

}