// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PortalPhysicsHandleComponent.h"
#include "Actors/Portal.h"
#include "Actors/PortalPhysicsActor.h"
#include "Characters/PortalPlayer.h"
#include "WorldSubsystems/PortalManager.h"

void UPortalPhysicsHandleComponent::SetTargetPortal(const APortal* const NewTargetPortal)
{
	TargetPortal = NewTargetPortal;
}

void UPortalPhysicsHandleComponent::ResetTargetPortal()
{
	TargetPortal = nullptr;
}

void UPortalPhysicsHandleComponent::ToggleTargetPortal(const APortal* const NewTargetPortal)
{
	TargetPortal = (TargetPortal == NewTargetPortal) ? nullptr : NewTargetPortal;
}

bool UPortalPhysicsHandleComponent::GetTargetLocationAndRotation(
	const AController* const OwnerController, 
	FVector& OutLocation, 
	FRotator& OutRotation) const
{
	if (!IsValid(OwnerController)) return false;

	FVector ViewLocation;
	FRotator ViewRotation;
	//OwningController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	ViewLocation = OwnerController->GetPawn()->GetActorLocation();
	ViewRotation = OwnerController->GetControlRotation();

	OutLocation = ViewLocation + ViewRotation.Vector() * HoldDistance;
	OutRotation = ViewRotation;

	if (TargetPortal.IsValid()) 
	{
		OutLocation = TargetPortal->TransformLocationToLinkedPortal(OutLocation);
		OutRotation = TargetPortal->TransformRotationToLinkedPortal(OutRotation);
	}

	return true;
}

void UPortalPhysicsHandleComponent::GrabTarget(
	UPrimitiveComponent* Component,
	FName InBoneName,
	FVector GrabLocation,
	FRotator GrabRotation,
	APortalPlayer* const Grabber,
	APortal* const Portal)
{
	SetTargetPortal(Portal);

	GrabComponentAtLocationWithRotation
	(
		Component,
		InBoneName,
		GrabLocation,
		GrabRotation
	);

	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
		PortalManager->RegisterGrabbedObject(Component, this, Grabber);

	if (const auto PhysicsActor = Cast<APortalPhysicsActor>(Component->GetOwner()))
		PhysicsActor->SetIsGrabbed(true);
}

void UPortalPhysicsHandleComponent::ReleaseTarget()
{
	const auto HeldComponent = GetGrabbedComponent();
	if (!HeldComponent) return;

	ReleaseComponent();
	ResetTargetPortal();

	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
		PortalManager->UnregisterGrabbedObject(HeldComponent);

	if (const auto PhysicsActor = Cast<APortalPhysicsActor>(HeldComponent->GetOwner()))
		PhysicsActor->SetIsGrabbed(false);
}

void UPortalPhysicsHandleComponent::ReGrabTarget(const FVector& TargetLocation, const FRotator& TargetRotation)
{
	const auto HeldComponent = GetGrabbedComponent();
	if (!HeldComponent) return;

	ReleaseComponent();

	HeldComponent->GetOwner()->SetActorLocationAndRotation
	(
		TargetLocation,
		TargetRotation,
		false,
		nullptr,
		ETeleportType::TeleportPhysics
	);

	SetTargetLocationAndRotation(TargetLocation, TargetRotation);

	GrabComponentAtLocationWithRotation
	(
		HeldComponent,
		NAME_None,
		TargetLocation,
		TargetRotation
	);
}

void UPortalPhysicsHandleComponent::UpdateTargetLocationAndRotation(float DeltaTime)
{
	const auto HeldComponent = GetGrabbedComponent();
	if (!HeldComponent) return;


	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
	{
		FPortalGrabInfo GrabInfo;
		if (PortalManager->GetGrabbedObjectInfo(HeldComponent, GrabInfo)) 
		{
			const auto Controller = GrabInfo.Grabber->GetController();

			FVector TargetLocation;
			FRotator TargetRotation;
			if (!GetTargetLocationAndRotation(Controller, TargetLocation, TargetRotation)) return;

			const auto CurrentLocation = HeldComponent->GetComponentLocation();
			const auto ErrorDistance = FVector::Dist(CurrentLocation, TargetLocation);

			if (ErrorDistance > MaxGrabErrorDistance)
			{
				GrabBlockedTime += DeltaTime;

				if (GrabBlockedTime >= BlockedDropDelay) {
					ReleaseTarget();
					return;
				}
			}
			else
			{
				GrabBlockedTime = 0.f;
			}

			SetTargetLocationAndRotation(TargetLocation, TargetRotation);
		}
	}
}