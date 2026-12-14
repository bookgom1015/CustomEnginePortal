// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/HardLightBridgeEmitter.h"
#include "Components/PortalPathComponent.h"
#include "Components/BoxComponent.h"

// Sets default values
AHardLightBridgeEmitter::AHardLightBridgeEmitter()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;

	PortalPathComponent = CreateDefaultSubobject<UPortalPathComponent>(TEXT("PortalPathComponent"));

	EmitterLocation = CreateDefaultSubobject<USceneComponent>(TEXT("EmitterLocation"));
	EmitterLocation->SetupAttachment(MeshComponent);
}

// Called when the game starts or when spawned
void AHardLightBridgeEmitter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AHardLightBridgeEmitter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsValid(PortalPathComponent))
	{
		PortalPathComponent->SetStartPoint(EmitterLocation->GetComponentLocation());

		const auto& Segments = PortalPathComponent->GetSegments();
		const auto SegmentCount = Segments.Num();
		while (BridgeCollisionBoxes.Num() < SegmentCount)
		{
			auto& NewBox = BridgeCollisionBoxes.Emplace_GetRef();

			NewBox = NewObject<UBoxComponent>(this);
			NewBox->SetupAttachment(GetRootComponent());
			NewBox->SetCollisionProfileName("HardLightBridge");
			NewBox->RegisterComponent();
		}

		for (int32 i = 0; i < BridgeCollisionBoxes.Num(); ++i)
		{
			if (i < PortalPathComponent->GetSegments().Num())
			{
				const auto& Segment = PortalPathComponent->GetSegments()[i];
				const auto& Box = BridgeCollisionBoxes[i];

				const auto CurrentLocation = Box->GetComponentLocation();
				const auto CurrentRotation = Box->GetComponentRotation();

				const auto NewCenter = Segment.Start + (Segment.End - Segment.Start) * 0.5f;
				const auto NewRotation = FRotationMatrix::MakeFromXZ(
					Segment.End - Segment.Start,
					Segment.Up
				).Rotator();

				const auto Distance = FVector::Distance(CurrentLocation, NewCenter);
				const auto RotationDifference = FQuat::ErrorAutoNormalize(CurrentRotation.Quaternion(), NewRotation.Quaternion());

				if (Distance > 1.f || RotationDifference > 0.01f)
				{
					const auto Extent = FVector((Segment.End - Segment.Start).Size() * 0.5f, BridgeWidth * 0.5f, BridgeThickness);

					Box->SetWorldLocation(NewCenter);
					Box->SetWorldRotation(NewRotation);
					Box->SetBoxExtent(Extent);
					Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					Box->SetHiddenInGame(false);
				}
			}
		}

		for (int32 Index = SegmentCount, Count = BridgeCollisionBoxes.Num(); Index < Count; ++Index)
		{
			auto& Box = BridgeCollisionBoxes[Index];
			Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Box->SetHiddenInGame(true);
		}
	}
}

