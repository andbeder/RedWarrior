// Copyright Epic Games, Inc. All Rights Reserved.

#include "RedWarriorPlayerController.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "RedWarriorCharacter.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "HarmonicInputComponent.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

ARedWarriorPlayerController::ARedWarriorPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	CachedDestination = FVector::ZeroVector;
	FollowTime = 0.f;
}

void ARedWarriorPlayerController::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();
}

void ARedWarriorPlayerController::SetupInputComponent()
{
	// set up gameplay key bindings
	Super::SetupInputComponent();

	// Add Input Mapping Context
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		// Setup mouse input events
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Started, this, &ARedWarriorPlayerController::OnInputStarted);
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Triggered, this, &ARedWarriorPlayerController::OnSetDestinationTriggered);
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Completed, this, &ARedWarriorPlayerController::OnSetDestinationReleased);
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Canceled, this, &ARedWarriorPlayerController::OnSetDestinationReleased);

		// Setup touch input events
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Started, this, &ARedWarriorPlayerController::OnInputStarted);
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Triggered, this, &ARedWarriorPlayerController::OnTouchTriggered);
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Completed, this, &ARedWarriorPlayerController::OnTouchReleased);
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Canceled, this, &ARedWarriorPlayerController::OnTouchReleased);

		// Setup gamepad/keyboard movement input events
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ARedWarriorPlayerController::OnMove);

		// Setup Harmonic Casting input events
		if (RightStickAction)
		{
			EnhancedInputComponent->BindAction(RightStickAction, ETriggerEvent::Triggered, this, &ARedWarriorPlayerController::OnRightStick);
		}

		if (ChromaticModifierAction)
		{
			EnhancedInputComponent->BindAction(ChromaticModifierAction, ETriggerEvent::Started, this, &ARedWarriorPlayerController::OnChromatic);
			EnhancedInputComponent->BindAction(ChromaticModifierAction, ETriggerEvent::Completed, this, &ARedWarriorPlayerController::OnChromatic);
		}

		// Setup Dash input
		if (DashAction)
		{
			EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Started, this, &ARedWarriorPlayerController::OnDash);
		}

		// Setup Attack input
		if (AttackAction)
		{
			EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &ARedWarriorPlayerController::OnAttack);
		}
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ARedWarriorPlayerController::OnInputStarted()
{
	StopMovement();
}

// Triggered every frame when the input is held down
void ARedWarriorPlayerController::OnSetDestinationTriggered()
{
	// We flag that the input is being pressed
	FollowTime += GetWorld()->GetDeltaSeconds();
	
	// We look for the location in the world where the player has pressed the input
	FHitResult Hit;
	bool bHitSuccessful = false;
	if (bIsTouch)
	{
		bHitSuccessful = GetHitResultUnderFinger(ETouchIndex::Touch1, ECollisionChannel::ECC_Visibility, true, Hit);
	}
	else
	{
		bHitSuccessful = GetHitResultUnderCursor(ECollisionChannel::ECC_Visibility, true, Hit);
	}

	// If we hit a surface, cache the location
	if (bHitSuccessful)
	{
		CachedDestination = Hit.Location;
	}
	
	// Move towards mouse pointer or touch
	APawn* ControlledPawn = GetPawn();
	if (ControlledPawn != nullptr)
	{
		FVector WorldDirection = (CachedDestination - ControlledPawn->GetActorLocation()).GetSafeNormal();
		ControlledPawn->AddMovementInput(WorldDirection, 1.0, false);
	}
}

void ARedWarriorPlayerController::OnSetDestinationReleased()
{
	// If it was a short press
	if (FollowTime <= ShortPressThreshold)
	{
		// We move there and spawn some particles
		UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, CachedDestination);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FXCursor, CachedDestination, FRotator::ZeroRotator, FVector(1.f, 1.f, 1.f), true, true, ENCPoolMethod::None, true);
	}

	FollowTime = 0.f;
}

// Triggered every frame when the input is held down
void ARedWarriorPlayerController::OnTouchTriggered()
{
	bIsTouch = true;
	OnSetDestinationTriggered();
}

void ARedWarriorPlayerController::OnTouchReleased()
{
	bIsTouch = false;
	OnSetDestinationReleased();
}

void ARedWarriorPlayerController::OnMove(const FInputActionValue& Value)
{
	// Get the 2D input value (from gamepad stick or WASD keys)
	const FVector2D MovementVector = Value.Get<FVector2D>();

	// Get the controlled pawn
	APawn* ControlledPawn = GetPawn();
	if (ControlledPawn != nullptr)
	{
		// For a top-down game, we need to convert the 2D input to world direction
		// X axis = forward/backward, Y axis = right/left
		const FRotator CameraRotation = PlayerCameraManager->GetCameraRotation();
		const FRotator YawRotation(0, CameraRotation.Yaw, 0);

		// Get forward and right vectors based on camera yaw
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// Add movement in both directions
		ControlledPawn->AddMovementInput(ForwardDirection, MovementVector.Y);
		ControlledPawn->AddMovementInput(RightDirection, MovementVector.X);
	}
}

void ARedWarriorPlayerController::OnRightStick(const FInputActionValue& Value)
{
	// Get the harmonic input component from the controlled pawn
	if (APawn* ControlledPawn = GetPawn())
	{
		if (UHarmonicInputComponent* HarmonicInput = ControlledPawn->FindComponentByClass<UHarmonicInputComponent>())
		{
			HarmonicInput->OnRightStickInput(Value);
		}
	}
}

void ARedWarriorPlayerController::OnChromatic(const FInputActionValue& Value)
{
	// Get the harmonic input component from the controlled pawn
	if (APawn* ControlledPawn = GetPawn())
	{
		if (UHarmonicInputComponent* HarmonicInput = ControlledPawn->FindComponentByClass<UHarmonicInputComponent>())
		{
			HarmonicInput->OnChromaticModifier(Value);
		}
	}
}

void ARedWarriorPlayerController::OnDash()
{
	// Get the character and call PerformDash
	if (ARedWarriorCharacter* RedWarriorChar = Cast<ARedWarriorCharacter>(GetPawn()))
	{
		RedWarriorChar->PerformDash();
	}
}

void ARedWarriorPlayerController::OnAttack()
{
	// Get the character and call PerformAttack
	if (ARedWarriorCharacter* RedWarriorChar = Cast<ARedWarriorCharacter>(GetPawn()))
	{
		RedWarriorChar->PerformAttack();
	}
}
