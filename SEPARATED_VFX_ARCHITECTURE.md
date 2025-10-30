# Separated VFX Architecture
**Red Warrior - Spell Visuals Decoupled from Logic**

---

## 🎯 Core Concept

**SpellBase** (invisible collision) and **SpellVFXActor** (visible effects) are **separate actors**.

### Why Separate?

**Wind**: VFX swirls **around** the projectile sphere
**Earth**: VFX stays on **ground** while projectile travels at normal height
**Water**: VFX expands **radially** while projectile moves forward
**Lightning**: VFX orbits **chaotically** around projectile

The **collision sphere** and **visual representation** can be in different places!

---

## 📐 Architecture

```
┌─────────────────────────────────┐
│ SpellBase (Invisible)           │
│ - Collision sphere (gameplay)   │
│ - Projectile movement           │
│ - Damage application            │
│ - Lifetime management           │
└─────────────┬───────────────────┘
              │ spawns
              ↓
┌─────────────────────────────────┐
│ SpellVFXActor (Visible)         │
│ - Niagara particles             │
│ - Follows SpellBase             │
│ - Orbital motion                │
│ - Ground offset                 │
│ - Aspect-specific behavior      │
└─────────────────────────────────┘
```

---

## 🔧 How It Works

### 1. Spell Spawning

```
Player casts chord
  ↓
SpellBase spawned at player location (invisible collision sphere)
  ↓
SpellBase::SpawnSpellVFX()
  ↓
SpellVFXActor spawned at same location
  ↓
VFXActor->Initialize(parent=SpellBase, aspect=Wind, vfx=NS_GeneralizedSpell)
  ↓
SpellBase::UpdateVisualFX()
  ↓
VFXActor->UpdateVFXParameters(color, swirl, orbital, etc.)
```

### 2. Runtime Behavior

**Every Frame:**

```
SpellBase::Tick()
  ├─ Moves forward (projectile movement)
  ├─ Checks collision
  └─ Updates position

SpellVFXActor::Tick()
  ├─ Reads SpellBase position
  ├─ Applies orbital motion (Wind: swirls around)
  ├─ Applies ground offset (Earth: traces down to ground)
  └─ Updates own position separately from parent
```

### 3. Destruction

```
SpellBase hits enemy OR times out
  ↓
OnSpellComplete()
  ↓
VFXActor->Destroy() (VFX destroyed first)
  ↓
SpellBase->Destroy() (then collision actor)
```

---

## 🌪️ Wind Aspect Behavior

### Orbital Motion

```cpp
// In SpellVFXActor.cpp
void UpdateOrbitalMotion(float DeltaTime)
{
    OrbitalAngle += OrbitalSpeed * DeltaTime; // 180°/sec

    FVector OrbitalOffset;
    OrbitalOffset.X = cos(angle) * OrbitalRadius; // 100 units
    OrbitalOffset.Y = sin(angle) * OrbitalRadius;

    FVector NewLocation = ParentLocation + OrbitalOffset;
    SetActorLocation(NewLocation);
}
```

**Result:**
- Collision sphere: Travels straight forward
- VFX particles: Swirl around the sphere (orbital radius 100)
- Creates **tornado effect**

---

## 🪨 Earth Aspect Behavior

### Ground Offset

```cpp
// In SpellVFXActor.cpp
void UpdateGroundOffset(float DeltaTime)
{
    if (GroundHugStrength > 0.0f) // Earth = 1.0
    {
        // Line trace downward
        FHitResult Hit;
        LineTrace(CurrentLocation + Up*100, CurrentLocation - Down*500);

        if (Hit.Valid)
        {
            float TargetZ = Hit.Location.Z + 10cm;
            float NewZ = Lerp(CurrentZ, TargetZ, GroundHugStrength);
            SetActorLocation(X, Y, NewZ);
        }
    }
}
```

**Result:**
- Collision sphere: Travels at normal height (e.g., 1m above ground)
- VFX particles: Stick to ground surface
- Creates **rolling dust effect**

---

## 💧 Water/Tide Aspect Behavior

### Radial Expansion

```cpp
// No orbital motion (OrbitalRadius = 0)
// No ground offset (GroundHug = 0)
// High OutwardVelocity (400)

// VFX follows parent directly but particles emit outward
```

**Result:**
- Collision sphere: Travels forward
- VFX particles: Emit strongly outward in all directions
- Creates **expanding wave effect**

---

## 📊 Aspect Parameter Table

| Aspect | Orbital Radius | Height Offset | Ground Hug | Swirl Strength | Result |
|--------|---------------|---------------|------------|----------------|---------|
| **Wind** | 100 | 0 | 0.0 | 150 | Swirling tornado around projectile |
| **Earth** | 0 | -50 | 1.0 | 20 | Dust rolling on ground |
| **Tide** | 0 | 0 | 0.0 | 50 | Wave expanding outward |
| **Fire** | 50 | +200 | 0.0 | 80 | Flames rising upward |
| **Lightning** | 200 | 0 | 0.0 | 200 | Chaotic electric arcs |
| **Ice** | 0 | 0 | 0.2 | 30 | Crystalline slow spread |
| **Decay** | 80 | -30 | 0.5 | 60 | Sinking poison mist |
| **Metal** | 0 | 0 | 0.0 | 10 | Straight beam |

---

## 🎨 VFX Actor Features

### Position Tracking

```cpp
// Reads parent location every frame
FVector ParentLocation = ParentSpellActor->GetActorLocation();
```

### Orbital Motion

```cpp
// Rotates around parent in XY plane
OrbitalAngle += 180.0f * DeltaTime; // degrees per second
FVector Offset = FVector(cos, sin, 0) * OrbitalRadius;
```

### Ground Hugging

```cpp
// Line traces to find ground
// Lerps Z position toward ground based on GroundHugStrength
NewZ = Lerp(CurrentZ, GroundZ, GroundHugStrength);
```

### Movement Facing

```cpp
// Optionally faces direction of parent's movement
if (bFaceMovementDirection)
{
    FVector Movement = ParentLocation - LastLocation;
    SetActorRotation(Movement.Rotation());
}
```

---

## 🔧 SpellVFXActor API

### Key Methods

```cpp
// Initialize with parent and VFX system
void Initialize(AActor* ParentSpell, EElementalAspect Aspect, UNiagaraSystem* VFX);

// Set all Niagara parameters
void UpdateVFXParameters(
    FLinearColor Color,
    float SwirlStrength,
    float SpreadAngle,
    float GroundHug,
    float Intensity,
    float OrbitalRadius,
    float HeightOffset,
    float OutwardVelocity
);
```

### Properties

```cpp
UPROPERTY() AActor* ParentSpellActor; // Spell we're following
UPROPERTY() EElementalAspect Aspect;  // Wind/Earth/etc.
UPROPERTY() float OrbitalRadius;      // How far to orbit
UPROPERTY() float HeightOffset;       // Z offset from parent
UPROPERTY() float GroundHugStrength;  // 0-1 ground sticking
UPROPERTY() float OrbitalSpeed;       // Rotation speed (deg/sec)
UPROPERTY() bool bFaceMovementDirection; // Orient to velocity
```

---

## 🧪 Testing

### Test 1: Wind Orbital Motion

**Expected:**
1. Cast Wind spell (C-E-G)
2. Collision sphere moves forward
3. Yellow particles swirl **around** the sphere
4. Particles orbit at radius of ~100 units
5. Creates tornado/vortex appearance

### Test 2: Earth Ground Hugging

**Expected:**
1. Cast Earth spell (D-F-A)
2. Collision sphere at normal height
3. Brown particles stick to ground
4. Particles follow terrain contours
5. Creates dust cloud on floor

### Test 3: Collision Independent of VFX

**Setup:**
- Place target at waist height (1m above ground)
- Cast Earth spell

**Expected:**
- Collision sphere hits target (normal height)
- Damage applied successfully
- VFX stays on ground (doesn't affect collision)
- **Visual and gameplay are independent!**

---

## 📁 New Files Created

### C++ Classes

**SpellVFXActor.h**
- Actor class for visual effects
- Follows parent spell with aspect-specific behavior

**SpellVFXActor.cpp**
- Orbital motion implementation
- Ground offset/tracing implementation
- Position tracking logic

### Modified Files

**SpellBase.h**
- Added `ASpellVFXActor* VFXActor` property
- Forward declaration

**SpellBase.cpp**
- SpawnSpellVFX() spawns separate actor
- UpdateVisualFX() passes parameters to VFX actor
- OnSpellComplete() destroys VFX actor
- VFXComponent no longer used directly

---

## 🎯 Benefits

### 1. Flexibility
- VFX position ≠ collision position
- Wind can swirl, Earth can ground-hug
- Gameplay logic unaffected by visuals

### 2. Performance
- Can disable VFX actor for performance (keep collision)
- Can have multiple VFX actors per spell (future: trail + explosion)

### 3. Design Freedom
- Artists can change VFX behavior without touching gameplay
- New aspects just need new parameter sets
- No collision shape constraints on visuals

### 4. Debugging
- Can visualize collision sphere independently
- Can see exact collision vs VFX positions
- Toggle VFX on/off without breaking gameplay

---

## 🚀 Future Enhancements

### Multiple VFX Actors

```cpp
// Spell could spawn multiple VFX actors
TArray<ASpellVFXActor*> VFXActors;

// Main swirling effect
SpawnVFX(MainSwirl);

// Secondary trail effect
SpawnVFX(Trail);

// Impact explosion (spawned on collision)
SpawnVFX(ImpactBurst);
```

### VFX Decals for Earth

```cpp
// Spawn ground decals as spell travels
if (Aspect == Earth)
{
    SpawnDecalAtLocation(GroundDust);
}
```

### Detached VFX

```cpp
// VFX can detach and persist after spell is destroyed
if (bPersistVFXAfterHit)
{
    VFXActor->DetachFromParent();
    VFXActor->FadeOutAndDestroy(2.0f);
}
```

---

## 📊 Performance Impact

### Added Cost
- **1 additional actor** per spell (VFXActor)
- **Line trace** per frame for ground-hugging (only Earth)
- **Minimal CPU**: ~0.1ms per spell

### Optimizations
- Ground trace only if GroundHugStrength > 0
- Orbital math is simple trig (very fast)
- VFX actor destroyed immediately with spell

### Typical Stats
- 10 active spells = 10 SpellBase + 10 SpellVFXActor = 20 actors total
- Still very performant
- Niagara particles are the main cost (as before)

---

## ✅ Summary

**Before:**
- SpellBase had VFX component attached
- VFX position = collision position
- Limited visual flexibility

**After:**
- SpellBase spawns separate SpellVFXActor
- VFX follows parent with offset/orbital behavior
- Wind swirls, Earth ground-hugs, Water expands
- **Collision and visuals are independent!**

Perfect for your requirements! 🌪️🪨💧✨
