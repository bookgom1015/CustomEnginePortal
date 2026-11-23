// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "../PortalTypes.h"
#include "PortalPlayer.generated.h"

class APortal;
class UPortalPhysicsHandleComponent;

UCLASS()
class CUSTOMENGINEPORTAL_API APortalPlayer : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	APortalPlayer();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	FORCEINLINE void StartPortalUprightCorrection();

public:
	FMatrix GetCustomProjectionMatrix() const;

	FVector GetCameraLocation() const;

public:
	void Move(const FVector2D& InputValue);
	void Look(const FVector2D& InputValue);

	void PlacePrimaryPortal();
	void PlaceSecondaryPortal();

	void StartJump();
	void StopJump();

	void Grab();
	void ReleaseGrab();
	void ReGrab(const APortal* const TargetPortal);

	bool GetTraceHit(FHitResult& OutHit, FVector Start, FVector End, APortal* Portal) const;

	bool IsGrabbing() const;
	UPrimitiveComponent* GetGrabbedComponent() const;

	void UpdatePhysicsHandleTarget(float DeltaTime);

private:
	void PlacePortal(EPortalSlot PortalSlot);

	void TryGrab(FVector Start, FVector End, APortal* TargetPortal);

	void CorrectPortalUpright(float DeltaTime);

	void LimitMoveComponentVelocity();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<class USceneComponent> CameraPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<class USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<class UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
	TSubclassOf<APortal> PortalClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
	float UprightInterpSpeed = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal | Placement")
	float PlacingPortalCooldown = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal | Placement")
	float MaxPortalPlacementDistance = 10000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal | Placement")
	float PortalPlacementTraceRadius = 10.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<UPortalPhysicsHandleComponent> PortalPhysicsHandle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	float MaxLinearVelocity = 2000.f;

private:
	bool bIsPlacingPrimaryPortal = false;
	bool bIsPlacingSecondaryPortal = false;

	bool bCorrectingPortalRotation = false;

	float ElapsedTimeSinceLastPortalPlacement = 0.f;
};

#ifdef CPP
#include "PortalPlayer.inl"
#endif