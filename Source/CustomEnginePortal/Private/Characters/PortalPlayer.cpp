// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/PortalPlayer.h"
#include "Actors/Portal.h"
#include "Actors/PortalPhysicsActor.h"
#include "Actors/PedestalButton.h"
#include "Components/PortalPhysicsHandleComponent.h"
#include "WorldSubsystems/PortalManager.h"

#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"

namespace
{
	constexpr float BaseEyeHeight = 50.f;
}

// Sets default values
APortalPlayer::APortalPlayer()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// 캐릭터 자체는 컨트롤러 yaw를 따라감
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	// 앉기, 점프는 블루프린트로 설정

	// 카메라 피봇
	CameraPivot = CreateDefaultSubobject<USceneComponent>(TEXT("CameraPivot"));
	CameraPivot->SetupAttachment(RootComponent);
	CameraPivot->SetRelativeLocation(FVector(0.f, 0.f, BaseEyeHeight));

	// 스프링암
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(CameraPivot);
	SpringArm->TargetArmLength = 0.f;
	SpringArm->bUsePawnControlRotation = true;

	// 카메라
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	PortalPhysicsHandle = CreateDefaultSubobject<UPortalPhysicsHandleComponent>(TEXT("PortalPhysicsHandle"));

	ADD_BUTTON_ACTIVATOR_TAG
}

// Called when the game starts or when spawned
void APortalPlayer::BeginPlay()
{
	Super::BeginPlay();

	ElapsedTimeSinceLastPortalPlacement = PlacingPortalCooldown;

	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
		PortalManager->RegisterPortalPlayer(this);
}

void APortalPlayer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>()) 
	{
		PortalManager->NotifyPortalOwnerDestroyed(this);
		PortalManager->UnregisterPortalPlayer(this);
	}

	Super::EndPlay(EndPlayReason);
}

// Called every frame
void APortalPlayer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	ElapsedTimeSinceLastPortalPlacement += DeltaTime;

	LimitMoveComponentVelocity();

	if (bCorrectingPortalRotation)
		CorrectPortalUpright(DeltaTime);
}

// Called to bind functionality to input
void APortalPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

FMatrix APortalPlayer::GetCustomProjectionMatrix() const
{
	FSceneViewProjectionData ProjectionData;
	if (const auto PlayerController = Cast<APlayerController>(Controller)) 
	{
		if (const auto LocalPlayer = Cast<ULocalPlayer>(PlayerController->Player)) 
		{
			const auto ViewportClient = GetWorld()->GetGameViewport();
			LocalPlayer->GetProjectionData(ViewportClient->Viewport, ProjectionData);

			return ProjectionData.ProjectionMatrix;
		}
	}

	return FMatrix::Identity;
}

FVector APortalPlayer::GetCameraLocation() const 
{ 
	return Camera->GetComponentLocation(); 
}

void APortalPlayer::Move(const FVector2D& InputValue)
{
	if (Controller == nullptr || InputValue.IsNearlyZero()) return;

	const auto ControlRotation = Controller->GetControlRotation();
	const auto YawRotation = FRotator(0.f, ControlRotation.Yaw, 0.f);

	const auto Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const auto Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, InputValue.Y);
	AddMovementInput(Right, InputValue.X);
}

void APortalPlayer::Look(const FVector2D& InputValue)
{
	if (InputValue.IsNearlyZero()) return;

	AddControllerYawInput(InputValue.X);
	AddControllerPitchInput(InputValue.Y);
}

void APortalPlayer::PlacePrimaryPortal()
{
	PlacePortal(EPortalSlot::Primary);
}

void APortalPlayer::PlaceSecondaryPortal()
{
	PlacePortal(EPortalSlot::Secondary);
}

void APortalPlayer::StartJump()
{
	Jump();
}

void APortalPlayer::StopJump()
{
	StopJumping();
}

void APortalPlayer::Grab()
{
	if (PortalPhysicsHandle && PortalPhysicsHandle->IsGrabbing()) 
	{
		PortalPhysicsHandle->ReleaseTarget();
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const auto Start = ViewLocation;
	const auto End = ViewLocation + ViewRotation.Vector() * PortalPhysicsHandle->GetGrabDistance();

	TryGrab(Start, End, nullptr);
}

void APortalPlayer::ReleaseGrab()
{
	if (PortalPhysicsHandle && PortalPhysicsHandle->IsGrabbing()) 
		PortalPhysicsHandle->ReleaseTarget();
}

void APortalPlayer::ReGrab(const APortal* const TargetPortal)
{
	PortalPhysicsHandle->ToggleTargetPortal(TargetPortal);

	FVector TargetLocation;
	FRotator TargetRotation;
	PortalPhysicsHandle->GetTargetLocationAndRotation(GetController(), TargetLocation, TargetRotation);

	PortalPhysicsHandle->ReGrabTarget(TargetLocation, TargetRotation);
}

bool APortalPlayer::GetTraceHit(FHitResult& OutHit, FVector Start, FVector End, APortal* Portal) const
{
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (Portal) 
	{
		Params.AddIgnoredActor(Portal);
	}

	const float TraceRadius = IsValid(PortalPhysicsHandle) ? PortalPhysicsHandle->GetTraceRadius() : 1.f;

	const bool bHit = GetWorld()->SweepSingleByChannel
	(
		OutHit,
		Start,
		End,
		FQuat::Identity,
		ECC_GameTraceChannel3 /* Grabbable */,
		FCollisionShape::MakeSphere(TraceRadius),
		Params
	);

#ifdef ENABLE_DRAW_DEBUG
	DrawDebugLine
	(
		GetWorld(),
		Start,
		End,
		bHit ? FColor::Green : FColor::Red,
		false, 1.f, 0, 2.f
	);
	DrawDebugSphere
	(
		GetWorld(),
		bHit ? OutHit.ImpactPoint : End, TraceRadius,
		16,
		bHit ? FColor::Blue : FColor::Yellow,
		false, 1.f, 0, 1.5f
	);
#endif

	return  bHit;
}

bool APortalPlayer::IsGrabbing() const
{
	return PortalPhysicsHandle && PortalPhysicsHandle->IsGrabbing();
}

UPrimitiveComponent* APortalPlayer::GetGrabbedComponent() const
{
	return PortalPhysicsHandle ? PortalPhysicsHandle->GetGrabbedComponent() : nullptr;
}

void APortalPlayer::UpdatePhysicsHandleTarget(float DeltaTime)
{
	if (!PortalPhysicsHandle) return;

	PortalPhysicsHandle->UpdateTargetLocationAndRotation(DeltaTime);
}

namespace
{
	constexpr float FloorDotThreshold = 0.7f;
}

void APortalPlayer::PlacePortal(EPortalSlot PortalSlot)
{
	if (ElapsedTimeSinceLastPortalPlacement < PlacingPortalCooldown) return;
	ElapsedTimeSinceLastPortalPlacement = 0.f;

	const auto World = GetWorld();
	if (!World) return;

	const auto PortalManager = World->GetSubsystem<UPortalManager>();
	if (!PortalManager || !PortalClass) return;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PortalPlacementScan), false, this);
	Params.bTraceComplex = false;
	Params.AddIgnoredActor(this);

	const auto Portal = PortalManager->GetPortal(this, PortalSlot);
	if (Portal) Params.AddIgnoredActor(Portal);

	const auto ControlRotation = GetControlRotation();
	const auto Forward = ControlRotation.RotateVector(FVector::ForwardVector);

	const auto ForwardStart = Camera->GetComponentLocation();
	const auto ForwardEnd = ForwardStart + Forward * MaxPortalPlacementDistance;

	FHitResult HitResult;
	const bool bHit = World->SweepSingleByChannel
	(
		HitResult,
		ForwardStart,
		ForwardEnd,
		FQuat::Identity,
		ECC_GameTraceChannel9 /* PlacePortal */,
		FCollisionShape::MakeSphere(PortalPlacementTraceRadius),
		Params
	);
#if ENABLE_DRAW_DEBUG
	DrawDebugLine
	(
		World,
		ForwardStart,
		bHit ? HitResult.ImpactPoint : ForwardEnd,
		bHit ? FColor::Green : FColor::Red,
		false, 1.f, 0, 2.f
	);
	DrawDebugSphere
	(
		GetWorld(),
		bHit ? HitResult.ImpactPoint : ForwardEnd, 
		PortalPlacementTraceRadius,
		16,
		FColor::Yellow,
		false, 1.f, 0, 1.5f
	);
#endif

	if (!bHit || !IsValid(HitResult.GetActor()) || !HitResult.GetActor()->ActorHasTag(PORTABLE_SURFACE_TAG)) return;

	const auto CollisionObjectType = HitResult.Component->GetCollisionObjectType();
	if (CollisionObjectType == ECC_GameTraceChannel4 /* EmanicipationField */) return;

	const auto PortalForward = HitResult.ImpactNormal.GetSafeNormal();
	const auto ViewForward = Forward.GetSafeNormal();

	FVector PortalUp;
	// 바닥
	if (PortalForward.Z > FloorDotThreshold)
		PortalUp = -FVector::VectorPlaneProject(ViewForward, PortalForward);
	// 천장
	else if (PortalForward.Z < -FloorDotThreshold)
		PortalUp = FVector::VectorPlaneProject(ViewForward, PortalForward);
	// 벽 / 경사면
	else
		PortalUp = FVector::VectorPlaneProject(FVector::UpVector, PortalForward);

	if (PortalUp.IsNearlyZero())
	{
		// 거의 수직으로 바닥/천장을 쏜 경우 fallback
		PortalUp = FVector::VectorPlaneProject
		(
			Camera->GetRightVector(),
			PortalForward
		).GetSafeNormal();
	}
	else
	{
		PortalUp.Normalize();
	}

	FTransform SpawnTransform;
	const bool bCanPlacePortal = PortalManager->TryBuildPortalSpawnTransform
	(
		this,
		PortalClass,
		PortalSlot,
		HitResult,
		GetControlRotation(),
		SpawnTransform
	);

	if (bCanPlacePortal)
	{
		PortalManager->PlacePortal
		(
			this,
			HitResult.GetActor(),
			PortalSlot,
			PortalClass,
			SpawnTransform
		);
	}
}

void APortalPlayer::TryGrab(FVector Start, FVector End, APortal* TargetPortal)
{
	FHitResult HitResult;
	if (!GetTraceHit(HitResult, Start, End, TargetPortal)) return;

	const auto HitComponent = HitResult.GetComponent();
	if (!IsValid(HitComponent)) return;

	if (HitComponent->GetCollisionObjectType() == ECC_GameTraceChannel1 /* Portal */)
	{
		const auto HitPortal = Cast<APortal>(HitComponent->GetOwner());
		if (!HitPortal) return;

		const auto LinkedPortal = HitPortal->GetLinkedPortal();
		if (!LinkedPortal) return;

		const auto TransformedStart = HitPortal->TransformLocationToLinkedPortal(Start);
		const auto TransformedEnd = HitPortal->TransformLocationToLinkedPortal(End);

		TryGrab(TransformedStart, TransformedEnd, LinkedPortal);
	}
	else if (HitComponent->GetCollisionObjectType() == ECC_GameTraceChannel2 /* GrabbableActor */)
	{
		if (const auto PhysicsActor = Cast<APortalPhysicsActor>(HitComponent->GetOwner()))
		{
			if (PhysicsActor->CanGrab())
			{
				if (!HitComponent->IsSimulatingPhysics())
				{
					HitComponent->SetSimulatePhysics(true);
				}

				const float Mass = HitComponent->GetMass();
				if (const auto MaxLiftMass = PortalPhysicsHandle->GetMaxLiftMass(); Mass >= MaxLiftMass)
				{
					UE_LOG
					(
						LogTemp,
						Warning,
						TEXT("Object too heavy to grab (Mass: %f, MaxLiftMass: %f)"),
						Mass, MaxLiftMass
					);
				}

				PortalPhysicsHandle->GrabTarget
				(
					HitComponent,
					HitResult.BoneName,
					HitComponent->GetComponentLocation(),
					HitComponent->GetComponentRotation(),
					this,
					TargetPortal
				);
			}
		}
	}
	else if (HitComponent->GetCollisionObjectType() == ECC_GameTraceChannel13 /* InteractableActor */)
	{			
		if (const auto PedestalButton = Cast<APedestalButton>(HitComponent->GetOwner()))
		{
			PedestalButton->PressButton();
		}
	}
}

void APortalPlayer::CorrectPortalUpright(float DeltaTime) {
	FRotator ControlRotation = Controller->GetControlRotation();
	ControlRotation.Normalize();

	FRotator TargetRotation = ControlRotation;
	TargetRotation.Roll = 0.f;

	ControlRotation = FMath::RInterpTo
	(
		ControlRotation,
		TargetRotation,
		DeltaTime,
		UprightInterpSpeed
	);

	ControlRotation.Roll = FRotator::NormalizeAxis(ControlRotation.Roll);

	Controller->SetControlRotation(ControlRotation);

	if (FMath::IsNearlyEqual(ControlRotation.Roll, 0.f, 0.01f))
	{
		bCorrectingPortalRotation = false;
	}
}

void APortalPlayer::LimitMoveComponentVelocity()
{
	if (const auto MoveComponent = GetCharacterMovement()) {
		auto Velocity = MoveComponent->Velocity;
		const float SpeedSq = Velocity.SizeSquared();

		if (SpeedSq > FMath::Square(MaxLinearVelocity)) {
			Velocity *= MaxLinearVelocity / FMath::Sqrt(SpeedSq);
			MoveComponent->Velocity = Velocity;
		}
	}
}