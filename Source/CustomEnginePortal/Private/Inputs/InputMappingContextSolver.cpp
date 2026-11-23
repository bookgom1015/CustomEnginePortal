// Fill out your copyright notice in the Description page of Project Settings.


#include "Inputs/InputMappingContextSolver.h"

#include "EnhancedInputComponent.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedInputSubsystems.h"

#include "InputMappingContext.h"
#include "InputAction.h"

void UInputMappingContextSolver::AddMappingContext(AController* Controller) 
{
	ClearAndBuildActions();

	const auto PlayerController = Cast<APlayerController>(Controller);
	if (!PlayerController) return;

	if (const auto LocalPlayer = PlayerController->GetLocalPlayer()) 
	{
		if (const auto Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()) 
		{
			Subsystem->ClearAllMappings();

			for (const auto Context : MappingContexts) 
			{
				if (Context == nullptr) continue;
				Subsystem->AddMappingContext(Context, 0);
			}
		}
	}
}

void UInputMappingContextSolver::ClearAll() 
{
	MappingContexts.Empty();
	Actions.Empty();
}

const UInputAction* UInputMappingContextSolver::FindActionByName(const FString& Name) const 
{
	if (Actions.Contains(Name)) return Actions[Name];
	return nullptr;
}

void UInputMappingContextSolver::ClearAndBuildActions() 
{
	Actions.Empty();

	for (const auto Context : MappingContexts) 
	{
		if (!Context) continue;

		for (const auto& Mapping : Context->GetMappings()) 
		{
			if (!IsValid(Mapping.Action)) continue;

			const auto ActionName = Mapping.Action->GetName();
			if (Actions.Contains(ActionName)) continue;

			Actions.Add(ActionName, Mapping.Action);
		}
	}
}