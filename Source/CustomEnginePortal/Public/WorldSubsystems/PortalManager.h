// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "../PortalTypes.h"
#include "PortalManager.generated.h"

class APortal;
class APortalPlayer;
class APortalPhysicsActor;
class UPortalPhysicsHandleComponent;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API UPortalManager : public UTickableWorldSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;

	virtual TStatId GetStatId() const override;

public:
	APortal* GetPortal(const APortalPlayer* const Owner, EPortalSlot Slot) const;
	APortal* GetPairedPortal(const APortal* const Portal) const;

	AActor* GetSurfaceActorForPortal(const APortal* const Portal) const;

	bool GetGrabbedObjectInfo(
		const UPrimitiveComponent* const GrabbedComponent, 
		FPortalGrabInfo& OutGrabInfo) const;

	bool HasEnoughPortalSurface(
		UWorld* const World,
		FVector& Center,
		const FVector& Normal,
		const FRotator& PortalRotation,
		const FVector2D& PortalHalfSize,
		const APortalPlayer* const PortalOwner,
		EPortalSlot PortalSlot,
		uint8 Depth = 0) const;

	bool TryBuildPortalSpawnTransform(
		APortalPlayer* const PortalOwner,
		TSubclassOf<APortal> PortalClass,
		EPortalSlot PortalSlot,
		const FHitResult& Hit,
		const FRotator& ViewRotation,
		FTransform& OutTransform);

	void UpdateCollisionResponse(const APortal* const Portal, const AActor* const OverlappedActor, bool bOverlapped);

public:
	APortal* PlacePortal(
		APortalPlayer* const Owner,
		const AActor* const SurfaceActor,
		EPortalSlot Slot,
		TSubclassOf<APortal> PortalClass,
		const FTransform& SpawnTransform);
	void ClearPortals(const APortalPlayer* const Owner);
	void RemovePortal(const APortal* const Portal);

	void NotifyPortalOwnerDestroyed(const APortalPlayer* const Owner);

	void RegisterGrabbedObject(
		UPrimitiveComponent* const GrabbedComponent,
		UPortalPhysicsHandleComponent* const Handle,
		APortalPlayer* const Grabber);
	void UnregisterGrabbedObject(UPrimitiveComponent* const GrabbedComponent);

	void RegisterPortalPlayer(APortalPlayer* const NewPlayer);
	void UnregisterPortalPlayer(APortalPlayer* const DestroyedPlayer);

	void RegisterPhysicsActor(APortalPhysicsActor* const PhysicsActor);
	void UnregisterPhysicsActor(APortalPhysicsActor* const PhysicsActor);

	void PrepareTeleport(const APortal* const SourcePortal, const AActor* const OverlappedActor);

private:
	void RelinkPair(FPortalPair& Pair);
	void CleanupInvalidPairs();

	void ModifySurfaceMaterialParameters(const APortal* const Portal, const AActor* const SurfaceActor);
	void ClearSurfaceMaterialParameters(const APortal* const Portal, const AActor* const SurfaceActor);

private:
	TMap<TWeakObjectPtr<const APortalPlayer>, FPortalPair> PortalPairsByOwner;
	
	TMap<TWeakObjectPtr<const APortal>, TWeakObjectPtr<const AActor>> PortalSurfaceActors;
	
	TMap<TWeakObjectPtr<const UPrimitiveComponent>, FPortalGrabInfo> GrabbedMap;
	
	TMap<TWeakObjectPtr<const APortal>, TWeakObjectPtr<const AActor>> SurfaceActorsWithModifiedMaterials;
	
	TMap<TPair<TWeakObjectPtr<const APortal>, TWeakObjectPtr<const AActor>>, TWeakObjectPtr<const AActor>> ActorsInsidePortal;
	
	TArray<TWeakObjectPtr<APortalPhysicsActor>> PhysicsActors;
	
	TArray<TWeakObjectPtr<APortalPlayer>> PortalPlayers;
};
