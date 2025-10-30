# Niagara Setup - Quick Guide
**NS_GeneralizedSpell - Parameter Setup**

---

## 📋 User Parameters (9 Total)

Create these in the **User Namespace**:

### 1. ParticleColor
- **Type**: `LinearColor`
- **Default**: `(1, 1, 1, 1)`

### 2. OrbitalRadius
- **Type**: `Float`
- **Default**: `0.0`
- **Description**: How far particles orbit around center

### 3. HeightOffset
- **Type**: `Float`
- **Default**: `0.0`
- **Description**: Vertical movement (+ = rise, - = sink)

### 4. OutwardVelocity
- **Type**: `Float`
- **Default**: `200.0`
- **Description**: Speed particles move outward

### 5. SwirlStrength
- **Type**: `Float`
- **Default**: `50.0`
- **Description**: Curl noise intensity

### 6. SpreadAngle
- **Type**: `Float`
- **Default**: `45.0`
- **Description**: Cone emission angle in degrees

### 7. GroundHug
- **Type**: `Float`
- **Default**: `0.0`
- **Description**: 0 = float, 1 = stick to ground

### 8. Intensity
- **Type**: `Float`
- **Default**: `1.0`
- **Description**: Spawn rate multiplier

### 9. ProjectileSpeed
- **Type**: `Float`
- **Default**: `600.0`
- **Description**: Overall movement speed (for projectiles)

---

## 🔧 Module Configuration

### Emitter Update Section

#### Spawn Rate
```
Module: Spawn Rate
Rate = 100 * Intensity
```
- Link to parameter: `Intensity`

---

### Particle Spawn Section

#### 1. Initialize Particle
```
Lifetime: 0.5 - 1.0 (random range)
Mass: 1.0
```

#### 2. Sprite Size
```
Sprite Size Mode: Uniform
Size: 15.0 - 30.0 (random range)
```

#### 3. Sprite Attributes
```
Color Mode: Direct Set
Color = ParticleColor (link to User Parameter)
```

#### 4. Cone Location
```
Cone Angle = SpreadAngle (link to User Parameter)
```

#### 5. Add Velocity in Cone
```
Velocity Magnitude = OutwardVelocity (link to User Parameter)
Cone Axis: (0, 0, 1) - Z-axis (up)
Cone Angle = SpreadAngle (link to User Parameter)
```

**OR for forward-facing:**
```
Cone Axis: (1, 0, 0) - X-axis (forward)
```

#### 6. Add Velocity (for height offset)
```
Module: Add Velocity
Velocity = (0, 0, HeightOffset)
```
- Link to parameter: `HeightOffset`

---

### Particle Update Section

#### 1. Curl Noise Force
```
Module: Curl Noise Force
Noise Strength = SwirlStrength (link to User Parameter)
Noise Frequency: 0.5
```

#### 2. Vortex Force (Optional - for orbital motion)
```
Module: Vortex Force
Only add if you want orbital swirling

Vortex Axis: (0, 0, 1) - Z-axis
Vortex Amount = OrbitalRadius * 0.01 (link to OrbitalRadius)
Rotation Strength = SwirlStrength * 0.5
```

#### 3. Gravity Force
```
Module: Gravity Force
Gravity = (0, 0, -980 * GroundHug)
```
- Use **Dynamic Input** → **Multiply Float** → Link `GroundHug`

#### 4. Collision (for GroundHug)
```
Module: Collision (if GroundHug > 0)
Collision Mode: Scene Depth
Bounce: 0.0
Friction: 0.8
```

#### 5. Scale Color
```
Module: Scale Color
Alpha Curve:
  0.0 → 1.0 (start)
  1.0 → 0.0 (end - fade out)
```

#### 6. Scale Sprite Size
```
Module: Scale Sprite Size
Size Curve:
  0.0 → 1.0 (start)
  1.0 → 0.3 (end - shrink)
```

---

### Sprite Renderer

```
Material: M_Radial_Gradient (or any additive sprite material)
Alignment: Velocity Aligned
Facing Mode: Custom Facing Vector
Sort Mode: View Distance
```

---

## 🎯 Quick Test Values

### Test 1: Wind (Yellow Swirl)
Set these manually in Niagara preview:
```
ParticleColor = (1.0, 0.9, 0.3)
OrbitalRadius = 100.0
HeightOffset = 0.0
OutwardVelocity = 300.0
SwirlStrength = 150.0
SpreadAngle = 30.0
GroundHug = 0.0
```

**Expected**: Yellow particles swirling outward

### Test 2: Earth (Brown Ground)
```
ParticleColor = (0.6, 0.4, 0.2)
OrbitalRadius = 0.0
HeightOffset = -50.0
OutwardVelocity = 50.0
SwirlStrength = 20.0
SpreadAngle = 90.0
GroundHug = 1.0
```

**Expected**: Brown dust spreading on ground

### Test 3: Water (Blue Wave)
```
ParticleColor = (0.2, 0.5, 1.0)
OrbitalRadius = 0.0
HeightOffset = 0.0
OutwardVelocity = 400.0
SwirlStrength = 50.0
SpreadAngle = 45.0
GroundHug = 0.0
```

**Expected**: Blue particles expanding outward

---

## ✅ Validation Checklist

- [ ] All 9 User Parameters created
- [ ] ParticleColor linked to Sprite Attributes
- [ ] OutwardVelocity linked to Add Velocity in Cone
- [ ] SpreadAngle linked to Cone Angle
- [ ] SwirlStrength linked to Curl Noise Force
- [ ] GroundHug linked to Gravity Force
- [ ] Intensity linked to Spawn Rate
- [ ] HeightOffset linked to Add Velocity (Z)
- [ ] System previews correctly with test values

---

## 🐛 Common Issues

**Particles don't show:**
- Check Spawn Rate > 0
- Check Intensity > 0
- Verify renderer is enabled

**Color doesn't change:**
- Make sure Color Mode is "Direct Set" not "Linear Interpolate"
- Link ParticleColor in Sprite Attributes module

**No swirling:**
- Add Curl Noise Force module
- Link SwirlStrength parameter
- Set Noise Frequency to 0.5

**Particles fly straight:**
- Check SpreadAngle is linked to cone
- Verify OutwardVelocity is set

---

Done! Save the system and assign to `BP_SpellActor.GeneralizedSpellVFX` 🎉
