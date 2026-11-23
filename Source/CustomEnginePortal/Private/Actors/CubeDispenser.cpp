// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/CubeDispenser.h"
#include "Actors/PortalPhysicsActor.h"

ACubeDispenser::ACubeDispenser()
{
	PrimaryActorTick.bCanEverTick = true;

	DispenserMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DispenserMesh"));
	RootComponent = DispenserMesh;

	SpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(RootComponent);
}

void ACubeDispenser::BeginPlay()
{
	Super::BeginPlay();
}

void ACubeDispenser::Interact()
{
	if (const auto World = GetWorld())
	{
		if (IsValid(SpawnedCube))
		{
			SpawnedCube->Destroy();
			SpawnedCube = nullptr;
		}

		SpawnedCube = World->SpawnActor<APortalPhysicsActor>(CubeClass, SpawnPoint->GetComponentTransform());

		if (const auto Primitive = SpawnedCube->GetStaticMeshComponent())
		{
			Primitive->SetCollisionProfileName(TEXT("GrabbableActor"));
			Primitive->SetMassOverrideInKg(NAME_None, 40.f);

			Primitive->SetSimulatePhysics(true);

			Primitive->SetWorldLocation(SpawnPoint->GetComponentLocation());
		}
	}
}