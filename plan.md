# Harmonic Casting System - Implementation Plan
**Project:** Red Warrior
**System:** Musical Spell-Casting Framework
**Version:** 1.0
**Last Updated:** 2025-10-28

---

## Executive Summary

This document outlines the phased implementation of the Harmonic Casting System, a novel input mechanism that transforms musical arpeggios into magical spells. The system maps right-stick directional input to musical notes, recognizes chord triads, and executes context-aware spell effects.

**Estimated Timeline:** 6-8 weeks
**Core Technologies:** Unreal Engine 5, Enhanced Input, Niagara VFX, MetaSounds/Audio Engine
**Team Requirements:** 1 Programmer, 1 Technical Artist, 1 Audio Designer

---

## Phase 1: Foundation & Input System
**Duration:** 1 week
**Priority:** Critical Path
**Dependencies:** None

### Objectives
- Establish input capture for right analog stick
- Map 8 directional zones to musical notes
- Implement chromatic modifier (ZL button)
- Create note buffer and timing system

### Tasks

#### 1.1 Enhanced Input Setup
- [ ] Create `IMC_HarmonicCasting` Input Mapping Context
- [ ] Define `IA_RightStick` Input Action (Vector2D)
- [ ] Define `IA_ChromaticModifier` Input Action (Boolean)
- [ ] Bind to player controller
- [ ] Set priority above standard movement inputs

#### 1.2 Note Detection Component
- [ ] Create `UHarmonicInputComponent` (ActorComponent)
- [ ] Implement 8-direction angle detection
  - Deadzone: 0.35 magnitude threshold
  - Angle mapping: `FMath::Atan2(Y, X)` → 0-360°
  - Snap to nearest 45° increment
- [ ] Map angles to note enum values:
  ```
  90° (Up) → C
  45° (Up-Right) → D
  0° (Right) → E
  315° (Down-Right) → F
  270° (Down) → G
  225° (Down-Left) → A
  180° (Left) → B
  135° (Up-Left) → High C
  ```
- [ ] Implement input debouncing (250ms cooldown between notes)
- [ ] Add chromatic modifier logic (adds/subtracts 1 semitone)

#### 1.3 Note Buffer System
- [ ] Create `FNote` struct:
  ```cpp
  USTRUCT(BlueprintType)
  struct FNote {
      UPROPERTY() int32 MIDIValue;
      UPROPERTY() float Timestamp;
      UPROPERTY() bool bIsFlat;
      UPROPERTY() ENoteType NoteName; // C, D, E, etc.
  };
  ```
- [ ] Implement circular buffer (max 3 notes)
- [ ] Add timeout mechanism (2.5s window to complete sequence)
- [ ] Fire `OnSequenceComplete` delegate when 3rd note added
- [ ] Fire `OnSequenceTimeout` when buffer expires

#### 1.4 Debug Visualization
- [ ] Create debug HUD showing:
  - Current stick angle
  - Detected note name
  - Note buffer contents (1/3, 2/3, 3/3)
  - Chromatic modifier state
- [ ] Add console command: `ShowHarmonicDebug`
- [ ] Color-code feedback (green = note detected, red = invalid)

### Deliverables
- Working note detection system
- Visual debug interface
- Unit tests for angle-to-note mapping

### Success Criteria
- Player can reliably input all 8 base notes
- Chromatic modifier works for all directions
- Debug UI shows real-time input state
- No double-triggers or missed inputs

---

## Phase 2: Chord Recognition Engine
**Duration:** 1.5 weeks
**Priority:** Critical Path
**Dependencies:** Phase 1 complete

### Objectives
- Implement music theory analysis
- Detect chord quality (Major, Minor, Diminished, Augmented)
- Determine inversion level (Root, 1st, 2nd)
- Identify true root note from any inversion

### Tasks

#### 2.1 Core Data Structures
- [ ] Create enums:
  ```cpp
  UENUM()
  enum class ENoteType : uint8 {
      C, Cs, D, Ds, E, F, Fs, G, Gs, A, As, B
  };

  UENUM()
  enum class EChordQuality : uint8 {
      Major, Minor, Diminished, Augmented,
      Suspended2, Suspended4, Invalid
  };

  UENUM()
  enum class ESpellLevel : uint8 {
      Level_I,    // Root position
      Level_II,   // 1st inversion
      Level_III   // 2nd inversion
  };
  ```
- [ ] Create `FChordAnalysis` struct:
  ```cpp
  USTRUCT(BlueprintType)
  struct FChordAnalysis {
      UPROPERTY() ENoteType Root;
      UPROPERTY() EChordQuality Quality;
      UPROPERTY() ESpellLevel Level;
      UPROPERTY() bool bIsValid;
      UPROPERTY() float HarmonicQuality; // 0.0-1.0
      UPROPERTY() TArray<int32> Intervals;
  };
  ```

#### 2.2 Chord Recognizer Class
- [ ] Create `UChordRecognizer` (UObject or GameInstanceSubsystem)
- [ ] Implement `AnalyzeChord(TArray<FNote> Notes)` method:
  1. Normalize notes to single octave (modulo 12)
  2. Calculate semitone intervals
  3. Match interval patterns:
     - Major: [4, 3] or inversions [3, 5], [5, 4]
     - Minor: [3, 4] or inversions [4, 5], [5, 3]
     - Diminished: [3, 3] or inversions [3, 6], [6, 3]
     - Augmented: [4, 4] or inversions [4, 4]
     - Sus2: [2, 5] or inversions
     - Sus4: [5, 2] or inversions
  4. Determine inversion from interval order
  5. Calculate true root based on inversion
  6. Compute harmonic quality score

#### 2.3 Inversion Detection
- [ ] Implement `DetermineInversion()` helper:
  - Root position: smallest note is root
  - 1st inversion: middle note is root (moved to bottom)
  - 2nd inversion: highest note is root (moved to bottom)
- [ ] Map inversions to spell levels per design doc
- [ ] Handle octave wrapping for 2nd inversion

#### 2.4 Harmonic Quality Scoring
- [ ] Perfect triad (exact intervals) = 1.0
- [ ] Suspended chords = 0.7 (partial harmony)
- [ ] Seventh chords = 0.8 (extended harmony bonus)
- [ ] Unrecognized patterns = 0.0 (discord)

#### 2.5 Unit Testing
- [ ] Create test suite with known chord examples:
  - C-E-G → C Major, Root, Level I
  - E-G-C → C Major, 1st Inv, Level II
  - G-C-E → C Major, 2nd Inv, Level III
  - C-Eb-G → C Minor, Root, Level I
  - C-Eb-Gb → C Diminished
  - C-E-G# → C Augmented
- [ ] Test edge cases:
  - Chromatic notes (C#, Bb, etc.)
  - Invalid combinations (C-D-E = no triad)
  - Duplicate notes

### Deliverables
- `UChordRecognizer` class with full analysis
- Unit test suite (100% pass rate)
- Debug visualization for detected chords

### Success Criteria
- All documented chord types correctly identified
- Inversions properly detected and mapped to spell levels
- Invalid input produces discord result
- Performance: <1ms per analysis

---

## Phase 3: Spell System Architecture
**Duration:** 1.5 weeks
**Priority:** Critical Path
**Dependencies:** Phase 2 complete

### Objectives
- Create data-driven spell registry
- Implement base spell class hierarchy
- Build spell lookup and instantiation system
- Create 1 complete vertical slice (Wind aspect)

### Tasks

#### 3.1 Spell Data Structures
- [ ] Create `FSpellDefinition` struct for DataTable:
  ```cpp
  USTRUCT(BlueprintType)
  struct FSpellDefinition : public FTableRowBase {
      UPROPERTY() ENoteType AspectRoot;
      UPROPERTY() EChordQuality ChordType;
      UPROPERTY() ESpellLevel SpellLevel;
      UPROPERTY() TSubclassOf<ASpellBase> SpellClass;
      UPROPERTY() FText SpellName;
      UPROPERTY() float ManaCost;
      UPROPERTY() UTexture2D* SpellIcon;
      UPROPERTY() FLinearColor AspectColor;
  };
  ```
- [ ] Create DataTable: `DT_SpellRegistry`
- [ ] Define aspect color palette (Wind=cyan, Fire=orange, etc.)

#### 3.2 Base Spell Class
- [ ] Create `ASpellBase` (Actor):
  ```cpp
  UCLASS(Abstract)
  class ASpellBase : public AActor {
      UPROPERTY() FSpellDefinition SpellData;
      UPROPERTY() UNiagaraComponent* VFXComponent;
      UPROPERTY() UAudioComponent* AudioComponent;

      UFUNCTION() virtual void CastSpell(ACharacter* Caster);
      UFUNCTION() virtual void OnSpellComplete();
      UPROPERTY() float SpellDuration;
  };
  ```
- [ ] Implement lifecycle methods:
  - `BeginPlay()` - spawn VFX/audio
  - `CastSpell()` - virtual override point
  - `OnSpellComplete()` - cleanup and destroy
- [ ] Add replication support (if multiplayer planned)

#### 3.3 Spell Registry System
- [ ] Create `USpellRegistry` (GameInstanceSubsystem):
  ```cpp
  UCLASS()
  class USpellRegistry : public UGameInstanceSubsystem {
      UPROPERTY() UDataTable* SpellDataTable;

      UFUNCTION()
      FSpellDefinition* FindSpell(
          ENoteType Root,
          EChordQuality Quality,
          ESpellLevel Level
      );

      UFUNCTION()
      ASpellBase* SpawnSpell(
          FChordAnalysis Chord,
          ACharacter* Caster
      );
  };
  ```
- [ ] Implement lookup with fuzzy matching:
  - Exact match = full power
  - Partial harmony = modified stats
  - Discord = return null
- [ ] Add caching for frequently-used spells

#### 3.4 Vertical Slice: Wind Aspect (C Root)
Implement 6 spells to prove all systems work:

**Major Triads (Offensive - Gust line):**
- [ ] `BP_Spell_Gust_I` (C-E-G):
  - Push enemies 10m away
  - Simple directional force
  - VFX: Small wind burst

- [ ] `BP_Spell_Gust_II` (E-G-C):
  - Push 15m with lightning proc
  - 0.5s stun on hit
  - VFX: Wind + electric arcs

- [ ] `BP_Spell_Cyclone_III` (G-C-E):
  - Large AoE vortex (8m radius)
  - Knock-up enemies 5m
  - VFX: Swirling tornado

**Minor Triads (Offensive - Lightning line):**
- [ ] `BP_Spell_Lightning_I` (C-Eb-G):
  - Single target bolt
  - 50 damage
  - VFX: Chain lightning to caster

- [ ] `BP_Spell_Lightning_II` (Eb-G-C):
  - Chain to 3 targets
  - 40 damage each
  - VFX: Branching arcs

- [ ] `BP_Spell_TempestNova_III` (G-C-Eb):
  - AoE electric storm (10m)
  - 30 damage/sec for 3 seconds
  - VFX: Electric dome

#### 3.5 Spell Manager Component
- [ ] Create `USpellCasterComponent` (ActorComponent):
  - Attach to player character
  - Listen to `OnSequenceComplete` from input component
  - Call chord recognizer
  - Query spell registry
  - Spawn spell at player location
  - Handle mana costs
  - Manage cooldowns (if any)

### Deliverables
- Complete spell system architecture
- 6 working Wind aspect spells
- DataTable with all spell definitions
- Integration with chord recognizer

### Success Criteria
- All 6 vertical slice spells cast correctly
- Proper spell level scaling (I → II → III)
- Invalid chords produce no spell
- Spells have correct VFX/audio hookups

---

## Phase 4: Visual Feedback System
**Duration:** 1.5 weeks
**Priority:** High
**Dependencies:** Phase 1 complete (can parallel with Phase 2)

### Objectives
- Create rune visualization for note input
- Implement triad formation animation
- Build spell-specific VFX
- Add screen-space UI feedback

### Tasks

#### 4.1 Harmonic Rune Actor
- [ ] Create `AHarmonicRune` (Actor):
  ```cpp
  UCLASS()
  class AHarmonicRune : public AActor {
      UPROPERTY() UNiagaraComponent* RuneParticles;
      UPROPERTY() UStaticMeshComponent* RuneGlyph;
      UPROPERTY() UMaterialInstanceDynamic* RuneMaterial;
      UPROPERTY() ENoteType Note;
      UPROPERTY() int32 SequenceIndex; // 0, 1, or 2

      UFUNCTION() void AnimateIn();
      UFUNCTION() void FormTriad(TArray<AHarmonicRune*> OtherRunes);
      UFUNCTION() void Fizzle();
  };
  ```
- [ ] Create base rune mesh (simple circle/octagon)
- [ ] Create emissive material with parameters:
  - `AspectColor` (LinearColor)
  - `Intensity` (float)
  - `PulseSpeed` (float)

#### 4.2 Rune Spawning System
- [ ] Modify `UHarmonicInputComponent` to spawn runes:
  - Spawn at player location + forward vector * 200cm
  - Position in circle around player (120° apart)
  - Orbital radius: 150cm
- [ ] Implement note-to-color mapping:
  ```cpp
  C → Cyan (Wind)
  D → Brown (Earth)
  E → Orange (Fire)
  F → Ice Blue (Frost)
  G → Deep Blue (Water)
  A → Purple (Shadow)
  B → Gold (Time)
  ```

#### 4.3 Triad Formation Animation
- [ ] Implement `FormTriad()`:
  1. Move runes to triangle corners (blueprint timeline)
  2. Draw connecting lines between runes (Niagara ribbon)
  3. Fill triangle with aspect-colored glow
  4. Pulse intensity to match chord resonance
  5. On spell cast: converge to center and burst
- [ ] Add timeline-based animation (0.5s duration)
- [ ] Use `UTimelineComponent` for smooth interpolation

#### 4.4 Discord Feedback
- [ ] Implement `Fizzle()` animation:
  - Runes flicker erratically
  - Material shifts to red/static noise
  - Particles disperse randomly
  - Fade out over 0.3s
- [ ] Add screen shake (very subtle)
- [ ] Camera chromatic aberration pulse (optional)

#### 4.5 Spell VFX Templates
Create Niagara systems for each spell type:

**Wind Spells:**
- [ ] `NS_Gust_Basic` - Directional wind particles
- [ ] `NS_Gust_Lightning` - Wind + electric arcs
- [ ] `NS_Cyclone` - Vortex with debris

**Generic Templates:**
- [ ] `NS_Projectile_Base` - Reusable projectile trail
- [ ] `NS_AoE_Base` - Expanding ring/sphere
- [ ] `NS_Buff_Aura` - Character surrounding glow

#### 4.6 UI Feedback
- [ ] Create `WBP_HarmonicFeedback` widget:
  - Note sequence display (musical staff optional)
  - Spell name popup on successful cast
  - Mana cost indicator
  - Chord quality meter (harmonic resonance bar)
- [ ] Add to player HUD
- [ ] Animate in/out with opacity curves

### Deliverables
- Rune actor with full animation set
- 3+ Niagara VFX templates
- UI widget for player feedback
- Material library for aspects

### Success Criteria
- Runes spawn for each note input
- Triangle forms on valid triad
- Fizzle animation plays on discord
- All VFX run at 60+ FPS
- Visual clarity in combat scenarios

---

## Phase 5: Audio System
**Duration:** 1 week
**Priority:** High
**Dependencies:** Phase 1 complete

### Objectives
- Implement per-note audio playback
- Create chord resolution sounds
- Add god-specific instrument timbres
- Build discord/fizzle audio feedback

### Tasks

#### 5.1 Audio Asset Creation/Sourcing
- [ ] Source or record 8 base notes × 7 instruments:
  - Wind (C) → Flute
  - Earth (D) → Drum
  - Fire (E) → Brass horn
  - Ice (F) → Chimes
  - Water (G) → Harp
  - Shadow (A) → Low strings (cello)
  - Time (B) → Bells
- [ ] Create chromatic variations (+/- 1 semitone)
- [ ] Record/generate chord resolution stings (major, minor, dim, aug)
- [ ] Create discord sound (detuned, distorted)

#### 5.2 Audio Manager
- [ ] Create `UHarmonicAudioManager` (GameInstanceSubsystem):
  ```cpp
  UCLASS()
  class UHarmonicAudioManager : public UGameInstanceSubsystem {
      UPROPERTY() TMap<ENoteType, USoundWave*> NoteLibrary;
      UPROPERTY() TMap<EChordQuality, USoundCue*> ChordLibrary;

      UFUNCTION() void PlayNote(FNote Note, ENoteType Aspect);
      UFUNCTION() void PlayChord(FChordAnalysis Chord);
      UFUNCTION() void PlayDiscord();
  };
  ```
- [ ] Implement note playback with pitch shifting:
  - Base octave: C4 (Middle C = 261.63 Hz)
  - High C: Shift up 1 octave (pitch multiplier = 2.0)
  - Chromatic: Shift by semitone (multiply by 1.059463)
- [ ] Use `UAudioComponent` for positional 3D audio

#### 5.3 Chord Resolution
- [ ] Create `USoundCue` for each chord type:
  - Plays all 3 notes simultaneously
  - Adds reverb tail (1-2s decay)
  - Filters based on aspect (wind = high-pass, earth = low-pass)
- [ ] Implement crossfade from arpeggiated notes to chord
- [ ] Sync with visual triangle formation (same 0.5s duration)

#### 5.4 MetaSounds Integration (Optional Advanced)
- [ ] Create MetaSound source for procedural note generation:
  - Input: MIDI note value
  - Oscillator with selectable waveform per aspect
  - ADSR envelope
  - Aspect-specific effects chain
- [ ] Allows runtime pitch/timbre manipulation
- [ ] Reduces asset count (generate notes on-the-fly)

#### 5.5 Audio Mixing
- [ ] Create Sound Class hierarchy:
  - `SC_HarmonicCasting` (parent)
    - `SC_Notes` (individual notes)
    - `SC_Chords` (triad resolution)
    - `SC_SpellEffects` (spell-specific sounds)
- [ ] Configure ducking: lower music/ambience during casting
- [ ] Set appropriate attenuation distances

### Deliverables
- Complete audio asset library
- `UHarmonicAudioManager` with playback system
- MetaSound source (if implemented)
- Mixed and balanced sound design

### Success Criteria
- Each note plays correct pitch and timbre
- Chord resolution feels satisfying
- Discord sound is clearly negative feedback
- No audio clipping or distortion
- Synced with visual feedback (<50ms latency)

---

## Phase 6: Integration & Polish
**Duration:** 1 week
**Priority:** Medium
**Dependencies:** Phases 1-5 complete

### Objectives
- Integrate all systems into player character
- Add haptic feedback
- Implement tutorial/onboarding
- Performance optimization
- Playtesting and iteration

### Tasks

#### 6.1 Player Character Integration
- [ ] Add components to player blueprint:
  - `UHarmonicInputComponent`
  - `USpellCasterComponent`
- [ ] Wire component events:
  ```
  Input → OnNoteDetected → SpawnRune + PlayAudio
  Input → OnSequenceComplete → AnalyzeChord → CastSpell
  ```
- [ ] Add mana/resource system (if not already present)
- [ ] Implement casting animations (optional):
  - Idle pose during note input
  - Cast gesture on spell execution

#### 6.2 Haptic Feedback
- [ ] Create haptic effect assets:
  - `HE_Note` - Light pulse (0.1s, low intensity)
  - `HE_ChordResonance` - Strong rumble (0.3s, high intensity)
  - `HE_Discord` - Irregular buzz (0.2s, sharp peaks)
- [ ] Integrate into `UHarmonicInputComponent`:
  ```cpp
  void PlayNoteHaptic() {
      PlayerController->PlayHapticEffect(
          NoteHaptic,
          EControllerHand::Right
      );
  }
  ```
- [ ] Test on multiple controller types (Xbox, PS5, Switch Pro)

#### 6.3 Tutorial System
- [ ] Create `WBP_HarmonicTutorial` widget:
  - Shows right stick with directional prompts
  - Highlights current note to play
  - Displays target chord
  - Progress indicator (1/3, 2/3, 3/3)
- [ ] Implement tutorial manager:
  - Stage 1: Play individual notes
  - Stage 2: Play a major triad (C-E-G)
  - Stage 3: Cast Gust I spell
  - Stage 4: Play 1st inversion (E-G-C)
  - Stage 5: Explore chromatic modifier
- [ ] Add skip option for experienced players

#### 6.4 Performance Optimization
- [ ] Profile with Unreal Insights:
  - Check frame time impact of chord recognition
  - Monitor VFX particle counts
  - Measure audio component overhead
- [ ] Optimization targets:
  - Chord analysis: <0.5ms per frame
  - Rune spawn: <2ms
  - Total system overhead: <5% frame budget
- [ ] Implement object pooling:
  - Reuse rune actors instead of spawning/destroying
  - Pool common spell actors
  - Cache material instances
- [ ] LOD for VFX (reduce particles at distance)

#### 6.5 Playtesting
- [ ] Internal testing checklist:
  - [ ] All 8 notes detectable
  - [ ] All chord types recognized
  - [ ] Vertical slice spells functional
  - [ ] No input edge cases (stuck notes, double triggers)
  - [ ] Audio/visual sync
  - [ ] Performance targets met
- [ ] External playtesting (5+ players):
  - Ease of learning curve
  - Input comfort (stick fatigue?)
  - Satisfaction of chord resolution
  - Suggested timing window adjustments
- [ ] Iterate based on feedback

#### 6.6 Documentation
- [ ] Create technical documentation:
  - System architecture diagram
  - API reference for `UChordRecognizer`
  - How to add new spells (designer guide)
  - Troubleshooting common issues
- [ ] Update design doc with implementation notes
- [ ] Create video demonstration of system

### Deliverables
- Fully integrated system in playable character
- Haptic feedback on all platforms
- Tutorial level/sequence
- Performance optimized build
- Technical documentation

### Success Criteria
- New players complete tutorial in <5 minutes
- Consistent 60+ FPS on target hardware
- Zero critical bugs
- Positive playtester feedback (>7/10 satisfaction)

---

## Phase 7: Content Expansion (Post-MVP)
**Duration:** 2-3 weeks
**Priority:** Low
**Dependencies:** Phase 6 complete and approved

### Objectives
- Implement remaining 6 aspects (Earth, Fire, Ice, Water, Shadow, Time)
- Create full spell roster per design doc
- Add modal system (Dorian, Phrygian, etc.)
- Build progression/unlock system

### Tasks

#### 7.1 Aspect Implementation
For each aspect (D, E, F, G, A, B):
- [ ] Create 6 base spells (Major/Minor × 3 levels)
- [ ] Implement suspended/augmented variants (optional)
- [ ] Create aspect-specific VFX color schemes
- [ ] Record instrument sounds
- [ ] Design UI icons
- [ ] Write lore text

**Estimated:** 1 aspect per day = 6 days

#### 7.2 Modal System
- [ ] Implement scale mode detection:
  - Track current biome/sanctuary
  - Shift tonal center (C Major → D Dorian)
  - Remap stick positions to modal scale
- [ ] Create mode transition animations
- [ ] Add UI indicator for active mode
- [ ] Test mode-specific spell variations

#### 7.3 Progression System
- [ ] Design unlock tree:
  - Start with C Major (Wind) only
  - Unlock aspects by visiting sanctuaries
  - Unlock inversions through practice/mastery
- [ ] Implement unlock UI (skill tree or linear path)
- [ ] Add achievement tracking:
  - "First Chord" - cast any spell
  - "Harmonic Master" - cast all 3 levels of one spell
  - "Polymath" - cast spell from each aspect
  - "Perfect Pitch" - 50 successful chords in a row
- [ ] Create sanctuary interaction system

#### 7.4 Advanced Features
- [ ] Seventh chords (optional complexity):
  - 4-note sequences
  - Extended spell modifiers
- [ ] Chord progressions (combo system):
  - I-IV-V sequence = mega spell
  - Track recent spells for progression detection
- [ ] Dynamic difficulty:
  - Adjust timing windows based on player performance
  - Offer "assisted mode" for accessibility

### Deliverables
- Complete spell roster (7 aspects × 6 spells = 42+ total)
- Modal system implementation
- Progression/unlock system
- Extended feature set

### Success Criteria
- All aspects feel distinct and balanced
- Progression curve teaches musical concepts gradually
- Advanced features add depth without overwhelming
- Content sufficient for 10+ hour gameplay

---

## Risk Management

### High-Risk Items
| Risk | Impact | Mitigation |
|------|--------|------------|
| Input feel unsatisfying | Critical | Extensive playtesting in Phase 1; adjustable sensitivity |
| Chord recognition inaccurate | Critical | Comprehensive unit tests; fuzzy matching |
| Performance issues with VFX | High | Early profiling; LOD system; object pooling |
| Audio sync latency | High | Use single audio component per event; optimize tick |
| Learning curve too steep | Medium | Robust tutorial; visual chord hints; simplified mode |

### Dependencies
- **Enhanced Input system** - Core requirement, ensure project uses UE5 EI
- **Niagara** - VFX backbone; fallback to Cascade if needed
- **Audio Engine** - MetaSounds preferred but not required

### Scope Creep Prevention
- Phase 7 is clearly marked post-MVP
- Vertical slice (Phase 3) validates core loop before expansion
- Feature freeze after Phase 6 until full content pass

---

## Testing Strategy

### Unit Tests (Automated)
- Chord recognition with 50+ test cases
- Note-to-MIDI conversion accuracy
- Inversion detection for all triad types

### Integration Tests (Manual)
- Input → Recognition → Spell pipeline
- Audio/visual synchronization
- UI updates on state changes

### Performance Tests (Profiled)
- 60 FPS with 10 active spells
- Memory footprint <200MB for casting system
- Audio component count <32 concurrent

### Playtesting Phases
1. **Alpha** (Phase 6): Internal team, functionality focus
2. **Beta** (Phase 7): External testers, UX focus
3. **Polish**: Final balance and edge case fixes

---

## Success Metrics

### Technical Metrics
- [ ] 100% chord recognition accuracy on valid triads
- [ ] <50ms audio-visual latency
- [ ] 60 FPS on target hardware (recommended specs)
- [ ] <5% frame budget for casting system

### User Experience Metrics
- [ ] Tutorial completion rate >80%
- [ ] Average time to first successful spell <2 minutes
- [ ] Player satisfaction score >7/10
- [ ] <10% abandonment rate in first hour

### Content Metrics
- [ ] 6 spells fully functional (vertical slice)
- [ ] 42+ spells implemented (full roster)
- [ ] 7 distinct aspect identities
- [ ] 100+ unique spell combinations (with advanced features)

---

## Post-Launch Considerations

### Potential Expansions
- **DLC Aspects**: Add 5 more aspects (12 total = full chromatic)
- **Multiplayer Harmonies**: Players combine chords for mega-spells
- **Rhythm Mode**: Timing-based spell power multipliers
- **Custom Scales**: Let players define their own spell mappings

### Live Service Support
- Balance patches based on spell usage data
- Community-requested spell variants
- Seasonal events with unique chord combinations

### Platform Considerations
- **PC**: Support MIDI keyboard input as alternative to gamepad
- **Mobile**: Touch-based circular note selector
- **VR**: Motion-controlled casting gestures

---

## Appendix

### A. File Structure
```
Content/
├── HarmonicCasting/
│   ├── Blueprints/
│   │   ├── Components/
│   │   │   ├── BP_HarmonicInput.uasset
│   │   │   └── BP_SpellCaster.uasset
│   │   ├── Spells/
│   │   │   ├── Wind/
│   │   │   │   ├── BP_Spell_Gust_I.uasset
│   │   │   │   ├── BP_Spell_Gust_II.uasset
│   │   │   │   └── BP_Spell_Cyclone_III.uasset
│   │   │   └── [Other aspects...]
│   │   └── BP_HarmonicRune.uasset
│   ├── Data/
│   │   └── DT_SpellRegistry.uasset
│   ├── Materials/
│   │   ├── M_Rune_Base.uasset
│   │   └── MI_Rune_[Aspect].uasset
│   ├── VFX/
│   │   ├── NS_Rune_Appear.uasset
│   │   ├── NS_Triad_Formation.uasset
│   │   └── NS_[Spell]_Effect.uasset
│   ├── Audio/
│   │   ├── Notes/
│   │   │   └── [Instrument]_[Note].uasset
│   │   ├── Chords/
│   │   │   └── SC_[Quality]_Chord.uasset
│   │   └── SFX/
│   │       └── SFX_Discord.uasset
│   └── UI/
│       ├── WBP_HarmonicFeedback.uasset
│       └── WBP_HarmonicTutorial.uasset
```

### B. Key Classes Reference
- `UHarmonicInputComponent` - Input capture and note detection
- `UChordRecognizer` - Musical analysis engine
- `USpellRegistry` - Spell database and lookup
- `USpellCasterComponent` - Casting manager
- `ASpellBase` - Base spell actor class
- `AHarmonicRune` - Visual feedback actor
- `UHarmonicAudioManager` - Audio playback system

### C. External Resources
- Music theory primer: Triad construction and inversions
- Unreal Enhanced Input documentation
- Niagara VFX best practices
- MetaSounds tutorials
- Haptic feedback design guidelines

---

**End of Implementation Plan**
*Next Steps: Begin Phase 1 prototyping*
