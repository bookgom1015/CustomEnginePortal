// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../PortalTypes.h"
#include "PortalPathComponent.generated.h"

class UNiagaraSystem;
class NiagaraComponent;
class AReflectionCube;
class USoundBase;
class USoundAttenuation;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class CUSTOMENGINEPORTAL_API UPortalPathComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UPortalPathComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
	FORCEINLINE const TArray<FPortalPathSegment>& GetSegments() const { return Segments; }			

	FORCEINLINE void SetStartPoint(const FVector& InStartPoint) { StartPoint = InStartPoint; }

	FORCEINLINE TWeakObjectPtr<AActor> GetHitActor() const { return HitActor; }

private:
	void UpdateSegments();
	void UpdateStartAndEndPointSegmentInstances();
	void UpdateSegmentInstances();
	void UpdateNiagaraVariables(FPortalPathSegmentInstance& SegmentInstance, const FPortalPathSegment& Segment);
	void UpdateReflectionCubes();

	void ArrangeSegments(
		const UWorld* const World, 
		FVector StartPoint, 
		FVector EndPoint, 
		FVector ForwardVector, 
		FVector UpVector,
		uint32 Level,
		const AActor* const IgnoredActor = nullptr);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Niagara")
	UNiagaraSystem* SegmentNiagaraSystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Niagara")
	UNiagaraSystem* StartPointNiagaraSystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Niagara")
	UNiagaraSystem* EndPointNiagaraSystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Path")
	float TraceStep = 10000.0f;

	UPROPERTY(EditAnywhere, Category = "Path")
	uint32 MaxRecursionLevel = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Path")
	bool bIsLaser = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Path")
	TWeakObjectPtr<AActor> HitActor;
	
private:
	TArray<FPortalPathSegment> Segments;
	TArray<FPortalPathSegmentInstance> SegmentInstances;

	FPortalPathSegmentInstance StartPointSegmentInstance;
	FPortalPathSegmentInstance EndPointSegmentInstance;

	TArray<TWeakObjectPtr<AReflectionCube>> ActiveReflectionCubes;
	TArray<TWeakObjectPtr<AReflectionCube>> NewReflectionCubes;

	UPROPERTY(EditAnywhere, Category = "Sound")
	TObjectPtr<USoundBase> SegmentSound;

	UPROPERTY(EditAnywhere, Category = "Sound")
	TObjectPtr<USoundBase> StartPointSound;

	UPROPERTY(EditAnywhere, Category = "Sound")
	TObjectPtr<USoundBase> EndPointSound;

	UPROPERTY(EditAnywhere, Category = "Sound")
	TObjectPtr<USoundAttenuation> SegmentSoundAttenuation;

	FVector StartPoint;
};
