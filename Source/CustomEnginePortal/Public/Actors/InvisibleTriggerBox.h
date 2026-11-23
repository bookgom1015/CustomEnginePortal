// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TriggerActor.h"
#include "InvisibleTriggerBox.generated.h"

class UBoxComponent;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API AInvisibleTriggerBox : public ATriggerActor
{
	GENERATED_BODY()
	
public:
	AInvisibleTriggerBox();

public:
	void BeginPlay() override;

public:
	UFUNCTION()
	void OnTriggerBoxBeginOverlap(	
		UPrimitiveComponent* OverlappedComponent, 
		AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, 
		int32 OtherBodyIndex, 
		bool bFromSweep, 
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnTriggerBoxEndOverlap(
		UPrimitiveComponent* OverlappedComponent, 
		AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, 
		int32 OtherBodyIndex);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> EditorMesh;
};
