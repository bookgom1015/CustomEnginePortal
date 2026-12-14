// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/Portal.h"
#include "Actors/PortalPhysicsActor.h"
#include "Characters/PortalPlayer.h"
#include "Components/BoxComponent.h"
#include "Components/PortalRenderComponent.h"
#include "Components/PortalPhysicsHandleComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "WorldSubsystems/PortalManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "NiagaraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "SceneView.h"

// Sets default values
APortal::APortal()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	EmptySceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComponent"));
	RootComponent = EmptySceneComponent;

	TeleportBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("TeleportBoxComponent"));
	TeleportBoxComponent->SetupAttachment(RootComponent);
	TeleportBoxComponent->SetRelativeScale3D(FVector(0.25f, 2.f, 4.f));
	TeleportBoxComponent->SetCollisionProfileName(TEXT("Portal"));

	ApproachDetectionBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("ApproachDetectionBoxComponent"));
	ApproachDetectionBoxComponent->SetupAttachment(RootComponent);
	ApproachDetectionBoxComponent->SetRelativeScale3D(FVector(0.5f, 2.f, 4.f));
	ApproachDetectionBoxComponent->SetCollisionProfileName(TEXT("PortalMesh"));

	PortalPlane = CreateDefaultSubobject<UBoxComponent>(TEXT("PortalPlane"));
	PortalPlane->SetupAttachment(RootComponent);
	PortalPlane->SetCollisionProfileName(TEXT("PortalPlane"));

	PortalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalMesh"));
	PortalMesh->SetupAttachment(RootComponent);
	PortalMesh->SetRelativeScale3D(FVector(1.f, 1.25f, 2.5f));
	PortalMesh->SetCollisionProfileName(TEXT("NoCollision"));

	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComponent"));
	NiagaraComponent->SetupAttachment(RootComponent);

	//PortalRenderComponent = CreateDefaultSubobject<UPortalRenderComponent>(TEXT("PortalRenderComponent"));
	//PortalRenderComponent->SetupAttachment(RootComponent);

	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
	SceneCapture->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void APortal::BeginPlay()
{
	Super::BeginPlay();
	
	if (IsValid(TeleportBoxComponent))
	{
		TeleportBoxComponent->OnComponentBeginOverlap.AddDynamic
		(
			this,
			&APortal::OnTeleportBoxBeginOverlap
		);
		TeleportBoxComponent->OnComponentEndOverlap.AddDynamic
		(
			this,
			&APortal::OnTeleportBoxEndOverlap
		);
	}
	if (IsValid(ApproachDetectionBoxComponent))
	{
		ApproachDetectionBoxComponent->OnComponentBeginOverlap.AddDynamic
		(
			this,
			&APortal::OnApproachDetectionBoxBeginOverlap
		);
		ApproachDetectionBoxComponent->OnComponentEndOverlap.AddDynamic
		(
			this,
			&APortal::OnApproachDetectionBoxEndOverlap
		);
	}

	CreateMaterialInstanceDynamics();

	if (IsValid(SceneCapture))
	{
		SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
		// Keep scene color linear for main-view tonemapping.
		SceneCapture->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDRNoAlpha;
		SceneCapture->bRenderInMainRenderer = false;
		SceneCapture->ShowFlags.SetEyeAdaptation(false);
		SceneCapture->bCaptureEveryFrame = false;
		SceneCapture->bCaptureOnMovement = false;
		SceneCapture->bEnableClipPlane = true;
		SceneCapture->bOverride_CustomNearClippingPlane = true;
		SceneCapture->bUseCustomProjectionMatrix = true;
		SceneCapture->bAlwaysPersistRenderingState = true;
		SceneCapture->LODDistanceFactor = 1.f;
		SceneCapture->MaxViewDistanceOverride = 0.f;

		FPostProcessSettings& Settings = SceneCapture->PostProcessSettings;

		// Lumen Global Illumination
		Settings.bOverride_DynamicGlobalIlluminationMethod = true;
		Settings.DynamicGlobalIlluminationMethod =
			EDynamicGlobalIlluminationMethod::Lumen;

		Settings.bOverride_ReflectionMethod = true;
		Settings.ReflectionMethod = EReflectionMethod::Lumen;

		// Match the main view's default Lumen surface cache scale.
		Settings.bOverride_LumenSurfaceCacheResolution = true;
		Settings.LumenSurfaceCacheResolution = 1.f;
	}
}

void APortal::EndPlay(const EEndPlayReason::Type EndPlayReason) 
{
	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
		PortalManager->RemovePortal(this);

	Super::EndPlay(EndPlayReason);
}

// Called every frame
void APortal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateLinkedPortalMaterialParameters();
	UpdateSceneCapture();
	UpdatePortalMeshPosition();

	++FrameCount;
}

void APortal::OnTeleportBoxBeginOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor)) return;
	UE_LOG(LogTemp, Log, TEXT("Begin Overlap with %s"), *OtherActor->GetName());

	if (OtherActor == this || !IsValid(LinkedPortal)) return;

	if (InsideTriggerBoxActors.Contains(OtherActor)) return;
	InsideTriggerBoxActors.Add(OtherActor);

	if (const auto PortalPlayer = Cast<APortalPlayer>(OtherActor))
	{
		ApproachingPortalPlayer = PortalPlayer;
	}

	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
	{
		PortalManager->UpdateCollisionResponse(this, OtherActor, true);
	}		
}

void APortal::OnTeleportBoxEndOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (!IsValid(OtherActor)) return;
	UE_LOG(LogTemp, Log, TEXT("End Overlap with %s"), *OtherActor->GetName());

	InsideTriggerBoxActors.Remove(OtherActor);

	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
	{
		PortalManager->UpdateCollisionResponse(this, OtherActor, false);
	}
}

void APortal::OnApproachDetectionBoxBeginOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor)) return;
	UE_LOG(LogTemp, Log, TEXT("PortalMesh Begin Overlap with %s"), *OtherActor->GetName());

	if (const auto Character = Cast<ACharacter>(OtherActor)) {}
	else if (const auto PhysicsActor = Cast<APortalPhysicsActor>(OtherActor))
	{
		PhysicsActor->SetTargetPortal(this);
	}
}

void APortal::OnApproachDetectionBoxEndOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (!IsValid(OtherActor)) return;
	UE_LOG(LogTemp, Log, TEXT("PortalMesh End Overlap with %s"), *OtherActor->GetName());

	if (const auto Character = Cast<ACharacter>(OtherActor)) {}
	else if (const auto PhysicsActor = Cast<APortalPhysicsActor>(OtherActor))
	{
		PhysicsActor->ResetTargetPortal(this);
	}
}

void APortal::InitializePortal(APortalPlayer* const InPortalOwner, EPortalSlot InPortalSlot)
{
	PortalOwner = InPortalOwner;
	PortalSlot = InPortalSlot;
}

namespace 
{
	static float SignedDistanceActorToPlaneMesh(const AActor* TargetActor, const AActor* PlaneActor) 
	{
		if (!TargetActor || !PlaneActor) return 0.f;

		const auto Point = TargetActor->GetActorLocation();

		const auto PlaneOrigin = PlaneActor->GetActorLocation();
		const auto PlaneNormal = PlaneActor->GetActorForwardVector();

		return FVector::DotProduct(Point - PlaneOrigin, PlaneNormal);
	}

	static float SignedDistanceActorToPlaneMesh(const APortalPlayer* TargetActor, const AActor* PlaneActor)
	{
		if (!TargetActor || !PlaneActor) return 0.f;

		const auto Point = TargetActor->GetActorLocation();

		const auto PlaneOrigin = PlaneActor->GetActorLocation();
		const auto PlaneNormal = PlaneActor->GetActorForwardVector();

		return FVector::DotProduct(Point - PlaneOrigin, PlaneNormal);
	}

	static float SignedDistanceActorToPlaneMesh(FVector Location, const AActor* PlaneActor) 
	{
		if (!PlaneActor) return 0.f;

		const auto Point = Location;

		const auto PlaneOrigin = PlaneActor->GetActorLocation();
		const auto PlaneNormal = PlaneActor->GetActorForwardVector();

		return FVector::DotProduct(Point - PlaneOrigin, PlaneNormal);
	}
}

void APortal::TeleportActors()
{
	const auto ActorsSnapshot = InsideTriggerBoxActors.Array();
	for (const auto Actor : ActorsSnapshot) 
	{
		if (!Actor.IsValid()) continue;

		const auto LastTeleportTime = LastTeleportTimeByActor.Find(Actor.Get());
		if (LastTeleportTime) 
		{
			if (const auto World = GetWorld())
			{
				const auto CurrentTime = World->GetTimeSeconds();
				if (CurrentTime - *LastTeleportTime < TeleportCooldown) continue;
				else LastTeleportTimeByActor.Remove(Actor.Get());
			}
		}

		if (const auto PhysicsActor = Cast<APortalPhysicsActor>(Actor.Get()))
		{
			const auto Velocity = PhysicsActor->GetVelocity();
			const auto Direction = Velocity.GetSafeNormal();
			const auto Dot = FVector::DotProduct(GetActorForwardVector(), Direction);
			if (Dot >= 0.f) continue;

			if (PhysicsActor->IsGrabbed()) 
			{
				if (const auto PrimitiveComponent = PhysicsActor->GetStaticMeshComponent()) 
				{
					if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
					{
						FPortalGrabInfo TeleportingGrabInfo;
						const auto bHasGrabbedObject = PortalManager->GetGrabbedObjectInfo(PrimitiveComponent, TeleportingGrabInfo);

						if (bHasGrabbedObject) 
						{
							FVector TargetLocation;
							FRotator TargetRotation;
							TeleportingGrabInfo.Handle->GetTargetLocationAndRotation(TeleportingGrabInfo.Grabber->GetController(), TargetLocation, TargetRotation);

							const auto SignedDistance = SignedDistanceActorToPlaneMesh(TargetLocation, this);
							if (SignedDistance < FLT_EPSILON)
								TryTeleportActor(PhysicsActor);
						}
					}
				}
			}
			else 
			{
				const auto SignedDistance = SignedDistanceActorToPlaneMesh(PhysicsActor, this);
				if (SignedDistance < FLT_EPSILON)
					TryTeleportActor(PhysicsActor);
			}
		}
		else if (const auto PortalPlayer = Cast<APortalPlayer>(Actor.Get()))
		{
			const auto SignedDistance = SignedDistanceActorToPlaneMesh(PortalPlayer, this);
			if (SignedDistance < FLT_EPSILON)
				TryTeleportActor(PortalPlayer);
		}
	}
}

FVector APortal::TransformLocationToLinkedPortal(const FVector& WorldLocation) const
{
	if (!LinkedPortal) return WorldLocation;

	const auto ThisTransform = GetActorTransform();
	const auto LinkedTransform = LinkedPortal->GetActorTransform();

	// 현재 카메라를 이 포탈의 로컬 공간으로 변환
	const auto LocalLocation = ThisTransform.InverseTransformPosition(WorldLocation);

	// 포탈은 앞뒤가 반전되어 이어진다고 보고 180도 회전 보정
	const auto PortalFlip = FQuat(FVector::UpVector, PI);

	const auto TargetLocation = LinkedTransform.TransformPosition(PortalFlip.RotateVector(LocalLocation));

	return TargetLocation;
}

FRotator APortal::TransformRotationToLinkedPortal(const FRotator& WorldRotation) const
{
	if (!LinkedPortal) return WorldRotation;

	const auto ThisTransform = GetActorTransform();
	const auto LinkedTransform = LinkedPortal->GetActorTransform();

	// 현재 카메라를 이 포탈의 로컬 공간으로 변환
	const auto LocalRotation = ThisTransform.InverseTransformRotation(WorldRotation.Quaternion());

	// 포탈은 앞뒤가 반전되어 이어진다고 보고 180도 회전 보정
	const auto PortalFlip = FQuat(FVector::UpVector, PI);

	const auto TargetRotation = LinkedTransform.TransformRotation(PortalFlip * LocalRotation);

	return TargetRotation.Rotator();
}

FVector APortal::TransformDirectionToLinkedPortal(const FVector& WorldDirection) const
{
	if (!LinkedPortal) return WorldDirection;

	const auto ThisTransform = GetActorTransform();
	const auto LinkedTransform = LinkedPortal->GetActorTransform();

	const auto LocalDirection = ThisTransform.InverseTransformVectorNoScale(WorldDirection);

	const auto PortalFlip = FQuat(FVector::UpVector, PI);

	const auto TargetDirection = LinkedTransform.TransformVectorNoScale(PortalFlip.RotateVector(LocalDirection));

	return TargetDirection;
}

FVector2D APortal::GetPortalHalfSize2D() const
{
	if (!PortalMesh) return FVector2D::ZeroVector;

	auto Mesh = PortalMesh->GetStaticMesh();
	if (!Mesh) return FVector2D::ZeroVector;

	const auto LocalExtent = Mesh->GetBounds().BoxExtent;
	const auto Scale = PortalMesh->GetRelativeScale3D().GetAbs();

	return FVector2D
	(
		LocalExtent.Y * Scale.Y,
		LocalExtent.Z * Scale.Z
	);
}

bool APortal::IsActorInsidePortal(const AActor* const Actor) const
{
	if (!IsValid(Actor) || !IsValid(PortalMesh)) return false;

	const auto StaticMesh = PortalMesh->GetStaticMesh();
	if (!IsValid(StaticMesh)) return false;

	// StaticMesh Bounds는 스케일 미적용 상태
	const auto LocalExtent = StaticMesh->GetBounds().BoxExtent;

	// Actor 위치를 PortalMesh 로컬 공간으로 변환
	const auto LocalPos = PortalMesh->GetComponentTransform().InverseTransformPosition(Actor->GetActorLocation());

	// 포탈 평면 기준 두께 허용값
	//constexpr float DepthTolerance = 100.f;

	// 보통 PortalMesh의 X가 Forward/Depth, Y가 Width, Z가 Height라고 가정
	//const bool bInsideDepth = FMath::Abs(LocalPos.Z) <= DepthTolerance;
	const bool bInsideWidth = FMath::Abs(LocalPos.Y) <= LocalExtent.Y;
	const bool bInsideHeight = FMath::Abs(LocalPos.Z) <= LocalExtent.Z;

	return bInsideWidth && bInsideHeight;
}

void APortal::UpdateRenderTargetSize(FIntPoint ViewSize)
{
	RenderTargets.SetNum((MaxRecursion + 1) * 2);
	for (TObjectPtr<UTextureRenderTarget2D>& Target : RenderTargets)
	{
		if (Target)
		{
			Target->ResizeTarget(ViewSize.X, ViewSize.Y);
		}
		else
		{
			Target = NewObject<UTextureRenderTarget2D>(this);
			Target->RenderTargetFormat = RTF_RGBA16f;
			Target->bForceLinearGamma = true;
			Target->ClearColor = FLinearColor::White;
			Target->InitAutoFormat(ViewSize.X, ViewSize.Y);
			Target->UpdateResourceImmediate(true);
		}
	}
}

void APortal::CreateMaterialInstanceDynamics()
{
	if (!PortalMaterialBase) return;

	PortalMID = UMaterialInstanceDynamic::Create(PortalMaterialBase, this);
	PortalMesh->SetMaterial(0, PortalMID);
}

void APortal::UpdateLinkedPortalMaterialParameters() 
{
	if (PortalMID)
	{
		PortalMID->SetScalarParameterValue(TEXT("LinkedPortalExists"), LinkedPortal ? 1.f : 0.f);
		PortalMID->SetScalarParameterValue(TEXT("PortalSlot"), PortalSlot == EPortalSlot::Primary ? 0.f : 1.f);
	}

	if (NiagaraComponent)
	{
		NiagaraComponent->SetVariableFloat(TEXT("PortalSlot"), PortalSlot == EPortalSlot::Primary ? 0.f : 1.f);
	}
}

void APortal::UpdateSceneCapture()
{
	if (!LinkedPortal) return;
	if (!PortalMID) return;

	const auto World = GetWorld();
	if (!World) return;

	const auto PlayerController = World->GetFirstPlayerController();
	if (!PlayerController) return;

	const auto CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	if (!CameraManager) return;

	const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	const UGameViewportClient* ViewportClient = World->GetGameViewport();
	FSceneViewProjectionData ProjectionData;
	if (!LocalPlayer || !ViewportClient || !ViewportClient->Viewport ||
		!LocalPlayer->GetProjectionData(ViewportClient->Viewport, ProjectionData))
	{
		return;
	}

	const FIntPoint ViewSize = ProjectionData.GetConstrainedViewRect().Size();
	if (ViewSize.X <= 0 || ViewSize.Y <= 0) return;

	UpdateRenderTargetSize(ViewSize);
	SceneCapture->CustomProjectionMatrix = ProjectionData.ProjectionMatrix;

	const auto CamLocation = CameraManager->GetCameraLocation();
	const auto CamRotation = CameraManager->GetCameraRotation();

	const auto TargetLocation = TransformLocationToLinkedPortal(CamLocation);
	const auto TargetRotation = TransformRotationToLinkedPortal(CamRotation);

	SceneCapture->SetWorldLocation(TargetLocation);
	SceneCapture->SetWorldRotation(TargetRotation);

	SceneCapture->ClipPlaneBase = LinkedPortal->GetActorLocation();
	SceneCapture->ClipPlaneNormal = LinkedPortal->GetActorForwardVector();

	const auto NewCameraLocation = TransformLocationToLinkedPortal(CamLocation);
	const auto NewCameraRotation = TransformRotationToLinkedPortal(CamRotation);

	const int32 DepthCount = MaxRecursion + 1;

	for (int32 i = MaxRecursion; i >= 0; --i) {
		FVector RecursiveLocation = NewCameraLocation;
		FRotator RecursiveRotation = NewCameraRotation;

		const APortal* CurrentPortal = this;

		for (int32 Step = 0; Step < i; ++Step) {
			RecursiveLocation = CurrentPortal->TransformLocationToLinkedPortal(RecursiveLocation);
			RecursiveRotation = CurrentPortal->TransformRotationToLinkedPortal(RecursiveRotation);

			CurrentPortal = CurrentPortal->GetLinkedPortal();
			if (!CurrentPortal) break;
		}

		const int32 CurrentFrame = GetCurrentFrameIndex();
		const int32 PreviousFrame = GetPreviousFrameIndex();

		const int32 OutputIndex = CurrentFrame * DepthCount + i;
		const int32 SampleDepth = FMath::Min(i + 1, static_cast<int32>(MaxRecursion));
		const int32 SampleIndex = PreviousFrame * DepthCount + SampleDepth;

		SceneCapture->SetWorldLocationAndRotation(RecursiveLocation, RecursiveRotation);
		SceneCapture->TextureTarget = RenderTargets[OutputIndex];

		PortalMID->SetTextureParameterValue(TEXT("PortalTexture"), RenderTargets[SampleIndex]);

		SceneCapture->CaptureScene();
	}

	// 메인 화면에 보일 포탈은 이번 프레임 depth 0 결과
	const int32 FinalIndex = GetCurrentFrameIndex() * DepthCount;
	PortalMID->SetTextureParameterValue(TEXT("PortalTexture"), RenderTargets[FinalIndex]);
}

void APortal::TryTeleportActor(AActor* const Actor) const
{
	if (!IsValid(Actor) || !IsValid(LinkedPortal)) return;

	const auto World = GetWorld();
	if (!IsValid(World)) return;

	if (const auto PortalManager = World->GetSubsystem<UPortalManager>())
	{
		PortalManager->PrepareTeleport(this, Actor);

		const auto OldLocation = Actor->GetActorLocation();
		const auto OldRotation = Actor->GetActorRotation();

		const auto NewLocation = TransformLocationToLinkedPortal(OldLocation);
		const auto FullPortalRotation = TransformRotationToLinkedPortal(OldRotation);

		// Character는 캡슐을 눕히면 안 되므로 별도 처리
		if (auto Character = Cast<ACharacter>(Actor))
		{
			const auto FullQuat = FullPortalRotation.Quaternion();

			auto NewForward = FullQuat.GetForwardVector();
			NewForward = FVector::VectorPlaneProject(NewForward, FVector::UpVector).GetSafeNormal();

			if (NewForward.IsNearlyZero())
				NewForward = Character->GetActorForwardVector();

			const auto CapsuleRotation = FRotationMatrix::MakeFromX(NewForward).Rotator();

			Character->SetActorLocationAndRotation
			(
				NewLocation,
				FRotator(0.f, CapsuleRotation.Yaw, 0.f),
				false,
				nullptr,
				ETeleportType::TeleportPhysics
			);

			if (auto Controller = Character->GetController())
			{
				const auto NewControlRotation = TransformRotationToLinkedPortal(Controller->GetControlRotation());
				Controller->SetControlRotation(NewControlRotation);
			}

			if (const auto Movement = Character->GetCharacterMovement())
				Movement->Velocity = TransformDirectionToLinkedPortal(Movement->Velocity);

			if (const auto PortalPlayer = Cast<APortalPlayer>(Character)) {
				PortalPlayer->StartPortalUprightCorrection();

				if (PortalPlayer->IsGrabbing())
				{
					const APortal* TargetPortalForHandle = nullptr;
					if (const auto HeldComponent = PortalPlayer->GetGrabbedComponent())
					{
						if (const auto HeldActor = HeldComponent->GetOwner())
						{
							const bool bHeldActorAlreadyTeleported = LinkedPortal->IsActorInsidePortal(HeldActor);
							if (!bHeldActorAlreadyTeleported)
								TargetPortalForHandle = this;
						}
					}
					PortalPlayer->ReGrab(TargetPortalForHandle);
				}
			}
		}
		else
		{
			const auto NewRotation = FullPortalRotation;

			if (const auto PhysicsActor = Cast<APortalPhysicsActor>(Actor))
			{
				if (PhysicsActor->IsGrabbed())
				{
					if (const auto PrimitiveComponent = PhysicsActor->FindComponentByClass<UPrimitiveComponent>())
					{
						FPortalGrabInfo TeleportingGrabInfo;
						const auto bHasGrabbedObject = PortalManager->GetGrabbedObjectInfo(PrimitiveComponent, TeleportingGrabInfo);
						if (bHasGrabbedObject)
						{
							const auto Grabber = TeleportingGrabInfo.Grabber.Get();
							const auto GrabberPlayer = Cast<APortalPlayer>(Grabber);

							const auto bIsInsideLinkedPortal = LinkedPortal->IsActorInsideTriggerBox(Grabber);
							GrabberPlayer->ReGrab(bIsInsideLinkedPortal ? nullptr : this);
						}
					}
				}
				else
				{
					Actor->SetActorLocationAndRotation
					(
						NewLocation,
						NewRotation,
						false,
						nullptr,
						ETeleportType::TeleportPhysics
					);
				}
			}
		}

		if (const auto ProjectileMovement = Actor->FindComponentByClass<UProjectileMovementComponent>())
			ProjectileMovement->Velocity = TransformDirectionToLinkedPortal(ProjectileMovement->Velocity);

		if (const auto RootPrimitive = Cast<UPrimitiveComponent>(Actor->GetRootComponent()))
		{
			const auto LinearVelocity = RootPrimitive->GetPhysicsLinearVelocity();
			const auto AngularVelocity = RootPrimitive->GetPhysicsAngularVelocityInRadians();

			RootPrimitive->SetPhysicsLinearVelocity(TransformDirectionToLinkedPortal(LinearVelocity));
			RootPrimitive->SetPhysicsAngularVelocityInRadians(TransformDirectionToLinkedPortal(AngularVelocity));
		}

		LastTeleportTimeByActor.Add(Actor, World->GetTimeSeconds());
		LinkedPortal->LastTeleportTimeByActor.Add(Actor, World->GetTimeSeconds());
	}
}

void APortal::UpdatePortalMeshPosition()
{
	if (!IsValid(PortalMesh))
	{
		return;
	}

	float RetractionDistance = 0.f;

	if (ApproachingPortalPlayer.IsValid())
	{
		const auto CameraLocation = ApproachingPortalPlayer->GetCameraLocation();
		const auto PortalLocation = PortalMesh->GetComponentLocation();
		const auto ActorLocation = GetActorLocation();
		const auto ActorForward = GetActorForwardVector();

		const auto Difference = CameraLocation - ActorLocation;
		const auto Distance = FVector::DotProduct(ActorForward, Difference);
		// 카메라가 액터를 지나쳐서 포탈 액터 뒤에 있는 경우
		if (Distance < 0.f)
		{
			const auto NewLocation = (Distance + -1.f * NearPlanePadding) * FVector::ForwardVector;
			PortalMesh->SetRelativeLocation(NewLocation);

			RetractionDistance = NewLocation.Size();
		}
		else
		// 카메라가 포탈 액터 앞에 있는 경우
		{
			const auto AbsDistance = FMath::Abs(Distance);
			if (AbsDistance < NearPlanePadding)
			{
				const auto NewLocation = (NearPlanePadding - AbsDistance) * -1.f * FVector::ForwardVector;
				PortalMesh->SetRelativeLocation(NewLocation);

				RetractionDistance = NewLocation.Size();
			}
			else
			{
				PortalMesh->SetRelativeLocation(FVector::ZeroVector);
			}
		}
	}
	else
	{
		PortalMesh->SetRelativeLocation(FVector::ZeroVector);
	}

	if (PortalMID)
	{
		PortalMID->SetScalarParameterValue(TEXT("RetractionDistance"), RetractionDistance);
	}
}