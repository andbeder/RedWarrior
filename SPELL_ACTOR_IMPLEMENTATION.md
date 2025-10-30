# 🎵 Spell Actor System — Implementation Guide
**Red Warrior - Quick Start Prototype**

## 📋 Executive Summary

**Goal:** Refactor from static one-shot spell execution → dynamic continuous Spell Actor that responds to musical performance in real-time.

**Key Paradigm Shift:**
- **Before:** Spawn spell → Execute once → Destroy
- **After:** Spawn SpellActor → Continuously update based on harmonic state → Persist/despawn based on musical resolution

**Prototype Scope:** One Wind aspect spell (Ionian Major, Closed Root = Line attack)

---

## 🔍 Analysis: Current vs. New System

### Current Implementation (Phase 3)
```cpp
// ASpellBase - Static execution model
void CastSpell(Properties) {
    ApplyDamageOnce();
    SpawnVFX();
    Destroy();
}
```

**Characteristics:**
- ✅ Simple, one-shot damage application
- ✅ Works for instant effects
- ❌ No continuous behavior
- ❌ No musical performance dynamics (tempo/velocity)
- ❌ Cannot change mid-cast

### New Spell Actor System
```cpp
// ASpellActor - Continuous behavior model
void Tick(DeltaTime) {
    UpdateTempoBasedPulse();
    EmitAoE(geometry, aspect);
    ApplyForce(intent, power);
    CheckForKeyChange(); // Dynamic modulation
}
```

**Characteristics:**
- ✅ Continuous frame-by-frame updates
- ✅ Tempo-driven emission pulses
- ✅ Velocity affects power
- ✅ Can modulate mid-cast (key changes)
- ✅ Persistent or phased based on musical resolution

---

## 🎯 Implementation Plan

### Phase 1: Refactor Core SpellBase → SpellActor ⚙️
**Duration:** 2 hours

#### Step 1.1: Add Harmonic State Properties
**File:** `Source/RedWarrior/SpellBase.h`

Add to class members:
```cpp
// ===== NEW: Harmonic Performance State =====
protected:
    /** Current tempo in BPM (affects pulse rate) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Performance")
    float Tempo;

    /** Velocity of note input (0-127, affects power) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Performance")
    float Velocity;

    /** Time since last tempo pulse */
    float TimeSinceLastPulse;

    /** Whether to use continuous emission mode */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Behavior")
    bool bContinuousEmission;

    /** Whether spell persists after cast or is one-shot */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Behavior")
    bool bPersistent;

    /** Tick rate multiplier (how often to pulse) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell Actor|Performance")
    float TickRateMultiplier;
```

#### Step 1.2: Add Continuous Update Methods
**File:** `Source/RedWarrior/SpellBase.h`

Add new methods:
```cpp
protected:
    /**
     * Called every frame to update spell behavior
     * Handles tempo-based pulsing and continuous effects
     */
    UFUNCTION(BlueprintNativeEvent, Category = "Spell Actor")
    void UpdateSpellBehavior(float DeltaTime);
    virtual void UpdateSpellBehavior_Implementation(float DeltaTime);

    /**
     * Emit AoE effect based on current geometry and aspect
     * Called on tempo pulses
     */
    UFUNCTION(BlueprintCallable, Category = "Spell Actor")
    virtual void EmitAoE();

    /**
     * Apply physical force based on intent and power
     */
    UFUNCTION(BlueprintCallable, Category = "Spell Actor")
    virtual void ApplyPhysicalForce();

    /**
     * Check if key change occurred and update aspect
     */
    UFUNCTION(BlueprintCallable, Category = "Spell Actor")
    virtual void CheckForModulation();

    /**
     * Update particle system based on current elemental aspect
     */
    UFUNCTION(BlueprintCallable, Category = "Spell Actor")
    virtual void UpdateVisualFX();
```

---

### Phase 2: Implement Continuous Behavior Logic 🔄
**Duration:** 3 hours

#### Step 2.1: Modify Tick Function
**File:** `Source/RedWarrior/SpellBase.cpp`

Replace current Tick:
```cpp
void ASpellBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Only update if spell has been cast
    if (!bHasExecuted)
    {
        return;
    }

    SpellLifetime += DeltaTime;

    // Continuous behavior mode
    if (bContinuousEmission)
    {
        UpdateSpellBehavior(DeltaTime);
    }

    // Check for completion (persistent spells don't auto-complete)
    if (!bPersistent && SpellLifetime >= SpellDuration)
    {
        OnSpellComplete();
    }
}
```

#### Step 2.2: Implement Tempo-Based Pulsing
**File:** `Source/RedWarrior/SpellBase.cpp`

Add new method:
```cpp
void ASpellBase::UpdateSpellBehavior_Implementation(float DeltaTime)
{
    // Tempo-based pulsing
    TimeSinceLastPulse += DeltaTime;

    // Calculate pulse interval from BPM: 60 seconds / BPM = seconds per beat
    float PulseInterval = 60.0f / Tempo;

    if (TimeSinceLastPulse >= PulseInterval * TickRateMultiplier)
    {
        // Emit AoE on pulse
        EmitAoE();

        // Reset pulse timer
        TimeSinceLastPulse = 0.0f;

        // Log for debugging
        if (bDebugDraw)
        {
            UE_LOG(LogTemp, Log, TEXT("SpellActor: Pulse emitted at tempo %.1f BPM"), Tempo);
        }
    }

    // Continuous force application
    ApplyPhysicalForce();

    // Check for musical modulation
    CheckForModulation();
}
```

#### Step 2.3: Implement EmitAoE
**File:** `Source/RedWarrior/SpellBase.cpp`

Add new method:
```cpp
void ASpellBase::EmitAoE()
{
    // Get targets based on current geometry
    TArray<AActor*> Targets = GetTargetsInGeometry();

    // Apply effects to all targets
    for (AActor* Target : Targets)
    {
        if (Target)
        {
            ApplyEffectToTarget(Target);
        }
    }

    // Refresh VFX
    UpdateVisualFX();

    // Debug visualization
    if (bDebugDraw)
    {
        UE_LOG(LogTemp, Log, TEXT("SpellActor: EmitAoE - %d targets affected"), Targets.Num());
    }
}
```

#### Step 2.4: Implement Physical Force Application
**File:** `Source/RedWarrior/SpellBase.cpp`

Add new method:
```cpp
void ASpellBase::ApplyPhysicalForce()
{
    // Get targets
    TArray<AActor*> Targets = GetTargetsInGeometry();

    // Calculate force based on velocity and aspect
    float ForceMagnitude = (Velocity / 127.0f) * 1000.0f; // Normalize velocity to force

    for (AActor* Target : Targets)
    {
        if (!Target)
        {
            continue;
        }

        // Apply force based on elemental aspect
        switch (SpellProperties.Aspect)
        {
            case EElementalAspect::Wind:
            {
                // Push force away from caster
                FVector Direction = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal();

                // Apply impulse if target has physics
                UPrimitiveComponent* PrimComp = Cast<UPrimitiveComponent>(Target->GetRootComponent());
                if (PrimComp && PrimComp->IsSimulatingPhysics())
                {
                    PrimComp->AddImpulse(Direction * ForceMagnitude, NAME_None, true);
                }
                break;
            }

            case EElementalAspect::Earth:
            {
                // Apply drag/slowdown
                // TODO: Implement velocity dampening
                break;
            }

            // Add other aspects as needed
            default:
                break;
        }
    }
}
```

#### Step 2.5: Implement Modulation Check
**File:** `Source/RedWarrior/SpellBase.cpp`

Add new method (placeholder for now):
```cpp
void ASpellBase::CheckForModulation()
{
    // TODO: Listen for mode changes from input system
    // For now, this is a placeholder for future dynamic key changes

    // Example logic:
    // if (InputSystem->HasModeChanged())
    // {
    //     EMusicalMode NewMode = InputSystem->GetCurrentMode();
    //     SpellProperties.Mode = NewMode;
    //     SpellProperties.Aspect = ModeToAspect(NewMode);
    //     UpdateVisualFX();
    // }
}
```

#### Step 2.6: Implement VFX Update
**File:** `Source/RedWarrior/SpellBase.cpp`

Add new method:
```cpp
void ASpellBase::UpdateVisualFX()
{
    if (!VFXComponent)
    {
        return;
    }

    // Update particle color based on aspect
    FLinearColor AspectColor;

    switch (SpellProperties.Aspect)
    {
        case EElementalAspect::Wind:
            AspectColor = FLinearColor(0.0f, 1.0f, 1.0f); // Cyan
            break;
        case EElementalAspect::Earth:
            AspectColor = FLinearColor(0.0f, 0.5f, 0.0f); // Green
            break;
        case EElementalAspect::Fire:
            AspectColor = FLinearColor(1.0f, 0.4f, 0.0f); // Orange
            break;
        case EElementalAspect::Ice:
            AspectColor = FLinearColor(0.5f, 0.5f, 1.0f); // Light Blue
            break;
        // Add other aspects
        default:
            AspectColor = FLinearColor::White;
            break;
    }

    // Set color parameter on Niagara system
    VFXComponent->SetColorParameter(FName("AspectColor"), AspectColor);

    // Set intensity based on velocity
    float Intensity = Velocity / 127.0f;
    VFXComponent->SetFloatParameter(FName("Intensity"), Intensity);
}
```

---

### Phase 3: Modify CastSpell for New Behavior 🎭
**Duration:** 1 hour

#### Step 3.1: Update CastSpell Method
**File:** `Source/RedWarrior/SpellBase.cpp`

Modify existing CastSpell:
```cpp
void ASpellBase::CastSpell(AActor* Caster, const FSpellProperties& Properties)
{
    if (!Caster)
    {
        UE_LOG(LogTemp, Warning, TEXT("SpellActor: Cannot cast spell without caster"));
        return;
    }

    CasterActor = Caster;
    SpellProperties = Properties;

    // Initialize performance parameters (defaults)
    Tempo = 120.0f; // Default 120 BPM
    Velocity = 100.0f; // Default medium velocity
    TickRateMultiplier = 1.0f;
    TimeSinceLastPulse = 0.0f;

    // Determine behavior mode based on role
    DetermineBehaviorMode();

    // Apply power multiplier to damage
    BaseDamage *= Properties.PowerMultiplier;

    // Position at caster
    SetActorLocation(Caster->GetActorLocation());
    SetActorRotation(Caster->GetActorRotation());

    // Spawn VFX
    SpawnSpellVFX();
    UpdateVisualFX(); // Set initial colors

    // Play audio
    PlaySpellAudio();

    // Execute initial logic
    if (!bContinuousEmission)
    {
        // One-shot mode (legacy behavior)
        ExecuteSpellLogic();
    }
    else
    {
        // Continuous mode - will pulse in Tick
        UE_LOG(LogTemp, Log, TEXT("SpellActor: Continuous emission started - Tempo: %.1f BPM"), Tempo);
    }

    bHasExecuted = true;
}
```

#### Step 3.2: Add Behavior Mode Determination
**File:** `Source/RedWarrior/SpellBase.cpp`

Add new method:
```cpp
void ASpellBase::DetermineBehaviorMode()
{
    // Determine if spell should be continuous or one-shot based on geometry
    switch (SpellProperties.Geometry)
    {
        case EAoEGeometry::OrbitingAura:
        case EAoEGeometry::PathTrail:
        case EAoEGeometry::ChainBeam:
            // These are inherently continuous
            bContinuousEmission = true;
            bPersistent = true;
            break;

        case EAoEGeometry::PulseWave:
            // Pulsing behavior
            bContinuousEmission = true;
            bPersistent = false;
            TickRateMultiplier = 0.5f; // Pulse every 2 beats
            break;

        case EAoEGeometry::Line:
        case EAoEGeometry::FrontalArc:
        case EAoEGeometry::Radial:
        default:
            // These work well as one-shot or continuous
            // For prototype, make Wind aspect continuous
            bContinuousEmission = (SpellProperties.Aspect == EElementalAspect::Wind);
            bPersistent = false;
            break;
    }
}
```

---

### Phase 4: Add Performance Parameters to Properties 📊
**Duration:** 1 hour

#### Step 4.1: Extend FSpellProperties
**File:** `Source/RedWarrior/HarmonicCastingTypes.h`

Add to `FSpellProperties` struct (around line 240):
```cpp
/** Performance velocity (0-127, MIDI standard) */
UPROPERTY(BlueprintReadOnly, Category = "Spell System|Performance")
float Velocity;

/** Performance tempo in BPM */
UPROPERTY(BlueprintReadOnly, Category = "Spell System|Performance")
float Tempo;
```

Update constructor:
```cpp
FSpellProperties()
    : Aspect(EElementalAspect::Invalid)
    , Role(ESpellRole::Invalid)
    , Geometry(EAoEGeometry::Invalid)
    , Mode(EMusicalMode::Invalid)
    , bIsValid(false)
    , PowerMultiplier(1.0f)
    , Velocity(100.0f)  // NEW: Default medium velocity
    , Tempo(120.0f)     // NEW: Default 120 BPM
{}
```

#### Step 4.2: Update SpellMapper to Set Performance Values
**File:** `Source/RedWarrior/SpellMapper.cpp`

In `MapChordToSpell()` method, add before return:
```cpp
// Set default performance parameters
// TODO: Get from actual input performance data
Result.Velocity = 100.0f; // Default medium
Result.Tempo = 120.0f;    // Default 120 BPM
```

---

### Phase 5: Constructor Updates 🔧
**Duration:** 30 minutes

#### Step 5.1: Initialize New Properties
**File:** `Source/RedWarrior/SpellBase.cpp`

Update constructor:
```cpp
ASpellBase::ASpellBase()
{
    PrimaryActorTick.bCanEverTick = true;

    // ... existing code ...

    // NEW: Harmonic performance defaults
    Tempo = 120.0f;
    Velocity = 100.0f;
    TimeSinceLastPulse = 0.0f;
    bContinuousEmission = false;
    bPersistent = false;
    TickRateMultiplier = 1.0f;

    // Adjust lifespan for persistent spells
    InitialLifeSpan = 0.0f; // Don't auto-destroy, handle in Tick
}
```

---

## 🎮 Unreal Editor Setup (Quick Start)

### Part A: Compile C++ Changes
**Time:** 5 minutes

1. **Close Unreal Editor**
2. **Open Visual Studio** (`RedWarrior.sln`)
3. **Build Solution** (F7)
   - Should compile successfully with new methods
4. **Launch Unreal Editor**

---

### Part B: Create Wind Spell Actor Blueprint
**Time:** 15 minutes

#### Step 1: Create Spell Actor Blueprint
1. **Content Browser** → Right-click in `Content/HarmonicCasting/Spells/`
2. **Blueprint Class** → Search for `SpellBase`
3. Name it: `BP_WindGustActor`
4. **Open** the blueprint

#### Step 2: Configure Spell Properties
In **Class Defaults** panel:

**Spell Actor | Behavior:**
- ✅ **Continuous Emission**: `true`
- ☐ **Persistent**: `false`
- **Tick Rate Multiplier**: `1.0`

**Spell Actor | Performance:**
- **Tempo**: `120.0` (BPM)
- **Velocity**: `100.0` (0-127)

**Spell | Stats:**
- **Base Damage**: `15.0` (lower since it's continuous)
- **Spell Range**: `300.0` cm
- **Spell Duration**: `3.0` seconds
- **Arc Angle**: `90.0` degrees

**Spell | Debug:**
- ✅ **Debug Draw**: `true` (for testing)

**Compile & Save**

#### Step 3: Add Simple VFX (Placeholder)
**Components Panel:**
1. Select **VFXComponent**
2. **Details** → **Niagara** section
3. If you have a wind effect: Assign it
4. If not: Create a simple Niagara system (see below)

---

### Part C: Create Simple Wind VFX (Optional)
**Time:** 10 minutes

1. **Content Browser** → Right-click
2. **Niagara System** → **New system from template**
3. Select **Fountain** template
4. Name: `NS_WindGust`
5. **Open** the system

**Configure:**
- **Emitter Update**:
  - Spawn Rate: `50` particles/sec
- **Particle Spawn**:
  - Color: Set to **Cyan** (0, 1, 1)
  - Size: `20`
- **Particle Update**:
  - Add Velocity: Forward direction, `200` speed
  - Scale: Fade to 0 over lifetime
  - Color: Fade alpha over lifetime

**Save** and assign to `BP_WindGustActor` → VFXComponent

---

### Part D: Wire Up Spell Casting in Character
**Time:** 10 minutes

#### Option 1: Blueprint Integration (Faster)

1. **Open** `BP_TopDownCharacter`
2. **Event Graph**
3. **Get Component by Class** → `HarmonicInputComponent`
4. **Get** `ChordRecognizer` from component
5. **Bind Event to OnChordAnalyzed**

**Create this chain:**
```
[OnChordAnalyzed Event]
  ↓
[Print String] "Chord Detected: {ChordAnalysis.Root} {ChordAnalysis.Quality}"
  ↓
[Create SpellMapper Object]
  ↓
[Map Chord To Spell] (ChordAnalysis, Mode: Ionian)
  ↓
[Spawn Actor from Class] (BP_WindGustActor)
  ↓
[Cast Spell] (Self, SpellProperties)
```

**Detailed Nodes:**
1. **Event OnChordAnalyzed** (from binding)
   - Has parameter: `ChordAnalysis`

2. **Construct Object from Class**
   - Class: `SpellMapper`
   - Outer: `Self`

3. **Map Chord To Spell**
   - Target: SpellMapper
   - Chord Analysis: From event
   - Current Mode: `Ionian`
   - Return: SpellProperties

4. **Branch** on `SpellProperties.Is Valid`
   - True → Continue
   - False → Print "Invalid chord"

5. **Spawn Actor from Class**
   - Class: `BP_WindGustActor`
   - Location: `Get Actor Location`
   - Rotation: `Get Actor Rotation`
   - Return: SpellActor

6. **Cast Spell**
   - Target: Spawned SpellActor
   - Caster: `Self`
   - Properties: SpellProperties

**Compile & Save**

---

## 🧪 Testing the Prototype

### Test 1: Basic Spell Spawning
**Expected:** Wind gust spawns and pulses at 120 BPM for 3 seconds

1. **PIE** (Play in Editor)
2. **Connect gamepad**
3. **Play chord**: C Major root position
   - Input: **Up → Right → Down** (C → E → G)
4. **Observe:**
   - ✅ Console: "Chord Detected: C Major"
   - ✅ Wind spell actor spawns at character
   - ✅ Debug lines show Line geometry (cyan line forward)
   - ✅ Particles emit cyan wind
   - ✅ Console: "SpellActor: Pulse emitted at tempo 120.0 BPM"
   - ✅ Pulses twice per second (120 BPM = 2 pulses/sec)
   - ✅ Destroys after 3 seconds

### Test 2: Different Geometries
**Test geometry changes with inversions**

**Test 2.1: Frontal Arc (1st Inversion)**
- Input: **Right → Down → Up** (E → G → C)
- Expected: Yellow cone debug, arc sweep

**Test 2.2: Radial Burst (2nd Inversion)**
- Input: **Down → Up → Right** (G → C → E)
- Expected: Red sphere debug, 360° effect

### Test 3: Continuous Damage
**Place a test enemy cube:**

1. **Content Browser** → Cube static mesh
2. **Drag** into level
3. Set collision to **Pawn** channel
4. Add Blueprint event **Event AnyDamage**
   - Print damage value
   - Destroy self after 3 hits

**Test:**
- Cast Wind Gust Line at cube
- Should pulse 2x per second for 3 seconds
- Total: ~6 hits of 15 damage each
- Cube should be destroyed

### Test 4: Physical Force (Wind Knockback)

1. **Place physics cube** in level
2. Enable **Simulate Physics**
3. Set mass to `10 kg`

**Test:**
- Cast Wind Gust Line at physics cube
- Should see cube pushed away continuously
- Force pulses with tempo

---

## 🐛 Troubleshooting

### Spell doesn't spawn
- ✅ Compiled C++ successfully?
- ✅ BP_WindGustActor exists and is based on SpellBase?
- ✅ OnChordAnalyzed event bound in character?
- ✅ Playing valid chord (C-E-G)?

### No pulsing/continuous behavior
- ✅ bContinuousEmission = true?
- ✅ Tempo > 0?
- ✅ Tick enabled on actor?
- ✅ Check console for "Pulse emitted" logs

### VFX doesn't show
- ✅ Niagara system assigned?
- ✅ VFXComponent activated?
- ✅ Check particle scale (might be too small)

### No damage applied
- ✅ Target has Pawn collision?
- ✅ BaseDamage > 0?
- ✅ Targets in range (check debug draw)?

### Compile errors
Check these common issues:
- Missing semicolons
- Forgot to add methods to .h file
- UFUNCTION/UPROPERTY macros correct

---

## 📊 Summary

### What You've Built
✅ **Dynamic Spell Actor System** that:
- Continuously emits based on tempo (120 BPM default)
- Applies physical forces (Wind knockback)
- Updates VFX based on aspect
- Pulses damage/effects on beat
- Uses velocity for power scaling

### Prototype Stats
- **Spell**: Wind Gust Line
- **Behavior**: Continuous emission, 2 pulses/sec
- **Duration**: 3 seconds
- **Damage**: 15 per pulse × 6 pulses = 90 total
- **Physics**: Knockback force on Wind aspect

### Next Steps (Future Enhancements)
1. **Add actual velocity/tempo detection** from input
2. **Implement all 8 aspects** (Earth, Fire, Ice, etc.)
3. **Dynamic modulation** (key changes mid-cast)
4. **Advanced geometries** (ChainBeam, OrbitingAura)
5. **Musical cadence detection** (resolve spells on chord progressions)
6. **Performance-driven intensity** (play harder = more power)

---

## 📁 Files Modified Summary

**New/Modified C++ Files:**
- `SpellBase.h` (+80 lines)
- `SpellBase.cpp` (+200 lines)
- `HarmonicCastingTypes.h` (+10 lines)
- `SpellMapper.cpp` (+5 lines)

**New Blueprint Assets:**
- `BP_WindGustActor` (Spell Actor)
- `NS_WindGust` (Niagara VFX, optional)

**Modified Blueprints:**
- `BP_TopDownCharacter` (Spell casting logic)

---

**Total Implementation Time:** ~6-7 hours
**Testing Time:** ~30 minutes
**Result:** Working continuous spell actor system with Wind prototype! 🎵⚔️

---

*You now have a SpellActor that "plays" like a musical instrument!*
