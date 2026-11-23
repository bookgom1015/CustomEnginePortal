// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TriggerActor.h"
#include "SuperCollidingButton.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API ASuperCollidingButton : public ATriggerActor
{
	GENERATED_BODY()

public:
	ASuperCollidingButton();

public:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

public:
	UFUNCTION()
	void OnButtonCollisionBeginOverlap(
		UPrimitiveComponent* OverlappedComponent, 
		AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, 
		int32 OtherBodyIndex, 
		bool bFromSweep, 
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnButtonCollisionEndOverlap(
		UPrimitiveComponent* OverlappedComponent, 
		AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, 
		int32 OtherBodyIndex);

private:
	bool CanActivateButton(const AActor* const Actor, const UPrimitiveComponent* const Component) const;

	void RefreshButtonState();
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> ButtonFrameMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> ButtonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	TObjectPtr<UBoxComponent> ButtonCollision;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button")
	float ButtonAnimationSpeed = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button")
	float ButtonPressDepth = 10.f;

private:
	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<const AActor>> OverlappingActors;

	FVector ReleasedLocation;
	FVector PressedLocation;

	bool bIsPressed = false;
};
