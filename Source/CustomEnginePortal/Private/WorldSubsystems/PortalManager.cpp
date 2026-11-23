// Fill out your copyright notice in the Description page of Project Settings.

// https://sketchfab.com/DavidAnd3D/collections/portal-2-free-original-models-14e18fb73ff04eedb08e12b423b270f2

#include "WorldSubsystems/PortalManager.h"
#include "Actors/Portal.h"
#include "Actors/PortalPhysicsActor.h"
#include "Characters/PortalPlayer.h"
#include "Components/PortalPhysicsHandleComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

#include "CollisionDisablerFunctionLibrary.h"

void UPortalManager::Deinitialize()
{
	PortalPairsByOwner.Empty();

	Super::Deinitialize();
}

namespace
{
    static void DisableCollisionFunction(const AActor* Actor, const AActor* SurfaceActor) 
    {
        if (const auto Character = Cast<ACharacter>(Actor)) 
        {
            if (const auto StaticMesh = SurfaceActor->FindComponentByClass<UStaticMeshComponent>()) 
            {
                StaticMesh->IgnoreComponentWhenMoving(Character->GetCapsuleComponent(), true);
                Character->GetCapsuleComponent()->IgnoreComponentWhenMoving(StaticMesh, true);
            }
        }
        else 
        {
            const auto PrimitiveComponent = Actor->GetComponentByClass<UPrimitiveComponent>();
            const auto StaticMesh = SurfaceActor->FindComponentByClass<UStaticMeshComponent>();
            if (PrimitiveComponent && StaticMesh) 
            {
                const auto bIsCollisionDisabled = UCollisionDisablerFunctionLibrary::IsCollisionDisabled
                (
                    PrimitiveComponent,
                    StaticMesh
                );
                if (!bIsCollisionDisabled) 
                {
                    UCollisionDisablerFunctionLibrary::DisableCollision_SingleBodyVsSingleBody
                    (
                        PrimitiveComponent,
                        StaticMesh
                    );
                }
            }
        }
    };

    static void EnableCollisionFunction(const AActor* Actor, const AActor* SurfaceActor) 
    {
        if (const auto Character = Cast<ACharacter>(Actor)) {
            if (const auto StaticMesh = SurfaceActor->FindComponentByClass<UStaticMeshComponent>()) {
                StaticMesh->IgnoreComponentWhenMoving(Character->GetCapsuleComponent(), false);
                Character->GetCapsuleComponent()->IgnoreComponentWhenMoving(StaticMesh, false);
            }
        }
        else {
            const auto PrimitiveComponent = Actor->GetComponentByClass<UPrimitiveComponent>();
            const auto StaticMesh = SurfaceActor->FindComponentByClass<UStaticMeshComponent>();
            const auto bIsCollisionDisabled = UCollisionDisablerFunctionLibrary::IsCollisionDisabled(
                PrimitiveComponent,
                StaticMesh);
            if (PrimitiveComponent && StaticMesh && bIsCollisionDisabled) {
                UCollisionDisablerFunctionLibrary::EnableCollision_SingleBodyVsSingleBody(
                    PrimitiveComponent,
                    StaticMesh
                );
            }
        }
    };
}

void UPortalManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    for (const auto& Pair : PortalPairsByOwner) 
    {
        const auto& Owner = Pair.Key;
        if (!Owner.IsValid()) continue;

        const auto& PrimaryPortal = Pair.Value.Primary;
        const auto& SecondaryPortal = Pair.Value.Secondary;

        if (PrimaryPortal && SecondaryPortal) 
        {
            PrimaryPortal->TeleportActors();
            SecondaryPortal->TeleportActors();
        }
    }

    for (const auto& Pair : ActorsInsidePortal)
    {
        const auto OverlappedActor = Pair.Key.Get<1>().Get();
        const auto Portal = Pair.Key.Get<0>().Get();
        const auto SurfaceActor = Pair.Value.Get();
        if (IsValid(Portal) && IsValid(OverlappedActor) && IsValid(SurfaceActor))
        {
            if (Portal->IsActorInsidePortal(OverlappedActor)) DisableCollisionFunction(OverlappedActor, SurfaceActor);
            else EnableCollisionFunction(OverlappedActor, SurfaceActor);
        }
    }

    for (const auto& Player : PortalPlayers) 
    {
        if (Player.IsValid())
            Player->UpdatePhysicsHandleTarget(DeltaTime);
    }

	for (const auto& PhysicsActor : PhysicsActors)
    {
        if (PhysicsActor.IsValid())
            PhysicsActor->UpdateCloneMeshComponent();
    }
}

TStatId UPortalManager::GetStatId() const
{
	return TStatId();
}

APortal* UPortalManager::GetPortal(const APortalPlayer* const Owner, EPortalSlot Slot) const
{
	if (!Owner) return nullptr;

	const auto Pair = PortalPairsByOwner.Find(Owner);
	if (!Pair) return nullptr;

	return Slot == EPortalSlot::Primary ? Pair->Primary.Get() : Pair->Secondary.Get();
}

APortal* UPortalManager::GetPairedPortal(const APortal* const Portal) const
{
	if (Portal)
	{
		for (const auto& Entry : PortalPairsByOwner)
		{
			const auto& Pair = Entry.Value;

			if (Pair.Primary == Portal) return Pair.Secondary.Get();
			if (Pair.Secondary == Portal) return Pair.Primary.Get();
		}
	}

	return nullptr;
}

AActor* UPortalManager::GetSurfaceActorForPortal(const APortal* const Portal) const
{
	if (!IsValid(Portal)) return nullptr;

	const auto SurfaceActor = PortalSurfaceActors.Find(Portal);
	if (!SurfaceActor || !SurfaceActor->IsValid()) return nullptr;

	return const_cast<AActor*>(SurfaceActor->Get());
}

bool UPortalManager::GetGrabbedObjectInfo(
	const UPrimitiveComponent* const GrabbedComponent,
	FPortalGrabInfo& OutGrabInfo) const
{
	if (!GrabbedMap.Contains(GrabbedComponent)) return false;

	const auto GrabInfo = GrabbedMap.Find(GrabbedComponent);
	OutGrabInfo = *GrabInfo;

	return true;
}

namespace 
{
    constexpr uint8 MaxDepth = 3;

    static FVector ProjectPointOntoPlane(
        const FVector& Point,
        const FVector& PlanePoint,
        const FVector& PlaneNormal)
    {
        const FVector Normal = PlaneNormal.GetSafeNormal();
        const float Distance = FVector::DotProduct(Point - PlanePoint, Normal);

        return Point - Distance * Normal;
    }
}

bool UPortalManager::HasEnoughPortalSurface(
	UWorld* World,
	FVector& Center,
	const FVector& Normal,
	const FRotator& PortalRotation,
	const FVector2D& PortalHalfSize,
    const APortalPlayer* const PortalOwner,
	EPortalSlot PortalSlot,
    uint8 Depth) const
{
    if (!World) return false;

    const auto N = Normal.GetSafeNormal();
    UE_LOG(LogTemp, Log, TEXT("Checking portal surface at %s with normal %s"), *Center.ToString(), *N.ToString());

    const auto Right = PortalRotation.RotateVector(FVector::RightVector);
    const auto Up = PortalRotation.RotateVector(FVector::UpVector);

    constexpr float TraceStartOffset = 25.f;
    constexpr float TraceLength = 1.f;
    constexpr float NormalDotTolerance = 0.97f;
    constexpr float PlaneDistanceTolerance = 5.f;

    TArray<FVector> CheckPoints;
    CheckPoints.Reserve(9);

    // Center
    CheckPoints.Add(Center);

    // Corners
    CheckPoints.Add(Center - Right * PortalHalfSize.X + Up * PortalHalfSize.Y); // Left Top
    CheckPoints.Add(Center + Right * PortalHalfSize.X + Up * PortalHalfSize.Y); // Right Top
    CheckPoints.Add(Center - Right * PortalHalfSize.X - Up * PortalHalfSize.Y); // Left Bottom
    CheckPoints.Add(Center + Right * PortalHalfSize.X - Up * PortalHalfSize.Y); // Right Bottom

    // Edge centers
    CheckPoints.Add(Center + Up * PortalHalfSize.Y);                    // Top
    CheckPoints.Add(Center - Up * PortalHalfSize.Y);                    // Bottom
    CheckPoints.Add(Center - Right * PortalHalfSize.X);                 // Left
    CheckPoints.Add(Center + Right * PortalHalfSize.X);                 // Right

    FCollisionQueryParams Params(SCENE_QUERY_STAT(PortalSurfaceCheck), false);
    if (PortalOwner)
    {
        Params.AddIgnoredActor(PortalOwner);

        if (const auto Portal = GetPortal(PortalOwner, PortalSlot))
            Params.AddIgnoredActor(Portal);
    }

    bool bRetry = false;
    for (const auto& Point : CheckPoints) 
    {
        const auto Start = Center + N * TraceStartOffset;
        const auto End = Point - N * TraceLength;
        //UE_LOG(LogTemp, Log, TEXT("Line trace from %s to %s"), *Start.ToString(), *End.ToString());

        FHitResult Hit;
        const bool bHit = World->LineTraceSingleByChannel
        (
            Hit,
            Start,
            End,
            ECC_GameTraceChannel9 /* PlacePortal */,
            Params
        );

#if ENABLE_DRAW_DEBUG
        DrawDebugLine
        (
            World,
            Start,
            bHit ? Hit.ImpactPoint : End,
            bHit ? FColor::Green : FColor::Red,
            false, 1.f, 0, 2.f
        );
#endif

        if (!bHit) return false;

        const auto HitNormal = Hit.ImpactNormal.GetSafeNormal();

        // 같은 방향의 면인지 확인
        const auto NormalDot = FVector::DotProduct(HitNormal, N);
        if (NormalDot < NormalDotTolerance)
        {
            bRetry = true;
			const auto ProjectedPoint =  ProjectPointOntoPlane(Hit.ImpactPoint, Center, N);
            const auto Offset = ProjectedPoint - Point;
            Center += Offset;
            break;
        }

        // 같은 평면 위에 있는지 확인
        const auto PlaneDistance = FMath::Abs(FVector::DotProduct(Hit.ImpactPoint - Center, N));
        if (PlaneDistance > PlaneDistanceTolerance) 
        {
            bRetry = true;
            const auto ProjectedPoint = ProjectPointOntoPlane(Hit.ImpactPoint, Center, N);
            const auto Offset = ProjectedPoint - Point;
            Center += Offset;
            break;
        }
    }

    if (!bRetry) return true;
    if (Depth >= MaxDepth) return false;

    return HasEnoughPortalSurface(World, Center, Normal, PortalRotation, PortalHalfSize, PortalOwner, PortalSlot, Depth + 1);
}

namespace 
{
    FVector SnapDirectionToCardinalOnPlane(const FVector& DesiredDir, const FVector& PlaneNormal) 
    {
        const FVector N = PlaneNormal.GetSafeNormal();

        TArray<FVector> Candidates;
        const FVector Axes[] = 
        {
            FVector::ForwardVector, -FVector::ForwardVector,
            FVector::RightVector, -FVector::RightVector,
            FVector::UpVector, -FVector::UpVector 
        };

        for (const FVector& Axis : Axes) 
        {
            auto Projected = FVector::VectorPlaneProject(Axis, N);
            if (Projected.Normalize()) Candidates.Add(Projected);
        }

        auto Desired = FVector::VectorPlaneProject(DesiredDir, N);
        if (!Desired.Normalize())
            return Candidates.Num() > 0 ? Candidates[0] : FVector::UpVector;

        float BestDot = -1.f;
        auto BestDir = Candidates.Num() > 0 ? Candidates[0] : Desired;

        for (const auto& Candidate : Candidates) {
            const auto Dot = FVector::DotProduct(Desired, Candidate);
            if (Dot > BestDot) 
            {
                BestDot = Dot;
                BestDir = Candidate;
            }
        }

        return BestDir;
    }
}

bool UPortalManager::TryBuildPortalSpawnTransform(
    APortalPlayer* const PortalOwner,
    TSubclassOf<APortal> PortalClass,
    EPortalSlot PortalSlot,
    const FHitResult& Hit,
    const FRotator& ViewRotation,
    FTransform& OutTransform)
{
    if (!IsValid(PortalOwner) || !IsValid(PortalClass)) return false;

    const auto World = GetWorld();
    if (!IsValid(World)) return false;

    const auto Normal = Hit.ImpactNormal.GetSafeNormal();

    //if (!IsValidPortalSurfaceNormal(Normal)) return false;

    // 임시 CDO에서 포탈 크기 가져오기
    const auto PortalCDO = PortalClass->GetDefaultObject<APortal>();
    if (!PortalCDO) return false;

    const auto HalfSize2D = PortalCDO->GetPortalHalfSize2D();
    const bool bHorizontal = FMath::Abs(FVector::DotProduct(Normal, FVector::UpVector)) > 0.95f;

    FVector PortalUp;
    if (bHorizontal) 
    {
        auto ViewForward = ViewRotation.Vector();
        ViewForward.Z = 0.f;
        if (!ViewForward.Normalize()) ViewForward = FVector::ForwardVector;

        PortalUp = ViewForward;
    }
    else {
        PortalUp = FVector::UpVector;
    }

    // 핵심: 포탈 면 위에서 Up 방향을 90도 단위 후보로 스냅
    PortalUp = SnapDirectionToCardinalOnPlane(PortalUp, Normal);

    const auto PortalRotation = FRotationMatrix::MakeFromXZ(Normal, PortalUp).Rotator();
    auto Center = Hit.ImpactPoint;

    const bool bEnoughSurface = HasEnoughPortalSurface
    (
        World,
        Center,
        Normal,
        PortalRotation,
        HalfSize2D,
        PortalOwner,
        PortalSlot
    );

    if (!bEnoughSurface) return false;

    const auto Location = Center;
    OutTransform = FTransform(PortalRotation, Location, FVector::OneVector);

    return true;
}

void UPortalManager::UpdateCollisionResponse(
    const APortal* const Portal,
    const AActor* const OverlappedActor,
    bool bOverlapped)
{
    if (!IsValid(Portal)) return;

    const auto LinkedPortal = Portal->GetLinkedPortal();
    if (!IsValid(LinkedPortal)) return;

    const auto InsideActors = Portal->GetInsideTriggerBoxActors();
    const auto LinkedInsideActors = LinkedPortal->GetInsideTriggerBoxActors();

    const auto SurfaceActor = GetSurfaceActorForPortal(Portal);
    const auto LinkedSurfaceActor = GetSurfaceActorForPortal(LinkedPortal);

    bool IsSameSurfaceActor = SurfaceActor == LinkedSurfaceActor;

    if (bOverlapped) 
    {
        if (!ActorsInsidePortal.Contains({ Portal , OverlappedActor }))
            ActorsInsidePortal.Add({ Portal , OverlappedActor }, SurfaceActor);
    }
    else 
    {
        if (ActorsInsidePortal.Contains({ Portal , OverlappedActor }))
            ActorsInsidePortal.Remove({ Portal , OverlappedActor });

        if (IsSameSurfaceActor) 
        {
            if (!ActorsInsidePortal.Contains({ LinkedPortal , OverlappedActor }))
                EnableCollisionFunction(OverlappedActor, SurfaceActor);
        }
        else 
        {
            EnableCollisionFunction(OverlappedActor, SurfaceActor);
        }
    }
}

APortal* UPortalManager::PlacePortal(
    APortalPlayer* const Owner,
    const AActor* const SurfaceActor,
    EPortalSlot Slot,
    TSubclassOf<APortal> PortalClass,
    const FTransform& SpawnTransform)
{
    if (!IsValid(Owner) || !IsValid(SurfaceActor) || !PortalClass) return nullptr;

    const auto World = GetWorld();
    if (!World) return nullptr;

    CleanupInvalidPairs();

    auto& Pair = PortalPairsByOwner.FindOrAdd(Owner);
    Pair.Owner = Owner;

    auto& TargetPortal = Slot == EPortalSlot::Primary ? Pair.Primary : Pair.Secondary;

    if (!IsValid(TargetPortal)) 
    {
        FActorSpawnParameters SpawnParams;
        SpawnParams.Owner = Owner;
        SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

        const auto NewPortal = World->SpawnActorDeferred<APortal>
        (
            PortalClass,
            SpawnTransform,
            Owner,
            nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn
        );

        if (!IsValid(NewPortal)) return nullptr;

        // 중요: FinishSpawning 전에 먼저 등록
        TargetPortal = NewPortal;
        Pair.Owner = Owner;

        NewPortal->InitializePortal(Owner, Slot);

        PortalSurfaceActors.Add(NewPortal, SurfaceActor);

        RelinkPair(Pair);

        NewPortal->FinishSpawning(SpawnTransform);

        ModifySurfaceMaterialParameters(TargetPortal, SurfaceActor);
    }
    else {
        if (const auto Found = PortalSurfaceActors.Find(TargetPortal)) 
        {
            const auto OldSurface = Found->Get();
            ClearSurfaceMaterialParameters(TargetPortal, SurfaceActor);
        }

        PortalSurfaceActors.Add(TargetPortal, SurfaceActor);

        TargetPortal->SetActorTransform
        (
            SpawnTransform,
            false,
            nullptr,
            ETeleportType::None
        );

        TargetPortal->InitializePortal(Owner, Slot);

        RelinkPair(Pair);

        ModifySurfaceMaterialParameters(TargetPortal, SurfaceActor);
    }

    return TargetPortal.Get();
}

void UPortalManager::ClearPortals(const APortalPlayer* const Owner)
{
    if (!Owner) return;

    FPortalPair Pair;
    if (!PortalPairsByOwner.RemoveAndCopyValue(Owner, Pair)) return;

    if (Pair.Primary) 
    {
        if (const auto MaterialModifeidSurface = SurfaceActorsWithModifiedMaterials.Find(Pair.Primary))
        {
            if (MaterialModifeidSurface->IsValid())
            {
                const auto MeshComponent = MaterialModifeidSurface->Get()->FindComponentByClass<UStaticMeshComponent>();
                if (MeshComponent)
                {
                    const auto MID = MeshComponent->CreateAndSetMaterialInstanceDynamic(0);
                    if (MID)
                    {
                        MID->SetVectorParameterValue(TEXT("Portal0_BoxCenter"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_BoxExtent"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_Forward"), FVector::ForwardVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_Right"), FVector::RightVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_Up"), FVector::UpVector);
                    }
                }
                SurfaceActorsWithModifiedMaterials.Remove(Pair.Primary);
            }
        }
        Pair.Primary->Destroy();
    }
    if (Pair.Secondary)
    {
        if (const auto MaterialModifeidSurface = SurfaceActorsWithModifiedMaterials.Find(Pair.Secondary))
        {
            if (MaterialModifeidSurface->IsValid())
            {
                const auto MeshComponent = MaterialModifeidSurface->Get()->FindComponentByClass<UStaticMeshComponent>();
                if (MeshComponent)
                {
                    const auto MID = MeshComponent->CreateAndSetMaterialInstanceDynamic(0);
                    if (MID)
                    {
                        MID->SetVectorParameterValue(TEXT("Portal1_BoxCenter"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_BoxExtent"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_Forward"), FVector::ForwardVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_Right"), FVector::RightVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_Up"), FVector::UpVector);
                    }
                }
                SurfaceActorsWithModifiedMaterials.Remove(Pair.Secondary);
            }
        }
        Pair.Secondary->Destroy();
    }
}

void UPortalManager::RemovePortal(const APortal* const Portal)
{
    if (!Portal) return;

    const auto Owner = Portal->GetPortalOwner();
    if (const auto Pair = PortalPairsByOwner.Find(Owner)) 
    {
        if (Pair->Primary == Portal) Pair->Primary = nullptr;
        if (Pair->Secondary == Portal) Pair->Secondary = nullptr;

        RelinkPair(*Pair);

        if (!Pair->Primary && !Pair->Secondary)
            PortalPairsByOwner.Remove(Owner);
    }
}

void UPortalManager::NotifyPortalOwnerDestroyed(const APortalPlayer* const Owner)
{
    if (!Owner) return;

    ClearPortals(Owner);
}

void UPortalManager::RegisterGrabbedObject(
    UPrimitiveComponent* const GrabbedComponent,
    UPortalPhysicsHandleComponent* const Handle,
    APortalPlayer* const Grabber)
{
    if (GrabbedMap.Contains(GrabbedComponent)) return;

    FPortalGrabInfo GrabInfo;
    GrabInfo.Grabber = Grabber;
    GrabInfo.Handle = Handle;
    GrabbedMap.Add(GrabbedComponent, GrabInfo);

    UE_LOG
    (
        LogTemp,
        Log,
        TEXT("Registered grabbed object: %s by %s"),
        *GrabbedComponent->GetName(),
        *Grabber->GetName()
    );
}

void UPortalManager::UnregisterGrabbedObject(UPrimitiveComponent* const GrabbedComponent)
{
    if (!GrabbedMap.Contains(GrabbedComponent)) return;

    GrabbedMap.Remove(GrabbedComponent);

    UE_LOG
    (
        LogTemp,
        Log,
        TEXT("Unregistered grabbed object: %s"),
        *GrabbedComponent->GetName()
    );
}

void UPortalManager::RegisterPortalPlayer(APortalPlayer* const NewPlayer)
{
    if (PortalPlayers.Contains(NewPlayer)) return;
    PortalPlayers.Add(NewPlayer);
}

void UPortalManager::UnregisterPortalPlayer(APortalPlayer* const DestroyedPlayer)
{
    if (!PortalPlayers.Contains(DestroyedPlayer)) return;
    PortalPlayers.Remove(DestroyedPlayer);
}

void UPortalManager::RegisterPhysicsActor(APortalPhysicsActor* const PhysicsActor)
{
    if (PhysicsActors.Contains(PhysicsActor)) return;
    PhysicsActors.Add(PhysicsActor);
}

void UPortalManager::UnregisterPhysicsActor(APortalPhysicsActor* const PhysicsActor)
{
    if (!PhysicsActors.Contains(PhysicsActor)) return;
    PhysicsActors.Remove(PhysicsActor);
}

void UPortalManager::PrepareTeleport(const APortal* const SourcePortal, const AActor* const OverlappedActor)
{
    if (!IsValid(SourcePortal) || !IsValid(OverlappedActor)) return;

    const auto DestPortal = SourcePortal->GetLinkedPortal();
    if (!IsValid(DestPortal)) return;

    const auto DestSurface = GetSurfaceActorForPortal(DestPortal);
    if (!IsValid(DestSurface)) return;

    ActorsInsidePortal.Add({ DestPortal, OverlappedActor }, DestSurface);
    DisableCollisionFunction(OverlappedActor, DestSurface);
}

void UPortalManager::RelinkPair(FPortalPair& Pair)
{
    if (Pair.Primary) 
    {
        Pair.Primary->SetLinkedPortal(Pair.Secondary.Get());
    }
    if (Pair.Secondary) 
    {
        Pair.Secondary->SetLinkedPortal(Pair.Primary.Get());
    }
}

void UPortalManager::CleanupInvalidPairs()
{

}

void UPortalManager::ModifySurfaceMaterialParameters(const APortal* const Portal, const AActor* const SurfaceActor)
{
    const auto MeshComponent = SurfaceActor->FindComponentByClass<UStaticMeshComponent>();
    if (!MeshComponent) return;

    const auto MID = MeshComponent->CreateAndSetMaterialInstanceDynamic(0);
    if (!MID) return;

    const auto HalfSize2D = Portal->GetPortalHalfSize2D();
    const auto BoxCenter = Portal->GetActorLocation();

    // 포탈 로컬 축
    const auto PortalForward = Portal->GetActorForwardVector();  // 두께 방향
    const auto PortalRight = Portal->GetActorRightVector();      // 가로 방향
    const auto PortalUp = Portal->GetActorUpVector();            // 세로 방향

    const auto BoxExtent = FVector
    (
        50.f,          // Forward 방향 반두께
        HalfSize2D.X,  // Right 방향 반가로
        HalfSize2D.Y   // Up 방향 반세로
    );

    const bool bPrimary = Portal->GetPortalSlot() == EPortalSlot::Primary;

    const auto CenterParam = bPrimary ? TEXT("Portal0_BoxCenter") : TEXT("Portal1_BoxCenter");
    const auto ExtentParam = bPrimary ? TEXT("Portal0_BoxExtent") : TEXT("Portal1_BoxExtent");
    const auto ForwardParam = bPrimary ? TEXT("Portal0_Forward") : TEXT("Portal1_Forward");
    const auto RightParam = bPrimary ? TEXT("Portal0_Right") : TEXT("Portal1_Right");
    const auto UpParam = bPrimary ? TEXT("Portal0_Up") : TEXT("Portal1_Up");

    MID->SetVectorParameterValue(CenterParam, BoxCenter);
    MID->SetVectorParameterValue(ExtentParam, BoxExtent);

    MID->SetVectorParameterValue(ForwardParam, PortalForward);
    MID->SetVectorParameterValue(RightParam, PortalRight);
    MID->SetVectorParameterValue(UpParam, PortalUp);

    SurfaceActorsWithModifiedMaterials.Add(const_cast<APortal*>(Portal), const_cast<AActor*>(SurfaceActor));
}

void UPortalManager::ClearSurfaceMaterialParameters(const APortal* const Portal, const AActor* const SurfaceActor)
{
    if (const auto MaterialModifeidSurface = SurfaceActorsWithModifiedMaterials.Find(const_cast<APortal*>(Portal))) 
    {
        if (MaterialModifeidSurface->IsValid()) 
        {
            const auto MeshComponent = MaterialModifeidSurface->Get()->FindComponentByClass<UStaticMeshComponent>();
            if (MeshComponent) 
            {
                const auto MID = MeshComponent->CreateAndSetMaterialInstanceDynamic(0);
                if (MID) 
                {
                    if (Portal->GetPortalSlot() == EPortalSlot::Primary) 
                    {
                        MID->SetVectorParameterValue(TEXT("Portal0_BoxCenter"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_BoxExtent"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_Forward"), FVector::ForwardVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_Right"), FVector::RightVector);
                        MID->SetVectorParameterValue(TEXT("Portal0_Up"), FVector::UpVector);
                    }
                    else {
                        MID->SetVectorParameterValue(TEXT("Portal1_BoxCenter"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_BoxExtent"), FVector::ZeroVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_Forward"), FVector::ForwardVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_Right"), FVector::RightVector);
                        MID->SetVectorParameterValue(TEXT("Portal1_Up"), FVector::UpVector);
                    }
                }
            }
            SurfaceActorsWithModifiedMaterials.Remove(const_cast<APortal*>(Portal));
        }
    }
}