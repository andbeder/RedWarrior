// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HarmonicCastingTypes.h"
#include "SpellVFXActor.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

/**
 * Separate actor for spell visual effects
 * Follows the parent spell actor with aspect-specific behaviors
 * (orbital motion, ground offset, radial expansion, etc.)
 */
UCLASS()
class REDWARRIOR_API ASpellVFXActor : public AActor
{
	GENERATED_BODY()

public:
	ASpellVFXActor();

	virtual void Tick(float DeltaTime) override;

	/**
	 * Initialize the VFX actor with aspect-specific parameters
	 * @param ParentSpell - The spell actor this VFX follows
	 * @param Aspect - The elemental aspect (determines behavior)
	 * @param VFXSystem - The Niagara system to use
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell VFX")
	void Initialize(AActor* ParentSpell, EElementalAspect Aspect, UNiagaraSystem* VFXSystem);

	/**
	 * Set all VFX parameters based on aspect
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell VFX")
	void UpdateVFXParameters(FLinearColor Color, float SwirlStrength, float SpreadAngle,
		float GroundHug, float Intensity, float OrbitalRadius, float HeightOffset, float OutwardVelocity, float InOrbitalSpeed);

protected:
	virtual void BeginPlay() override;

	/** Update position relative to parent spell */
	void UpdatePosition(float DeltaTime);

	/** Update orbital motion (for Wind, Lightning, etc.) */
	void UpdateOrbitalMotion(float DeltaTime);

	/** Update ground offset (for Earth, Decay, etc.) */
	void UpdateGroundOffset(float DeltaTime);

	/** Niagara VFX component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UNiagaraComponent* VFXComponent;

	/** Parent spell actor we're following */
	UPROPERTY(BlueprintReadOnly, Category = "Spell VFX")
	AActor* ParentSpellActor;

	/** Elemental aspect (determines behavior) */
	UPROPERTY(BlueprintReadOnly, Category = "Spell VFX")
	EElementalAspect Aspect;

	// Behavior parameters

	/** How far to orbit around parent (0 = no orbit) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell VFX|Behavior")
	float OrbitalRadius;

	/** Height offset from parent (+ = above, - = below) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell VFX|Behavior")
	float HeightOffset;

	/** How much to stick to ground (0-1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell VFX|Behavior")
	float GroundHugStrength;

	/** Speed of orbital rotation (degrees per second) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell VFX|Behavior")
	float OrbitalSpeed;

	/** Whether to face movement direction */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell VFX|Behavior")
	bool bFaceMovementDirection;

private:
	/** Current orbital angle */
	float OrbitalAngle;

	/** Last known parent location */
	FVector LastParentLocation;
};
