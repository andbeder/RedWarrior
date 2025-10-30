# Creating BP_SpellActor Blueprint

## Step-by-Step Guide

### Prerequisites
1. **Compile C++ code first!**
   - Open the Unreal project
   - Wait for hot reload
   - OR close Unreal → Rebuild in Visual Studio → Reopen Unreal

---

## Creating the Blueprint

### 1. Navigate to Content Browser
```
Content/HarmonicCasting/Spells/
```

If the `Spells` folder doesn't exist:
- Right-click on `HarmonicCasting` folder
- New Folder → Name: `Spells`

### 2. Create Blueprint Class
- Right-click in the `Spells` folder
- **Blueprint Class**
- In the "Pick Parent Class" window:
  - Click **"All Classes"** dropdown at the top
  - Search for: `SpellBase`
  - Select `SpellBase`
  - Click **"Select"**

**⚠️ Important**: If `SpellBase` doesn't appear in the list:
- The C++ hasn't compiled yet
- Close the picker and compile first

### 3. Name the Blueprint
```
BP_SpellActor
```

### 4. Open the Blueprint

Double-click `BP_SpellActor` to open it.

---

## Configuring BP_SpellActor

### Class Defaults (Right panel)

#### Spell | VFX
- **Generalized Spell VFX**: Click dropdown → Select `NS_GeneralizedSpell`
- **Spell VFX**: Leave empty
- **Spell Sound**: Leave empty for now

#### Spell | Stats
```
Base Damage: 25.0
Spell Range: 500.0
Spell Duration: 5.0
Arc Angle: 90.0
```

#### Spell | Debug
```
☑ Debug Draw: true (check this for testing)
```

#### Spell Actor | Performance
```
Tempo: 120.0
Velocity: 100.0
Tick Rate Multiplier: 1.0
```

#### Spell Actor | Behavior
```
☐ Continuous Emission: false
☐ Persistent: false
☐ Use Projectile Movement: false (Wind will auto-enable this)
Projectile Speed: 600.0
```

#### Spell Actor | Collision
```
Collision Radius: 75.0
```

---

## Component Hierarchy

Your blueprint should show these components in the **Components** panel (left):

```
[BP_SpellActor (Self)]
├─ CollisionComponent (USphereComponent) [Root]
│  ├─ VFXComponent (UNiagaraComponent)
│  └─ ProjectileMovement (UProjectileMovementComponent)
```

**These are created automatically by C++** - you don't need to add them manually.

### Verify Components:

**CollisionComponent** (should be root):
- Sphere Radius: 75.0 (or whatever you set in Collision Radius)
- Collision Preset: Custom
- Object Type: WorldDynamic
- Collision Enabled: Query Only

**VFXComponent**:
- Attached to CollisionComponent
- Auto Activate: false (will be activated by code)
- Asset: Will be set at runtime

**ProjectileMovement**:
- Initial Speed: 600.0
- Max Speed: 600.0
- Gravity Scale: 0.0
- Should Bounce: false
- Active: false (will be activated by code when needed)

---

## Compile & Save

1. Click **"Compile"** button (top toolbar)
2. Check for any errors in the log
3. Click **"Save"** button
4. Close the blueprint

---

## Troubleshooting

### "SpellBase not found in class picker"

**Solution:**
1. Close Unreal Editor completely
2. Navigate to project folder
3. Delete these folders:
   - `Binaries/`
   - `Intermediate/`
   - `Saved/` (optional, but safe)
4. Right-click `RedWarrior.uproject` → **"Generate Visual Studio project files"**
5. Open `RedWarrior.sln` in Visual Studio
6. Build → **"Build Solution"** (Ctrl+Shift+B)
7. Wait for successful compilation
8. Launch Unreal Editor from Visual Studio (Debug → Start Without Debugging)

### "CollisionComponent missing"

If you don't see the collision component:
- The C++ constructor didn't run properly
- Try: File → Refresh Visual Studio Project
- Recompile

### Blueprint won't compile

Check the **Compiler Results** at the bottom of the Blueprint Editor:
- Red errors must be fixed
- Yellow warnings can usually be ignored

Common issues:
- Missing parent class functions (usually auto-fixed on compile)
- Old references to deleted properties

**Fix:**
- Right-click on any error nodes → Replace with valid nodes
- Or delete the problematic nodes

---

## Testing

### Quick Test:

1. Drag `BP_SpellActor` into the level
2. In the **Details** panel:
   - Set `Generalized Spell VFX` to `NS_GeneralizedSpell`
   - Check `Debug Draw`
3. Click **Play**
4. In the game, run this console command:
   ```
   summon BP_SpellActor_C
   ```

You should see:
- Debug sphere (collision)
- If VFX is set, particles should spawn

### Proper Test (with spell casting):

1. Open `BP_TopDownCharacter`
2. Make sure spell casting logic spawns `BP_SpellActor`
3. Play game
4. Cast a chord (e.g., C-E-G)
5. Check console logs for spell spawning messages

---

## Alternative: Create via C++ Instantiation

If the blueprint is causing too many issues, you can create it programmatically:

In your Character's spell casting code:
```cpp
// Instead of spawning a blueprint
ASpellBase* Spell = GetWorld()->SpawnActor<ASpellBase>(
    ASpellBase::StaticClass(),
    SpawnLocation,
    SpawnRotation
);
```

But this loses the ability to configure values in the Blueprint editor.

---

## Summary Checklist

- [ ] C++ code compiled successfully
- [ ] Created `BP_SpellActor` from `SpellBase` parent
- [ ] Set `Generalized Spell VFX` to `NS_GeneralizedSpell`
- [ ] Configured default values (damage, range, etc.)
- [ ] Enabled `Debug Draw` for testing
- [ ] Compiled and saved blueprint
- [ ] Verified components exist (Collision, VFX, ProjectileMovement)
- [ ] Tested spawning in level

---

Done! Your `BP_SpellActor` is ready to use. 🎉
