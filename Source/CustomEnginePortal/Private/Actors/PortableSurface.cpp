// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/PortableSurface.h"
#include "../PortalTypes.h"

// Sets default values
APortableSurface::APortableSurface()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;

	MeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
	MeshComponent->SetMobility(EComponentMobility::Static);

	ADD_PORTABLE_SURFACE_TAG
}

// Called when the game starts or when spawned
void APortableSurface::BeginPlay()
{
	Super::BeginPlay();
	

}
