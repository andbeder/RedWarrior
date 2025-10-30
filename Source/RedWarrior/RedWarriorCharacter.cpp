// Copyright Epic Games, Inc. All Rights Reserved.

#include "RedWarriorCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/Material.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Sound/SoundBase.h"

ARedWarriorCharacter::ARedWarriorCharacter()
{
	// Set size for player capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate character to camera direction
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Rotate character to moving direction
	GetCharacterMovement()->RotationRate = FRotator(0.f, 640.f, 0.f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	// Create a camera boom...
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true); // Don't want arm to rotate when character does
	CameraBoom->TargetArmLength = 800.f;
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	CameraBoom->bDoCollisionTest = false; // Don't want to pull camera in when it collides with level

	// Create a camera...
	TopDownCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
	TopDownCameraComponent->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCameraComponent->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

	// Activate ticking in order to update the cursor every frame.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	// Initialize dash properties
	DashDistance = 500.0f;
	DashSpeed = 3000.0f;
	DashCooldown = 1.0f;
	bDashIgnoresCollision = false;

	// Initialize dash state
	bIsDashing = false;
	DashDirection = FVector::ZeroVector;
	DashDistanceRemaining = 0.0f;
	LastDashTime = -999.0f;

	// Initialize attack properties
	AttackRange = 150.0f;
	AttackArc = 120.0f;
	AttackDamage = 25.0f;
	AttackCooldown = 0.5f;
	AttackMontage = nullptr;
	bDebugDrawAttack = false;

	// Initialize attack state
	LastAttackTime = -999.0f;
	bIsAttacking = false;

	// Initialize VFX and audio
	SlashEffect = nullptr;
	ImpactEffect = nullptr;
	SlashSound = nullptr;
	ImpactSound = nullptr;
	SlashEffectOffset = FVector(50.0f, 0.0f, 0.0f);
	SlashEffectScale = 1.0f;
}

void ARedWarriorCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Handle dash movement
    if (bIsDashing)
    {
        float DashStepDistance = DashSpeed * DeltaSeconds;

        if (DashStepDistance >= DashDistanceRemaining)
        {
            // Finish the dash
            DashStepDistance = DashDistanceRemaining;
            bIsDashing = false;
            DashDistanceRemaining = 0.0f;
        }
        else
        {
            DashDistanceRemaining -= DashStepDistance;
        }

        // Move the character
        FVector DashOffset = DashDirection * DashStepDistance;

        if (bDashIgnoresCollision)
        {
            // Teleport without collision
            FVector NewLocation = GetActorLocation() + DashOffset;
            SetActorLocation(NewLocation, false);
        }
        else
        {
            // Move with collision checking
            AddActorWorldOffset(DashOffset, true);
        }
    }
}

void ARedWarriorCharacter::PerformDash()
{
    if (!CanDash())
    {
        return;
    }

    // Get the current velocity or last movement input direction
    FVector DashDir = GetVelocity();

    // If not moving, dash in the direction the character is facing
    if (DashDir.SizeSquared() < 1.0f)
    {
        DashDir = GetActorForwardVector();
    }

    // Normalize and store the direction (2D only for top-down)
    DashDir.Z = 0.0f;
    DashDir.Normalize();

    if (DashDir.SizeSquared() < 0.1f)
    {
        // Still no valid direction, default to forward
        DashDir = FVector(1.0f, 0.0f, 0.0f);
    }

    // Start the dash
    bIsDashing = true;
    DashDirection = DashDir;
    DashDistanceRemaining = DashDistance;
    LastDashTime = GetWorld()->GetTimeSeconds();
}

bool ARedWarriorCharacter::CanDash() const
{
    if (bIsDashing)
    {
        return false;
    }

    if (GetWorld())
    {
        float TimeSinceLastDash = GetWorld()->GetTimeSeconds() - LastDashTime;
        return TimeSinceLastDash >= DashCooldown;
    }

    return false;
}

float ARedWarriorCharacter::GetDashCooldownRemaining() const
{
    if (!GetWorld())
    {
        return 0.0f;
    }

    float TimeSinceLastDash = GetWorld()->GetTimeSeconds() - LastDashTime;
    float Remaining = DashCooldown - TimeSinceLastDash;
    return FMath::Max(0.0f, Remaining);
}

void ARedWarriorCharacter::PerformAttack()
{
	if (!CanAttack())
	{
		return;
	}

	// Mark as attacking
	bIsAttacking = true;
	LastAttackTime = GetWorld()->GetTimeSeconds();

	// Play attack animation if available
	if (AttackMontage && GetMesh() && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Play(AttackMontage);
	}

	// Get attack origin and direction
	FVector AttackOrigin = GetActorLocation();
	FVector AttackDirection = GetActorForwardVector();

	// Spawn slash VFX
	if (SlashEffect)
	{
		FVector SlashLocation = AttackOrigin + GetActorForwardVector() * SlashEffectOffset.X
			+ GetActorRightVector() * SlashEffectOffset.Y
			+ GetActorUpVector() * SlashEffectOffset.Z;
		FRotator SlashRotation = GetActorRotation();

		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			SlashEffect,
			SlashLocation,
			SlashRotation,
			FVector(SlashEffectScale),
			true,
			true,
			ENCPoolMethod::AutoRelease
		);
	}

	// Play slash sound
	if (SlashSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			SlashSound,
			AttackOrigin
		);
	}

	// Perform sweep to detect hits
	TArray<FHitResult> HitResults;
	FCollisionShape SweepShape = FCollisionShape::MakeSphere(AttackRange);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.bTraceComplex = false;

	// Sweep in front of the character
	FVector EndLocation = AttackOrigin + (AttackDirection * AttackRange);

	bool bHit = GetWorld()->SweepMultiByChannel(
		HitResults,
		AttackOrigin,
		EndLocation,
		FQuat::Identity,
		ECC_Pawn,
		SweepShape,
		QueryParams
	);

	// Debug draw if enabled
	if (bDebugDrawAttack)
	{
		DrawDebugSphere(GetWorld(), EndLocation, AttackRange, 16, FColor::Red, false, 1.0f);
		DrawDebugLine(GetWorld(), AttackOrigin, EndLocation, FColor::Yellow, false, 1.0f, 0, 2.0f);
	}

	// Process hits
	if (bHit)
	{
		TSet<AActor*> HitActors; // Track already damaged actors

		for (const FHitResult& Hit : HitResults)
		{
			AActor* HitActor = Hit.GetActor();
			if (!HitActor || HitActors.Contains(HitActor))
			{
				continue;
			}

			// Check if hit is within attack arc
			FVector ToTarget = (HitActor->GetActorLocation() - AttackOrigin).GetSafeNormal();
			float DotProduct = FVector::DotProduct(AttackDirection, ToTarget);
			float AngleToTarget = FMath::Acos(DotProduct) * (180.0f / PI);

			if (AngleToTarget <= AttackArc / 2.0f)
			{
				// Apply damage
				UGameplayStatics::ApplyDamage(
					HitActor,
					AttackDamage,
					GetController(),
					this,
					UDamageType::StaticClass()
				);

				HitActors.Add(HitActor);

				// Spawn impact VFX at hit location
				if (ImpactEffect)
				{
					FVector ImpactLocation = Hit.ImpactPoint;
					FRotator ImpactRotation = Hit.ImpactNormal.Rotation();

					UNiagaraFunctionLibrary::SpawnSystemAtLocation(
						GetWorld(),
						ImpactEffect,
						ImpactLocation,
						ImpactRotation,
						FVector(1.0f),
						true,
						true,
						ENCPoolMethod::AutoRelease
					);
				}

				// Play impact sound at hit location
				if (ImpactSound)
				{
					UGameplayStatics::PlaySoundAtLocation(
						GetWorld(),
						ImpactSound,
						Hit.ImpactPoint
					);
				}

				// Debug feedback
				if (bDebugDrawAttack)
				{
					DrawDebugSphere(GetWorld(), HitActor->GetActorLocation(), 50.0f, 8, FColor::Green, false, 1.0f);
				}
			}
		}
	}

	// Reset attacking flag after a short delay
	FTimerHandle AttackResetHandle;
	GetWorld()->GetTimerManager().SetTimer(
		AttackResetHandle,
		[this]() { bIsAttacking = false; },
		0.2f,
		false
	);
}

bool ARedWarriorCharacter::CanAttack() const
{
	if (bIsAttacking)
	{
		return false;
	}

	if (GetWorld())
	{
		float TimeSinceLastAttack = GetWorld()->GetTimeSeconds() - LastAttackTime;
		return TimeSinceLastAttack >= AttackCooldown;
	}

	return false;
}

float ARedWarriorCharacter::GetAttackCooldownRemaining() const
{
	if (!GetWorld())
	{
		return 0.0f;
	}

	float TimeSinceLastAttack = GetWorld()->GetTimeSeconds() - LastAttackTime;
	float Remaining = AttackCooldown - TimeSinceLastAttack;
	return FMath::Max(0.0f, Remaining);
}
