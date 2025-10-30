// Copyright Epic Games, Inc. All Rights Reserved.

#include "HarmonicInputComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"

UHarmonicInputComponent::UHarmonicInputComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Default settings
	DeadzoneMagnitude = 0.35f;
	NoteDebounceTime = 0.25f;
	SequenceTimeoutDuration = 2.5f;
	BaseMIDIValue = 60; // Middle C
	bAutoAnalyzeChords = true; // Auto-analyze by default

	// Initialize state
	bChromaticModifierActive = false;
	TimeSinceLastNote = 0.0f;
	SequenceStartTime = 0.0f;
	bInDebounce = false;
	LastDetectedAngle = -1.0f;
	ChordRecognizer = nullptr;
}

void UHarmonicInputComponent::BeginPlay()
{
	Super::BeginPlay();
	ClearNoteBuffer();

	// Create chord recognizer instance
	ChordRecognizer = NewObject<UChordRecognizer>(this);
	if (ChordRecognizer)
	{
		ChordRecognizer->bDebugLog = false; // Can be enabled for debugging
	}
}

void UHarmonicInputComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Update debounce timer
	if (bInDebounce)
	{
		TimeSinceLastNote += DeltaTime;
		if (TimeSinceLastNote >= NoteDebounceTime)
		{
			bInDebounce = false;
			TimeSinceLastNote = 0.0f;
		}
	}

	// Check for sequence timeout
	if (NoteBuffer.Num() > 0)
	{
		CheckSequenceTimeout(DeltaTime);
	}
}

void UHarmonicInputComponent::OnRightStickInput(const FInputActionValue& Value)
{
	// Get the 2D stick input
	FVector2D StickInput = Value.Get<FVector2D>();

	// Check if stick is outside deadzone
	float Magnitude = StickInput.Size();
	if (Magnitude < DeadzoneMagnitude)
	{
		return;
	}

	// Don't detect if we're in debounce period
	if (bInDebounce)
	{
		return;
	}

	// Detect the note
	DetectNote(StickInput);
}

void UHarmonicInputComponent::OnChromaticModifier(const FInputActionValue& Value)
{
	bChromaticModifierActive = Value.Get<bool>();
}

void UHarmonicInputComponent::ClearNoteBuffer()
{
	NoteBuffer.Empty();
	SequenceStartTime = 0.0f;
}

ENoteType UHarmonicInputComponent::AngleToNote(float Angle) const
{
	// Normalize angle to 0-360
	while (Angle < 0.0f) Angle += 360.0f;
	while (Angle >= 360.0f) Angle -= 360.0f;

	// Map angles to 8 directions (45-degree increments)
	// Using Unreal's coordinate system: Right=0°, Up=90°, Left=180°, Down=270°

	// We want:
	// Up (90°) = C
	// Up-Right (45°) = D
	// Right (0°/360°) = E
	// Down-Right (315°) = F
	// Down (270°) = G
	// Down-Left (225°) = A
	// Left (180°) = B
	// Up-Left (135°) = High C

	if (Angle >= 67.5f && Angle < 112.5f)
	{
		return ENoteType::C; // Up
	}
	else if (Angle >= 22.5f && Angle < 67.5f)
	{
		return ENoteType::D; // Up-Right
	}
	else if ((Angle >= 0.0f && Angle < 22.5f) || (Angle >= 337.5f && Angle < 360.0f))
	{
		return ENoteType::E; // Right
	}
	else if (Angle >= 292.5f && Angle < 337.5f)
	{
		return ENoteType::F; // Down-Right
	}
	else if (Angle >= 247.5f && Angle < 292.5f)
	{
		return ENoteType::G; // Down
	}
	else if (Angle >= 202.5f && Angle < 247.5f)
	{
		return ENoteType::A; // Down-Left
	}
	else if (Angle >= 157.5f && Angle < 202.5f)
	{
		return ENoteType::B; // Left
	}
	else // 112.5f - 157.5f
	{
		return ENoteType::HighC; // Up-Left
	}
}

int32 UHarmonicInputComponent::NoteToMIDI(ENoteType Note, bool bApplyChromatic) const
{
	int32 MIDIOffset = 0;

	switch (Note)
	{
		case ENoteType::C:		MIDIOffset = 0; break;
		case ENoteType::Cs:		MIDIOffset = 1; break;
		case ENoteType::D:		MIDIOffset = 2; break;
		case ENoteType::Ds:		MIDIOffset = 3; break;
		case ENoteType::E:		MIDIOffset = 4; break;
		case ENoteType::F:		MIDIOffset = 5; break;
		case ENoteType::Fs:		MIDIOffset = 6; break;
		case ENoteType::G:		MIDIOffset = 7; break;
		case ENoteType::Gs:		MIDIOffset = 8; break;
		case ENoteType::A:		MIDIOffset = 9; break;
		case ENoteType::As:		MIDIOffset = 10; break;
		case ENoteType::B:		MIDIOffset = 11; break;
		case ENoteType::HighC:	MIDIOffset = 12; break; // Octave up
		default:				MIDIOffset = 0; break;
	}

	// Apply chromatic modifier (subtract 1 semitone for flat)
	if (bApplyChromatic && Note != ENoteType::C && Note != ENoteType::HighC)
	{
		MIDIOffset -= 1;
	}

	return BaseMIDIValue + MIDIOffset;
}

void UHarmonicInputComponent::DetectNote(const FVector2D& StickInput)
{
	// Calculate angle from stick input
	// Atan2 gives us angle in radians, convert to degrees
	float AngleRadians = FMath::Atan2(StickInput.Y, StickInput.X);
	float AngleDegrees = FMath::RadiansToDegrees(AngleRadians);

	// Check if this is the same angle as last detection (with small tolerance)
	const float AngleTolerance = 20.0f;
	if (FMath::Abs(AngleDegrees - LastDetectedAngle) < AngleTolerance && NoteBuffer.Num() > 0)
	{
		return; // Same direction, don't retrigger
	}

	// Convert angle to note
	ENoteType DetectedNote = AngleToNote(AngleDegrees);

	// Convert to MIDI value
	int32 MIDIValue = NoteToMIDI(DetectedNote, bChromaticModifierActive);

	// Get current world time
	float CurrentTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	// Create note struct
	FMusicalNote NewNote(MIDIValue, DetectedNote, CurrentTime, bChromaticModifierActive);

	// Add to buffer
	NoteBuffer.Add(NewNote);

	// Set sequence start time if this is the first note
	if (NoteBuffer.Num() == 1)
	{
		SequenceStartTime = CurrentTime;
	}

	// Broadcast note detected event
	OnNoteDetected.Broadcast(NewNote);

	// Start debounce period
	bInDebounce = true;
	TimeSinceLastNote = 0.0f;
	LastDetectedAngle = AngleDegrees;

	// If we have 3 notes, complete the sequence
	if (NoteBuffer.Num() >= 3)
	{
		OnSequenceComplete.Broadcast(NoteBuffer);

		// Auto-analyze chord if enabled
		if (bAutoAnalyzeChords && ChordRecognizer)
		{
			FChordAnalysis Analysis = ChordRecognizer->AnalyzeChord(NoteBuffer);

			// Broadcast the chord analysis event
			OnChordAnalyzed.Broadcast(Analysis);
		}

		ClearNoteBuffer();
		LastDetectedAngle = -1.0f;
	}
}

void UHarmonicInputComponent::CheckSequenceTimeout(float DeltaTime)
{
	if (GetWorld() == nullptr)
	{
		return;
	}

	float CurrentTime = GetWorld()->GetTimeSeconds();
	float ElapsedTime = CurrentTime - SequenceStartTime;

	if (ElapsedTime >= SequenceTimeoutDuration)
	{
		// Sequence timed out
		OnSequenceTimeout.Broadcast();
		ClearNoteBuffer();
		LastDetectedAngle = -1.0f;
	}
}
