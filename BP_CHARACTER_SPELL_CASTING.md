# BP_TopDownCharacter - Spell Casting Event Graph
**Step-by-Step Guide**

---

## Overview

We need to connect the chord recognition system to spawn and cast spells.

**Flow:**
```
Chord Detected → Map to Spell Properties → Spawn BP_SpellActor → Cast Spell
```

---

## Prerequisites

Make sure these exist:
- ✅ `HarmonicInputComponent` added to character
- ✅ `ChordRecognizer` (or chord analysis system)
- ✅ `SpellMapper` C++ class compiled
- ✅ `BP_SpellActor` blueprint created

---

## Event Graph Setup

### Step 1: Get Harmonic Input Component

First, we need a reference to the input component that detects chords.

**Add Node:**
1. Right-click in Event Graph
2. Search: `Get Component by Class`
3. Select it

**Configure:**
- Component Class: `HarmonicInputComponent` (or whatever your input component is called)

**Output:** Drag from the return value → Right-click → **Promote to Variable**
- Name: `HarmonicInputRef`

---

### Step 2: Create Chord Analyzed Event

We need to listen for when a chord is detected.

**Two options:**

#### Option A: If you have a custom event delegate

1. Drag from `HarmonicInputRef` → Search: `Bind Event to On Chord Analyzed`
2. Connect Execute from `BeginPlay` or `Event Construct`

#### Option B: Create a Custom Event (simpler)

1. Right-click → Add Custom Event
2. Name: `OnChordDetected`
3. Add Input Parameter:
   - Name: `ChordAnalysis`
   - Type: `FChordAnalysis` (struct)

**For testing**, you can trigger this manually or call it from your input system.

---

### Step 3: Map Chord to Spell Properties

Now we convert the chord into spell properties (aspect, geometry, etc.)

**Node Chain:**

```
[OnChordDetected Event]
  ↓ (ChordAnalysis output)
  ↓
[Construct Object from Class]
  ↓
[Map Chord To Spell]
  ↓
[Branch] (check if valid)
```

#### 3.1: Construct SpellMapper Object

**Add Node:** `Construct Object from Class`

**Configure:**
- Class: `SpellMapper`
- Outer: `Self`

**Connect:**
- Execution from `OnChordDetected` → Construct Object

#### 3.2: Map Chord To Spell

**Add Node:** `Map Chord To Spell`
- This is a function on the SpellMapper class

**Connect:**
- Target: Output from "Construct Object"
- Chord Analysis: From `OnChordDetected` parameter
- Current Mode: `Ionian` (dropdown - or get from game state)

**Output:** This returns `FSpellProperties` struct

#### 3.3: Check if Valid

**Add Node:** `Branch`

**Connect:**
- Condition: Get `Is Valid` from the returned SpellProperties
  - Drag from SpellProperties → "Break FSpellProperties" → Get `Is Valid` pin

**Connect:**
- True → Continue to spawn spell
- False → Print "Invalid chord" (for debugging)

---

### Step 4: Spawn BP_SpellActor

**Add Node:** `Spawn Actor from Class`

**Configure:**
- Class: `BP_SpellActor` (click dropdown, search for it)

**Transform:**
- Location: `Get Actor Location` (Self)
- Rotation: `Get Actor Rotation` (Self)

**Connect:**
- Execution: From Branch (True pin)

**Output:**
- Drag from Return Value → Promote to local variable
- Name: `SpawnedSpell`

---

### Step 5: Cast the Spell

**Add Node:** `Cast Spell`
- This is a function on the SpellBase actor

**Connect:**
- Target: `SpawnedSpell` (from previous step)
- Caster: `Self`
- Properties: SpellProperties (from Map Chord To Spell)

**Connect:**
- Execution: From Spawn Actor

---

### Step 6: Debug Output (Optional)

Add these for testing:

**After Map Chord To Spell:**
- `Print String`
  - String: Append these:
    - `"Chord: "`
    - ChordAnalysis → Root (enum to string)
    - `" "`
    - ChordAnalysis → Quality (enum to string)
  - Duration: 5.0
  - Text Color: Yellow

**After Spawn Actor:**
- `Print String`
  - String: `"Spell spawned!"`
  - Duration: 2.0
  - Text Color: Green

---

## Complete Node Layout

Here's the full flow visually:

```
[Event BeginPlay]
  ↓
[Get Component by Class] (HarmonicInputComponent)
  ↓
[Promote to Variable: HarmonicInputRef]


[OnChordDetected] ← Custom Event (called by input system)
  ↓ (ChordAnalysis parameter)
  ↓
[Print String] "Chord detected" (optional debug)
  ↓
[Construct Object from Class: SpellMapper]
  ↓
[Map Chord To Spell]
  ├─ Target: SpellMapper object
  ├─ Chord Analysis: From event
  └─ Current Mode: Ionian
  ↓ (Returns: SpellProperties)
  ↓
[Break FSpellProperties] → Get "Is Valid" pin
  ↓
[Branch] (Is Valid?)
  ├─ FALSE → [Print String] "Invalid chord"
  │
  └─ TRUE ↓
     [Spawn Actor from Class: BP_SpellActor]
       ├─ Location: Get Actor Location (Self)
       └─ Rotation: Get Actor Rotation (Self)
       ↓ (Returns: SpellActor)
       ↓
     [Cast Spell]
       ├─ Target: SpawnedSpell
       ├─ Caster: Self
       └─ Properties: SpellProperties
       ↓
     [Print String] "Spell cast!" (optional debug)
```

---

## Testing Without Chord Input

If your chord system isn't wired up yet, you can test manually:

### Create Test Event:

1. Right-click → Add Custom Event
2. Name: `TestCastWindSpell`

3. **Add nodes:**
```
[TestCastWindSpell]
  ↓
[Make FSpellProperties]
  ├─ Aspect: Wind
  ├─ Role: Attack
  ├─ Geometry: Line
  ├─ Mode: Ionian
  ├─ Is Valid: TRUE
  ├─ Power Multiplier: 1.0
  ├─ Spell Name: "Test Wind Blade"
  └─ Velocity: 100.0
  ↓
[Spawn Actor from Class: BP_SpellActor]
  ↓
[Cast Spell]
  ├─ Caster: Self
  └─ Properties: (from Make FSpellProperties)
```

4. In the editor, select the character in the level
5. In Details panel, scroll to bottom → Events section
6. Click `+ Test Cast Wind Spell` to trigger it

---

## Connecting to Your Input System

You need to call `OnChordDetected` from wherever your chord recognition happens.

### If you have a HarmonicInputComponent:

1. Open `HarmonicInputComponent` blueprint (or C++)
2. When a valid chord is detected:
   - Call: `OnChordDetected` on the owning character
   - Pass the `ChordAnalysis` data

### Example in Blueprint:

In `HarmonicInputComponent`:
```
[When Chord Recognized]
  ↓
[Get Owner] → Cast to TopDownCharacter
  ↓
[OnChordDetected] (call custom event)
  └─ ChordAnalysis: (your chord data)
```

---

## Troubleshooting

### "Map Chord To Spell not found"

**Problem:** SpellMapper C++ class not compiled

**Fix:**
1. Close Unreal
2. Build C++ in Visual Studio
3. Reopen Unreal

### "Cannot find BP_SpellActor in dropdown"

**Problem:** Blueprint doesn't exist or isn't saved

**Fix:**
1. Create BP_SpellActor (see `CREATE_BP_SPELL_ACTOR.md`)
2. Save it
3. Refresh the dropdown

### "Spell spawns but no VFX"

**Problem:** NS_GeneralizedSpell not assigned

**Fix:**
1. Open BP_SpellActor
2. Set `Generalized Spell VFX` = `NS_GeneralizedSpell`
3. Compile & Save

### "Nothing happens when casting"

**Debugging steps:**
1. Add Print String nodes everywhere
2. Check Output Log for errors
3. Verify OnChordDetected is being called
4. Check that ChordAnalysis has valid data
5. Check Branch condition (Is Valid should be true)

### "Spell spawns at wrong location"

**Fix:**
```
Spawn Actor → Transform → Location
  ↓
[Get Actor Location] + [Get Actor Forward Vector] * 100.0
```
This spawns it 100 units in front of the character.

---

## Advanced: Multiple Spells

If you want to support multiple spells/aspects:

### Store Current Mode:

1. Add Variable: `CurrentMode` (Type: `EMusicalMode`)
2. Default: `Ionian`
3. Change based on biome/sanctuary

### Use in Map Chord To Spell:
```
[Map Chord To Spell]
  ├─ Current Mode: CurrentMode (variable)
```

This way different areas change your aspect!

---

## Complete Checklist

- [ ] HarmonicInputComponent added to character
- [ ] Created `OnChordDetected` custom event
- [ ] Added SpellMapper object construction
- [ ] Added Map Chord To Spell node
- [ ] Added validation branch
- [ ] Added Spawn Actor (BP_SpellActor)
- [ ] Added Cast Spell node
- [ ] Added debug print strings
- [ ] Connected to chord input system
- [ ] Tested with manual test event
- [ ] Verified spell spawns and moves
- [ ] Verified VFX shows correct colors

---

## Example: Simple Version

If the above is too complex, here's the absolute minimum:

```
[Event: OnChordDetected]
  ↓
[Spawn Actor: BP_SpellActor]
  ↓
[Cast Spell]
  ├─ Caster: Self
  └─ Properties: (hardcoded Wind properties)
```

This will at least spawn a spell, even if it's always Wind aspect.

---

Done! Your character should now cast spells when chords are detected. 🎵⚔️✨
