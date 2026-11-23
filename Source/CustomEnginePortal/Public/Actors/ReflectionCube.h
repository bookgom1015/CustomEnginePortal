// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/PortalPhysicsActor.h"
#include "ReflectionCube.generated.h"

class UNiagaraComponent;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API AReflectionCube : public APortalPhysicsActor
{
	GENERATED_BODY()	

public:
	AReflectionCube();

public:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

public:
	void ActivateEmissionEffect();
	void DeactivateEmissionEffect();

	FVector GetEmitterLocation() const;
	FVector GetEmitterForwardVector() const;
	FVector GetEmitterUpVector() const;
	
protected:
	UPROPERTY(VisibleAnywhere, Category = "Niagara")
	TObjectPtr<UNiagaraComponent> EmissionEffectNiagaraComponent;	

	UPROPERTY(VisibleAnywhere, Category = "Emitter")
	TObjectPtr<USceneComponent> EmitterLocation;

private:
	bool bActivateEmissionEffect = false;
};
