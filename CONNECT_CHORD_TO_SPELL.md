# Connecting Chord Detection to Spell Casting

## The Problem

You have:
- ✅ `OnChordDetected` custom event in BP_TopDownCharacter
- ✅ Spell casting logic that needs ChordAnalysis data
- ❓ **How does the input system trigger this event?**

---

## Solution Overview

Your **HarmonicInputComponent** (or wherever chord detection happens) needs to **call** the `OnChordDetected` event on the character.

---

## Option 1: Event Dispatcher (Recommended)

### Step 1: Add Event Dispatcher to HarmonicInputComponent

**If HarmonicInputComponent is C++:**

Add to `HarmonicInputComponent.h`:
```cpp
// Event dispatcher for when chord is analyzed
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChordAnalyzedSignature, FChordAnalysis, ChordAnalysis);

UPROPERTY(BlueprintAssignable, Category = "Harmonic Input")
FOnChordAnalyzedSignature OnChordAnalyzed;
```

Then call it when chord is detected:
```cpp
// In your chord recognition code
if (ChordIsValid)
{
    OnChordAnalyzed.Broadcast(ChordAnalysis);
}
```

**If HarmonicInputComponent is Blueprint:**

1. Open the HarmonicInputComponent blueprint
2. In **Class Settings** (top toolbar)
3. Scroll to **Event Dispatchers** section
4. Click **+ Event Dispatcher**
5. Name: `OnChordAnalyzed`
6. Add Input:
   - Name: `ChordAnalysis`
   - Type: `FChordAnalysis`

### Step 2: Bind Event in Character

In **BP_TopDownCharacter** Event Graph:

```
[Event BeginPlay]
  ↓
[Get Component by Class: HarmonicInputComponent]
  ↓
[Assign OnChordAnalyzed] ← Bind Event to On Chord Analyzed
  ↓
[OnChordAnalyzed_Event] ← This creates automatically
  ↓
[YOUR SPELL CASTING LOGIC HERE]
```

**Detailed steps:**
1. Get Component by Class (HarmonicInputComponent)
2. Drag from output pin → Search: "Assign On Chord Analyzed"
3. This creates a **red Event node** called `OnChordAnalyzed_Event`
4. Connect your spell casting logic to that red event node

---

## Option 2: Direct Function Call (Simple)

If you don't want event dispatchers, have the component call the character directly.

### In HarmonicInputComponent:

**When chord is detected:**

```
[Chord Detected]
  ↓
[Get Owner]
  ↓
[Cast to TopDownCharacter]
  ↓
[OnChordDetected] ← Call your custom event
  └─ ChordAnalysis: (your chord data)
```

**Blueprint nodes:**
1. `Get Owner` (gets the character that owns this component)
2. `Cast to TopDownCharacter`
3. `OnChordDetected` (function call to your custom event)
4. Connect ChordAnalysis data

---

## Option 3: Interface (Most Flexible)

Create an interface so any actor can receive chord events.

### Step 1: Create Interface

1. Content Browser → Right-click → Blueprint → **Blueprint Interface**
2. Name: `BPI_ChordReceiver`
3. Open it

4. Add Function: `OnChordDetected`
5. Add Input:
   - Name: `ChordAnalysis`
   - Type: `FChordAnalysis`

### Step 2: Implement in Character

1. Open **BP_TopDownCharacter**
2. **Class Settings** → **Interfaces** section
3. Click **Add** → Select `BPI_ChordReceiver`
4. In Event Graph, you'll now see: `Event On Chord Detected`
5. Connect your spell casting logic to this event

### Step 3: Call from Component

In **HarmonicInputComponent**:

```
[Chord Detected]
  ↓
[Get Owner]
  ↓
[Does Implement Interface?] (BPI_ChordReceiver)
  ↓ TRUE
[OnChordDetected] (Message/Interface call)
  └─ ChordAnalysis: (data)
```

---

## Option 4: Polling (Not Recommended but Simple)

Character constantly checks if a chord was detected.

### In BP_TopDownCharacter:

```
[Event Tick]
  ↓
[Get Component: HarmonicInputComponent]
  ↓
[Has Pending Chord?] (custom function on component)
  ↓ TRUE
[Get Last Chord Analysis] (custom function)
  ↓
[OnChordDetected] (call your event)
```

**Downside:** Runs every frame, less efficient.

---

## Quick Test: Manual Trigger

For testing, you can manually trigger the event:

### Step 1: Make ChordAnalysis Test Data

In **BP_TopDownCharacter**:

1. Add Custom Event: `TestWindSpell`
2. Add nodes:

```
[TestWindSpell]
  ↓
[Make FChordAnalysis]
  ├─ Root: C
  ├─ Quality: Major
  ├─ Level: Level_I
  └─ Is Valid: TRUE
  ↓
[OnChordDetected]
  └─ ChordAnalysis: (from Make node)
```

3. Compile & Save

### Step 2: Trigger from Editor

1. Place character in level
2. Select character
3. Details panel → Bottom → Events
4. Click `TestWindSpell` button

This manually fires the event for testing!

---

## Recommended Setup (Step-by-Step)

### For C++ HarmonicInputComponent:

**In HarmonicInputComponent.h:**
```cpp
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChordAnalyzedSignature, FChordAnalysis, ChordAnalysis);

UCLASS()
class UHarmonicInputComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnChordAnalyzedSignature OnChordAnalyzed;
};
```

**In HarmonicInputComponent.cpp (when chord detected):**
```cpp
void UHarmonicInputComponent::AnalyzeChord()
{
    FChordAnalysis Analysis = RecognizeChord(); // Your logic

    if (Analysis.bIsValid)
    {
        OnChordAnalyzed.Broadcast(Analysis);
    }
}
```

**In BP_TopDownCharacter Event Graph:**
```
[Event BeginPlay]
  ↓
[Get Component: HarmonicInputComponent]
  ↓
[Assign OnChordAnalyzed]
  ↓
[OnChordAnalyzed_Event] ← Auto-created
  ├─ ChordAnalysis (output)
  ↓
[Construct SpellMapper]
  ↓
[Map Chord To Spell]
  ↓
[Branch]
  ↓ TRUE
[Spawn BP_SpellActor]
  ↓
[Cast Spell]
```

---

## For Blueprint-Only HarmonicInputComponent:

### In HarmonicInputComponent Blueprint:

**Class Settings:**
- Add Event Dispatcher: `OnChordAnalyzed`
- Input Parameter: `ChordAnalysis` (FChordAnalysis)

**Event Graph:**
```
[When Chord is Recognized] ← Your existing logic
  ↓
[Call OnChordAnalyzed] (event dispatcher)
  └─ ChordAnalysis: (your data)
```

### In BP_TopDownCharacter:

**Event Graph:**
```
[Event BeginPlay]
  ↓
[Get Component: HarmonicInputComponent]
  ↓
[Assign OnChordAnalyzed]
  ↓
[OnChordAnalyzed_Event]
  ↓
[YOUR SPELL CASTING LOGIC]
```

---

## Debugging: Is the Event Being Called?

Add a Print String immediately after the event:

```
[OnChordAnalyzed_Event] or [OnChordDetected]
  ↓
[Print String] "CHORD EVENT FIRED!"
  └─ Duration: 5.0
  └─ Text Color: Red
  ↓
[Continue with spell casting...]
```

If you **DON'T** see "CHORD EVENT FIRED!" in-game:
- The event is not being triggered
- Check your input component logic
- Make sure the component is calling the event dispatcher

If you **DO** see it:
- The connection works!
- Any issues are in the spell casting logic

---

## Complete Example: Event Dispatcher Method

### HarmonicInputComponent (C++):

```cpp
// .h file
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChordAnalyzedSignature, FChordAnalysis, ChordAnalysis);

UPROPERTY(BlueprintAssignable)
FOnChordAnalyzedSignature OnChordAnalyzed;

// .cpp file
void UHarmonicInputComponent::DetectChord()
{
    // Your chord recognition logic
    FChordAnalysis Result = AnalyzeInput();

    if (Result.bIsValid)
    {
        UE_LOG(LogTemp, Log, TEXT("Broadcasting chord: %s"), *Result.ToString());
        OnChordAnalyzed.Broadcast(Result);
    }
}
```

### BP_TopDownCharacter:

**Event Graph:**
```
[Event BeginPlay]
  ↓
[Get Component by Class: HarmonicInputComponent]
  ↓ (return value)
[Assign OnChordAnalyzed]
  ↓ (execution)
[OnChordAnalyzed_Event] ← RED EVENT NODE (auto-created)
  ↓ (execution) + ChordAnalysis output
[Print String] "Chord received: [ChordAnalysis.Root]"
  ↓
[Construct Object: SpellMapper]
  ↓
[Map Chord To Spell]
  ├─ Target: SpellMapper
  ├─ Chord Analysis: from event
  └─ Current Mode: Ionian
  ↓
[Branch] (SpellProperties.Is Valid)
  ↓ TRUE
[Spawn Actor: BP_SpellActor]
  ├─ Location: Get Actor Location
  └─ Rotation: Get Actor Rotation
  ↓
[Cast Spell]
  ├─ Target: SpawnedSpell
  ├─ Caster: Self
  └─ Properties: SpellProperties
```

---

## Checklist

- [ ] Event Dispatcher exists on HarmonicInputComponent
- [ ] Component broadcasts the event when chord detected
- [ ] Character binds to event in BeginPlay
- [ ] Spell casting logic connected to event
- [ ] Test with Print String to verify event fires
- [ ] ChordAnalysis data is passed correctly

---

## Summary

**Best method: Event Dispatcher**

1. Add `OnChordAnalyzed` event dispatcher to HarmonicInputComponent
2. Broadcast it when chord is detected
3. In Character: Bind to event in BeginPlay
4. Connect spell casting logic to the auto-generated event node

This is the cleanest, most Unreal-standard way to do it! 🎵✨
