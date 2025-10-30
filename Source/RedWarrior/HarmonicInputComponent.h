// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HarmonicCastingTypes.h"
#include "InputActionValue.h"
#include "ChordRecognizer.h"
#include "HarmonicInputComponent.generated.h"

class UInputAction;

/**
 * Delegate fired when a single note is detected
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNoteDetected, const FMusicalNote&, Note);

/**
 * Delegate fired when a three-note sequence is completed
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSequenceComplete, const TArray<FMusicalNote>&, NoteSequence);

/**
 * Delegate fired when the note buffer times out
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSequenceTimeout);

/**
 * Component that handles right analog stick input and converts it to musical notes
 * Maps 8 directional zones to notes in the C Major scale with chromatic modifier support
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class REDWARRIOR_API UHarmonicInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHarmonicInputComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Called when a note is successfully detected */
	UPROPERTY(BlueprintAssignable, Category = "Harmonic Casting")
	FOnNoteDetected OnNoteDetected;

	/** Called when a three-note sequence is completed */
	UPROPERTY(BlueprintAssignable, Category = "Harmonic Casting")
	FOnSequenceComplete OnSequenceComplete;

	/** Called when the note sequence times out */
	UPROPERTY(BlueprintAssignable, Category = "Harmonic Casting")
	FOnSequenceTimeout OnSequenceTimeout;

	/** Called when a chord is analyzed (after sequence complete) */
	UPROPERTY(BlueprintAssignable, Category = "Harmonic Casting")
	FOnChordAnalyzed OnChordAnalyzed;

	/**
	 * Handle right stick input for note detection
	 * Called by Enhanced Input system
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmonic Casting")
	void OnRightStickInput(const FInputActionValue& Value);

	/**
	 * Handle chromatic modifier button input
	 * Called by Enhanced Input system
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmonic Casting")
	void OnChromaticModifier(const FInputActionValue& Value);

	/** Get the current note buffer */
	UFUNCTION(BlueprintPure, Category = "Harmonic Casting")
	const TArray<FMusicalNote>& GetNoteBuffer() const { return NoteBuffer; }

	/** Get whether chromatic modifier is active */
	UFUNCTION(BlueprintPure, Category = "Harmonic Casting")
	bool IsChromaticModifierActive() const { return bChromaticModifierActive; }

	/** Clear the note buffer */
	UFUNCTION(BlueprintCallable, Category = "Harmonic Casting")
	void ClearNoteBuffer();

	/** Get the chord recognizer instance */
	UFUNCTION(BlueprintPure, Category = "Harmonic Casting")
	UChordRecognizer* GetChordRecognizer() const { return ChordRecognizer; }

protected:
	virtual void BeginPlay() override;

	/** Minimum stick magnitude to register input (deadzone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmonic Casting|Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DeadzoneMagnitude;

	/** Cooldown time between note detections (prevents double-triggering) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmonic Casting|Settings")
	float NoteDebounceTime;

	/** Maximum time window to complete a three-note sequence */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmonic Casting|Settings")
	float SequenceTimeoutDuration;

	/** Base MIDI value for Middle C */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmonic Casting|Settings")
	int32 BaseMIDIValue;

	/** Automatically analyze chords when sequence completes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmonic Casting|Settings")
	bool bAutoAnalyzeChords;

private:
	/** Chord recognizer instance */
	UPROPERTY()
	UChordRecognizer* ChordRecognizer;
	/** Convert stick angle (0-360 degrees) to note type */
	ENoteType AngleToNote(float Angle) const;

	/** Convert note type to MIDI value */
	int32 NoteToMIDI(ENoteType Note, bool bApplyChromatic) const;

	/** Detect note from current stick position */
	void DetectNote(const FVector2D& StickInput);

	/** Check if sequence has timed out */
	void CheckSequenceTimeout(float DeltaTime);

	/** Buffer of detected notes (max 3) */
	UPROPERTY()
	TArray<FMusicalNote> NoteBuffer;

	/** Current state of chromatic modifier button */
	bool bChromaticModifierActive;

	/** Time since last note was detected (for debouncing) */
	float TimeSinceLastNote;

	/** Time when the first note in current sequence was detected */
	float SequenceStartTime;

	/** Whether we're currently in a cooldown period */
	bool bInDebounce;

	/** Last detected stick angle to prevent retriggering same note */
	float LastDetectedAngle;
};
