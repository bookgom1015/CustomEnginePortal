// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TriggerActor.h"
#include "PedestalButton.generated.h"

class UAudioComponent;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API APedestalButton : public ATriggerActor
{
	GENERATED_BODY()

public:
	APedestalButton();

public:
	virtual void Tick(float DeltaTime) override;
	
public:
	void PressButton();

private:
	void AnimateButtonPress(float DeltaTime);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> ButtonFrameMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> ButtonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAudioComponent> AudioComponent;
};
