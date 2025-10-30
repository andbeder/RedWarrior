// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "HarmonicCastingTypes.h"
#include "SpellMapper.generated.h"

/**
 * Delegate fired when spell properties are successfully generated
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpellPropertiesGenerated, const FSpellProperties&, SpellProperties);

/**
 * Maps musical chord analysis to spell properties
 * Handles Mode→Aspect, Quality→Role, Inversion→Geometry conversions
 */
UCLASS(BlueprintType)
class REDWARRIOR_API USpellMapper : public UObject
{
	GENERATED_BODY()

public:
	USpellMapper();

	/**
	 * Convert chord analysis to spell properties
	 * @param ChordAnalysis - The analyzed chord
	 * @param CurrentMode - The active musical mode (default: Ionian/C Major)
	 * @return FSpellProperties with all spell information
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell System")
	FSpellProperties MapChordToSpell(const FChordAnalysis& ChordAnalysis, EMusicalMode CurrentMode = EMusicalMode::Ionian);

	/**
	 * Called when spell properties are generated
	 */
	UPROPERTY(BlueprintAssignable, Category = "Spell System")
	FOnSpellPropertiesGenerated OnSpellPropertiesGenerated;

	/**
	 * Get the current active mode
	 */
	UFUNCTION(BlueprintPure, Category = "Spell System")
	EMusicalMode GetCurrentMode() const { return CurrentMode; }

	/**
	 * Set the current active mode (changes elemental aspect)
	 */
	UFUNCTION(BlueprintCallable, Category = "Spell System")
	void SetCurrentMode(EMusicalMode NewMode);

	/**
	 * Enable debug logging
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bDebugLog;

protected:
	/**
	 * Map musical mode to elemental aspect
	 */
	EElementalAspect ModeToAspect(EMusicalMode Mode) const;

	/**
	 * Map chord quality to spell role
	 * Major = Attack, Minor = Defense, Dim = Utility, Aug = Movement
	 */
	ESpellRole QualityToRole(EChordQuality Quality) const;

	/**
	 * Map chord inversion to AoE geometry
	 * Root = Line, 1st Inv = Arc, 2nd Inv = Radial (for closed voicings)
	 */
	EAoEGeometry InversionToGeometry(int32 Inversion, EChordQuality Quality) const;

	/**
	 * Calculate power multiplier from harmonic quality and spell level
	 */
	float CalculatePowerMultiplier(const FChordAnalysis& Analysis) const;

	/**
	 * Generate spell name from properties
	 */
	FText GenerateSpellName(EElementalAspect Aspect, ESpellRole Role, EAoEGeometry Geometry) const;

	/**
	 * Get base spell name for aspect + role combination
	 */
	FString GetBaseSpellName(EElementalAspect Aspect, ESpellRole Role) const;

private:
	/** Current active musical mode */
	UPROPERTY()
	EMusicalMode CurrentMode;
};
