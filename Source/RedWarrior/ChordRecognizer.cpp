// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChordRecognizer.h"
#include "Engine/Engine.h"

UChordRecognizer::UChordRecognizer()
{
	bDebugLog = false;
}

FChordAnalysis UChordRecognizer::AnalyzeChord(const TArray<FMusicalNote>& Notes)
{
	FChordAnalysis Analysis;
	Analysis.OriginalNotes = Notes;

	// Validate input
	if (Notes.Num() != 3)
	{
		if (bDebugLog)
		{
			UE_LOG(LogTemp, Warning, TEXT("ChordRecognizer: Invalid note count (%d). Need exactly 3 notes."), Notes.Num());
		}
		return Analysis; // Returns invalid analysis
	}

	// Calculate intervals between notes
	Analysis.Intervals = CalculateIntervals(Notes);

	if (bDebugLog)
	{
		FString IntervalsStr;
		for (int32 Interval : Analysis.Intervals)
		{
			IntervalsStr += FString::Printf(TEXT("%d "), Interval);
		}
		UE_LOG(LogTemp, Log, TEXT("ChordRecognizer: Intervals = [%s]"), *IntervalsStr);
	}

	// Detect chord quality and inversion
	EChordQuality Quality;
	int32 Inversion;
	bool bRecognized = DetectChordQuality(Analysis.Intervals, Quality, Inversion);

	if (bRecognized)
	{
		Analysis.Quality = Quality;
		Analysis.Level = InversionToSpellLevel(Inversion);
		Analysis.Root = DetermineRootNote(Notes, Quality, Inversion);
		Analysis.HarmonicQuality = CalculateHarmonicQuality(Quality, Analysis.Intervals);
		Analysis.bIsValid = true;

		if (bDebugLog)
		{
			UE_LOG(LogTemp, Log, TEXT("ChordRecognizer: Recognized %s chord (Inversion %d) - Root: %s - Level: %d"),
				*UEnum::GetValueAsString(Quality),
				Inversion,
				*UEnum::GetValueAsString(Analysis.Root),
				static_cast<int32>(Analysis.Level));
		}

		// Broadcast event
		OnChordAnalyzed.Broadcast(Analysis);
	}
	else
	{
		Analysis.Quality = EChordQuality::Invalid;
		Analysis.Level = ESpellLevel::Invalid;
		Analysis.bIsValid = false;
		Analysis.HarmonicQuality = 0.0f;

		if (bDebugLog)
		{
			UE_LOG(LogTemp, Warning, TEXT("ChordRecognizer: Discord - unrecognized chord pattern"));
		}
	}

	return Analysis;
}

TArray<int32> UChordRecognizer::CalculateIntervals(const TArray<FMusicalNote>& Notes) const
{
	TArray<int32> Intervals;

	if (Notes.Num() < 2)
	{
		return Intervals;
	}

	// Normalize notes to single octave
	TArray<int32> NormalizedNotes = NormalizeToOctave(Notes);

	// Calculate intervals between consecutive notes
	for (int32 i = 0; i < NormalizedNotes.Num() - 1; i++)
	{
		int32 Interval = NormalizedNotes[i + 1] - NormalizedNotes[i];

		// Handle wrap-around (e.g., B to C)
		if (Interval < 0)
		{
			Interval += 12;
		}

		Intervals.Add(Interval);
	}

	return Intervals;
}

TArray<int32> UChordRecognizer::NormalizeToOctave(const TArray<FMusicalNote>& Notes) const
{
	TArray<int32> Normalized;

	for (const FMusicalNote& Note : Notes)
	{
		// Get note within single octave (0-11)
		int32 NormalizedValue = Note.MIDIValue % 12;
		Normalized.Add(NormalizedValue);
	}

	return Normalized;
}

bool UChordRecognizer::DetectChordQuality(const TArray<int32>& Intervals, EChordQuality& OutQuality, int32& OutInversion) const
{
	if (Intervals.Num() != 2)
	{
		return false;
	}

	// Define chord patterns: [interval1, interval2]
	// Major chord: Root-3rd-5th = [4, 3] semitones
	// Minor chord: Root-3rd-5th = [3, 4] semitones
	// Diminished: [3, 3]
	// Augmented: [4, 4]
	// Suspended 2nd: [2, 5]
	// Suspended 4th: [5, 2]

	// Check Major chord and inversions
	if (MatchesPattern(Intervals, {4, 3}))
	{
		OutQuality = EChordQuality::Major;
		OutInversion = 0; // Root position
		return true;
	}
	if (MatchesPattern(Intervals, {3, 5}))
	{
		OutQuality = EChordQuality::Major;
		OutInversion = 1; // 1st inversion (3rd in bass)
		return true;
	}
	if (MatchesPattern(Intervals, {5, 4}))
	{
		OutQuality = EChordQuality::Major;
		OutInversion = 2; // 2nd inversion (5th in bass)
		return true;
	}

	// Check Minor chord and inversions
	if (MatchesPattern(Intervals, {3, 4}))
	{
		OutQuality = EChordQuality::Minor;
		OutInversion = 0; // Root position
		return true;
	}
	if (MatchesPattern(Intervals, {4, 5}))
	{
		OutQuality = EChordQuality::Minor;
		OutInversion = 1; // 1st inversion
		return true;
	}
	if (MatchesPattern(Intervals, {5, 3}))
	{
		OutQuality = EChordQuality::Minor;
		OutInversion = 2; // 2nd inversion
		return true;
	}

	// Check Diminished chord and inversions
	if (MatchesPattern(Intervals, {3, 3}))
	{
		OutQuality = EChordQuality::Diminished;
		OutInversion = 0; // Root position
		return true;
	}
	if (MatchesPattern(Intervals, {3, 6}))
	{
		OutQuality = EChordQuality::Diminished;
		OutInversion = 1; // 1st inversion
		return true;
	}
	if (MatchesPattern(Intervals, {6, 3}))
	{
		OutQuality = EChordQuality::Diminished;
		OutInversion = 2; // 2nd inversion
		return true;
	}

	// Check Augmented chord (symmetrical, all inversions sound the same)
	if (MatchesPattern(Intervals, {4, 4}))
	{
		OutQuality = EChordQuality::Augmented;
		OutInversion = 0; // Augmented is symmetrical
		return true;
	}

	// Check Suspended 2nd and inversions
	if (MatchesPattern(Intervals, {2, 5}))
	{
		OutQuality = EChordQuality::Suspended2;
		OutInversion = 0;
		return true;
	}
	if (MatchesPattern(Intervals, {5, 5}))
	{
		OutQuality = EChordQuality::Suspended2;
		OutInversion = 1;
		return true;
	}
	if (MatchesPattern(Intervals, {5, 2}))
	{
		OutQuality = EChordQuality::Suspended2;
		OutInversion = 2;
		return true;
	}

	// Check Suspended 4th and inversions
	if (MatchesPattern(Intervals, {5, 2}))
	{
		OutQuality = EChordQuality::Suspended4;
		OutInversion = 0;
		return true;
	}
	if (MatchesPattern(Intervals, {2, 5}))
	{
		OutQuality = EChordQuality::Suspended4;
		OutInversion = 1;
		return true;
	}
	if (MatchesPattern(Intervals, {5, 5}))
	{
		OutQuality = EChordQuality::Suspended4;
		OutInversion = 2;
		return true;
	}

	// No recognized pattern
	OutQuality = EChordQuality::Invalid;
	OutInversion = -1;
	return false;
}

ENoteType UChordRecognizer::DetermineRootNote(const TArray<FMusicalNote>& Notes, EChordQuality Quality, int32 Inversion) const
{
	if (Notes.Num() < 3)
	{
		return ENoteType::C; // Default fallback
	}

	// Get normalized notes
	TArray<int32> NormalizedNotes = NormalizeToOctave(Notes);

	// Determine which note is the root based on inversion
	int32 RootIndex = 0;

	switch (Inversion)
	{
		case 0: // Root position - first note is root
			RootIndex = 0;
			break;
		case 1: // 1st inversion - third note is root (it's in bass)
			RootIndex = 2;
			break;
		case 2: // 2nd inversion - second note is root
			RootIndex = 1;
			break;
		default:
			RootIndex = 0;
			break;
	}

	// Convert back to ENoteType
	return Notes[RootIndex].NoteName;
}

ESpellLevel UChordRecognizer::InversionToSpellLevel(int32 Inversion) const
{
	switch (Inversion)
	{
		case 0:
			return ESpellLevel::Level_I;
		case 1:
			return ESpellLevel::Level_II;
		case 2:
			return ESpellLevel::Level_III;
		default:
			return ESpellLevel::Invalid;
	}
}

float UChordRecognizer::CalculateHarmonicQuality(EChordQuality Quality, const TArray<int32>& Intervals) const
{
	switch (Quality)
	{
		case EChordQuality::Major:
		case EChordQuality::Minor:
			return 1.0f; // Perfect consonance

		case EChordQuality::Diminished:
			return 0.85f; // Slightly dissonant

		case EChordQuality::Augmented:
			return 0.8f; // More dissonant

		case EChordQuality::Suspended2:
		case EChordQuality::Suspended4:
			return 0.7f; // Partial harmony (unstable)

		case EChordQuality::Invalid:
		default:
			return 0.0f; // Discord
	}
}

bool UChordRecognizer::MatchesPattern(const TArray<int32>& Intervals, const TArray<int32>& Pattern) const
{
	if (Intervals.Num() != Pattern.Num())
	{
		return false;
	}

	// Allow 1 semitone tolerance for near-matches
	const int32 Tolerance = 1;

	for (int32 i = 0; i < Intervals.Num(); i++)
	{
		int32 Difference = FMath::Abs(Intervals[i] - Pattern[i]);
		if (Difference > Tolerance)
		{
			return false;
		}
	}

	return true;
}

int32 UChordRecognizer::NoteTypeToSemitone(ENoteType Note) const
{
	switch (Note)
	{
		case ENoteType::C:		return 0;
		case ENoteType::Cs:		return 1;
		case ENoteType::D:		return 2;
		case ENoteType::Ds:		return 3;
		case ENoteType::E:		return 4;
		case ENoteType::F:		return 5;
		case ENoteType::Fs:		return 6;
		case ENoteType::G:		return 7;
		case ENoteType::Gs:		return 8;
		case ENoteType::A:		return 9;
		case ENoteType::As:		return 10;
		case ENoteType::B:		return 11;
		case ENoteType::HighC:	return 0; // Same as C in terms of pitch class
		default:				return 0;
	}
}

ENoteType UChordRecognizer::SemitoneToNoteType(int32 Semitone) const
{
	// Normalize to 0-11
	Semitone = Semitone % 12;
	if (Semitone < 0) Semitone += 12;

	switch (Semitone)
	{
		case 0:		return ENoteType::C;
		case 1:		return ENoteType::Cs;
		case 2:		return ENoteType::D;
		case 3:		return ENoteType::Ds;
		case 4:		return ENoteType::E;
		case 5:		return ENoteType::F;
		case 6:		return ENoteType::Fs;
		case 7:		return ENoteType::G;
		case 8:		return ENoteType::Gs;
		case 9:		return ENoteType::A;
		case 10:	return ENoteType::As;
		case 11:	return ENoteType::B;
		default:	return ENoteType::C;
	}
}
