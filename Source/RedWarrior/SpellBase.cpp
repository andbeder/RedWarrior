// Copyright Epic Games, Inc. All Rights Reserved.

#include "SpellBase.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/OverlapResult.h"
#include "Components/PrimitiveComponent.h"
#include "SpellVFXActor.h"

ASpellBase::ASpellBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// Create collision sphere as root (for projectile spells)
	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	CollisionComponent->SetSphereRadius(50.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	SetRootComponent(CollisionComponent);

	// Bind collision event
	CollisionComponent->OnComponentBeginOverlap.AddDynamic(this, &ASpellBase::OnCollisionOverlapBegin);

	// Create Niagara VFX component
	VFXComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VFXComponent"));
	VFXComponent->SetupAttachment(RootComponent);
	VFXComponent->bAutoActivate = false;

	// Create projectile movement component (optional, controlled by bUseProjectileMovement)
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 600.0f;
	ProjectileMovement->MaxSpeed = 600.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bInitialVelocityInLocalSpace = true;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->SetActive(false); // Disabled by default

	// Default stats
	BaseDamage = 25.0f;
	SpellRange = 500.0f;
	SpellDuration = 2.0f;
	ArcAngle = 90.0f;

	// Default state
	SpellVFX = nullptr;
	SpellSound = nullptr;
	bDebugDraw = false;
	CasterActor = nullptr;
	SpellLifetime = 0.0f;
	bHasExecuted = false;

	// NEW: Harmonic performance defaults
	Tempo = 120.0f;
	Velocity = 100.0f;
	TimeSinceLastPulse = 0.0f;
	bContinuousEmission = false;
	bPersistent = false;
	TickRateMultiplier = 1.0f;

	// Projectile and collision defaults
	bUseProjectileMovement = false;
	ProjectileSpeed = 600.0f;
	CollisionRadius = 50.0f;

	// VFX actor
	VFXActor = nullptr;

	// Adjust lifespan for persistent spells (handled in Tick instead)
	InitialLifeSpan = 0.0f;
}

void ASpellBase::BeginPlay()
{
	Super::BeginPlay();
}

void ASpellBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Only update if spell has been cast
	if (!bHasExecuted)
	{
		return;
	}

	SpellLifetime += DeltaTime;

	// Continuous behavior mode
	if (bContinuousEmission)
	{
		UpdateSpellBehavior(DeltaTime);
	}

	// Check if spell duration is complete (persistent spells don't auto-complete)
	if (!bPersistent && SpellLifetime >= SpellDuration && bHasExecuted)
	{
		OnSpellComplete();
	}
}

void ASpellBase::CastSpell(AActor* Caster, const FSpellProperties& Properties)
{
	if (!Caster)
	{
		UE_LOG(LogTemp, Warning, TEXT("SpellActor: Cannot cast spell without caster"));
		return;
	}

	CasterActor = Caster;
	SpellProperties = Properties;

	// Initialize performance parameters from properties (or defaults)
	Tempo = (Properties.Tempo > 0.0f) ? Properties.Tempo : 120.0f;
	Velocity = (Properties.Velocity > 0.0f) ? Properties.Velocity : 100.0f;
	TickRateMultiplier = 1.0f;
	TimeSinceLastPulse = 0.0f;

	// Determine behavior mode based on properties
	DetermineBehaviorMode();

	// Apply power multiplier to damage
	BaseDamage *= Properties.PowerMultiplier;

	// Position at caster
	SetActorLocation(Caster->GetActorLocation());
	SetActorRotation(Caster->GetActorRotation());

	// Configure collision
	if (CollisionComponent)
	{
		CollisionComponent->SetSphereRadius(CollisionRadius);
	}

	// Enable projectile movement if needed
	if (bUseProjectileMovement && ProjectileMovement)
	{
		ProjectileMovement->InitialSpeed = ProjectileSpeed;
		ProjectileMovement->MaxSpeed = ProjectileSpeed;
		ProjectileMovement->Velocity = GetActorForwardVector() * ProjectileSpeed;
		ProjectileMovement->SetActive(true);

		if (bDebugDraw)
		{
			UE_LOG(LogTemp, Log, TEXT("SpellActor: Projectile movement enabled - Speed: %.1f"), ProjectileSpeed);
		}
	}

	// Spawn VFX
	SpawnSpellVFX();
	UpdateVisualFX(); // Set initial colors

	// Play audio
	PlaySpellAudio();

	// Execute initial logic
	if (!bContinuousEmission)
	{
		// One-shot mode (legacy behavior)
		ExecuteSpellLogic();
	}
	else
	{
		// Continuous mode - will pulse in Tick
		UE_LOG(LogTemp, Log, TEXT("SpellActor: Continuous emission started - Tempo: %.1f BPM, Aspect: %d"),
			Tempo, static_cast<int32>(SpellProperties.Aspect));
	}

	bHasExecuted = true;
}

void ASpellBase::ExecuteSpellLogic_Implementation()
{
	// Get targets based on geometry
	TArray<AActor*> Targets = GetTargetsInGeometry();

	// Apply effects to all targets
	for (AActor* Target : Targets)
	{
		if (Target)
		{
			ApplyEffectToTarget(Target);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("SpellBase: %s - Hit %d targets"), *SpellProperties.SpellName.ToString(), Targets.Num());
}

void ASpellBase::ApplyEffectToTarget(AActor* Target)
{
	if (!Target || !CasterActor)
	{
		return;
	}

	// Apply effect based on spell role
	switch (SpellProperties.Role)
	{
		case ESpellRole::Attack:
		{
			// Calculate damage with aspect-specific modifiers
			float FinalDamage = BaseDamage;

			// Air Blade - Enhanced cutting damage for Wind aspect
			if (SpellProperties.Aspect == EElementalAspect::Wind)
			{
				FinalDamage *= 1.25f; // 25% bonus for sharp cutting damage
			}

			// Deal damage
			UGameplayStatics::ApplyDamage(
				Target,
				FinalDamage,
				CasterActor->GetInstigatorController(),
				CasterActor,
				UDamageType::StaticClass()
			);

			if (bDebugDraw)
			{
				UE_LOG(LogTemp, Log, TEXT("SpellActor: Dealt %.1f damage to %s (Aspect: %d)"),
					FinalDamage, *Target->GetName(), static_cast<int32>(SpellProperties.Aspect));
			}
			break;
		}

		case ESpellRole::Defense:
		{
			// TODO: Apply shield/barrier effect
			UE_LOG(LogTemp, Log, TEXT("SpellBase: Applied defense effect to %s"), *Target->GetName());
			break;
		}

		case ESpellRole::Utility:
		{
			// TODO: Apply utility effect (slow, debuff, etc.)
			UE_LOG(LogTemp, Log, TEXT("SpellBase: Applied utility effect to %s"), *Target->GetName());
			break;
		}

		case ESpellRole::Movement:
		{
			// TODO: Apply movement effect (speed boost, dash, etc.)
			UE_LOG(LogTemp, Log, TEXT("SpellBase: Applied movement effect to %s"), *Target->GetName());
			break;
		}

		default:
			break;
	}
}

void ASpellBase::SpawnSpellVFX()
{
	UNiagaraSystem* VFXToUse = GeneralizedSpellVFX ? GeneralizedSpellVFX : SpellVFX;

	if (!VFXToUse)
	{
		if (bDebugDraw)
		{
			UE_LOG(LogTemp, Warning, TEXT("SpellActor: No VFX system assigned!"));
		}
		return;
	}

	// Spawn separate VFX actor
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = GetInstigator();

	VFXActor = GetWorld()->SpawnActor<ASpellVFXActor>(ASpellVFXActor::StaticClass(), GetActorLocation(), GetActorRotation(), SpawnParams);

	if (VFXActor)
	{
		// Initialize VFX actor
		VFXActor->Initialize(this, SpellProperties.Aspect, VFXToUse);

		if (bDebugDraw)
		{
			UE_LOG(LogTemp, Log, TEXT("SpellActor: Spawned separate VFX actor"));
		}
	}
}

void ASpellBase::PlaySpellAudio()
{
	if (SpellSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			SpellSound,
			GetActorLocation()
		);
	}
}

TArray<AActor*> ASpellBase::GetTargetsInGeometry()
{
	switch (SpellProperties.Geometry)
	{
		case EAoEGeometry::Line:
			return GetTargetsInLine();

		case EAoEGeometry::FrontalArc:
			return GetTargetsInFrontalArc();

		case EAoEGeometry::Radial:
			return GetTargetsInRadial();

		case EAoEGeometry::TargetedField:
			return GetTargetsInField();

		// TODO: Implement other geometries
		case EAoEGeometry::ChainBeam:
		case EAoEGeometry::OrbitingAura:
		case EAoEGeometry::PathTrail:
		case EAoEGeometry::PulseWave:
		default:
			return GetTargetsInRadial(); // Fallback to radial
	}
}

TArray<AActor*> ASpellBase::GetTargetsInLine()
{
	TArray<AActor*> Targets;

	if (!GetWorld())
	{
		return Targets;
	}

	FVector Start = GetActorLocation();
	FVector End = Start + GetActorForwardVector() * SpellRange;

	// Line trace
	TArray<FHitResult> HitResults;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(CasterActor);

	GetWorld()->LineTraceMultiByChannel(
		HitResults,
		Start,
		End,
		ECC_Pawn,
		QueryParams
	);

	// Debug draw
	if (bDebugDraw)
	{
		DrawDebugLine(GetWorld(), Start, End, FColor::Cyan, false, 2.0f, 0, 3.0f);
	}

	// Collect unique targets
	TSet<AActor*> UniqueTargets;
	for (const FHitResult& Hit : HitResults)
	{
		if (Hit.GetActor())
		{
			UniqueTargets.Add(Hit.GetActor());

			if (bDebugDraw)
			{
				DrawDebugSphere(GetWorld(), Hit.ImpactPoint, 30.0f, 8, FColor::Green, false, 2.0f);
			}
		}
	}

	return UniqueTargets.Array();
}

TArray<AActor*> ASpellBase::GetTargetsInFrontalArc()
{
	TArray<AActor*> Targets;

	if (!GetWorld())
	{
		return Targets;
	}

	FVector Origin = GetActorLocation();
	FVector Forward = GetActorForwardVector();

	// Sphere overlap to get potential targets
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(CasterActor);

	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		Origin,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(SpellRange),
		QueryParams
	);

	// Filter by arc angle
	TSet<AActor*> UniqueTargets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target)
		{
			continue;
		}

		// Check if target is within arc
		FVector ToTarget = (Target->GetActorLocation() - Origin).GetSafeNormal();
		float DotProduct = FVector::DotProduct(Forward, ToTarget);
		float AngleToTarget = FMath::Acos(DotProduct) * (180.0f / PI);

		if (AngleToTarget <= ArcAngle / 2.0f)
		{
			UniqueTargets.Add(Target);
		}
	}

	// Debug draw
	if (bDebugDraw)
	{
		DrawDebugCone(GetWorld(), Origin, Forward, SpellRange, FMath::DegreesToRadians(ArcAngle / 2.0f),
			FMath::DegreesToRadians(ArcAngle / 2.0f), 16, FColor::Yellow, false, 2.0f);

		for (AActor* Target : UniqueTargets)
		{
			DrawDebugSphere(GetWorld(), Target->GetActorLocation(), 50.0f, 8, FColor::Green, false, 2.0f);
		}
	}

	return UniqueTargets.Array();
}

TArray<AActor*> ASpellBase::GetTargetsInRadial()
{
	TArray<AActor*> Targets;

	if (!GetWorld())
	{
		return Targets;
	}

	FVector Origin = GetActorLocation();

	// Sphere overlap
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(CasterActor);

	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		Origin,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(SpellRange),
		QueryParams
	);

	// Debug draw
	if (bDebugDraw)
	{
		DrawDebugSphere(GetWorld(), Origin, SpellRange, 16, FColor::Red, false, 2.0f);
	}

	// Collect unique targets
	TSet<AActor*> UniqueTargets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (Overlap.GetActor())
		{
			UniqueTargets.Add(Overlap.GetActor());

			if (bDebugDraw)
			{
				DrawDebugSphere(GetWorld(), Overlap.GetActor()->GetActorLocation(), 50.0f, 8, FColor::Green, false, 2.0f);
			}
		}
	}

	return UniqueTargets.Array();
}

TArray<AActor*> ASpellBase::GetTargetsInField()
{
	// For targeted field, use similar logic to radial but at a target location
	// For now, use radial as fallback
	return GetTargetsInRadial();
}

void ASpellBase::OnSpellComplete_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("SpellActor: Spell complete - %s"), *SpellProperties.SpellName.ToString());

	// Destroy the VFX actor first
	if (VFXActor)
	{
		VFXActor->Destroy();
		VFXActor = nullptr;
	}

	// Destroy the spell actor
	Destroy();
}

// ===== NEW: Spell Actor System Methods =====

void ASpellBase::UpdateSpellBehavior_Implementation(float DeltaTime)
{
	// Tempo-based pulsing
	TimeSinceLastPulse += DeltaTime;

	// Calculate pulse interval from BPM: 60 seconds / BPM = seconds per beat
	float PulseInterval = 60.0f / Tempo;

	if (TimeSinceLastPulse >= PulseInterval * TickRateMultiplier)
	{
		// Emit AoE on pulse
		EmitAoE();

		// Reset pulse timer
		TimeSinceLastPulse = 0.0f;

		// Log for debugging
		if (bDebugDraw)
		{
			UE_LOG(LogTemp, Log, TEXT("SpellActor: Pulse emitted at tempo %.1f BPM"), Tempo);
		}
	}

	// Continuous force application
	ApplyPhysicalForce();

	// Check for musical modulation
	CheckForModulation();
}

void ASpellBase::EmitAoE()
{
	// Get targets based on current geometry
	TArray<AActor*> Targets = GetTargetsInGeometry();

	// Apply effects to all targets
	for (AActor* Target : Targets)
	{
		if (Target)
		{
			ApplyEffectToTarget(Target);
		}
	}

	// Refresh VFX
	UpdateVisualFX();

	// Debug visualization
	if (bDebugDraw)
	{
		UE_LOG(LogTemp, Log, TEXT("SpellActor: EmitAoE - %d targets affected"), Targets.Num());
	}
}

void ASpellBase::ApplyPhysicalForce()
{
	// NOTE: This is called every frame for continuous spells
	// Some aspects may not need per-frame physics (like Air Blade which is damage-based)

	// Get targets
	TArray<AActor*> Targets = GetTargetsInGeometry();

	// Calculate force magnitude based on velocity
	float ForceMagnitude = (Velocity / 127.0f) * 1000.0f;

	for (AActor* Target : Targets)
	{
		if (!Target)
		{
			continue;
		}

		// Apply aspect-specific physics
		switch (SpellProperties.Aspect)
		{
			case EElementalAspect::Wind:
			{
				// Air Blade - No physics force, just enhanced cutting damage
				// Damage is applied in EmitAoE() through ApplyEffectToTarget()
				// This creates a sharp, slicing effect rather than knockback
				break;
			}

			case EElementalAspect::Earth:
			{
				// Apply drag/slowdown
				UPrimitiveComponent* PrimComp = Cast<UPrimitiveComponent>(Target->GetRootComponent());
				if (PrimComp && PrimComp->IsSimulatingPhysics())
				{
					// Reduce velocity by applying opposing force
					FVector CurrentVelocity = PrimComp->GetPhysicsLinearVelocity();
					PrimComp->AddForce(-CurrentVelocity * ForceMagnitude * 0.1f, NAME_None, true);
				}
				break;
			}

			case EElementalAspect::Fire:
			{
				// Fire could apply upward force (heat rises)
				UPrimitiveComponent* PrimComp = Cast<UPrimitiveComponent>(Target->GetRootComponent());
				if (PrimComp && PrimComp->IsSimulatingPhysics())
				{
					FVector UpwardForce = FVector(0, 0, 1) * ForceMagnitude * 0.3f;
					PrimComp->AddForce(UpwardForce, NAME_None, true);
				}
				break;
			}

			// Add other aspects as needed
			default:
				break;
		}
	}
}

void ASpellBase::CheckForModulation()
{
	// TODO: Listen for mode changes from input system
	// For now, this is a placeholder for future dynamic key changes

	// Example logic:
	// if (InputSystem->HasModeChanged())
	// {
	//     EMusicalMode NewMode = InputSystem->GetCurrentMode();
	//     SpellProperties.Mode = NewMode;
	//     SpellProperties.Aspect = ModeToAspect(NewMode);
	//     UpdateVisualFX();
	// }
}

void ASpellBase::UpdateVisualFX()
{
	if (!VFXActor)
	{
		return;
	}

	// ===== ASPECT-SPECIFIC PARAMETERS =====

	FLinearColor AspectColor;
	FVector MovementPattern; // X=orbital radius, Y=height offset, Z=outward force
	float GroundHug = 0.0f; // 0-1, how much to stick to ground
	float SwirlStrength = 0.0f; // Curl noise strength
	float SpreadAngle = 0.0f; // Cone emission angle
	float OrbitalSpeed = 720.0f; // Degrees per second - rotation speed around projectile

	switch (SpellProperties.Aspect)
	{
		case EElementalAspect::Wind:
		{
			// Yellow swirling pattern around moving center
			AspectColor = FLinearColor(1.0f, 0.9f, 0.3f); // Yellow/Gold
			MovementPattern = FVector(100.0f, 0.0f, 300.0f); // Orbital radius 100, outward 300
			SwirlStrength = 150.0f; // Strong swirl
			SpreadAngle = 30.0f; // Wide cone
			GroundHug = 0.0f; // Float freely
			OrbitalSpeed = 1400.0f; // Fast spin - full rotation per second
			break;
		}

		case EElementalAspect::Earth:
		{
			// Brown particles moving along ground
			AspectColor = FLinearColor(0.6f, 0.4f, 0.2f); // Brown
			MovementPattern = FVector(0.0f, -50.0f, 50.0f); // Slight downward, slow outward
			SwirlStrength = 20.0f; // Minimal swirl
			SpreadAngle = 90.0f; // Wide spread
			GroundHug = 1.0f; // Stick to ground
			break;
		}

		case EElementalAspect::Tide:
		{
			// Blue particles moving outwards
			AspectColor = FLinearColor(0.2f, 0.5f, 1.0f); // Blue
			MovementPattern = FVector(0.0f, 0.0f, 400.0f); // Strong outward
			SwirlStrength = 50.0f; // Medium swirl
			SpreadAngle = 45.0f; // Medium cone
			GroundHug = 0.0f; // Float
			break;
		}

		case EElementalAspect::Fire:
		{
			AspectColor = FLinearColor(1.0f, 0.4f, 0.0f); // Orange
			MovementPattern = FVector(50.0f, 200.0f, 200.0f); // Rise upward
			SwirlStrength = 80.0f;
			SpreadAngle = 60.0f;
			GroundHug = 0.0f;
			break;
		}

		case EElementalAspect::Ice:
		{
			AspectColor = FLinearColor(0.7f, 0.9f, 1.0f); // Light Blue
			MovementPattern = FVector(0.0f, 0.0f, 100.0f); // Slow outward
			SwirlStrength = 30.0f; // Gentle swirl
			SpreadAngle = 20.0f; // Narrow
			GroundHug = 0.2f; // Slightly grounded
			break;
		}

		case EElementalAspect::Lightning:
		{
			AspectColor = FLinearColor(0.8f, 0.7f, 1.0f); // Violet/white
			MovementPattern = FVector(200.0f, 0.0f, 500.0f); // Erratic, fast
			SwirlStrength = 200.0f; // Chaotic
			SpreadAngle = 15.0f; // Tight beam
			GroundHug = 0.0f;
			OrbitalSpeed = 720.0f; // Very fast - 2 rotations per second
			break;
		}

		case EElementalAspect::Decay:
		{
			AspectColor = FLinearColor(0.3f, 0.5f, 0.4f); // Sickly green-teal
			MovementPattern = FVector(80.0f, -30.0f, 150.0f); // Sink slightly
			SwirlStrength = 60.0f;
			SpreadAngle = 70.0f;
			GroundHug = 0.5f; // Medium ground
			break;
		}

		case EElementalAspect::Metal:
		{
			AspectColor = FLinearColor(0.8f, 0.7f, 0.5f); // Metallic gold
			MovementPattern = FVector(0.0f, 0.0f, 250.0f); // Straight outward
			SwirlStrength = 10.0f; // Minimal swirl
			SpreadAngle = 5.0f; // Very tight
			GroundHug = 0.0f;
			break;
		}

		default:
			AspectColor = FLinearColor::White;
			MovementPattern = FVector(0.0f, 0.0f, 200.0f);
			SwirlStrength = 50.0f;
			SpreadAngle = 45.0f;
			GroundHug = 0.0f;
			break;
	}

	// ===== PASS PARAMETERS TO VFX ACTOR =====

	// Intensity based on velocity
	float Intensity = Velocity / 127.0f;

	// Override intensity for specific aspects
	if (SpellProperties.Aspect == EElementalAspect::Wind)
	{
		Intensity = 10.0f; // High particle density for Wind
	}

	// Call VFXActor to set all parameters (including behavior)
	VFXActor->UpdateVFXParameters(
		AspectColor,
		SwirlStrength,
		SpreadAngle,
		GroundHug,
		Intensity,
		MovementPattern.X, // OrbitalRadius
		MovementPattern.Y, // HeightOffset
		MovementPattern.Z, // OutwardVelocity
		OrbitalSpeed       // Rotation speed (degrees/sec)
	);

	if (bDebugDraw)
	{
		UE_LOG(LogTemp, Log, TEXT("SpellActor VFX: Aspect=%d, Color=(%s), Swirl=%.1f, Orbital=%.1f, Ground=%.1f"),
			static_cast<int32>(SpellProperties.Aspect),
			*AspectColor.ToString(),
			SwirlStrength,
			MovementPattern.X,
			GroundHug);
	}
}

void ASpellBase::DetermineBehaviorMode()
{
	// Determine if spell should be continuous or one-shot based on geometry
	switch (SpellProperties.Geometry)
	{
		case EAoEGeometry::OrbitingAura:
		case EAoEGeometry::PathTrail:
		case EAoEGeometry::ChainBeam:
			// These are inherently continuous
			bContinuousEmission = true;
			bPersistent = true;
			break;

		case EAoEGeometry::PulseWave:
			// Pulsing behavior
			bContinuousEmission = true;
			bPersistent = false;
			TickRateMultiplier = 0.5f; // Pulse every 2 beats
			break;

		case EAoEGeometry::Line:
		case EAoEGeometry::FrontalArc:
		case EAoEGeometry::Radial:
		default:
			// These work well as one-shot or continuous
			// For Wind aspect (Air Blade), use projectile movement
			if (SpellProperties.Aspect == EElementalAspect::Wind)
			{
				bContinuousEmission = false; // One-time collision
				bUseProjectileMovement = true;
				bPersistent = false;
			}
			else
			{
				bContinuousEmission = false;
				bPersistent = false;
			}
			break;
	}
}

void ASpellBase::OnCollisionOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Ignore self and caster
	if (!OtherActor || OtherActor == this || OtherActor == CasterActor)
	{
		return;
	}

	// Check if we've already hit this actor (prevent double-hits)
	if (HitActors.Contains(OtherActor))
	{
		return;
	}

	// Mark as hit
	HitActors.Add(OtherActor);

	// Apply effect to the hit target
	ApplyEffectToTarget(OtherActor);

	if (bDebugDraw)
	{
		UE_LOG(LogTemp, Log, TEXT("SpellActor: Collision with %s"), *OtherActor->GetName());
		DrawDebugSphere(GetWorld(), OtherActor->GetActorLocation(), 75.0f, 8, FColor::Red, false, 1.0f);
	}

	// For projectile spells, destroy on first hit (unless persistent)
	if (bUseProjectileMovement && !bPersistent)
	{
		OnSpellComplete();
	}
}
