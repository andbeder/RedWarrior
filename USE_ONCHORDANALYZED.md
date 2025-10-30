# Using OnChordAnalyzed Event - Simple Guide

## What I Just Added

✅ **OnChordAnalyzed** event dispatcher to HarmonicInputComponent
✅ Broadcasts automatically when 3 notes are entered

---

## Next Steps

### 1. Compile C++ Code ⚙️

**Close Unreal Editor**, then:
- Open `RedWarrior.uproject` (let it hot-reload)
- **OR** open Visual Studio and Build Solution

### 2. Setup in BP_TopDownCharacter 🎮

Open `BP_TopDownCharacter` Event Graph:

#### Delete Your Old Custom Event
- Delete the `OnChordDetected` custom event you created

#### Add These Nodes:

```
[Event BeginPlay]
  ↓
[Get Component by Class]
  └─ Component Class: HarmonicInputComponent
  ↓ (return value)
[Assign OnChordAnalyzed] ← THIS WILL NOW APPEAR!
  ↓
[OnChordAnalyzed_Event] ← RED EVENT NODE (auto-created)
  ↓ ChordAnalysis output
[Print String] "Chord: [Root] [Quality]" (optional debug)
  ↓
[Construct Object from Class]
  └─ Class: SpellMapper
  ↓
[Map Chord To Spell]
  ├─ Target: SpellMapper
  ├─ Chord Analysis: from event
  └─ Current Mode: Ionian
  ↓ (returns SpellProperties)
[Break FSpellProperties] → Get "Is Valid"
  ↓
[Branch]
  ├─ FALSE → [Print String] "Invalid chord"
  │
  └─ TRUE ↓
     [Spawn Actor from Class]
       ├─ Class: BP_SpellActor
       ├─ Location: Get Actor Location
       └─ Rotation: Get Actor Rotation
       ↓ (returns SpawnedSpell)
     [Cast Spell]
       ├─ Target: SpawnedSpell
       ├─ Caster: Self
       └─ Properties: SpellProperties
```

---

## Key Node: "Assign OnChordAnalyzed"

After compiling, when you drag from the HarmonicInputComponent output:

**Search for:** `"Assign On Chord Analyzed"`

This will:
1. Create the binding
2. Auto-create a **RED event node** called `OnChordAnalyzed_Event`
3. Give you a `ChordAnalysis` output pin

**Connect your spell casting logic to that red event node!**

---

## How It Works

1. Player moves right stick → Detects note
2. After 3 notes → HarmonicInputComponent analyzes chord
3. **OnChordAnalyzed.Broadcast()** fires ← We just added this!
4. Your event binding receives the ChordAnalysis
5. Map to spell → Spawn actor → Cast spell

---

## Testing

1. Play game
2. Move right stick in pattern:
   - **Up** → **Right** → **Down** = C-E-G (Wind chord)
3. Should see:
   - Console log: "Chord detected"
   - Spell actor spawns
   - Yellow particles (if VFX is set)

---

## Troubleshooting

### "Still don't see Assign OnChordAnalyzed"

**Solution:**
1. Make sure C++ compiled successfully
2. Close Unreal completely
3. Delete `Binaries/` and `Intermediate/` folders
4. Right-click .uproject → Generate Visual Studio files
5. Compile in Visual Studio
6. Reopen Unreal

### "Red event node doesn't have ChordAnalysis output"

**Check:**
- Make sure you used "Assign OnChordAnalyzed" not "Bind Event"
- The auto-created red event should have a `ChordAnalysis` output pin

### "Event never fires"

**Debug:**
1. Add Print String right after the red event node
2. If it doesn't print, check:
   - HarmonicInputComponent is on the character
   - `bAutoAnalyzeChords` is true (it is by default)
   - ChordRecognizer exists

---

## Complete Visual Layout

```
╔═══════════════════════════════════════════╗
║         Event BeginPlay                    ║
╚═══════════════════════════════════════════╝
                ↓
╔═══════════════════════════════════════════╗
║  Get Component by Class                    ║
║  (HarmonicInputComponent)                  ║
╚═══════════════════════════════════════════╝
                ↓
╔═══════════════════════════════════════════╗
║  Assign OnChordAnalyzed                    ║  ← Drag from component output
╚═══════════════════════════════════════════╝
                ↓
╔═══════════════════════════════════════════╗
║  🔴 OnChordAnalyzed_Event                 ║  ← Auto-created RED node
║     └─ ChordAnalysis (output)              ║
╚═══════════════════════════════════════════╝
                ↓
        Your spell casting logic
```

---

## Summary

✅ **Added:** `OnChordAnalyzed` event dispatcher to C++
✅ **Broadcasts:** Automatically when chord is analyzed
✅ **Use:** Drag from component → "Assign OnChordAnalyzed"
✅ **Result:** Red event node with ChordAnalysis data

**After compiling, you'll be able to bind to this event!** 🎵✨
