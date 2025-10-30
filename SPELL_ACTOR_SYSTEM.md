# 🎵 Harmonic Spell Actor System — Red Warrior

## 🧠 Core Concept
> There is **only one spell** — the *Spell Actor*.  
> It interprets harmonic input as behavioral instructions.  
>  
> The **music** shapes how the Actor behaves:  
> - **Mode** = *Aspect* (element / emotional tone)  
> - **Chord structure** = *Intent* (attack / defend / move / interact)  
> - **Voicing & inversion** = *Shape & spatial focus*  
> - **Performance** (velocity / tempo) = *Energy & duration*  

---

## ⚙️ System Model

### `SpellActor` Lifecycle
1. **Spawned** whenever the player completes a harmonic phrase.  
2. **Samples** the current harmonic context (`mode`, `chord`, `tempo`).  
3. **Builds behavior state machine** dynamically from that data.  
4. **Executes** continuous updates (force, visual FX, collision).  
5. **Despawns or persists** based on harmonic resolution (cadence).

---

## 🎶 Harmonic Control Mapping

| Musical Feature | Mapped Attribute | Description |
|------------------|------------------|-------------|
| **Mode / Scale** | `elementalAffinity` | Determines particle color, damage type, emotional tone |
| **Chord Quality** | `intent` | Defines role (Attack, Defense, Utility, Movement) |
| **Voicing / Inversion** | `aoeShape` | Controls emission pattern (Line, Arc, Radial, etc.) |
| **Extensions (7th/9th/11th)** | `modifiers` | Duration, area, dual-aspect fusion |
| **Velocity (note strength)** | `power` | Intensity of applied force or damage |
| **Tempo (BPM)** | `tickRate` | Pulse rate for repeating effects |
| **Key Changes / Modulations** | `phaseShift()` | Re-inflects element mid-cast |

---

## 🌈 Elemental Aspects (from Mode)

| Mode | Affinity | Primary Physical Effect |
|------|-----------|--------------------------|
| Ionian | Wind | Applies impulse (push / lift) |
| Dorian | Earth | Applies drag / stability |
| Phrygian | Decay | Applies corrosion / DOT |
| Lydian | Tide | Applies healing / absorption |
| Mixolydian | Fire | Applies burn / overheat |
| Aeolian | Lightning | Applies chain / stun |
| Locrian | Ice | Applies freeze / silence |
| Harmonic | Metal | Applies reflect / structure |

---

## 🌀 AoE Geometry (from Voicing / Inversion)

| Voicing Pattern | AoE Shape | Physical Interpretation |
|------------------|------------|--------------------------|
| Closed Root | Line | Forward emission |
| Closed 1st Inv | Arc | Semi-circular sweep |
| Closed 2nd Inv | Radial | Outward burst |
| Open Root | Field | External target zone |
| Open 1st Inv | Beam | Continuous link |
| Open 2nd Inv | Aura | Sustained local field |
| Spread | Trail | Path-following emission |
| Cluster | Pulse | Periodic shockwave |

---

## 🧩 SpellActor Data Model (JSON)

```json
{
  "SpellActor": {
    "harmonicInput": {
      "rootNote": "C",
      "mode": "Ionian",
      "quality": "Major",
      "voicing": "ClosedRoot",
      "inversion": 0,
      "extensions": [9],
      "velocity": 110,
      "tempo": 120
    },
    "derivedState": {
      "elementalAffinity": "Wind",
      "intent": "Attack",
      "aoeShape": "Line",
      "power": 1.3,
      "duration": 2.0,
      "tickRate": 2.5
    },
    "runtimeBehavior": {
      "emitParticles": true,
      "applyForce": {"direction": "forward", "magnitude": 40},
      "applyStatusEffect": "Knockback",
      "visualFX": "wind_cone",
      "soundFX": "whoosh_major"
    }
  }
}
```

---

## 🧠 Behavior Engine

```cpp
void SpellActor::Update(float deltaTime) {
    // Continuous influence of tempo & harmonic drift
    timeSinceLastPulse += deltaTime;
    if (timeSinceLastPulse > (60.0f / tempo)) {
        EmitAoE(aoeShape, elementalAffinity);
        timeSinceLastPulse = 0;
    }

    // Dynamic modulation
    if (keyChangeDetected) {
        element = MapModeToElement(newMode);
        UpdateParticleSystem(element);
    }

    ApplyForce(intent, power);
    UpdateVisuals(elementalAffinity, power);
}
```

---

## 🔄 Example Runtime Behavior

| Harmonic State | Resulting Actor Behavior |
|----------------|--------------------------|
| *C Ionian Major, Closed Root* | Emits a focused air blast (Wind Line) |
| *G Mixolydian Major, Open 2nd* | Sustains radial fire aura (Fire Radial) |
| *A Aeolian Minor, Cluster* | Pulses electric waves periodically (Lightning Pulse) |
| *B Locrian Dim, Open Root* | Projects freezing field (Ice Field) |

Each of these is still the **same `SpellActor`**, simply parameterized differently by the current harmonic state.

---

## 🧩 Design Benefits

- 🎼 **One System, Infinite Expression**  
  – All spell behaviors are emergent from harmony, not hand-authored.  
- ⚡ **Dynamic Real-Time Control**  
  – Player “plays” the Actor like an instrument.  
- 🌈 **Biome Integration**  
  – Mode ties directly to environmental aspect & god affinity.  
- 🧠 **Scalable Implementation**  
  – Extendable with new modes, voicings, or modifiers without new content.
