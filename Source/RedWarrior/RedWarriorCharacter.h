// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RedWarriorCharacter.generated.h"

UCLASS(Blueprintable)
class ARedWarriorCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARedWarriorCharacter();

	// Called every frame.
	virtual void Tick(float DeltaSeconds) override;

	/** Returns TopDownCameraComponent subobject **/
	FORCEINLINE class UCameraComponent* GetTopDownCameraComponent() const { return TopDownCameraComponent; }
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Perform a dash in the current movement direction */
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void PerformDash();

	/** Check if character can currently dash */
	UFUNCTION(BlueprintPure, Category = "Movement")
	bool CanDash() const;

	/** Get the remaining cooldown time for dash */
	UFUNCTION(BlueprintPure, Category = "Movement")
	float GetDashCooldownRemaining() const;

	/** Perform a sword attack */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void PerformAttack();

	/** Check if character can currently attack */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool CanAttack() const;

	/** Get the remaining cooldown time for attack */
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetAttackCooldownRemaining() const;

protected:
	/** Distance to dash (in cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Dash", meta = (ClampMin = "100.0", ClampMax = "2000.0"))
	float DashDistance;

	/** Speed of the dash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Dash", meta = (ClampMin = "1000.0", ClampMax = "10000.0"))
	float DashSpeed;

	/** Cooldown time between dashes (in seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Dash", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float DashCooldown;

	/** Whether the dash ignores collision (phases through enemies) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Dash")
	bool bDashIgnoresCollision;

	/** Attack range (how far the sword reaches in cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack", meta = (ClampMin = "50.0", ClampMax = "500.0"))
	float AttackRange;

	/** Attack arc angle (in degrees, 180 = half circle in front) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack", meta = (ClampMin = "30.0", ClampMax = "360.0"))
	float AttackArc;

	/** Base damage dealt by the attack */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack", meta = (ClampMin = "1.0", ClampMax = "1000.0"))
	float AttackDamage;

	/** Time between attacks (attack speed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float AttackCooldown;

	/** Attack animation montage to play */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack")
	UAnimMontage* AttackMontage;

	/** Debug draw attack range and arc */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack")
	bool bDebugDrawAttack;

	/** Slash VFX to spawn when attacking */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	class UNiagaraSystem* SlashEffect;

	/** Impact VFX to spawn on hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	class UNiagaraSystem* ImpactEffect;

	/** Slash sound to play when attacking */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	class USoundBase* SlashSound;

	/** Impact sound to play on hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	class USoundBase* ImpactSound;

	/** Offset for slash effect spawn (relative to character) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	FVector SlashEffectOffset;

	/** Scale of slash effect */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	float SlashEffectScale;

private:
	/** Whether the character is currently dashing */
	bool bIsDashing;

	/** Direction of the current dash */
	FVector DashDirection;

	/** Remaining distance to travel in the current dash */
	float DashDistanceRemaining;

	/** Time when the last dash was performed */
	float LastDashTime;

	/** Time when the last attack was performed */
	float LastAttackTime;

	/** Whether the character is currently attacking */
	bool bIsAttacking;

	/** Top down camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class UCameraComponent* TopDownCameraComponent;

	/** Camera boom positioning the camera above the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent* CameraBoom;
};

