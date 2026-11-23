// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HardLightBridgeEmitter.generated.h"

class UBoxComponent;
class UPortalPathComponent;

UCLASS()
class CUSTOMENGINEPORTAL_API AHardLightBridgeEmitter : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AHardLightBridgeEmitter();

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge")
	float BridgeWidth = 125.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge")
	float BridgeThickness = 5.f;

private:
	TArray<TObjectPtr<UBoxComponent>> BridgeCollisionBoxes;
};
