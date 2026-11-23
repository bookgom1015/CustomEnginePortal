// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnergyCore.generated.h"

class USphereComponent;
class UNiagaraSystem;

UCLASS()
class CUSTOMENGINEPORTAL_API AEnergyCore : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AEnergyCore();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	UFUNCTION()
	void OnTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

public:
	void MoveForward(float DeltaTime);

	void PlayHitEffect(FVector Offset);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Mesh")
	TObjectPtr<USphereComponent> SphereComponent;

	UPROPERTY(EditAnywhere, Category = "Niagara")
	UNiagaraSystem* HitEffect;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float MoveSpeed = 300.f;
};
