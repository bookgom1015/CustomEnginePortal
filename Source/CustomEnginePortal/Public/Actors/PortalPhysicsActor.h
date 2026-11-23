// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PortalPhysicsActor.generated.h"

class APortal;
class UMaterialInstanceDynamic;
class UNiagaraComponent;

UCLASS()
class CUSTOMENGINEPORTAL_API APortalPhysicsActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	APortalPhysicsActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	UFUNCTION()
	void OnMeshHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit);

public:
	FORCEINLINE bool IsGrabbed() const;
	FORCEINLINE void SetIsGrabbed(bool bNewIsGrabbed);

	FORCEINLINE bool CanGrab() const;

	FORCEINLINE UStaticMeshComponent* GetStaticMeshComponent() const;

public:
	void UpdateCloneMeshComponent();

	void StartFizzle();

	void SetTargetPortal(APortal* const NewTargetPortal);
	void ResetTargetPortal(APortal* const NewTargetPortal);

private:
	void InitializeMaterials();

	void Fizzle(float DeltaTime);

	void LimitPhysicsVelocity();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> CloneMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Niagara")
	TObjectPtr<UNiagaraComponent> DissolveEffectNiagaraComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	float MaxLinearVelocity = 2000.f;

private:
	UPROPERTY()
	TWeakObjectPtr<APortal> TargetPortal;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	bool bIsGrabbed = false;
	bool bCanGrab = true;

	bool bIsFizzling = false;
	float FizzleSpeed = 0.4f;
	float FizzleAlpha;

	FVector LastVelocity;
	FVector LastAngularVelocity;
};

#ifdef CPP
#include "PortalPhysicsActor.inl"
#endif