# Orbital Speed Control Guide
**Red Warrior - Controlling Swirl/Rotation Speed**

---

## 🎯 Where to Control Orbital Speed

### ✅ Best Place: C++ (Aspect-Specific)

**File:** `Source/RedWarrior/SpellBase.cpp`
**Function:** `UpdateVisualFX()`

```cpp
case EElementalAspect::Wind:
{
    OrbitalSpeed = 360.0f; // ← CHANGE THIS!
    break;
}
```

---

## 🔢 Speed Reference

| Speed (deg/sec) | Rotation Time | Feel | Best For |
|----------------|---------------|------|----------|
| **90** | 4 seconds | Slow, gentle | Ice, gentle breeze |
| **180** | 2 seconds | Medium | Default, balanced |
| **360** | 1 second | Fast | Wind, active swirl |
| **540** | 0.67 seconds | Very fast | Fire, aggressive |
| **720** | 0.5 seconds | Chaotic | Lightning, violent |
| **1080** | 0.33 seconds | Blur | Extreme effects |

---

## 🌪️ Current Aspect Speeds

### Wind
```cpp
OrbitalSpeed = 360.0f; // Full rotation per second
```
**Result:** Active tornado swirl

### Lightning
```cpp
OrbitalSpeed = 720.0f; // 2 rotations per second
```
**Result:** Chaotic electric arcs

### Earth, Tide, Fire, Ice, Decay, Metal
```cpp
OrbitalSpeed = 180.0f; // Default (not explicitly set)
```

---

## 🛠️ How to Change Per Aspect

### Step 1: Open SpellBase.cpp

Navigate to line ~662 in `UpdateVisualFX()` function

### Step 2: Find Your Aspect

```cpp
switch (SpellProperties.Aspect)
{
    case EElementalAspect::Wind: // ← Find this
    {
        // ...
        OrbitalSpeed = 360.0f; // ← Change here
        break;
    }
}
```

### Step 3: Set Speed

```cpp
// Gentle swirl
OrbitalSpeed = 180.0f;

// Fast tornado
OrbitalSpeed = 540.0f;

// Blur speed
OrbitalSpeed = 1080.0f;

// Reverse rotation (negative)
OrbitalSpeed = -360.0f; // Spins backwards!
```

---

## 🎨 Creative Speed Options

### Reverse Rotation
```cpp
OrbitalSpeed = -360.0f; // Negative = counterclockwise
```

### Randomized Speed
```cpp
OrbitalSpeed = FMath::RandRange(180.0f, 540.0f);
```

### Speed Based on Power
```cpp
OrbitalSpeed = 180.0f + (Properties.PowerMultiplier * 180.0f);
// Level I: 180°/sec
// Level II: 360°/sec
// Level III: 540°/sec
```

### Pulsing Speed (requires Tick update)
```cpp
// In SpellVFXActor::Tick():
OrbitalSpeed = 180.0f + (FMath::Sin(GetWorld()->GetTimeSeconds() * 2.0f) * 180.0f);
// Speed oscillates between 0-360
```

---

## 📊 Recommended Speeds by Aspect

```cpp
case EElementalAspect::Wind:
    OrbitalSpeed = 360.0f; // Fast, visible tornado
    break;

case EElementalAspect::Earth:
    OrbitalSpeed = 90.0f; // Slow rolling dust
    break;

case EElementalAspect::Fire:
    OrbitalSpeed = 540.0f; // Aggressive flames
    break;

case EElementalAspect::Ice:
    OrbitalSpeed = 120.0f; // Slow, crystalline
    break;

case EElementalAspect::Lightning:
    OrbitalSpeed = 720.0f; // Violent, erratic
    break;

case EElementalAspect::Tide:
    OrbitalSpeed = 0.0f; // No orbit, pure radial
    break;

case EElementalAspect::Decay:
    OrbitalSpeed = 240.0f; // Medium, ominous
    break;

case EElementalAspect::Metal:
    OrbitalSpeed = 0.0f; // No orbit, straight beam
    break;
```

---

## 🧪 Testing Different Speeds

### Quick Test:

1. Change speed in `SpellBase.cpp`:
```cpp
case EElementalAspect::Wind:
{
    OrbitalSpeed = 720.0f; // Try different values
    break;
}
```

2. Compile C++

3. Play game, cast Wind spell (C-E-G)

4. Watch the rotation speed

5. Tweak until it feels right!

---

## 🎮 Advanced: Dynamic Speed

### In SpellVFXActor.cpp

You can make speed change over time:

```cpp
void ASpellVFXActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (ParentSpellActor)
    {
        // Speed up over time
        OrbitalSpeed += 50.0f * DeltaTime; // +50 deg/sec per second
        OrbitalSpeed = FMath::Min(OrbitalSpeed, 720.0f); // Cap at 720

        UpdatePosition(DeltaTime);
        UpdateOrbitalMotion(DeltaTime);
        UpdateGroundOffset(DeltaTime);
    }
}
```

**Result:** Wind starts slow, speeds up to tornado!

---

## 🔧 Blueprint Override (Optional)

Since `OrbitalSpeed` is `EditAnywhere`, you can also set it in Blueprint:

1. Create `BP_SpellVFXActor` (child of SpellVFXActor)
2. Set default `OrbitalSpeed` in Class Defaults
3. Use this blueprint class instead

**But C++ per-aspect is cleaner!**

---

## 📐 Math Behind Orbital Speed

```cpp
// In UpdateOrbitalMotion():
OrbitalAngle += OrbitalSpeed * DeltaTime;

// Example with 360 deg/sec at 60 FPS:
OrbitalAngle += 360.0f * 0.0167; // = 6 degrees per frame
// After 60 frames (1 second): 360 degrees = full circle
```

---

## 🎯 Quick Reference

**File to Edit:**
```
Source/RedWarrior/SpellBase.cpp
```

**Line Number:**
```
~Line 674 (Wind aspect)
~Line 727 (Lightning aspect)
```

**Property Name:**
```cpp
OrbitalSpeed
```

**Units:**
```
Degrees per second
```

**Example Values:**
```
Slow:    90 - 180
Medium:  180 - 360
Fast:    360 - 540
Blur:    540 - 1080
```

---

## ✅ Summary

**Orbital Speed** controls how fast the VFX rotates around the spell projectile.

- **Set per aspect** in `SpellBase.cpp` → `UpdateVisualFX()`
- **Units**: Degrees per second
- **360° = full rotation in 1 second**
- **Wind**: 360 deg/sec (fast tornado)
- **Lightning**: 720 deg/sec (chaotic arcs)
- **Negative values**: Reverse direction

**Just tweak the number and recompile to see different rotation speeds!** 🌪️✨
