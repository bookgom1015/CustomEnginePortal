// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../PortalTypes.h"
#include "Portal.generated.h"

class UBoxComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UNiagaraComponent;
class UPortalManager;
class UPortalRenderComponent;
class APortalPlayer;

UCLASS()
class CUSTOMENGINEPORTAL_API APortal : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	APortal();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	UFUNCTION()
	void OnTeleportBoxBeginOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnTeleportBoxEndOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	UFUNCTION()
	void OnApproachDetectionBoxBeginOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnApproachDetectionBoxEndOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);
		
public:
	FORCEINLINE APortalPlayer* GetPortalOwner() const;
	FORCEINLINE EPortalSlot GetPortalSlot() const;

	FORCEINLINE FTransform GetPortalTransform() const;

	FORCEINLINE bool IsLinked() const;
	FORCEINLINE APortal* GetLinkedPortal() const;
	FORCEINLINE void SetLinkedPortal(APortal* const LinkedPortal);

	FORCEINLINE uint32 GetCurrentFrameIndex() const;
	FORCEINLINE uint32 GetPreviousFrameIndex() const;

	FORCEINLINE TSet<TWeakObjectPtr<AActor>> GetInsideTriggerBoxActors() const;
	FORCEINLINE bool IsActorInsideTriggerBox(const AActor* const Actor) const;

public:
	void InitializePortal(APortalPlayer* const InPortalOwner, EPortalSlot InPortalSlot);

	void TeleportActors();

	FVector TransformLocationToLinkedPortal(const FVector& WorldLocation) const;
	FRotator TransformRotationToLinkedPortal(const FRotator& WorldRotation) const;
	FVector TransformDirectionToLinkedPortal(const FVector& WorldDirection) const;

	FVector2D GetPortalHalfSize2D() const;

	bool IsActorInsidePortal(const AActor* const Actor) const;

private:
	void UpdateRenderTargetSize(FIntPoint ViewSize);
	void CreateMaterialInstanceDynamics();

	void UpdateLinkedPortalMaterialParameters();
	void UpdateSceneCapture();

	void TryTeleportActor(AActor* const Actor) const;

	void UpdatePortalMeshPosition();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<USceneComponent> EmptySceneComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UBoxComponent> TeleportBoxComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UBoxComponent> ApproachDetectionBoxComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UBoxComponent> PortalPlane;

	UPROPERTY(VisibleAnywhere, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> PortalMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	UMaterialInterface* PortalMaterialBase;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	UPROPERTY(VisibleAnywhere, Category = "Niagara")
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

	UPROPERTY(VisibleInstanceOnly, Category = "Portal")
	TObjectPtr<APortalPlayer> PortalOwner;

	UPROPERTY(VisibleInstanceOnly, Category = "Portal")
	EPortalSlot PortalSlot = EPortalSlot::Primary;

	UPROPERTY(VisibleInstanceOnly, Category = "Portal")
	TObjectPtr<APortal> LinkedPortal;

	UPROPERTY(EditDefaultsOnly, Category = "Portal")
	float TeleportCooldown = 0.1f;

	UPROPERTY(EditAnywhere, Category = "Portal")
	uint32 MaxRecursion = 0;

	UPROPERTY(EditAnywhere, Category = "Portal")
	float NearPlanePadding = 20.f;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextureRenderTarget2D>> RenderTargets;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PortalMID;

	UPROPERTY(Transient)
	TWeakObjectPtr<APortalPlayer> ApproachingPortalPlayer;

	//UPROPERTY(VisibleAnywhere, Category = "Render")
	//TObjectPtr<UPortalRenderComponent> PortalRenderComponent;

	mutable TMap<TWeakObjectPtr<AActor>, double> LastTeleportTimeByActor;

	TSet<TWeakObjectPtr<AActor>> InsideTriggerBoxActors;

	uint32 FrameCount = 0;
};

#ifdef CPP
#include "Portal.inl"
#endif