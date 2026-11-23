// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/SuperCollidingButton.h"
#include "Actors/InteractableActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "../PortalTypes.h"

ASuperCollidingButton::ASuperCollidingButton()
{
	ButtonFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonFrameMesh"));
	RootComponent = ButtonFrameMesh;

	ButtonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonMesh"));
	ButtonMesh->SetupAttachment(ButtonFrameMesh);

	ButtonCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ButtonCollision"));
	ButtonCollision->SetupAttachment(ButtonFrameMesh);
	ButtonCollision->SetCollisionProfileName(TEXT("InteractableVolume"));
}

void ASuperCollidingButton::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(ButtonCollision))
	{
		ButtonCollision->OnComponentBeginOverlap.AddDynamic(this, &ASuperCollidingButton::OnButtonCollisionBeginOverlap);
		ButtonCollision->OnComponentEndOverlap.AddDynamic(this, &ASuperCollidingButton::OnButtonCollisionEndOverlap);
	}	

	if (IsValid(ButtonMesh))
	{ 
		ReleasedLocation = ButtonMesh->GetRelativeLocation();
		PressedLocation = ReleasedLocation - FVector(0.0f, 0.0f, ButtonPressDepth);
	}	
}

void ASuperCollidingButton::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (IsValid(ButtonMesh))
	{
		const FVector TargetLocation = bIsPressed ? PressedLocation : ReleasedLocation;

		const FVector NewLocation = FMath::VInterpTo
		(
			ButtonMesh->GetRelativeLocation(),
			TargetLocation,
			DeltaTime,
			ButtonAnimationSpeed
		);

		ButtonMesh->SetRelativeLocation(NewLocation);
	}
}

void ASuperCollidingButton::OnButtonCollisionBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor) || !IsValid(OtherComp))
	{
		return;
	}

	if (!CanActivateButton(OtherActor, OtherComp))
	{
		return;
	}

	OverlappingActors.Add(OtherActor);
	RefreshButtonState();
}
void ASuperCollidingButton::OnButtonCollisionEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (!IsValid(OtherActor))
	{
		return;
	}

	OverlappingActors.Remove(OtherActor);
	RefreshButtonState();
}

bool ASuperCollidingButton::CanActivateButton(const AActor* const Actor, const UPrimitiveComponent* const Component) const
{
	return Actor->ActorHasTag(BUTTON_ACTIVATOR_TAG);
}

void ASuperCollidingButton::RefreshButtonState()
{
	for (auto Iter = OverlappingActors.CreateIterator(); Iter; ++Iter)
	{
		if (!Iter->IsValid())
		{
			Iter.RemoveCurrent();
		}
	}

	const bool bShouldBePressed = !OverlappingActors.IsEmpty();

	if (bIsPressed == bShouldBePressed)
	{
		return;
	}

	bIsPressed = bShouldBePressed;

	if (TargetActor.IsValid())
	{
		if (bIsPressed)
		{
			TargetActor->Interact();
		}
		else
		{
			TargetActor->Interact();
		}
	}
}
