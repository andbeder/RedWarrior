// Copyright Epic Games, Inc. All Rights Reserved.

#include "SpellMapper.h"
#include "Engine/Engine.h"

USpellMapper::USpellMapper()
{
	CurrentMode = EMusicalMode::Ionian; // Start with C Major / Wind
	bDebugLog = false;
}

FSpellProperties USpellMapper::MapChordToSpell(const FChordAnalysis& ChordAnalysis, EMusicalMode Mode)
{
	FSpellProperties Properties;
	Properties.ChordAnalysis = ChordAnalysis;
	Properties.Mode = Mode;

	// If invalid chord, return invalid spell
	if (!ChordAnalysis.bIsValid)
	{
		if (bDebugLog)
		{
			UE_LOG(LogTemp, Warning, TEXT("SpellMapper: Invalid chord analysis, cannot map to spell"));
		}
		return Properties;
	}

	// Map mode to elemental aspect
	Properties.Aspect = ModeToAspect(Mode);

	// Map chord quality to spell role
	Properties.Role = QualityToRole(ChordAnalysis.Quality);

	// Map inversion to AoE geometry
	int32 Inversion = static_cast<int32>(ChordAnalysis.Level); // Level I=0, II=1, III=2
	Properties.Geometry = InversionToGeometry(Inversion, ChordAnalysis.Quality);

	// Calculate power multiplier
	Properties.PowerMultiplier = CalculatePowerMultiplier(ChordAnalysis);

	// Generate spell name
	Properties.SpellName = GenerateSpellName(Properties.Aspect, Properties.Role, Properties.Geometry);

	// Set default performance parameters
	// TODO: Get from actual input performance data
	Properties.Velocity = 100.0f; // Default medium velocity
	Properties.Tempo = 120.0f;    // Default 120 BPM

	// Mark as valid
	Properties.bIsValid = true;

	if (bDebugLog)
	{
		UE_LOG(LogTemp, Log, TEXT("SpellMapper: Generated Spell - %s"), *Properties.SpellName.ToString());
		UE_LOG(LogTemp, Log, TEXT("  Aspect: %s, Role: %s, Geometry: %s"),
			*UEnum::GetValueAsString(Properties.Aspect),
			*UEnum::GetValueAsString(Properties.Role),
			*UEnum::GetValueAsString(Properties.Geometry));
		UE_LOG(LogTemp, Log, TEXT("  Power Multiplier: %.2f"), Properties.PowerMultiplier);
	}

	// Broadcast event
	OnSpellPropertiesGenerated.Broadcast(Properties);

	return Properties;
}

void USpellMapper::SetCurrentMode(EMusicalMode NewMode)
{
	CurrentMode = NewMode;

	if (bDebugLog)
	{
		UE_LOG(LogTemp, Log, TEXT("SpellMapper: Mode changed to %s"), *UEnum::GetValueAsString(NewMode));
	}
}

EElementalAspect USpellMapper::ModeToAspect(EMusicalMode Mode) const
{
	switch (Mode)
	{
		case EMusicalMode::Ionian:		return EElementalAspect::Wind;
		case EMusicalMode::Dorian:		return EElementalAspect::Earth;
		case EMusicalMode::Phrygian:	return EElementalAspect::Decay;
		case EMusicalMode::Lydian:		return EElementalAspect::Tide;
		case EMusicalMode::Mixolydian:	return EElementalAspect::Fire;
		case EMusicalMode::Aeolian:		return EElementalAspect::Lightning;
		case EMusicalMode::Locrian:		return EElementalAspect::Ice;
		case EMusicalMode::Harmonic:	return EElementalAspect::Metal;
		default:						return EElementalAspect::Invalid;
	}
}

ESpellRole USpellMapper::QualityToRole(EChordQuality Quality) const
{
	switch (Quality)
	{
		case EChordQuality::Major:			return ESpellRole::Attack;
		case EChordQuality::Minor:			return ESpellRole::Defense;
		case EChordQuality::Diminished:		return ESpellRole::Utility;
		case EChordQuality::Augmented:		return ESpellRole::Movement;
		case EChordQuality::Suspended2:		return ESpellRole::Utility;  // Sus chords are utility
		case EChordQuality::Suspended4:		return ESpellRole::Utility;
		default:							return ESpellRole::Invalid;
	}
}

EAoEGeometry USpellMapper::InversionToGeometry(int32 Inversion, EChordQuality Quality) const
{
	// For "closed voicings" (standard triads), map inversions to basic geometries
	// Root position = Line (focused forward)
	// 1st inversion = FrontalArc (sweep)
	// 2nd inversion = Radial (burst)

	// Future: Detect "open voicings" for more complex geometries
	// For now, all triads are treated as closed voicings

	switch (Inversion)
	{
		case 0: // Root position
			return EAoEGeometry::Line;

		case 1: // 1st inversion
			return EAoEGeometry::FrontalArc;

		case 2: // 2nd inversion
			return EAoEGeometry::Radial;

		default:
			return EAoEGeometry::Invalid;
	}

	// Future expansion for open voicings and extensions:
	/*
	if (IsOpenVoicing())
	{
		switch (Inversion)
		{
			case 0: return EAoEGeometry::TargetedField;
			case 1: return EAoEGeometry::ChainBeam;
			case 2: return EAoEGeometry::OrbitingAura;
		}
	}

	if (HasExtensions())
	{
		// 7th/9th/11th/13th chords get special geometries
		return EAoEGeometry::PathTrail; // or PulseWave
	}
	*/
}

float USpellMapper::CalculatePowerMultiplier(const FChordAnalysis& Analysis) const
{
	// Base multiplier from harmonic quality
	float BasePower = Analysis.HarmonicQuality;

	// Scaling based on spell level (inversion)
	float LevelMultiplier = 1.0f;
	switch (Analysis.Level)
	{
		case ESpellLevel::Level_I:		LevelMultiplier = 1.0f; break;   // Basic
		case ESpellLevel::Level_II:		LevelMultiplier = 1.5f; break;   // Empowered
		case ESpellLevel::Level_III:	LevelMultiplier = 2.0f; break;   // Master
		default:						LevelMultiplier = 1.0f; break;
	}

	return BasePower * LevelMultiplier;
}

FText USpellMapper::GenerateSpellName(EElementalAspect Aspect, ESpellRole Role, EAoEGeometry Geometry) const
{
	FString BaseName = GetBaseSpellName(Aspect, Role);
	FString GeometrySuffix;

	// Add geometry suffix
	switch (Geometry)
	{
		case EAoEGeometry::Line:			GeometrySuffix = "Strike"; break;
		case EAoEGeometry::FrontalArc:		GeometrySuffix = "Sweep"; break;
		case EAoEGeometry::Radial:			GeometrySuffix = "Burst"; break;
		case EAoEGeometry::TargetedField:	GeometrySuffix = "Field"; break;
		case EAoEGeometry::ChainBeam:		GeometrySuffix = "Chain"; break;
		case EAoEGeometry::OrbitingAura:	GeometrySuffix = "Aura"; break;
		case EAoEGeometry::PathTrail:		GeometrySuffix = "Trail"; break;
		case EAoEGeometry::PulseWave:		GeometrySuffix = "Wave"; break;
		default:							GeometrySuffix = ""; break;
	}

	FString FullName = BaseName + " " + GeometrySuffix;
	return FText::FromString(FullName);
}

FString USpellMapper::GetBaseSpellName(EElementalAspect Aspect, ESpellRole Role) const
{
	// Wind aspect spell names
	if (Aspect == EElementalAspect::Wind)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Gust");
			case ESpellRole::Defense:	return TEXT("Wind Wall");
			case ESpellRole::Utility:	return TEXT("Breeze");
			case ESpellRole::Movement:	return TEXT("Dash");
			default:					return TEXT("Wind");
		}
	}

	// Earth aspect spell names
	if (Aspect == EElementalAspect::Earth)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Stone");
			case ESpellRole::Defense:	return TEXT("Root");
			case ESpellRole::Utility:	return TEXT("Vine");
			case ESpellRole::Movement:	return TEXT("Earth Glide");
			default:					return TEXT("Earth");
		}
	}

	// Fire aspect spell names
	if (Aspect == EElementalAspect::Fire)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Flame");
			case ESpellRole::Defense:	return TEXT("Fire Ward");
			case ESpellRole::Utility:	return TEXT("Ember");
			case ESpellRole::Movement:	return TEXT("Blazing Step");
			default:					return TEXT("Fire");
		}
	}

	// Lightning aspect spell names
	if (Aspect == EElementalAspect::Lightning)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Bolt");
			case ESpellRole::Defense:	return TEXT("Storm Shield");
			case ESpellRole::Utility:	return TEXT("Spark");
			case ESpellRole::Movement:	return TEXT("Thunder Step");
			default:					return TEXT("Lightning");
		}
	}

	// Ice aspect spell names
	if (Aspect == EElementalAspect::Ice)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Frost");
			case ESpellRole::Defense:	return TEXT("Ice Barrier");
			case ESpellRole::Utility:	return TEXT("Chill");
			case ESpellRole::Movement:	return TEXT("Frost Glide");
			default:					return TEXT("Ice");
		}
	}

	// Decay aspect spell names
	if (Aspect == EElementalAspect::Decay)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Wither");
			case ESpellRole::Defense:	return TEXT("Rot Shield");
			case ESpellRole::Utility:	return TEXT("Mire");
			case ESpellRole::Movement:	return TEXT("Shadow Step");
			default:					return TEXT("Decay");
		}
	}

	// Tide aspect spell names
	if (Aspect == EElementalAspect::Tide)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Tide");
			case ESpellRole::Defense:	return TEXT("Water Shield");
			case ESpellRole::Utility:	return TEXT("Ripple");
			case ESpellRole::Movement:	return TEXT("Flow");
			default:					return TEXT("Water");
		}
	}

	// Metal aspect spell names
	if (Aspect == EElementalAspect::Metal)
	{
		switch (Role)
		{
			case ESpellRole::Attack:	return TEXT("Steel");
			case ESpellRole::Defense:	return TEXT("Metal Ward");
			case ESpellRole::Utility:	return TEXT("Construct");
			case ESpellRole::Movement:	return TEXT("Mechanical Step");
			default:					return TEXT("Metal");
		}
	}

	// Default fallback
	return TEXT("Unknown Spell");
}
