// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/ReflectionCube.h"
#include "Components/SceneComponent.h"
#include "NiagaraComponent.h"

AReflectionCube::AReflectionCube()
{
	EmissionEffectNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("EmissionEffectNiagaraComponent"));
	EmissionEffectNiagaraComponent->SetupAttachment(RootComponent);
	EmissionEffectNiagaraComponent->SetAutoActivate(false);

	EmitterLocation = CreateDefaultSubobject<USceneComponent>(TEXT("EmitterLocation"));
	EmitterLocation->SetupAttachment(RootComponent);
}

void AReflectionCube::BeginPlay()
{
	Super::BeginPlay();
}

void AReflectionCube::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
}

void AReflectionCube::ActivateEmissionEffect()
{
	EmissionEffectNiagaraComponent->Activate(true);
}

void AReflectionCube::DeactivateEmissionEffect()
{
	EmissionEffectNiagaraComponent->DeactivateImmediate();
}

FVector AReflectionCube::GetEmitterLocation() const 
{ 
	return EmitterLocation->GetComponentLocation(); 
}

FVector AReflectionCube::GetEmitterForwardVector() const 
{ 
	return EmitterLocation->GetForwardVector(); 
}

FVector AReflectionCube::GetEmitterUpVector() const
{
	return EmitterLocation->GetUpVector();
}