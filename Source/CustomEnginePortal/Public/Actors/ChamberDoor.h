// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/InteractableActor.h"
#include "ChamberDoor.generated.h"

class UAudioComponent;
class USoundBase;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API AChamberDoor : public AInteractableActor
{
	GENERATED_BODY()
		
public:
	AChamberDoor();

public:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

public:
	virtual void Interact() override;

private:
	void OpenDoor(float DeltaTime);
	void CloseDoor(float DeltaTime);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> DoorFrameMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> DoorLeftMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> DoorRightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAudioComponent> DoorAudioComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float OpenDistance = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float OpenSpeed = 2.0f;

private:
	bool bIsOpen = false;
};
