// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonicCastingTypes.generated.h"

/**
 * Enum representing musical notes in the chromatic scale
 */
UENUM(BlueprintType)
enum class ENoteType : uint8
{
	C		UMETA(DisplayName = "C"),
	Cs		UMETA(DisplayName = "C#/Db"),
	D		UMETA(DisplayName = "D"),
	Ds		UMETA(DisplayName = "D#/Eb"),
	E		UMETA(DisplayName = "E"),
	F		UMETA(DisplayName = "F"),
	Fs		UMETA(DisplayName = "F#/Gb"),
	G		UMETA(DisplayName = "G"),
	Gs		UMETA(DisplayName = "G#/Ab"),
	A		UMETA(DisplayName = "A"),
	As		UMETA(DisplayName = "A#/Bb"),
	B		UMETA(DisplayName = "B"),
	HighC	UMETA(DisplayName = "High C (Octave)")
};

/**
 * Enum representing chord quality/type
 */
UENUM(BlueprintType)
enum class EChordQuality : uint8
{
	Major		UMETA(DisplayName = "Major"),
	Minor		UMETA(DisplayName = "Minor"),
	Diminished	UMETA(DisplayName = "Diminished"),
	Augmented	UMETA(DisplayName = "Augmented"),
	Suspended2	UMETA(DisplayName = "Suspended 2nd"),
	Suspended4	UMETA(DisplayName = "Suspended 4th"),
	Invalid		UMETA(DisplayName = "Invalid/Discord")
};

/**
 * Enum representing spell level based on chord inversion (LEGACY - keeping for compatibility)
 */
UENUM(BlueprintType)
enum class ESpellLevel : uint8
{
	Level_I		UMETA(DisplayName = "Level I - Basic"),
	Level_II	UMETA(DisplayName = "Level II - Empowered"),
	Level_III	UMETA(DisplayName = "Level III - Master"),
	Invalid		UMETA(DisplayName = "Invalid")
};

/**
 * Enum representing spell role based on chord quality
 * Major = Attack, Minor = Defense, Diminished = Utility, Augmented = Movement
 */
UENUM(BlueprintType)
enum class ESpellRole : uint8
{
	Attack		UMETA(DisplayName = "Attack"),
	Defense		UMETA(DisplayName = "Defense"),
	Utility		UMETA(DisplayName = "Utility"),
	Movement	UMETA(DisplayName = "Movement"),
	Invalid		UMETA(DisplayName = "Invalid")
};

/**
 * Enum representing AoE geometry based on voicing/inversion
 */
UENUM(BlueprintType)
enum class EAoEGeometry : uint8
{
	Line			UMETA(DisplayName = "Line - Focused forward"),
	FrontalArc		UMETA(DisplayName = "Frontal Arc - Short-range sweep"),
	Radial			UMETA(DisplayName = "Radial - Burst around caster"),
	TargetedField	UMETA(DisplayName = "Targeted Field - Ground-impact zone"),
	ChainBeam		UMETA(DisplayName = "Chain Beam - Linking effect"),
	OrbitingAura	UMETA(DisplayName = "Orbiting Aura - Persistent buff"),
	PathTrail		UMETA(DisplayName = "Path Trail - Follows motion"),
	PulseWave		UMETA(DisplayName = "Pulse Wave - Expanding explosion"),
	Invalid			UMETA(DisplayName = "Invalid")
};

/**
 * Enum representing musical modes (8 modal aspects)
 */
UENUM(BlueprintType)
enum class EMusicalMode : uint8
{
	Ionian		UMETA(DisplayName = "Ionian (C Major) - Wind/Air"),
	Dorian		UMETA(DisplayName = "Dorian - Earth/Life"),
	Phrygian	UMETA(DisplayName = "Phrygian - Decay/Water"),
	Lydian		UMETA(DisplayName = "Lydian - Tide/Water"),
	Mixolydian	UMETA(DisplayName = "Mixolydian - Fire/Heat"),
	Aeolian		UMETA(DisplayName = "Aeolian (Natural Minor) - Lightning/Storm"),
	Locrian		UMETA(DisplayName = "Locrian - Ice/Shadow"),
	Harmonic	UMETA(DisplayName = "Harmonic (Custom) - Metal/Order"),
	Invalid		UMETA(DisplayName = "Invalid")
};

/**
 * Enum representing elemental aspects tied to modes
 */
UENUM(BlueprintType)
enum class EElementalAspect : uint8
{
	Wind		UMETA(DisplayName = "Wind/Air - Push, knockback"),
	Earth		UMETA(DisplayName = "Earth/Life - Root, barrier"),
	Decay		UMETA(DisplayName = "Decay - Corrode, slow"),
	Tide		UMETA(DisplayName = "Tide - Flow, heal"),
	Fire		UMETA(DisplayName = "Fire/Heat - Burn, drain"),
	Lightning	UMETA(DisplayName = "Lightning/Storm - Chain, stun"),
	Ice			UMETA(DisplayName = "Ice/Shadow - Freeze, conceal"),
	Metal		UMETA(DisplayName = "Metal/Order - Construct, reflect"),
	Invalid		UMETA(DisplayName = "Invalid")
};

/**
 * Struct representing a single musical note with timing and modifier information
 */
USTRUCT(BlueprintType)
struct FMusicalNote
{
	GENERATED_BODY()

	/** The MIDI note value (Middle C = 60) */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	int32 MIDIValue;

	/** The note type (C, D, E, etc.) */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	ENoteType NoteName;

	/** Timestamp when this note was detected */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	float Timestamp;

	/** Whether this note uses the chromatic modifier (flat) */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	bool bIsFlat;

	/** Default constructor */
	FMusicalNote()
		: MIDIValue(60)
		, NoteName(ENoteType::C)
		, Timestamp(0.0f)
		, bIsFlat(false)
	{}

	/** Parameterized constructor */
	FMusicalNote(int32 InMIDI, ENoteType InNote, float InTime, bool InFlat)
		: MIDIValue(InMIDI)
		, NoteName(InNote)
		, Timestamp(InTime)
		, bIsFlat(InFlat)
	{}
};

/**
 * Struct representing the result of chord analysis
 */
USTRUCT(BlueprintType)
struct FChordAnalysis
{
	GENERATED_BODY()

	/** The root note of the chord (true root, accounting for inversions) */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	ENoteType Root;

	/** The quality/type of the chord */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	EChordQuality Quality;

	/** The spell level based on inversion */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	ESpellLevel Level;

	/** Whether this is a valid, recognized chord */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	bool bIsValid;

	/** Harmonic quality score (0.0 = discord, 1.0 = perfect) */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	float HarmonicQuality;

	/** The intervals between notes (in semitones) */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	TArray<int32> Intervals;

	/** The original notes that were analyzed */
	UPROPERTY(BlueprintReadOnly, Category = "Harmonic Casting")
	TArray<FMusicalNote> OriginalNotes;

	/** Default constructor */
	FChordAnalysis()
		: Root(ENoteType::C)
		, Quality(EChordQuality::Invalid)
		, Level(ESpellLevel::Invalid)
		, bIsValid(false)
		, HarmonicQuality(0.0f)
	{}
};

/**
 * Struct representing complete spell properties derived from musical input
 */
USTRUCT(BlueprintType)
struct FSpellProperties
{
	GENERATED_BODY()

	/** The elemental aspect (from mode) */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	EElementalAspect Aspect;

	/** The spell role (from chord quality) */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	ESpellRole Role;

	/** The AoE geometry (from voicing/inversion) */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	EAoEGeometry Geometry;

	/** The musical mode */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	EMusicalMode Mode;

	/** Original chord analysis */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	FChordAnalysis ChordAnalysis;

	/** Whether this is a valid spell */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	bool bIsValid;

	/** Power multiplier (based on harmonic quality) */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	float PowerMultiplier;

	/** Display name for the spell */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System")
	FText SpellName;

	/** Performance velocity (0-127, MIDI standard) */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System|Performance")
	float Velocity;

	/** Performance tempo in BPM */
	UPROPERTY(BlueprintReadOnly, Category = "Spell System|Performance")
	float Tempo;

	/** Default constructor */
	FSpellProperties()
		: Aspect(EElementalAspect::Invalid)
		, Role(ESpellRole::Invalid)
		, Geometry(EAoEGeometry::Invalid)
		, Mode(EMusicalMode::Invalid)
		, bIsValid(false)
		, PowerMultiplier(1.0f)
		, Velocity(100.0f)  // Default medium velocity
		, Tempo(120.0f)     // Default 120 BPM
	{}
};
