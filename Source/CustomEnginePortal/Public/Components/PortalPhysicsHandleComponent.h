// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "PortalPhysicsHandleComponent.generated.h"

class APortal;
class APortalPlayer;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API UPortalPhysicsHandleComponent : public UPhysicsHandleComponent
{
	GENERATED_BODY()
	
public:
	void SetTargetPortal(const APortal* const NewTargetPortal);
	void ResetTargetPortal();
	void ToggleTargetPortal(const APortal* const NewTargetPortal);

	bool GetTargetLocationAndRotation(
		const AController* const OwnerController,
		FVector& OutLocation,
		FRotator& OutRotation) const;

	void GrabTarget(
		UPrimitiveComponent* Component,
		FName InBoneName,
		FVector GrabLocation,
		FRotator GrabRotation,
		APortalPlayer* const Grabber,
		APortal* const Portal);
	void ReleaseTarget();
	void ReGrabTarget(const FVector& TargetLocation, const FRotator& TargetRotation);

	void UpdateTargetLocationAndRotation(float DeltaTime);

public:
	FORCEINLINE bool IsGrabbing() const;

	FORCEINLINE float GetGrabDistance() const;

	FORCEINLINE float GetMaxLiftMass() const;

	FORCEINLINE float GetTraceRadius() const;
	
private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Controller", meta = (AllowPrivateAccess = "true"))
	TWeakObjectPtr<AController> OwningController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal", meta = (AllowPrivateAccess = "true"))
	TWeakObjectPtr<const APortal> TargetPortal;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float GrabDistance = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float HoldDistance = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float MaxLiftMass = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float TraceRadius = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float MaxGrabErrorDistance = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float BlockedDropDelay = 0.15f;

private:
	float GrabBlockedTime = 0.f;
};

#ifdef CPP
#include "PortalPhysicsHandleComponent.inl"
#endif