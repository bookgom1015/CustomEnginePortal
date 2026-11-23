// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../PortalTypes.h"
#include "GravityTunnel.generated.h"

class UPortalPathComponent;

UCLASS()
class CUSTOMENGINEPORTAL_API AGravityTunnel : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AGravityTunnel();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UPortalPathComponent> PortalPathComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	TObjectPtr<USceneComponent> EmitterLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnel")
	float TunnelRadius = 125.f;

	UPROPERTY(EditAnywhere, Category = "Tunnel")
	float ForwardAcceleration = 100.f;

	UPROPERTY(EditAnywhere, Category = "Excursion Tunnel")
	float MaxForwardSpeed = 100.f;

	UPROPERTY(EditAnywhere, Category = "Tunnel")
	float CenteringStrength = 10.f;

	UPROPERTY(EditAnywhere, Category = "Tunnel")
	float CenteringDamping = 5.f;

private:
	UPROPERTY(Transient)
	TArray<FExcursionActor> ExcursionOverlappedActors;
};
