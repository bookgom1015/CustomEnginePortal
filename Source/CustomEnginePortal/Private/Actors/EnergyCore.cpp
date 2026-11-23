// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/EnergyCore.h"
#include "Components/SphereComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"

// Sets default values
AEnergyCore::AEnergyCore()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	SphereComponent->SetCollisionProfileName(TEXT("EnergyCore"));
	SphereComponent->SetSphereRadius(32.f);
	RootComponent = SphereComponent;
}

// Called when the game starts or when spawned
void AEnergyCore::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(SphereComponent))
	{
		SphereComponent->OnComponentBeginOverlap.AddDynamic(
			this,
			&AEnergyCore::OnTriggerBeginOverlap
		);
	}
}

// Called every frame
void AEnergyCore::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	MoveForward(DeltaTime);
}

void AEnergyCore::OnTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	const auto Offset = SweepResult.ImpactNormal * 100.f;

	PlayHitEffect(Offset);
	Destroy();
}

void AEnergyCore::MoveForward(float DeltaTime)
{
	const auto NewLocation = GetActorLocation() + GetActorForwardVector() * DeltaTime * MoveSpeed;
	SetActorLocation(NewLocation);
}

void AEnergyCore::PlayHitEffect(FVector Offset)
{
	if (!HitEffect)
	{
		UE_LOG(LogTemp, Warning, TEXT("HitEffect Niagara System is not assigned."));
		return;
	}

	UNiagaraComponent* SpawnedNiagara = UNiagaraFunctionLibrary::SpawnSystemAtLocation
	(
		this,							// WorldContextObject
		HitEffect,						// 생성할 나이아가라 시스템
		GetActorLocation() + Offset,	// 월드 위치
		GetActorRotation(),				// 월드 회전
		FVector::OneVector,				// 스케일
		true,							// bAutoDestroy
		true,							// bAutoActivate
		ENCPoolMethod::AutoRelease,		// 풀링 방식
		true							// bPreCullCheck
	);
}