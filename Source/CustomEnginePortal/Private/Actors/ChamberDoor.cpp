// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/ChamberDoor.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"

AChamberDoor::AChamberDoor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	DoorFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorFrameMesh"));
	RootComponent = DoorFrameMesh;

	DoorLeftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorLeftMesh"));
	DoorLeftMesh->SetupAttachment(DoorFrameMesh);

	DoorRightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorRightMesh"));
	DoorRightMesh->SetupAttachment(DoorFrameMesh);

	DoorAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("DoorAudioComponent"));
	DoorAudioComponent->SetupAttachment(DoorFrameMesh);
	DoorAudioComponent->SetAutoActivate(false); // Don't play sound on start
}

void AChamberDoor::BeginPlay()
{
	Super::BeginPlay();
}

void AChamberDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsOpen)
	{
		OpenDoor(DeltaTime);
	}
	else
	{
		CloseDoor(DeltaTime);
	}
}

void AChamberDoor::Interact()
{
	bIsOpen = !bIsOpen;
}

void AChamberDoor::OpenDoor(float DeltaTime)
{
	const auto RightVector = FVector::RightVector;
	const auto LeftVector = -RightVector;

	const auto RightDoorTargetLocation = RightVector * OpenDistance;
	const auto LeftDoorTargetLocation = LeftVector * OpenDistance;

	const auto TargetRightDoorLocation = FMath::Lerp(DoorRightMesh->GetRelativeLocation(), RightDoorTargetLocation, DeltaTime * OpenSpeed);
	DoorRightMesh->SetRelativeLocation(TargetRightDoorLocation);

	const auto TargetLeftDoorLocation = FMath::Lerp(DoorLeftMesh->GetRelativeLocation(), LeftDoorTargetLocation, DeltaTime * OpenSpeed);
	DoorLeftMesh->SetRelativeLocation(TargetLeftDoorLocation);

	if (DoorAudioComponent && !DoorAudioComponent->IsPlaying())
	{
		if (DoorAudioComponent->IsPlaying())
		{
			DoorAudioComponent->Stop();
		}

		DoorAudioComponent->Play();
	}
}

void AChamberDoor::CloseDoor(float DeltaTime)
{
	const auto RightVector = FVector::RightVector;
	const auto LeftVector = -RightVector;

	const auto RightDoorTargetLocation = FVector::ZeroVector;
	const auto LeftDoorTargetLocation = FVector::ZeroVector;

	const auto TargetRightDoorLocation = FMath::Lerp(DoorRightMesh->GetRelativeLocation(), RightDoorTargetLocation, DeltaTime * OpenSpeed);
	DoorRightMesh->SetRelativeLocation(TargetRightDoorLocation);

	const auto TargetLeftDoorLocation = FMath::Lerp(DoorLeftMesh->GetRelativeLocation(), LeftDoorTargetLocation, DeltaTime * OpenSpeed);
	DoorLeftMesh->SetRelativeLocation(TargetLeftDoorLocation);

	if (DoorAudioComponent)
	{
		if (DoorAudioComponent->IsPlaying())
		{
			DoorAudioComponent->Stop();
		}

		DoorAudioComponent->Play();
	}
}