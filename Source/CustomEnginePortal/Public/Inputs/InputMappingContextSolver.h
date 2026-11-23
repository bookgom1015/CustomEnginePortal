// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "InputMappingContextSolver.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API UInputMappingContextSolver : public UObject
{
	GENERATED_BODY()
	
	
public:
	void AddMappingContext(AController* Controller);
	void ClearAll();

	const UInputAction* FindActionByName(const FString& Name) const;

private:
	void ClearAndBuildActions();

private:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TArray<const UInputMappingContext* const> MappingContexts;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TMap<FString, const UInputAction* const> Actions;	
};
