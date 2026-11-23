#pragma once

#include "CoreMinimal.h"
#include "PortalTypes.generated.h"

class APortal;
class APortalPlayer;
class UPortalPhysicsHandleComponent;
class UNiagaraComponent;
class UAudioComponent;

#define BUTTON_ACTIVATOR_TAG TEXT("ButtonActivator")
#define ADD_BUTTON_ACTIVATOR_TAG { Tags.Add(BUTTON_ACTIVATOR_TAG); }

#define PORTABLE_SURFACE_TAG TEXT("PortableSurface")
#define ADD_PORTABLE_SURFACE_TAG { Tags.Add(PORTABLE_SURFACE_TAG); }

UENUM(BlueprintType)
enum class EPortalSlot : uint8 
{
    Primary   UMETA(DisplayName = "Primary"),
    Secondary UMETA(DisplayName = "Secondary")
};

USTRUCT(BlueprintType)
struct FPortalPair 
{
    GENERATED_BODY()

    UPROPERTY(VisibleInstanceOnly, Category = "Portal")
    TObjectPtr<APortal> Primary;
    
    UPROPERTY(VisibleInstanceOnly, Category = "Portal")
    TObjectPtr<APortal> Secondary;
    
    UPROPERTY(VisibleInstanceOnly, Category = "Portal")
    TObjectPtr<APortalPlayer> Owner;
};

USTRUCT(BlueprintType)
struct FPortalGrabInfo 
{
    GENERATED_BODY()

    UPROPERTY(VisibleInstanceOnly, Category = "Grab")
    TWeakObjectPtr<UPortalPhysicsHandleComponent> Handle;
    
    UPROPERTY(VisibleInstanceOnly, Category = "Grab")
    TWeakObjectPtr<APortalPlayer> Grabber;
};

USTRUCT()
struct FPortalPathSegment
{
    GENERATED_BODY()

    FVector Start;
    FVector End;

    FVector Forward;
    FVector Up;

	FVector ImpactNormal;
};

USTRUCT()
struct FPortalPathSegmentInstance
{
    GENERATED_BODY()

    UPROPERTY(Transient)
    TObjectPtr<UNiagaraComponent> NiagaraComponent;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> AudioComponent;

    bool bActive = false;
};

USTRUCT()
struct FExcursionActor
{
    GENERATED_BODY()

	FPortalPathSegment Segment;

    UPROPERTY()
	TWeakObjectPtr<AActor> Actor;

    bool operator==(const FExcursionActor& Other) const
    {
        return Actor == Other.Actor;
    }
};