// Copyright Epic Games, Inc. All Rights Reserved.

#include "SpellVFXActor.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"

ASpellVFXActor::ASpellVFXActor()
{
	PrimaryActorTick.bCanEverTick = true;

	// Create root component
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// Create Niagara VFX component
	VFXComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VFXComponent"));
	VFXComponent->SetupAttachment(RootComponent);
	VFXComponent->bAutoActivate = false;

	// Defaults
	ParentSpellActor = nullptr;
	Aspect = EElementalAspect::Wind;
	OrbitalRadius = 0.0f;
	HeightOffset = 0.0f;
	GroundHugStrength = 0.0f;
	OrbitalSpeed = 180.0f; // 180 degrees per second
	bFaceMovementDirection = true;
	OrbitalAngle = 0.0f;
	LastParentLocation = FVector::ZeroVector;
}

void ASpellVFXActor::BeginPlay()
{
	Super::BeginPlay();
}

void ASpellVFXActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ParentSpellActor)
	{
		UpdatePosition(DeltaTime);
		UpdateOrbitalMotion(DeltaTime);
		UpdateGroundOffset(DeltaTime);
	}
}

void ASpellVFXActor::Initialize(AActor* ParentSpell, EElementalAspect InAspect, UNiagaraSystem* VFXSystem)
{
	ParentSpellActor = ParentSpell;
	Aspect = InAspect;

	if (VFXSystem && VFXComponent)
	{
		VFXComponent->SetAsset(VFXSystem);
		VFXComponent->Activate(true);
	}

	if (ParentSpell)
	{
		LastParentLocation = ParentSpell->GetActorLocation();
	}
}

void ASpellVFXActor::UpdateVFXParameters(FLinearColor Color, float SwirlStrength, float SpreadAngle,
	float GroundHug, float Intensity, float InOrbitalRadius, float InHeightOffset, float OutwardVelocity, float InOrbitalSpeed)
{
	if (!VFXComponent)
	{
		return;
	}

	// Set Niagara parameters
	VFXComponent->SetColorParameter(FName("ParticleColor"), Color);
	VFXComponent->SetFloatParameter(FName("SwirlStrength"), SwirlStrength);
	VFXComponent->SetFloatParameter(FName("SpreadAngle"), SpreadAngle);
	VFXComponent->SetFloatParameter(FName("GroundHug"), GroundHug);
	VFXComponent->SetFloatParameter(FName("Intensity"), Intensity);
	VFXComponent->SetFloatParameter(FName("OrbitalRadius"), InOrbitalRadius);
	VFXComponent->SetFloatParameter(FName("HeightOffset"), InHeightOffset);
	VFXComponent->SetFloatParameter(FName("OutwardVelocity"), OutwardVelocity);

	// Store behavior parameters
	OrbitalRadius = InOrbitalRadius;
	HeightOffset = InHeightOffset;
	GroundHugStrength = GroundHug;
	OrbitalSpeed = InOrbitalSpeed; // Set rotation speed
}

void ASpellVFXActor::UpdatePosition(float DeltaTime)
{
	if (!ParentSpellActor)
	{
		return;
	}

	FVector ParentLocation = ParentSpellActor->GetActorLocation();
	FVector TargetLocation = ParentLocation;

	// Apply height offset
	TargetLocation.Z += HeightOffset;

	// Apply orbital offset (in XY plane)
	if (OrbitalRadius > 0.0f)
	{
		// Calculate orbital position
		float RadiusInRadians = FMath::DegreesToRadians(OrbitalAngle);
		FVector OrbitalOffset;
		OrbitalOffset.X = FMath::Cos(RadiusInRadians) * OrbitalRadius;
		OrbitalOffset.Y = FMath::Sin(RadiusInRadians) * OrbitalRadius;
		OrbitalOffset.Z = 0.0f;

		TargetLocation += OrbitalOffset;
	}

	// Set position
	SetActorLocation(TargetLocation);

	// Face movement direction if enabled
	if (bFaceMovementDirection)
	{
		FVector Movement = ParentLocation - LastParentLocation;
		if (Movement.SizeSquared() > 1.0f)
		{
			FRotator NewRotation = Movement.Rotation();
			SetActorRotation(NewRotation);
		}
	}

	LastParentLocation = ParentLocation;
}

void ASpellVFXActor::UpdateOrbitalMotion(float DeltaTime)
{
	if (OrbitalRadius > 0.0f)
	{
		// Update orbital angle
		OrbitalAngle += OrbitalSpeed * DeltaTime;

		// Keep angle in 0-360 range
		while (OrbitalAngle >= 360.0f)
		{
			OrbitalAngle -= 360.0f;
		}
	}
}

void ASpellVFXActor::UpdateGroundOffset(float DeltaTime)
{
	if (GroundHugStrength > 0.0f && GetWorld())
	{
		FVector CurrentLocation = GetActorLocation();
		FVector TraceStart = CurrentLocation + FVector(0, 0, 100);
		FVector TraceEnd = CurrentLocation - FVector(0, 0, 500);

		FHitResult HitResult;
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(this);
		if (ParentSpellActor)
		{
			QueryParams.AddIgnoredActor(ParentSpellActor);
		}

		// Trace down to find ground
		if (GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_WorldStatic, QueryParams))
		{
			// Lerp towards ground based on GroundHugStrength
			float TargetZ = HitResult.Location.Z + 10.0f; // 10cm above ground
			float NewZ = FMath::Lerp(CurrentLocation.Z, TargetZ, GroundHugStrength);

			FVector NewLocation = CurrentLocation;
			NewLocation.Z = NewZ;
			SetActorLocation(NewLocation);
		}
	}
}
