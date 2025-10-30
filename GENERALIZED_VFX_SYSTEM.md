# Generalized Spell VFX System
**Red Warrior - One Niagara System, Infinite Aspects**
**Date:** 2025-10-29

---

## 🎯 Core Philosophy

**ONE** Niagara system with **parameters** that C++ drives dynamically.

No more creating separate VFX for each aspect/geometry combination.
The code sets the behavior at runtime.

---

## 📊 System Architecture

```
SpellBase.cpp (C++)
    ↓
UpdateVisualFX() → Reads Aspect enum
    ↓
Sets Niagara Parameters:
    - ParticleColor (Yellow/Brown/Blue)
    - MovementPattern (Swirl/Ground/Outward)
    - SwirlStrength (0-200)
    - SpreadAngle (5-90 degrees)
    - GroundHug (0-1)
    - Intensity (0-1)
    ↓
NS_GeneralizedSpell (Niagara)
    ↓
Reads parameters → Renders particles dynamically
```

---

## 🎨 Niagara System Setup

### Create: `NS_GeneralizedSpell`

**Content Browser:**
1. Right-click → Niagara System → New system from template
2. Select: **Fountain** template
3. Name: `NS_GeneralizedSpell`

---

### ⚙️ Required Parameters (User Exposed)

In the Niagara System, add these **User Parameters**:

#### 1. **ParticleColor** (LinearColor)
- Type: `LinearColor`
- Default: `(1, 1, 1, 1)` (white)
- Description: Base color of particles (set by C++ based on aspect)

#### 2. **MovementPattern** (Vector)
- Type: `Vector3`
- Default: `(0, 0, 200)`
- Description:
  - **X**: Orbital radius (swirl distance from center)
  - **Y**: Height offset (rise/sink)
  - **Z**: Outward velocity

#### 3. **SwirlStrength** (Float)
- Type: `Float`
- Default: `50.0`
- Range: `0 - 200`
- Description: Curl noise force strength

#### 4. **SpreadAngle** (Float)
- Type: `Float`
- Default: `45.0`
- Range: `0 - 180` (degrees)
- Description: Cone emission angle

#### 5. **GroundHug** (Float)
- Type: `Float`
- Default: `0.0`
- Range: `0 - 1`
- Description: `0` = float freely, `1` = stick to ground

#### 6. **Intensity** (Float)
- Type: `Float`
- Default: `1.0`
- Range: `0 - 1`
- Description: Particle spawn rate multiplier

#### 7. **ProjectileSpeed** (Float)
- Type: `Float`
- Default: `600.0`
- Description: Speed when spell is projectile-based

---

### 🧩 Niagara Module Configuration

#### **Emitter Update**

**Spawn Rate:**
```
Spawn Rate = 100 * Intensity
```
- Bind to User Parameter: `Intensity`
- Scale curve: Linear 0-1 → 0-100 particles/sec

#### **Particle Spawn**

**Color:**
```
Particle.Color = ParticleColor
```
- Set from User Parameter: `ParticleColor`

**Initial Velocity:**
```
Cone Angle = SpreadAngle
Velocity Magnitude = MovementPattern.Z
```
- Use **Cone** location
- Cone angle: Bind to `SpreadAngle` parameter
- Velocity: Bind to `MovementPattern.Z`

**Position Offset:**
```
Offset.Z = MovementPattern.Y * (1 - GroundHug)
```
- Height offset controlled by Y component
- Reduced when GroundHug is high

#### **Particle Update**

**1. Curl Noise Force**
```
Module: Curl Noise Force
Noise Strength = SwirlStrength
Noise Frequency = 0.5
```
- Bind Strength to User Parameter: `SwirlStrength`
- Creates swirling motion

**2. Vortex Force (Orbital Movement)**
```
Module: Vortex Force (Optional)
Vortex Radius = MovementPattern.X
Rotation Strength = SwirlStrength * 0.5
```
- Only active if `MovementPattern.X > 0`
- Creates orbital pattern around center

**3. Gravity Override**
```
Module: Gravity Force
Force.Z = -980 * GroundHug
```
- When `GroundHug = 1`: Full gravity (particles fall to ground)
- When `GroundHug = 0`: No gravity (particles float)

**4. Collision (Ground Hugging)**
```
Module: Collision (Scene Depth)
Enabled = GroundHug > 0.5
Bounce Coefficient = 0.0
Friction = 0.8
```
- Particles stick to surfaces when ground hugging

**5. Scale Over Life**
```
Module: Scale Color
Alpha Curve: 1.0 → 0.0 (fade out)

Module: Scale Sprite Size
Size Curve: 1.0 → 0.3 (shrink)
```

#### **Sprite Renderer**

**Settings:**
- Alignment: **Velocity Aligned** (for motion streaks)
- Facing Mode: **Custom Facing Vector**
- Sort Mode: **View Distance**
- Material: **M_Radial_Gradient** (soft sprite)

---

## 🌈 Aspect → Parameter Mapping (C++)

### Wind (Yellow Swirl)
```cpp
AspectColor = (1.0, 0.9, 0.3)      // Yellow/Gold
MovementPattern = (100, 0, 300)    // Orbital swirl, outward
SwirlStrength = 150.0              // Strong curl
SpreadAngle = 30.0                 // Wide cone
GroundHug = 0.0                    // Float freely
```

**Result:** Yellow particles swirl around moving projectile center

### Earth (Brown Ground)
```cpp
AspectColor = (0.6, 0.4, 0.2)      // Brown
MovementPattern = (0, -50, 50)     // Downward, slow spread
SwirlStrength = 20.0               // Minimal swirl
SpreadAngle = 90.0                 // Wide spread
GroundHug = 1.0                    // Stick to ground
```

**Result:** Brown dust particles that roll along the ground

### Tide/Water (Blue Outward)
```cpp
AspectColor = (0.2, 0.5, 1.0)      // Blue
MovementPattern = (0, 0, 400)      // Strong outward
SwirlStrength = 50.0               // Medium swirl
SpreadAngle = 45.0                 // Medium cone
GroundHug = 0.0                    // Float
```

**Result:** Blue particles expanding outward like a wave

### Fire (Orange Rising)
```cpp
AspectColor = (1.0, 0.4, 0.0)      // Orange
MovementPattern = (50, 200, 200)   // Rise upward
SwirlStrength = 80.0               // Good swirl
SpreadAngle = 60.0                 // Wide
GroundHug = 0.0                    // Float
```

**Result:** Orange flames rising and spreading

### Ice (Light Blue Slow)
```cpp
AspectColor = (0.7, 0.9, 1.0)      // Light Blue
MovementPattern = (0, 0, 100)      // Slow outward
SwirlStrength = 30.0               // Gentle
SpreadAngle = 20.0                 // Narrow
GroundHug = 0.2                    // Slightly grounded
```

**Result:** Crystalline ice particles moving slowly

### Lightning (Violet Chaotic)
```cpp
AspectColor = (0.8, 0.7, 1.0)      // Violet/White
MovementPattern = (200, 0, 500)    // Erratic orbit, fast
SwirlStrength = 200.0              // Chaotic
SpreadAngle = 15.0                 // Tight beam
GroundHug = 0.0                    // Float
```

**Result:** Violent electric sparks

### Decay (Sickly Green)
```cpp
AspectColor = (0.3, 0.5, 0.4)      // Sickly teal
MovementPattern = (80, -30, 150)   // Sink slightly
SwirlStrength = 60.0               // Medium
SpreadAngle = 70.0                 // Wide
GroundHug = 0.5                    // Medium ground
```

**Result:** Poisonous mist clinging to ground

### Metal (Gold Beam)
```cpp
AspectColor = (0.8, 0.7, 0.5)      // Metallic gold
MovementPattern = (0, 0, 250)      // Straight
SwirlStrength = 10.0               // Minimal
SpreadAngle = 5.0                  // Laser-like
GroundHug = 0.0                    // Float
```

**Result:** Focused metallic beam

---

## 🔧 Blueprint Setup

### BP_SpellActor Configuration

**Class Defaults:**

**Spell | VFX:**
- **Generalized Spell VFX**: `NS_GeneralizedSpell`
- ~~Spell VFX~~: Leave empty (deprecated)
- ~~Aspect VFX Map~~: Delete (deprecated)
- ~~Geometry VFX Map~~: Delete (deprecated)

**Spell Actor | Behavior:**
- **Use Projectile Movement**: `false` (Wind will auto-enable)
- **Projectile Speed**: `600.0`
- **Collision Radius**: `75.0`

**Spell | Stats:**
- **Base Damage**: `25.0`
- **Spell Range**: `500.0`
- **Spell Duration**: `5.0`

That's it! The C++ code handles everything else.

---

## 🧪 Testing Each Aspect

### Test Setup:
1. Create test function in Character Blueprint
2. Manually set aspect enum before spawning spell
3. Observe VFX behavior

### Wind Test:
```
Chord: C-E-G (Ionian Major)
Expected: Yellow swirling projectile
Visual: Particles orbit around center while moving forward
```

### Earth Test:
```
Manually set Aspect = Earth in BP_SpellActor
Cast any spell
Expected: Brown dust rolling on ground
Visual: Wide spread, minimal height, sticks to terrain
```

### Tide Test:
```
Manually set Aspect = Tide
Expected: Blue wave expanding outward
Visual: Smooth radial expansion, moderate swirl
```

---

## 🎮 Runtime Flow

```
1. Player casts chord (e.g., C-E-G)
   ↓
2. SpellMapper determines Aspect = Wind
   ↓
3. SpellBase::CastSpell() called with Properties
   ↓
4. SpawnSpellVFX()
   - Loads NS_GeneralizedSpell
   - Activates VFXComponent
   ↓
5. UpdateVisualFX()
   - Reads Aspect = Wind
   - Sets ParticleColor = Yellow
   - Sets MovementPattern = (100, 0, 300)
   - Sets SwirlStrength = 150
   - Sets SpreadAngle = 30
   - Sets GroundHug = 0
   ↓
6. Niagara System receives parameters
   ↓
7. Particles spawn yellow, swirl strongly, move outward
   ↓
8. Spell hits target → Collision → Destroy
```

---

## 📈 Advantages

### ✅ One Asset, Infinite Variations
- No need to create 8+ separate Niagara systems
- Aspect changes handled by parameters

### ✅ Tweakable in C++
- Designers can adjust values in code
- No need to reopen Niagara editor

### ✅ Consistent Performance
- All aspects use same particle budget
- Easy to optimize once

### ✅ Easy to Extend
- Add new aspect? Just add case in UpdateVisualFX()
- Add new parameter? Expose in Niagara, use in C++

### ✅ Biome Variations
- Can override color per biome:
  ```cpp
  if (CurrentBiome == Plains)
      AspectColor *= FLinearColor(1.2, 1.1, 0.8); // Warm tint
  ```

---

## 🔄 Optional Enhancements

### 1. Texture Swapping
Add User Parameter: `ParticleTexture` (Texture2D)
```cpp
switch (Aspect)
{
    case Wind: VFXComponent->SetTextureParameter("ParticleTexture", WindTexture); break;
    case Earth: VFXComponent->SetTextureParameter("ParticleTexture", RockTexture); break;
}
```

### 2. Material Parameters
Add User Parameter: `MaterialEmissive` (Float)
```cpp
VFXComponent->SetFloatParameter("MaterialEmissive", Intensity * 2.0f);
```

### 3. Sound Reactive
Add User Parameter: `AudioReactivity` (Float)
```cpp
float AudioLevel = GetMusicAmplitude();
VFXComponent->SetFloatParameter("AudioReactivity", AudioLevel);
```

### 4. Size Scaling
Add User Parameter: `ParticleScale` (Float)
```cpp
float Scale = PowerMultiplier; // Higher level spells = bigger particles
VFXComponent->SetFloatParameter("ParticleScale", Scale);
```

---

## 🐛 Troubleshooting

### Particles don't change color
- ✅ Check `ParticleColor` parameter exists in Niagara
- ✅ Verify color is set in Particle Spawn → Initial Color
- ✅ Check Renderer material supports vertex color

### Swirl doesn't work
- ✅ Add **Curl Noise Force** module in Particle Update
- ✅ Bind `SwirlStrength` parameter to module's Noise Strength
- ✅ Check Noise Frequency is > 0

### Ground hugging doesn't work
- ✅ Add **Collision (Scene Depth)** module
- ✅ Enable collision when `GroundHug > 0.5`
- ✅ Add **Gravity Force** scaled by GroundHug

### Parameters not updating
- ✅ Call `UpdateVisualFX()` in `CastSpell()`
- ✅ Verify parameter names match exactly (case-sensitive)
- ✅ Check VFXComponent is activated before setting parameters

---

## 📋 Quick Reference

### Niagara Parameters (7 total):
1. `ParticleColor` (LinearColor)
2. `MovementPattern` (Vector3)
3. `SwirlStrength` (Float)
4. `SpreadAngle` (Float)
5. `GroundHug` (Float)
6. `Intensity` (Float)
7. `ProjectileSpeed` (Float)

### C++ Functions:
- `SpawnSpellVFX()` - Loads NS_GeneralizedSpell
- `UpdateVisualFX()` - Sets all parameters based on Aspect

### Blueprint Setup:
- Set `GeneralizedSpellVFX = NS_GeneralizedSpell`
- Remove old VFX maps
- Done!

---

## 🎯 Result

**Before:**
- 8 aspects × 8 geometries = 64 Niagara systems needed
- Hard to maintain
- Inconsistent behavior

**After:**
- **1** Niagara system
- C++ drives all variations
- Consistent, flexible, maintainable

Perfect! 🎵✨⚔️
