// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HarmonicCastingTypes.h"
#include "SpellBase.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USoundBase;
class USphereComponent;
class UProjectileMovementComponent;
class ASpellVFXActor;

/**
 * Base class for all harmonic spells
 * Handles VFX, damage, geometry-based targeting, and elemental effects
 */
UCLASS(Abstract, Blueprintable)
class REDWARRIOR_API ASpellBase : public AActor
{
	GENERATED_BODY()

public:
	ASpellBase();

	virtual void Tick(float DeltaTime) override;

	/**
	 * Initialize and cast the spell
	 * @param Caster - The character casting the spell
	 * @param Properties - The spell properties (aspect, role, geometry, power)
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell")
	virtual void CastSpell(AActor* Caster, const FSpellProperties& Properties);

	/**
	 * Get the spell properties
	 */
	UFUNCTION(BlueprintPure, Category = "Spell")
	const FSpellProperties& GetSpellProperties() const { return SpellProperties; }

protected:
	virtual void BeginPlay() override;

	/**
	 * Execute spell logic based on geometry
	 * Override in child classes for specific implementations
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Spell")
	void ExecuteSpellLogic();
	virtual void ExecuteSpellLogic_Implementation();

	/**
	 * Apply damage or effects to a target actor
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell")
	virtual void ApplyEffectToTarget(AActor* Target);

	/**
	 * Spawn VFX based on spell properties
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell")
	virtual void SpawnSpellVFX();

	/**
	 * Play spell audio
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell")
	virtual void PlaySpellAudio();

	/**
	 * Get targets based on AoE geometry
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell")
	virtual TArray<AActor*> GetTargetsInGeometry();

	/**
	 * Called when spell completes
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Spell")
	void OnSpellComplete();
	virtual void OnSpellComplete_Implementation();

	// ===== NEW: Spell Actor System Methods =====

	/**
	 * Called every frame to update spell behavior
	 * Handles tempo-based pulsing and continuous effects
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Spell Actor")
	void UpdateSpellBehavior(float DeltaTime);
	virtual void UpdateSpellBehavior_Implementation(float DeltaTime);

	/**
	 * Emit AoE effect based on current geometry and aspect
	 * Called on tempo pulses
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell Actor")
	virtual void EmitAoE();

	/**
	 * Apply physical force based on intent and power
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell Actor")
	virtual void ApplyPhysicalForce();

	/**
	 * Check if key change occurred and update aspect
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell Actor")
	virtual void CheckForModulation();

	/**
	 * Update particle system based on current elemental aspect
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell Actor")
	virtual void UpdateVisualFX();

	/**
	 * Determine if spell should be continuous or one-shot based on properties
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell Actor")
	virtual void DetermineBehaviorMode();

	/** The properties of this spell instance */
	UPROPERTY(BlueprintReadOnly, Category = "Spell")
	FSpellProperties SpellProperties;

	/** The actor who cast this spell */
	UPROPERTY(BlueprintReadOnly, Category = "Spell")
	AActor* CasterActor;

	/** Base damage for attack spells */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|Stats")
	float BaseDamage;

	/** Range/radius of the spell effect */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|Stats")
	float SpellRange;

	/** Duration of the spell effect (for persistent spells) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|Stats")
	float SpellDuration;

	/** Arc angle for frontal arc geometry (in degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|Stats")
	float ArcAngle;

	/** Niagara VFX component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Components")
	UNiagaraComponent* VFXComponent;

	/** Collision component for projectile-based spells */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Components")
	USphereComponent* CollisionComponent;

	/** Projectile movement component for moving spells */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Components")
	UProjectileMovementComponent* ProjectileMovement;

	/** Spell VFX system to spawn (DEPRECATED - use AspectVFXMap instead) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|VFX")
	UNiagaraSystem* SpellVFX;

	/** Single generalized VFX system that accepts parameters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|VFX")
	UNiagaraSystem* GeneralizedSpellVFX;

	/** Separate VFX actor (spawned at runtime, follows spell with aspect-specific behavior) */
	UPROPERTY(BlueprintReadOnly, Category = "Spell|VFX")
	ASpellVFXActor* VFXActor;

	/** Spell audio to play */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|Audio")
	USoundBase* SpellSound;

	/** Whether to debug draw spell geometry */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|Debug")
	bool bDebugDraw;

	// ===== NEW: Harmonic Performance State =====

	/** Current tempo in BPM (affects pulse rate) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Performance")
	float Tempo;

	/** Velocity of note input (0-127, MIDI standard) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Performance")
	float Velocity;

	/** Tick rate multiplier (how often to pulse) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Performance")
	float TickRateMultiplier;

	/** Whether to use continuous emission mode */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Behavior")
	bool bContinuousEmission;

	/** Whether spell persists after cast or is one-shot */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Behavior")
	bool bPersistent;

	/** Whether spell uses projectile movement (moves outward from player) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Behavior")
	bool bUseProjectileMovement;

	/** Projectile speed when using projectile movement */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Behavior")
	float ProjectileSpeed;

	/** Collision sphere radius */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Collision")
	float CollisionRadius;

private:
	/** Time since last tempo pulse */
	float TimeSinceLastPulse;
	/** Time since spell was cast */
	float SpellLifetime;

	/** Whether spell has been executed */
	bool bHasExecuted;

	/** Line geometry targeting */
	TArray<AActor*> GetTargetsInLine();

	/** Frontal arc geometry targeting */
	TArray<AActor*> GetTargetsInFrontalArc();

	/** Radial geometry targeting */
	TArray<AActor*> GetTargetsInRadial();

	/** Targeted field geometry targeting */
	TArray<AActor*> GetTargetsInField();

	/** Collision event handler */
	UFUNCTION()
	void OnCollisionOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Track actors that have already been hit (to prevent multiple hits) */
	TSet<AActor*> HitActors;
};
