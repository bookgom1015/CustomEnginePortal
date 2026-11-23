// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/LaserEmitter.h"
#include "Actors/LaserReceiver.h"
#include "Components/PortalPathComponent.h"

// Sets default values
ALaserEmitter::ALaserEmitter()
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
void ALaserEmitter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ALaserEmitter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsValid(PortalPathComponent))
	{
		PortalPathComponent->SetStartPoint(EmitterLocation->GetComponentLocation());

		if (const auto LaserReceiver = Cast<ALaserReceiver>(PortalPathComponent->GetHitActor()))
		{
			LaserReceiver->Activate();
		}
	}
}

