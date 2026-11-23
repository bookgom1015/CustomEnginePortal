// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/PortalPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Inputs/InputMappingContextSolver.h"
#include "Characters/PortalPlayer.h"

APortalPlayerController::APortalPlayerController() {
	bShowMouseCursor = false;

	InputMappingContextSolver = CreateDefaultSubobject<UInputMappingContextSolver>(TEXT("InputMappingContextSolver"));
}

void APortalPlayerController::BeginPlay() {
	Super::BeginPlay();

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

void APortalPlayerController::SetupInputComponent() {
	Super::SetupInputComponent();

	InputMappingContextSolver->AddMappingContext(this);

	if (auto EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent)) {
		if (const auto Action = InputMappingContextSolver->FindActionByName(TEXT("IA_Move")))
			EnhancedInput->BindAction(
				Action, ETriggerEvent::Triggered, this, &APortalPlayerController::InputMove);

		if (const auto Action = InputMappingContextSolver->FindActionByName(TEXT("IA_Look")))
			EnhancedInput->BindAction(
				Action, ETriggerEvent::Triggered, this, &APortalPlayerController::InputLook);

		if (const auto Action = InputMappingContextSolver->FindActionByName(TEXT("IA_PrimaryAction"))) 
			EnhancedInput->BindAction(
				Action, ETriggerEvent::Triggered, this, &APortalPlayerController::InputPrimaryActionTriggered);

		if (const auto Action = InputMappingContextSolver->FindActionByName(TEXT("IA_SecondaryAction"))) 
			EnhancedInput->BindAction(
				Action, ETriggerEvent::Triggered, this, &APortalPlayerController::InputSecondaryActionTriggered);

		if (const auto Action = InputMappingContextSolver->FindActionByName(TEXT("IA_Jump")))
		{
			EnhancedInput->BindAction(
				Action, ETriggerEvent::Started, this, &APortalPlayerController::InputJumpStarted);
			EnhancedInput->BindAction(
				Action, ETriggerEvent::Completed, this, &APortalPlayerController::InputJumpCompleted);
		}

		if (const auto Action = InputMappingContextSolver->FindActionByName(TEXT("IA_Grab"))) 
			EnhancedInput->BindAction(
				Action, ETriggerEvent::Triggered, this, &APortalPlayerController::InputGrabTriggered);
	}
}

void APortalPlayerController::InputMove(const FInputActionValue& Value) {
	const auto MoveValue = Value.Get<FVector2D>();

	if (auto PortalCharacter = Cast<APortalPlayer>(GetPawn()))
		PortalCharacter->Move(MoveValue);
}

void APortalPlayerController::InputLook(const FInputActionValue& Value) {
	const auto LookValue = Value.Get<FVector2D>();

	if (auto PortalCharacter = Cast<APortalPlayer>(GetPawn()))
		PortalCharacter->Look(LookValue);
}

void APortalPlayerController::InputPrimaryActionTriggered(const FInputActionValue& Value) {
	if (auto PortalCharacter = Cast<APortalPlayer>(GetPawn()))
		PortalCharacter->PlacePrimaryPortal();
}

void APortalPlayerController::InputSecondaryActionTriggered(const FInputActionValue& Value) {
	if (auto PortalCharacter = Cast<APortalPlayer>(GetPawn()))
		PortalCharacter->PlaceSecondaryPortal();
}

void APortalPlayerController::InputJumpStarted(const FInputActionValue& Value)
{
	if (auto PortalCharacter = Cast<APortalPlayer>(GetPawn()))
		PortalCharacter->StartJump();
}

void APortalPlayerController::InputJumpCompleted(const FInputActionValue& Value)
{
	if (auto PortalCharacter = Cast<APortalPlayer>(GetPawn()))
		PortalCharacter->StopJump();
}

void APortalPlayerController::InputGrabTriggered(const FInputActionValue& Value) {
	if (auto PortalCharacter = Cast<APortalPlayer>(GetPawn()))
		PortalCharacter->Grab();
}

