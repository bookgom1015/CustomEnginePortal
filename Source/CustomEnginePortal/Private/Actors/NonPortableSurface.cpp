// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/NonPortableSurface.h"


// Sets default values
ANonPortableSurface::ANonPortableSurface()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;

	MeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
	MeshComponent->SetMobility(EComponentMobility::Static);
}

// Called when the game starts or when spawned
void ANonPortableSurface::BeginPlay()
{
	Super::BeginPlay();
	
}
