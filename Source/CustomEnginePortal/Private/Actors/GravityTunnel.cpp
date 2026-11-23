// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/GravityTunnel.h"
#include "Actors/PortalPhysicsActor.h"
#include "Characters/PortalPlayer.h"
#include "Components/PortalPathComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// Sets default values
AGravityTunnel::AGravityTunnel()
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
void AGravityTunnel::BeginPlay()
{
	Super::BeginPlay();

}

// Called every frame
void AGravityTunnel::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsValid(PortalPathComponent))
	{
		PortalPathComponent->SetStartPoint(EmitterLocation->GetComponentLocation());

		if (const auto World = GetWorld())
		{
			TArray<FExcursionActor> NewOverlappedActors;

			const auto& Segments = PortalPathComponent->GetSegments();
			const auto SegmentCount = Segments.Num();
			for (int32 i = 0; i < SegmentCount; ++i)
			{
				TArray<FHitResult> HitResults;
				World->SweepMultiByChannel
				(
					HitResults,
					Segments[i].Start,
					Segments[i].End,
					FQuat::Identity,
					ECC_GameTraceChannel11 /* GravityTunnel */,
					FCollisionShape::MakeSphere(TunnelRadius)
				);

				for (const auto& HitResult : HitResults)
				{
					if (const auto HitActor = HitResult.GetActor())
					{
						FExcursionActor NewExcursionActor;
						NewExcursionActor.Actor = HitActor;
						NewExcursionActor.Segment = Segments[i];
						NewOverlappedActors.Add(NewExcursionActor);
					}
				}

				const bool bHit = HitResults.Num() > 0;

#ifdef ENABLE_DRAW_DEBUG
				const auto Color = bHit ? FColor::Green : FColor::Red;
				DrawDebugSphere
				(
					GetWorld(),
					Segments[i].Start,
					TunnelRadius,
					24,
					Color,
					false,
					0.f
				);
				DrawDebugSphere
				(
					GetWorld(),
					Segments[i].End,
					TunnelRadius,
					24,
					Color,
					false,
					0.f
				);
				DrawDebugLine
				(
					GetWorld(),
					Segments[i].Start,
					Segments[i].End,
					Color,
					false,
					0.f,
					0,
					2.5f
				);
#endif
			}

			for (const auto& NewOverlappedActor : NewOverlappedActors)
			{
				const auto Actor = NewOverlappedActor.Actor.Get();

				if (!IsValid(Actor))
				{
					continue;
				}

				// =========================================================
				// Player
				// =========================================================
				if (const auto PortalPlayer = Cast<APortalPlayer>(Actor))
				{
					const auto CharacterMovement = PortalPlayer->GetCharacterMovement();

					if (!IsValid(CharacterMovement))
					{
						continue;
					}

					// 터널에 처음 진입
					if (!ExcursionOverlappedActors.Contains(NewOverlappedActor))
					{
						CharacterMovement->Velocity = FVector::ZeroVector;

						// 중력 제거
						CharacterMovement->SetMovementMode(MOVE_Flying);
					}

					const auto& Segment = NewOverlappedActor.Segment;

					const auto ToVector = Segment.End - Segment.Start;
					const auto Direction = ToVector.GetSafeNormal();

					if (Direction.IsNearlyZero())
					{
						continue;
					}

					const auto ActorLocation = PortalPlayer->GetActorLocation();
					const auto ToActorVector = ActorLocation - Segment.Start;

					// -----------------------------------------------------
					// 터널 중심축 위치 계산
					// -----------------------------------------------------

					const auto ProjectionLength =
						FVector::DotProduct(ToActorVector, Direction);

					const auto ProjectedLocation =
						Segment.Start + Direction * ProjectionLength;

					// 중심축으로 돌아가기 위한 벡터
					const auto CorrectionVector =
						ProjectedLocation - ActorLocation;

					// -----------------------------------------------------
					// 현재 속도 분리
					// -----------------------------------------------------

					const auto CurrentVelocity =
						CharacterMovement->Velocity;

					const auto CurrentForwardSpeed =
						FVector::DotProduct(CurrentVelocity, Direction);

					const auto ForwardVelocity =
						CurrentForwardSpeed * Direction;

					// 터널 진행 방향을 제외한 횡방향 속도
					const auto LateralVelocity =
						CurrentVelocity - ForwardVelocity;

					// -----------------------------------------------------
					// 횡방향 가속도
					// -----------------------------------------------------

					// 중심으로 당기는 가속도
					const auto CenteringAcceleration =
						CorrectionVector * CenteringStrength;

					// 중심을 지나쳐 진동하는 것을 억제
					const auto DampingAcceleration =
						-LateralVelocity * CenteringDamping;

					const auto LateralAcceleration =
						CenteringAcceleration + DampingAcceleration;

					// -----------------------------------------------------
					// 터널 진행 방향 속도
					// -----------------------------------------------------
					auto NewForwardSpeed =
						CurrentForwardSpeed + ForwardAcceleration * DeltaTime;

					// 역방향 이동 방지 + 최대 속도 제한
					NewForwardSpeed = FMath::Clamp(
						NewForwardSpeed,
						0.f,
						MaxForwardSpeed
					);

					const auto NewForwardVelocity =
						Direction * NewForwardSpeed;

					// -----------------------------------------------------
					// 횡방향 속도 갱신
					// -----------------------------------------------------

					const auto NewLateralVelocity =
						LateralVelocity + LateralAcceleration * DeltaTime;

					// -----------------------------------------------------
					// 최종 속도
					// -----------------------------------------------------

					CharacterMovement->Velocity =
						NewForwardVelocity + NewLateralVelocity;
				}
				// =========================================================
				// Physics Actor
				// =========================================================
				else if (const auto PhysicsActor = Cast<APortalPhysicsActor>(Actor))
				{
					if (!ExcursionOverlappedActors.Contains(NewOverlappedActor))
					{
						if (const auto Primitive =
							Cast<UPrimitiveComponent>(Actor->GetRootComponent()))
						{
							Primitive->SetPhysicsLinearVelocity(FVector::ZeroVector);
							Primitive->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
						}
						else
						{
							continue;
						}
					}

					if (!PhysicsActor->IsGrabbed())
					{
						const auto& Segment = NewOverlappedActor.Segment;

						const auto Primitive =
							Cast<UPrimitiveComponent>(Actor->GetRootComponent());

						if (!IsValid(Primitive) ||
							!Primitive->IsSimulatingPhysics())
						{
							continue;
						}

						Primitive->SetEnableGravity(false);

						const auto ToVector =
							Segment.End - Segment.Start;

						const auto Direction =
							ToVector.GetSafeNormal();

						if (Direction.IsNearlyZero())
						{
							continue;
						}

						const auto ActorLocation =
							Actor->GetActorLocation();

						const auto ToActorVector =
							ActorLocation - Segment.Start;

						// Actor 위치를 터널 중심축에 투영
						const auto ProjectionLength =
							FVector::DotProduct(
								ToActorVector,
								Direction
							);

						const auto ProjectedLocation =
							Segment.Start +
							Direction * ProjectionLength;

						// 중심축으로 돌아가기 위한 벡터
						const auto CorrectionVector =
							ProjectedLocation -
							ActorLocation;

						// 현재 물리 속도
						const auto CurrentVelocity =
							Primitive->GetPhysicsLinearVelocity();

						const auto CurrentForwardSpeed =
							FVector::DotProduct(
								CurrentVelocity,
								Direction
							);

						// 진행 방향 속도
						const auto ForwardVelocity =
							CurrentForwardSpeed *
							Direction;

						// 진행 방향을 제외한 횡방향 속도
						const auto LateralVelocity =
							CurrentVelocity -
							ForwardVelocity;

						// 중심으로 당기는 가속도
						const auto CenteringAcceleration =
							CorrectionVector *
							CenteringStrength;

						// 중심을 지나쳐 진동하는 것을 억제
						const auto DampingAcceleration =
							-LateralVelocity *
							CenteringDamping;

						// 터널 진행 방향으로 미는 가속도
						auto ForwardAccelerationVector =
							FVector::ZeroVector;

						if (CurrentForwardSpeed < MaxForwardSpeed)
						{
							ForwardAccelerationVector =
								Direction *
								ForwardAcceleration;
						}

						// 최종 가속도
						const auto Acceleration =
							ForwardAccelerationVector +
							CenteringAcceleration +
							DampingAcceleration;

						// 질량과 상관없이 동일한 가속도가 적용되도록 Mass 곱하기
						Primitive->AddForce(
							Acceleration *
							Primitive->GetMass()
						);
					}
				}
			}

			// =========================================================
			// 터널에서 빠져나간 Actor 처리
			// =========================================================

			for (const auto& ExcursionActor : ExcursionOverlappedActors)
			{
				const bool bStillInside =
					NewOverlappedActors.ContainsByPredicate(
						[&ExcursionActor](const FExcursionActor& NewActor)
						{
							return NewActor.Actor == ExcursionActor.Actor;
						});

				if (bStillInside)
				{
					continue;
				}

				const auto Actor = ExcursionActor.Actor.Get();

				if (!IsValid(Actor))
				{
					continue;
				}

				// ---------------------------------------------------------
				// Player 종료 처리
				// ---------------------------------------------------------

				if (const auto PortalPlayer = Cast<APortalPlayer>(Actor))
				{
					if (const auto CharacterMovement =
						PortalPlayer->GetCharacterMovement())
					{
						CharacterMovement->SetMovementMode(MOVE_Walking);
					}
				}

				// ---------------------------------------------------------
				// Physics Actor 종료 처리
				// ---------------------------------------------------------

				else if (const auto PhysicsActor =
					Cast<APortalPhysicsActor>(Actor))
				{
					if (const auto Primitive =
						Cast<UPrimitiveComponent>(
							Actor->GetRootComponent()))
					{
						if (Primitive->IsSimulatingPhysics())
						{
							Primitive->SetEnableGravity(true);
						}
					}
				}
			}

			ExcursionOverlappedActors = NewOverlappedActors;

		}
	}
}

