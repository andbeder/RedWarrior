// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "HarmonicCastingTypes.h"
#include "ChordRecognizer.generated.h"

/**
 * Delegate fired when a chord is successfully analyzed
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChordAnalyzed, const FChordAnalysis&, ChordAnalysis);

/**
 * Subsystem that recognizes musical chords from note sequences
 * Analyzes intervals, determines chord quality, detects inversions
 */
UCLASS(BlueprintType)
class REDWARRIOR_API UChordRecognizer : public UObject
{
	GENERATED_BODY()

public:
	UChordRecognizer();

	/**
	 * Analyze a sequence of 3 notes to determine chord properties
	 * @param Notes - Array of 3 musical notes to analyze
	 * @return FChordAnalysis structure with chord information
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmonic Casting")
	FChordAnalysis AnalyzeChord(const TArray<FMusicalNote>& Notes);

	/**
	 * Called when a chord is successfully analyzed
	 */
	UPROPERTY(BlueprintAssignable, Category = "Harmonic Casting")
	FOnChordAnalyzed OnChordAnalyzed;

	/**
	 * Enable debug logging for chord analysis
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bDebugLog;

protected:
	/**
	 * Calculate the intervals between notes in semitones
	 * @param Notes - Array of notes
	 * @return Array of intervals (e.g., [4, 3] for Major chord)
	 */
	TArray<int32> CalculateIntervals(const TArray<FMusicalNote>& Notes) const;

	/**
	 * Normalize notes to a single octave (0-11 semitones)
	 * @param Notes - Input notes
	 * @return Array of normalized MIDI values
	 */
	TArray<int32> NormalizeToOctave(const TArray<FMusicalNote>& Notes) const;

	/**
	 * Detect chord quality from interval pattern
	 * @param Intervals - Array of semitone intervals
	 * @param OutQuality - Detected chord quality
	 * @param OutInversion - Detected inversion (0=root, 1=first, 2=second)
	 * @return True if valid chord pattern recognized
	 */
	bool DetectChordQuality(const TArray<int32>& Intervals, EChordQuality& OutQuality, int32& OutInversion) const;

	/**
	 * Determine the true root note based on inversion
	 * @param Notes - Original notes
	 * @param Quality - Chord quality
	 * @param Inversion - Inversion number (0, 1, or 2)
	 * @return The root note of the chord
	 */
	ENoteType DetermineRootNote(const TArray<FMusicalNote>& Notes, EChordQuality Quality, int32 Inversion) const;

	/**
	 * Map inversion number to spell level
	 * @param Inversion - 0=root, 1=first, 2=second
	 * @return Spell level enum
	 */
	ESpellLevel InversionToSpellLevel(int32 Inversion) const;

	/**
	 * Calculate harmonic quality score (0.0 - 1.0)
	 * @param Quality - Chord quality
	 * @param Intervals - Interval pattern
	 * @return Quality score
	 */
	float CalculateHarmonicQuality(EChordQuality Quality, const TArray<int32>& Intervals) const;

	/**
	 * Check if intervals match a specific pattern
	 * @param Intervals - Actual intervals
	 * @param Pattern - Expected pattern
	 * @return True if match (within tolerance)
	 */
	bool MatchesPattern(const TArray<int32>& Intervals, const TArray<int32>& Pattern) const;

	/**
	 * Convert ENoteType back to semitone value (0-11)
	 */
	int32 NoteTypeToSemitone(ENoteType Note) const;

	/**
	 * Convert semitone value (0-11) to ENoteType
	 */
	ENoteType SemitoneToNoteType(int32 Semitone) const;
};
