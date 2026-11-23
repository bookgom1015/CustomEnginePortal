// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/InteractableActor.h"
#include "CubeDispenser.generated.h"

class APortalPhysicsActor;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API ACubeDispenser : public AInteractableActor
{
	GENERATED_BODY()

public:
	ACubeDispenser();

public:
	virtual void BeginPlay() override;

public:
	virtual void Interact() override;
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> DispenserMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dispenser")
	TObjectPtr<USceneComponent> SpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispenser")
	TSubclassOf<APortalPhysicsActor> CubeClass;

private:
	UPROPERTY(Transient)
	TObjectPtr<APortalPhysicsActor> SpawnedCube;
};
