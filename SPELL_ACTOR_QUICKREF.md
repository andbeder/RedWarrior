# ⚡ Spell Actor System — Quick Reference Card

## 🎯 Core Concept
**One Actor, Infinite Musical Expressions**

The SpellActor interprets musical input as real-time behavioral instructions.

---

## 🔑 Key Changes from Old System

| Aspect | Old (Phase 3) | New (Spell Actor) |
|--------|---------------|-------------------|
| **Execution** | One-shot, instant | Continuous, tempo-driven |
| **Lifespan** | Spawn → Execute → Destroy | Spawn → Pulse → Persist/Resolve |
| **Performance** | Static properties | Velocity + Tempo affect behavior |
| **Modulation** | Fixed after spawn | Can change mid-cast |
| **Timing** | Immediate damage | Pulses on musical beats |

---

## 🎵 Musical → Behavior Mapping

```
TEMPO (BPM) → Pulse Rate
├─ 120 BPM = 2 pulses/second
├─ 60 BPM = 1 pulse/second
└─ 180 BPM = 3 pulses/second

VELOCITY (0-127) → Power
├─ 127 = Full power (2000 units force)
├─ 100 = Medium power (1575 units force)
└─ 64 = Half power (1000 units force)

MODE → Aspect → Physics
├─ Ionian (C) → Wind → Knockback impulse
├─ Dorian (D) → Earth → Drag/root
├─ Mixolydian (G) → Fire → Burn DOT
└─ Aeolian (A) → Lightning → Chain/stun
```

---

## 📝 Implementation Checklist

### Phase 1: C++ Core (2 hours)
- [ ] Add 6 new properties to `SpellBase.h`
- [ ] Add 5 new method declarations
- [ ] Implement `UpdateSpellBehavior()` with tempo logic
- [ ] Implement `EmitAoE()` for pulsing
- [ ] Implement `ApplyPhysicalForce()` for Wind
- [ ] Modify `Tick()` to call updates
- [ ] Modify `CastSpell()` to initialize performance state
- [ ] Update `FSpellProperties` struct

### Phase 2: UE Setup (40 min)
- [ ] Compile C++
- [ ] Create `BP_WindGustActor` from SpellBase
- [ ] Configure: Continuous=true, Tempo=120, Duration=3s
- [ ] Create `NS_WindGust` Niagara (optional)
- [ ] Wire Character: OnChordAnalyzed → SpellMapper → Spawn

### Phase 3: Testing (30 min)
- [ ] Test chord detection (C-E-G)
- [ ] Verify 120 BPM = 2 pulses/sec
- [ ] Test Line/Arc/Radial geometries
- [ ] Test Wind knockback on physics cube

---

## 🎮 Quick Test Inputs

| Chord | Input | Expected Result |
|-------|-------|-----------------|
| **C Major Root** | Up → Right → Down | Line forward, continuous pulses |
| **C Major 1st Inv** | Right → Down → Up | Frontal arc sweep |
| **C Major 2nd Inv** | Down → Up → Right | Radial burst around caster |

---

## 🔧 New SpellBase Properties

```cpp
// Performance
float Tempo;              // BPM (default 120)
float Velocity;           // 0-127 (default 100)
float TimeSinceLastPulse; // Internal timer

// Behavior
bool bContinuousEmission; // true = pulse mode
bool bPersistent;         // true = doesn't auto-destroy
float TickRateMultiplier; // Pulse frequency modifier
```

---

## 📊 Prototype Spell Stats

**BP_WindGustActor Configuration:**
```yaml
Spell Actor | Behavior:
  Continuous Emission: ✓ true
  Persistent: ✗ false
  Tick Rate Multiplier: 1.0

Spell Actor | Performance:
  Tempo: 120 BPM
  Velocity: 100

Spell | Stats:
  Base Damage: 15 (per pulse)
  Spell Range: 300 cm
  Spell Duration: 3 seconds
  Total Damage: ~90 (15 × 6 pulses)
```

---

## 🧮 Pulse Calculation Formula

```cpp
PulseInterval = 60.0f / Tempo;
// 120 BPM → 60/120 = 0.5 seconds between pulses

if (TimeSinceLastPulse >= PulseInterval)
{
    EmitAoE(); // Fire!
    TimeSinceLastPulse = 0;
}
```

---

## 🎨 Aspect Color Codes

```cpp
switch (Aspect)
{
    case Wind:      return Cyan     (0.0, 1.0, 1.0);
    case Earth:     return Green    (0.0, 0.5, 0.0);
    case Fire:      return Orange   (1.0, 0.4, 0.0);
    case Ice:       return LightBlue(0.5, 0.5, 1.0);
    case Lightning: return Violet   (0.5, 0.0, 1.0);
}
```

---

## 🐛 Common Issues & Fixes

| Problem | Check | Fix |
|---------|-------|-----|
| Spell doesn't spawn | Chord valid? | Try C-E-G exactly |
| No pulsing | bContinuousEmission? | Set to true in BP |
| No VFX | Niagara assigned? | Assign NS_WindGust |
| No damage | Target collision? | Set to Pawn channel |
| Wrong pulse rate | Tempo value? | Should be 120 BPM |

---

## 🚀 Future Enhancements

**Phase 2 Features:**
- [ ] Real velocity detection from input force
- [ ] Real tempo tracking from input timing
- [ ] Dynamic modulation (key changes mid-cast)
- [ ] All 8 aspects (Earth, Fire, Ice, etc.)
- [ ] Advanced geometries (Chain, Aura, Trail)

**Phase 3 Features:**
- [ ] Chord progressions (I-IV-V combos)
- [ ] Musical cadence resolution
- [ ] Dual-aspect fusion spells
- [ ] Performance-driven particle density

---

## 📂 File Locations

```
Source/RedWarrior/
├── SpellBase.h            [MODIFY: +80 lines]
├── SpellBase.cpp          [MODIFY: +200 lines]
├── HarmonicCastingTypes.h [MODIFY: +10 lines]
└── SpellMapper.cpp        [MODIFY: +5 lines]

Content/HarmonicCasting/Spells/
├── BP_WindGustActor.uasset    [CREATE]
└── NS_WindGust.uasset         [CREATE - optional]

Content/TopDown/Blueprints/
└── BP_TopDownCharacter.uasset [MODIFY: Add casting logic]
```

---

## 💡 Key Code Snippets

### Tempo-Based Pulsing
```cpp
void ASpellBase::UpdateSpellBehavior_Implementation(float DeltaTime)
{
    TimeSinceLastPulse += DeltaTime;
    float PulseInterval = 60.0f / Tempo;

    if (TimeSinceLastPulse >= PulseInterval)
    {
        EmitAoE();
        TimeSinceLastPulse = 0.0f;
    }
}
```

### Wind Knockback Force
```cpp
void ASpellBase::ApplyPhysicalForce()
{
    float ForceMagnitude = (Velocity / 127.0f) * 1000.0f;
    FVector Direction = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal();
    PrimComp->AddImpulse(Direction * ForceMagnitude);
}
```

---

## ⏱️ Time Estimates

| Task | Time |
|------|------|
| C++ Implementation | 6 hours |
| UE Blueprint Setup | 40 min |
| VFX Creation | 30 min |
| Testing & Debug | 30 min |
| **Total** | **~8 hours** |

---

## ✅ Success Criteria

Your prototype is complete when:
- [x] C Major chord spawns Wind Gust Actor
- [x] Actor pulses 2 times per second (120 BPM)
- [x] Lasts 3 seconds (~6 damage pulses)
- [x] Applies ~90 total damage
- [x] Pushes physics objects continuously
- [x] Debug lines show geometry clearly
- [x] VFX shows cyan wind particles

---

**Quick Start:** Follow `SPELL_ACTOR_IMPLEMENTATION.md` for detailed steps!
