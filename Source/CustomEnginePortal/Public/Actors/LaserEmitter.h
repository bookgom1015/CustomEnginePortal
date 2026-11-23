// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../PortalTypes.h"
#include "LaserEmitter.generated.h"

class UNiagaraSystem;
class UPortalPathComponent;

UCLASS()
class CUSTOMENGINEPORTAL_API ALaserEmitter : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ALaserEmitter();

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
};
