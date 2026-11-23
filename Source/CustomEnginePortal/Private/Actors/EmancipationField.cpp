// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/EmancipationField.h"
#include "Actors/PortalPhysicsActor.h"
#include "Characters/PortalPlayer.h"
#include "WorldSubsystems/PortalManager.h"

// Sets default values
AEmancipationField::AEmancipationField()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	EmancipationFieldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EmancipationFieldMesh"));
	EmancipationFieldMesh->SetCollisionProfileName(TEXT("EmanicipationField"));
	RootComponent = EmancipationFieldMesh;
}

// Called when the game starts or when spawned
void AEmancipationField::BeginPlay()
{
	Super::BeginPlay();
	
    EmancipationFieldMesh->OnComponentBeginOverlap.AddDynamic
    (
        this,
        &AEmancipationField::OnTriggerBeginOverlap
    );
}

// Called every frame
void AEmancipationField::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AEmancipationField::OnTriggerBeginOverlap(
    UPrimitiveComponent* OverlappedComp,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
	if (const auto PortalPlayer = Cast<APortalPlayer>(OtherActor))
    {
        if (const auto World = GetWorld())
        {
            if (const auto PortalManager = World->GetSubsystem<UPortalManager>())
            {
				PortalManager->ClearPortals(PortalPlayer);
            }
        }
    }
    else if (const auto PhysicsActor = Cast<APortalPhysicsActor>(OtherActor))
    {
        if (PhysicsActor->IsGrabbed())
        {
            if (const auto GrabbedComponent = PhysicsActor->GetComponentByClass<UPrimitiveComponent>())
            {
                if (const auto World = GetWorld())
                {
                    if (const auto PortalManager = World->GetSubsystem<UPortalManager>())
                    {
						FPortalGrabInfo GrabInfo;
						PortalManager->GetGrabbedObjectInfo(GrabbedComponent, GrabInfo);

                        GrabInfo.Grabber->ReleaseGrab();
                    }
                }
            }
        }

        PhysicsActor->StartFizzle();
    }
}