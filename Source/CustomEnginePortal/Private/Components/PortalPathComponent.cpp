// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PortalPathComponent.h"
#include "Components/AudioComponent.h"
#include "Actors/Portal.h"
#include "Actors/ReflectionCube.h"
#include "Sound/SoundBase.h"
#include "WorldSubsystems/PortalManager.h"
#include "NiagaraComponent.h"

// Sets default values for this component's properties
UPortalPathComponent::UPortalPathComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UPortalPathComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...

	if (const auto Owner = GetOwner())
	{
		if (StartPointNiagaraSystem)
		{
			StartPointSegmentInstance.NiagaraComponent = NewObject<UNiagaraComponent>(Owner);
			StartPointSegmentInstance.NiagaraComponent->SetupAttachment(Owner->GetRootComponent());
			StartPointSegmentInstance.NiagaraComponent->SetAutoActivate(false);
			if (StartPointNiagaraSystem)
			{
				StartPointSegmentInstance.NiagaraComponent->SetAsset(StartPointNiagaraSystem);
			}
			StartPointSegmentInstance.NiagaraComponent->RegisterComponent();

			StartPointSegmentInstance.AudioComponent = NewObject<UAudioComponent>(Owner);
			StartPointSegmentInstance.AudioComponent->SetupAttachment(Owner->GetRootComponent());			
			StartPointSegmentInstance.AudioComponent->SetAutoActivate(false);
			if (IsValid(StartPointSound))
			{
				StartPointSegmentInstance.AudioComponent->SetSound(StartPointSound);
			}
			if (IsValid(SegmentSoundAttenuation))
			{
				StartPointSegmentInstance.AudioComponent->AttenuationSettings = SegmentSoundAttenuation;
			}
			StartPointSegmentInstance.AudioComponent->RegisterComponent();
		}
		if (EndPointNiagaraSystem)
		{
			EndPointSegmentInstance.NiagaraComponent = NewObject<UNiagaraComponent>(Owner);
			EndPointSegmentInstance.NiagaraComponent->SetupAttachment(Owner->GetRootComponent());
			EndPointSegmentInstance.NiagaraComponent->SetAutoActivate(false);
			if (EndPointNiagaraSystem)
			{
				EndPointSegmentInstance.NiagaraComponent->SetAsset(EndPointNiagaraSystem);
			}
			EndPointSegmentInstance.NiagaraComponent->RegisterComponent();

			EndPointSegmentInstance.AudioComponent = NewObject<UAudioComponent>(Owner);
			EndPointSegmentInstance.AudioComponent->SetupAttachment(Owner->GetRootComponent());
			EndPointSegmentInstance.AudioComponent->SetAutoActivate(false);
			if (IsValid(EndPointSound))
			{
				EndPointSegmentInstance.AudioComponent->SetSound(EndPointSound);
			}
			if (IsValid(SegmentSoundAttenuation))
			{
				EndPointSegmentInstance.AudioComponent->AttenuationSettings = SegmentSoundAttenuation;
			}
			EndPointSegmentInstance.AudioComponent->RegisterComponent();
		}
	}
}


// Called every frame
void UPortalPathComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateSegments();
	UpdateSegmentInstances();
	UpdateReflectionCubes();
}

void UPortalPathComponent::UpdateSegments()
{
	if (const auto World = GetWorld())
	{
		Segments.Empty();

		const auto Owner = GetOwner();
		const auto EndPoint = StartPoint + Owner->GetActorForwardVector() * TraceStep;

		const auto ForwardVector = Owner->GetActorForwardVector();
		const auto UpVector = Owner->GetActorUpVector();

		ArrangeSegments(World, StartPoint, EndPoint, ForwardVector, UpVector, 0);
	}
}

void UPortalPathComponent::UpdateStartAndEndPointSegmentInstances()
{
	if (Segments.Num() > 0)
	{
		const auto StartPointNiagaraComponent = StartPointSegmentInstance.NiagaraComponent;
		if (IsValid(StartPointNiagaraComponent))
		{
			StartPointNiagaraComponent->SetWorldLocation(FVector(Segments[0].Start));

			if (!StartPointNiagaraComponent->IsActive())
			{
				StartPointNiagaraComponent->Activate(true);
			}
		}
		const auto StartPointAudioComponent = StartPointSegmentInstance.AudioComponent;
		if (IsValid(StartPointAudioComponent))
		{
			StartPointAudioComponent->SetWorldLocation(FVector(Segments[0].Start));

			if (!StartPointAudioComponent->IsPlaying())
			{
				StartPointAudioComponent->Play();
			}
		}

		const auto EndPointNiagaraComponent = EndPointSegmentInstance.NiagaraComponent;
		if (IsValid(EndPointNiagaraComponent))
		{
			EndPointNiagaraComponent->SetWorldLocation(FVector(Segments.Last().End));
			EndPointNiagaraComponent->SetVariableVec3(TEXT("User.ImpactNormal"), FVector(Segments.Last().ImpactNormal));

			if (!EndPointNiagaraComponent->IsActive())
			{
				EndPointNiagaraComponent->Activate(true);
			}
		}
		const auto EndPointAudioComponent = EndPointSegmentInstance.AudioComponent;
		if (IsValid(EndPointAudioComponent))
		{
			EndPointAudioComponent->SetWorldLocation(FVector(Segments.Last().End));

			if (!EndPointAudioComponent->IsPlaying())
			{
				EndPointAudioComponent->Play();
			}
		}
	}
	else
	{
		if (IsValid(StartPointSegmentInstance.NiagaraComponent))
		{
			StartPointSegmentInstance.NiagaraComponent->Deactivate();
		}
		if (IsValid(StartPointSegmentInstance.AudioComponent))
		{
			StartPointSegmentInstance.AudioComponent->Stop();
		}

		if (IsValid(EndPointSegmentInstance.NiagaraComponent))
		{
			EndPointSegmentInstance.NiagaraComponent->Deactivate();
		}
		if (IsValid(EndPointSegmentInstance.AudioComponent))
		{
			EndPointSegmentInstance.AudioComponent->Stop();
		}
	}
}

void UPortalPathComponent::UpdateSegmentInstances()
{
	const auto SegmentCount = Segments.Num();
	const auto Owner = GetOwner();
	while (SegmentInstances.Num() < SegmentCount)
	{
		auto& NewInstance = SegmentInstances.Emplace_GetRef();

		NewInstance.NiagaraComponent = NewObject<UNiagaraComponent>(Owner);
		NewInstance.NiagaraComponent->SetupAttachment(Owner->GetRootComponent());
		NewInstance.NiagaraComponent->SetAsset(SegmentNiagaraSystem);
		NewInstance.NiagaraComponent->SetAutoActivate(false);
		NewInstance.NiagaraComponent->RegisterComponent();

		NewInstance.AudioComponent = NewObject<UAudioComponent>(Owner);

		NewInstance.AudioComponent->SetupAttachment(Owner->GetRootComponent());
		if (IsValid(SegmentSound))
		{
			NewInstance.AudioComponent->SetSound(SegmentSound);
		}
		if (IsValid(SegmentSoundAttenuation))
		{
			NewInstance.AudioComponent->AttenuationSettings = SegmentSoundAttenuation;
		}
		NewInstance.AudioComponent->bAutoActivate = false;
		NewInstance.AudioComponent->RegisterComponent();

		NewInstance.bActive = false;
	}

	UpdateStartAndEndPointSegmentInstances();

	for (int32 Index = 0; Index < SegmentCount; ++Index)
	{
		UpdateNiagaraVariables(SegmentInstances[Index], Segments[Index]);
	}

	for (int32 Index = SegmentCount, Count = SegmentInstances.Num(); Index < Count; ++Index)
	{
		auto& SegmentInstance = SegmentInstances[Index];
		if (IsValid(SegmentInstance.NiagaraComponent))
		{
			SegmentInstance.NiagaraComponent->DeactivateImmediate();
		}
		if (IsValid(SegmentInstance.AudioComponent))
		{
			SegmentInstance.AudioComponent->Stop();
		}
		SegmentInstance.bActive = false;
	}
}

void UPortalPathComponent::UpdateNiagaraVariables(FPortalPathSegmentInstance& SegmentInstance, const FPortalPathSegment& Segment)
{
	const auto Niagara = SegmentInstance.NiagaraComponent;
	const auto Audio = SegmentInstance.AudioComponent;

	if (IsValid(Niagara))
	{
		Niagara->SetVariableVec3(TEXT("User.BeamStart"), Segment.Start);
		Niagara->SetVariableVec3(TEXT("User.BeamEnd"), Segment.End);
		Niagara->SetVariableVec3(TEXT("User.UpVector"), Segment.Up);

		const auto RightVector = FVector::CrossProduct(Segment.Up, Segment.Forward);

		Niagara->SetVariableVec3(TEXT("User.RightVector"), RightVector);

		const auto BeamLength = FVector::Distance(Segment.Start, Segment.End);

		Niagara->SetVariableFloat(TEXT("User.BeamLength"), BeamLength);

		// 실제 Niagara 상태 기준
		if (!Niagara->IsActive())
		{
			Niagara->Activate(true);
		}
	}

	if (IsValid(Audio))
	{
		const auto SegmentCenter = (Segment.Start + Segment.End) * 0.5f;
		Audio->SetWorldLocation(SegmentCenter);

		if (!Audio->IsPlaying())
		{
			Audio->Play();
		}
	}

	SegmentInstance.bActive = true;
}

void UPortalPathComponent::UpdateReflectionCubes()
{
	for (const auto& ReflectionCube : ActiveReflectionCubes)
	{
		if (!NewReflectionCubes.Contains(ReflectionCube))
		{
			if (ReflectionCube.IsValid())
			{
				ReflectionCube->DeactivateEmissionEffect();
			}
		}
	}

	for (const auto& ReflectionCube : NewReflectionCubes)
	{
		if (!ActiveReflectionCubes.Contains(ReflectionCube))
		{
			if (ReflectionCube.IsValid())
			{
				ReflectionCube->ActivateEmissionEffect();
			}
		}
	}

	ActiveReflectionCubes = NewReflectionCubes;
	NewReflectionCubes.Empty();
}

void UPortalPathComponent::ArrangeSegments(
	const UWorld* const World,
	FVector InStartPoint, 
	FVector EndPoint, 
	FVector ForwardVector, 
	FVector UpVector,
	uint32 Level,
	const AActor* const IgnoredActor)
{
	FCollisionQueryParams QueryParams;
	if (IsValid(IgnoredActor))
	{
		QueryParams.AddIgnoredActor(IgnoredActor);

		if (const auto Portal = Cast<APortal>(IgnoredActor))
		{
			if (const auto PortalManager = GetWorld()->GetSubsystem<UPortalManager>())
			{
				if (const auto SurfaceActor = PortalManager->GetSurfaceActorForPortal(Portal))
				{
					QueryParams.AddIgnoredActor(SurfaceActor);
				}
			}
		}
	}

	FHitResult HitResult;
	const auto bHit = World->LineTraceSingleByChannel
	(
		HitResult,
		InStartPoint,
		EndPoint,
		bIsLaser ? ECC_GameTraceChannel7 : ECC_GameTraceChannel6,
		QueryParams
	);

	if (!bHit)
	{
		Segments.Add({ InStartPoint, EndPoint, ForwardVector, UpVector, FVector::ZeroVector });

		HitActor = nullptr;

		return;
	}

	if (Level > 0) {
		const auto PrevSgementIndex = Level - 1;
		const auto& PrevSegment =  Segments[PrevSgementIndex];

		const auto IsCloseStartPoint = FVector::Dist(PrevSegment.Start, InStartPoint) < 0.5f;
		const auto IsCloseEndPoint = FVector::Dist(PrevSegment.End, HitResult.ImpactPoint) < 0.5f;

		if (IsCloseStartPoint && IsCloseEndPoint)
		{
			return;
		}
	}

	HitActor = HitResult.GetActor();

	Segments.Add({ InStartPoint, HitResult.ImpactPoint, ForwardVector, UpVector, HitResult.ImpactNormal });

	if (Level >= MaxRecursionLevel) return;

	if (const auto Portal = Cast<APortal>(HitResult.GetActor()))
	{
		if (const auto LinkedPortal = Portal->GetLinkedPortal())
		{
			const auto NewForwardVector = Portal->TransformDirectionToLinkedPortal(ForwardVector);
			const auto NewUpVector = Portal->TransformDirectionToLinkedPortal(UpVector);

			const auto NewStartPoint = Portal->TransformLocationToLinkedPortal(HitResult.ImpactPoint);
			const auto NewEndPoint = NewStartPoint + NewForwardVector * (TraceStep - HitResult.Distance);

			ArrangeSegments(World, NewStartPoint, NewEndPoint, NewForwardVector, NewUpVector, Level + 1, LinkedPortal);
		}
	}
	else if (const auto ReflectionCube = Cast<AReflectionCube>(HitResult.GetActor()))
	{
		if (bIsLaser)
		{                                                                                                                                           
			const auto NewForwardVector = ReflectionCube->GetEmitterForwardVector();
			const auto NewUpVector = ReflectionCube->GetEmitterUpVector();
			
			const auto NewStartPoint = ReflectionCube->GetEmitterLocation();
			const auto NewEndPoint = NewStartPoint + NewForwardVector * (TraceStep - HitResult.Distance);
			
			ArrangeSegments(World, NewStartPoint, NewEndPoint, NewForwardVector, NewUpVector, Level + 1, ReflectionCube);

			if (!NewReflectionCubes.Contains(ReflectionCube))
			{
				NewReflectionCubes.Add(ReflectionCube);
			}
		}
		
	}
}