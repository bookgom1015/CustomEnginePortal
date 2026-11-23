// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TriggerActor.h"
#include "LaserReceiver.generated.h"

class UBoxComponent;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API ALaserReceiver : public ATriggerActor
{
	GENERATED_BODY()
	
public:
	ALaserReceiver();

public:
	virtual void Tick(float DeltaTime) override;

public:
	void Activate();
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
	TObjectPtr<UBoxComponent> TriggerComponent;

private:
	bool bIsActivatedCurrentFrame = false;
	bool bIsActivated = false;
};
