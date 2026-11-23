// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/InvisibleTriggerBox.h"
#include "Actors/InteractableActor.h"
#include "Characters/PortalPlayer.h"
#include "Components/BoxComponent.h"

AInvisibleTriggerBox::AInvisibleTriggerBox()
{
	PrimaryActorTick.bCanEverTick = true;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	RootComponent = TriggerBox;

	EditorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EditorMesh"));
	EditorMesh->SetupAttachment(RootComponent);

	EditorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EditorMesh->SetGenerateOverlapEvents(false);
	EditorMesh->SetCastShadow(false);
	EditorMesh->bIsEditorOnly = true;

}

void AInvisibleTriggerBox::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(TriggerBox))
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AInvisibleTriggerBox::OnTriggerBoxBeginOverlap);
		TriggerBox->OnComponentEndOverlap.AddDynamic(this, &AInvisibleTriggerBox::OnTriggerBoxEndOverlap);
	}

	if (EditorMesh)
	{
		EditorMesh->SetVisibility(false);
	}
}

void AInvisibleTriggerBox::OnTriggerBoxBeginOverlap(
	UPrimitiveComponent* OverlappedComponent, 
	AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, 
	int32 OtherBodyIndex, 
	bool bFromSweep, 
	const FHitResult& SweepResult)
{
	if (Cast<APortalPlayer>(OtherActor))
	{
		if (TargetActor.IsValid())
		{
			TargetActor->Interact();
		}
	}
}

void AInvisibleTriggerBox::OnTriggerBoxEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (Cast<APortalPlayer>(OtherActor))
	{
		if (TargetActor.IsValid())
		{
			TargetActor->Interact();
		}
	}
}