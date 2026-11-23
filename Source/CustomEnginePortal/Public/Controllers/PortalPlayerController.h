// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "PortalPlayerController.generated.h"

class UInputMappingContextSolver;

/**
 * 
 */
UCLASS()
class CUSTOMENGINEPORTAL_API APortalPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APortalPlayerController();
	
protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

protected:
	void InputMove(const FInputActionValue& Value);
	void InputLook(const FInputActionValue& Value);

	void InputPrimaryActionTriggered(const FInputActionValue& Value);
	void InputSecondaryActionTriggered(const FInputActionValue& Value);

	void InputJumpStarted(const FInputActionValue& Value);
	void InputJumpCompleted(const FInputActionValue& Value);

	void InputGrabTriggered(const FInputActionValue& Value);

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input", Instanced, meta = (AllowPrivateAccess = "true"))
	UInputMappingContextSolver* InputMappingContextSolver;	
};
