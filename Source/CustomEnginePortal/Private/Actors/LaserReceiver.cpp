// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/LaserReceiver.h"
#include "Actors/InteractableActor.h"
#include "Components/BoxComponent.h"

ALaserReceiver::ALaserReceiver()
{
	PrimaryActorTick.bCanEverTick = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;

	TriggerComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerComponent"));
	TriggerComponent->SetupAttachment(RootComponent);
}

void ALaserReceiver::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsActivatedCurrentFrame)
	{
		// 비활성 -> 활성 전환 순간
		if (!bIsActivated)
		{
			bIsActivated = true;

			if (TargetActor.IsValid())
			{
				TargetActor->Interact();
			}
		}
	}
	else
	{
		// 활성 -> 비활성 전환 순간
		if (bIsActivated)
		{
			bIsActivated = false;

			if (TargetActor.IsValid())
			{
				TargetActor->Interact();
			}
		}
	}

	// 다음 프레임을 위해 초기화
	bIsActivatedCurrentFrame = false;
}

void ALaserReceiver::Activate()
{
	bIsActivatedCurrentFrame = true;
}