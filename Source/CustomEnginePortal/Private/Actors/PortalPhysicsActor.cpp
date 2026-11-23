// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/PortalPhysicsActor.h"
#include "Actors/Portal.h"
#include "WorldSubsystems/PortalManager.h"
#include "NiagaraComponent.h"
#include "CollisionDisablerFunctionLibrary.h"

// Sets default values
APortalPhysicsActor::APortalPhysicsActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMeshComponent->SetCollisionProfileName(TEXT("GrabbableActor"));
	RootComponent = StaticMeshComponent;

	DissolveEffectNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DissolveEffectNiagaraComponent"));
	DissolveEffectNiagaraComponent->SetupAttachment(RootComponent);

	ADD_BUTTON_ACTIVATOR_TAG
}

// Called when the game starts or when spawned
void APortalPhysicsActor::BeginPlay()
{
	Super::BeginPlay();

	CloneMeshComponent = NewObject<UStaticMeshComponent>(this, TEXT("CloneMeshComponent"));
	if (IsValid(StaticMeshComponent) && IsValid(CloneMeshComponent))
	{
		CloneMeshComponent->SetCollisionProfileName(TEXT("GrabbableActor"));
		CloneMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CloneMeshComponent->SetMobility(EComponentMobility::Movable);
		CloneMeshComponent->SetSimulatePhysics(false);
		CloneMeshComponent->SetComponentTickEnabled(false);
		CloneMeshComponent->RegisterComponent();

		CloneMeshComponent->SetStaticMesh(StaticMeshComponent->GetStaticMesh());

		const int32 MaterialCount = StaticMeshComponent->GetNumMaterials();
		for (int32 i = 0; i < MaterialCount; ++i)
			CloneMeshComponent->SetMaterial(i, StaticMeshComponent->GetMaterial(i));

		CloneMeshComponent->SetNotifyRigidBodyCollision(true);
		CloneMeshComponent->OnComponentHit.AddDynamic(this, &APortalPhysicsActor::OnMeshHit);
	}

	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
		PortalManager->RegisterPhysicsActor(this);

	InitializeMaterials();
}

void APortalPhysicsActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
		PortalManager->UnregisterPhysicsActor(this);

	Super::EndPlay(EndPlayReason);
}

// Called every frame
void APortalPhysicsActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	LimitPhysicsVelocity();

	if (bIsFizzling)
		Fizzle(DeltaTime);
}

void APortalPhysicsActor::OnMeshHit(
	UPrimitiveComponent* HitComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& Hit)
{

}

void APortalPhysicsActor::UpdateCloneMeshComponent()
{
	if (!IsValid(CloneMeshComponent) || !IsValid(StaticMeshComponent)) return;

	if (TargetPortal.IsValid() && TargetPortal->GetLinkedPortal()) 
	{
		const auto TransformedLocation = TargetPortal->TransformLocationToLinkedPortal(GetActorLocation());
		const auto TransformedRotation = TargetPortal->TransformRotationToLinkedPortal(GetActorRotation());

		CloneMeshComponent->SetWorldLocationAndRotation
		(
			TransformedLocation,
			TransformedRotation,
			false,
			nullptr,
			ETeleportType::None
		);

		CloneMeshComponent->SetWorldScale3D(StaticMeshComponent->GetComponentScale());
		CloneMeshComponent->SetHiddenInGame(false);
		CloneMeshComponent->SetVisibility(true, true);
		//CloneMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		//
		//const auto CollisionModified = UCollisionDisablerFunctionLibrary::IsCollisionDisabled
		//(
		//	StaticMeshComponent,
		//	CloneMeshComponent
		//);		
		//if (!CollisionModified)
		//{
		//	UCollisionDisablerFunctionLibrary::DisableCollision_SingleBodyVsSingleBody
		//	(
		//		StaticMeshComponent,
		//		CloneMeshComponent
		//	);
		//}
	}
	else
	{
		CloneMeshComponent->SetHiddenInGame(true);
		CloneMeshComponent->SetVisibility(false, true);
		CloneMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void APortalPhysicsActor::StartFizzle()
{
	if (bIsFizzling) return;

	bIsFizzling = true;
	bCanGrab = false;
	FizzleAlpha = 0.f;

	LastVelocity = StaticMeshComponent->GetComponentVelocity();
	LastAngularVelocity = StaticMeshComponent->GetPhysicsAngularVelocityInDegrees();

	StaticMeshComponent->SetSimulatePhysics(false);
}

void APortalPhysicsActor::SetTargetPortal(APortal* const NewTargetPortal)
{
	TargetPortal = NewTargetPortal;
}

void APortalPhysicsActor::ResetTargetPortal(APortal* const NewTargetPortal)
{
	if (TargetPortal == NewTargetPortal) TargetPortal.Reset();
}

void APortalPhysicsActor::InitializeMaterials()
{
	if (!IsValid(StaticMeshComponent)) return;

	const auto MaterialCount = StaticMeshComponent->GetNumMaterials();

	MIDs.SetNum(MaterialCount);

	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		if (!IsValid(MIDs[MaterialIndex]))
		{
			MIDs[MaterialIndex] = StaticMeshComponent->CreateAndSetMaterialInstanceDynamic(MaterialIndex);
		}
	}
}

void APortalPhysicsActor::Fizzle(float DeltaTime)
{
	if(MIDs.Num() != StaticMeshComponent->GetNumMaterials())
	{
		InitializeMaterials();
	}

	FizzleAlpha = FMath::Clamp(FizzleAlpha + DeltaTime * FizzleSpeed, 0.f, 1.f);

	for (auto MaterialMID : MIDs)
	{
		if (IsValid(MaterialMID))
		{
			MaterialMID->SetScalarParameterValue(TEXT("Alpha"), FizzleAlpha);
		}
	}

	const FVector NewLocation = GetActorLocation() + LastVelocity * DeltaTime;

	SetActorLocation(NewLocation);

	const FRotator NewRotation = GetActorRotation() + FRotator(LastAngularVelocity.Rotation() * DeltaTime);

	SetActorRotation(NewRotation);

	LastVelocity = FMath::Lerp(LastVelocity, FVector(0.f, 0.f, 120.f), FMath::Clamp(DeltaTime * FizzleSpeed * 2.f, 0.f, 1.f));

	if (IsValid(DissolveEffectNiagaraComponent))
	{
		DissolveEffectNiagaraComponent->SetVariableFloat(TEXT("Alpha"), FizzleAlpha);
	}

	if (FizzleAlpha >= 1.f)
	{
		bIsFizzling = false;
		
		for (auto MaterialMID : MIDs)
		{
			if (IsValid(MaterialMID))
			{
				MaterialMID->SetScalarParameterValue(TEXT("IsDead"), 1.f);
			}
		}

		FTimerHandle DummyHandle;
		GetWorldTimerManager().SetTimer(
			DummyHandle, 
			FTimerDelegate::CreateWeakLambda(
				this,
				[this]()
				{
					Destroy();
				}
			),
			2.f,
			false
		);
	}
}

void APortalPhysicsActor::LimitPhysicsVelocity()
{
	if (IsValid(StaticMeshComponent))
	{
		auto Velocity = StaticMeshComponent->GetPhysicsLinearVelocity();
		const float SpeedSq = Velocity.SizeSquared();

		if (SpeedSq > FMath::Square(MaxLinearVelocity)) {
			Velocity *= MaxLinearVelocity / FMath::Sqrt(SpeedSq);
			StaticMeshComponent->SetPhysicsLinearVelocity(Velocity);
		}
	}
}