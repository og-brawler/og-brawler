<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: correctionStateBuffer::kWireFormatVersion -- og-simulation's correction version constant: og-brawler-feature-separation W3 moved the version to the brawler's SimulationStateVersion and W4b deleted the constant; named in dated history and in the R0 table. It must NOT resolve -->
<!-- lint-external-ref: FSimulationStateSyncBuffer::kBufferBytes -- deleted by og-input-latency task P5-9; named in the projectile include's dated history. It must NOT resolve -->
<!-- lint-external-ref: AOGBrawlerSimulationManager::m_staticData -- the manager's member until og-ue-simulationcomponentandmanagersplit task 24a moved the static data to the session; named in the R0 table. It must NOT resolve -->
<!-- lint-external-ref: AOGBrawlerSimulationManager::BeginPlay -- the gravity checkf's site before it moved to BrawlerSessionGameUImpl::beforeWorldBuild; named in the R0 table only -->
<!-- lint-external-ref: PhysicsBodyOrderPinTest -- og-brawler-tests' body-order pin, deleted by og-brawler-feature-separation G2d; named in §13's dated record of G2a's measurement. It must NOT resolve -->
# `SimulatableBrawlerTypes.h` — rationale

Source: `OGBrawler/SimulatableBrawlerTypes.h`. The brawler's composite types: `State`, the specialisation of
`SimulationStateVersion` for it, `DerivedState`, `AllState`, `PlayerInput` and `getZeroPlayerInput`, `StaticData`,
`PhysicsBodies`, `SubSimulations` and `ExecutionOrder`. The **prohibitions** are in `SimulatableBrawlerTypes-guards.md`
(one live guard, G-01, on `State`); nothing here is a fence.

**If this file and `SimulatableBrawlerTypes.h` disagree, the header is authoritative and this file is stale.** Fix
this file.

**Provenance.** Converted by og-brawler-feature-separation task G3 (2026-12-19). The pre-conversion header is
og-brawler `f701b02`: 479 lines, 273 of them comment lines, md5 `4d5afbcb…`. Every one of its comments is here, in
`SimulatableBrawlerTypes-guards.md`, or held by the compiler; the guards doc's census (§C) says which. The text below
is the comments' own words, with three kinds of change: a false sentence is corrected (each is listed in §R0 with its
evidence), a position word ("above", "below", "four lines above") is replaced by the name it pointed at, and lines
are rewrapped. Bracketed task tags (`[ringout task 2, 2026-09-13]`) are the comments' own and keep their dates.
G3 changed no code: the one `static_assert` it added in place of a comment was dropped on review (§12.1).

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. What the header is

The canonical home for the brawler composite simulation: the type aggregates (`State`, `DerivedState`, `AllState`,
`PlayerInput`, `StaticData`, `PhysicsBodies`) plus the list of its sub-simulations, `SubSimulations`, in the order
they run. `SimulatableBrawler::integrate` runs that list through og-simulation's validating loop,
`integrateSubSimulations` (`SimulatableBrawler-rationale.md` §3).

This file names the feature types the header's code names; each feature's internals are in that feature's own docs.

## 2. The includes

### 2.1 The projectile sub-simulation

Phase 2 / Task 15 (2026-06-24): the projectile sub-sim was RE-WIRED into the brawler composite. The transport changes
it was blocked on (og-netcode-v1-impl Stage 1/2, 60 Hz + split watermark-trimmed buffers) landed 2026-06-22, and the
T13 closed-form projectile State redesign shrank the per-character wire footprint (115 B vs 196 B).
`FSimulationStateSyncBuffer::kBufferBytes` (deleted by og-input-latency task P5-9; og-simulation's
`CorrectionStateBuffer::kBufferBytes` now) was bumped to 384 (T14) to fit the re-wired composite (~304 B).

### 2.2 Routing's derived slices

[hit-resolution T2] The inbound-hit signal is carried on the composite `DerivedState`. Off-wire (no
`SerializableFields` specialization), so including it here adds no bytes to the `State` composite — see
current_state.md §D1 (the hit-resolution initiative's workspace, outside this repository). Since
og-brawler-feature-separation task G2b the include is `HitRoutingDerivedState.h`, which holds both of routing's
slices, `brawlerHitRouting::derivedState::InboundHit` and `brawlerHitRouting::derivedState::ReportedHits`. That they
stay off the wire is held by the compiler (§5.1).

### 2.3 The movement sub-simulation

[Task 35, re-pointed at movement-sim task 62] THE MOVEMENT SUB-SIM HEADER. Task 35 added this include for
`CharacterBindings`; since movement-sim task 11 the header has needed movement for a different reason — the composite
owns `m_movementStaticData` and the movement `State`/`InitialConditions` slices (§3, §8). It is NOT a visibility
convenience.

⚠ It is also not load-bearing in the compile sense, which the comment claimed. Measured by G3 (`probe.py`'s
`no_movement_include`, in the task's workspace folder): with this include deleted the header still compiles, because
`BrawlerRingoutSimulation.h` includes the movement header. The include stays because the header names movement's types
itself.

⚠ [movement-sim task 62] Two things task 35's wording said about this include are no longer true. It is not a "minimal
header" (that described the skeleton; it was 1600+ lines at task 62, and is 1003 on 2026-12-19), and it is no longer
where `CharacterBindings` is DEFINED — that type moved to the leaf `OGBrawler/BrawlerCharacterBindings.h` so the machine
sub-sim could have it without an include cycle. Downstream consumers of `SimulatableBrawlerTypes.h` still see
`simulatableBrawler::CharacterBindings` transitively, because the movement and machine headers include that leaf —
which is what the UNFILED, PARKED T34 migration (a bindings field on every sub-sim's RuntimeBindings) would want;
`BrawlerCharacterBindings-rationale.md` §6 says where that task actually lives.

⚠ [movement-sim task 64] The namespace read `brawlerMovementSimulation` until task 64 put it back to
`simulatableBrawler`. Neither the include nor the transitive visibility changed.

### 2.4 The ring-out sub-simulation

[ringout task 2, 2026-09-13] THE RING-OUT SUB-SIM. Needed for the same reason the movement include is: the composite
owns the ring-out `State`/`InitialConditions`/`DerivedState` slices and its `Dependencies` entry in `ExecutionOrder`.
Ring-out itself includes the movement header (it reads that `State` and writes that `InitialConditions`), and no other
sub-simulation's header, so this include adds no dependency on another sub-simulation.

### 2.5 The ground sample's sub-simulation

[og-brawler-feature-separation P3] THE GROUND SAMPLE'S SUB-SIM: it owns the `GroundSample` slice of `DerivedState`
(§5.6) and is the first entry of `SubSimulations` (§14).

## 3. `State` — the serialization wire order

The prohibition on this list's order is guard G-01 of `SimulatableBrawlerTypes-guards.md`. The when-to-bump rule and
the version's history are `SimulatableBrawlerStateVersion-rationale.md` §2 and §3 (cited, not copied).

### 3.1 The map

Serialization wire order. Sizes are the ones the fences PIN (the core's in og-brawler-tests'
`SimulatableBrawlerTest.cpp`, `DAttack.SimulatableBrawler.WireFootprint`; each attack's in its own test folder); the
composite total is 325 B. Slices with no figure are not individually pinned — do not invent one.

```
radialIC -> radialState -> guardState (0 B) -> guardIC (0 B)
-> machineState -> projectileIC -> projectileState
-> movementIC (16 B) -> movementState (61 B)
-> ringoutIC (4 B) -> ringoutState (5 B)
```

⚠ [movement-sim task 17] `movementIC` read "(0 bytes)" until here. Stale since task 11 put the teleport seed on the
wire — the SAME defect as the former input-order comment, found by this task's widened sweep rather than by the routed
list, which named only that one.

The projectile slices were appended last by Task 15; the movement and ring-out slices came after them. The machine
writes `projectileIC` and the projectile consumes it — see `ExecutionOrder` (§14).

⚠ [ringout task 2, 2026-09-13] THE "321 B" OF THE MAP'S TOTAL IS STALE AND WAS ALREADY STALE BEFORE THIS TASK. The
fence measures **335 B** now. 321 -> 326 was `[movement-sim task 27]` appending `m_hitReaction` + `m_flinchDuration` to
the machine slice (uncommitted in this tree when ring-out arrived, which is why the number never moved with it);
326 -> 335 is this task's two ring-out slices. The fence in `SimulatableBrawlerTest.cpp` is the authority for the total
— this map is a map of the ORDER, and that is what it should be read for.

⚠ [og-brawler-feature-separation W3, 2026-12-09] The map's total now reads the fence's figure, 325 B (the correction
payload is 333 B with its 8 B header); 321, 326 and 335 in this note are the figures of their dates.

### 3.2 Why ring-out is appended last

The two blocks that explained why the ring-out slices are appended last, and why the version was bumped anyway, are a
prohibition: they moved, in their own words, to guard G-01 of `SimulatableBrawlerTypes-guards.md`. In short: the
declaration order is the serialization order and is independent of `ExecutionOrder`; an append keeps every earlier
offset, an insertion moves them; and appending a whole sub-simulation still needs the version bump, because an older
build does not have that sub-simulation and no byte says so.

### 3.3 The ring-out slices

[ringout task 2, 2026-09-13] +9 B, composite 326 -> 335. Both slices ride the wire so a death and its respawn REPLAY
IDENTICALLY under resim: `spawnSlot` (4 B) is the authority's assignment, restored by a correction rather than
recomputed per peer; `flags` + `respawnAtTick` (5 B) are the dead bit and the absolute respawn tick, which a correction
must restore or a client resumes a countdown it no longer knows the end of. `brawlerRingout::DerivedState`
(`diedThisTick`) is deliberately NOT in `State` — an edge that arrives on a correction is an edge that can be scored
twice (§5.4).

## 4. The state version

The specialisation `SimulationStateVersion<simulatableBrawler::State>` follows `State`, at global namespace scope
between the two `simulatableBrawler` blocks. What it declares, where it must stand, what reads it and when to bump it
are `SimulatableBrawlerStateVersion-rationale.md`. Until G3 a bare line above it pointed at that doc; the comment rule
allows a source file only its docs pointer and tags, so the user's ruling (b) for G3 moved the link here.

## 5. `DerivedState`

OFF-WIRE per-tick scratch, accessed by TYPE: `derivedState.get<T>()` / `.edit<T>()`, exactly as `State` is.

### 5.1 Off the wire, by the compiler

`DerivedState` is a `SimulationDerivedComposite` (og-simulation's `SimulationComposite.h`), whose requires-clause
refuses any element that is `Serializable`. So "off-wire" is not a comment's promise for any slice in this list: it is a
build break. Measured by G3 (`probe.py`'s `serializable_in_derived`): `brawlerRingout::State` added to the list stops
the build with `C7602` ("the associated constraints are not satisfied"). This is what the comments' "the alias above
now enforces it" and "held by the alias above" meant: og-simulation's alias template, not this header's alias.

### 5.2 The movement slice

[movement-sim T1] Empty at the skeleton. It now holds the movement sub-simulation's per-tick contact scratch: five
fields on 2026-12-19. Movement's `Dependencies` lists this slot in `OwnedDerived`, as the guard, the projectile, the
radial and ring-out list theirs.

### 5.3 The inbound-hit slice

[hit-resolution T2] Per-tick inbound-hit signal, and NOT a sub-simulation's own scratch. Reset + populated by
`brawlerHitRouting::System::preIntegrate`; read in the SAME tick by the machine sim's `integrate3` (and the movement
sub-sim) to drive the HitFlinch transition [og-netcode-v2-field-defects task 20].

[og-brawler-feature-separation P4b] Routing's pre hook owns it, in its `PreIntegrate`'s `OwnedDerived` (P4a); the
machine and movement read it through their `ExternalDerived`, as `const`, so an executor over brawlers must list
routing. Until P4b both took it as a plain by-ref parameter (see that initiative's design D7, and follow-on F3).

[og-brawler-feature-separation A12b] No longer the ONE such element: the reported-hits slice (§5.5) is the second.

Off-wire (see the hit-resolution design's D1) — no `SerializableFields` entry, and og-simulation's
`SimulationDerivedComposite` enforces it (§5.1).

### 5.4 The ring-out slice

[ringout task 2, 2026-09-13] `diedThisTick` — the single-tick death EDGE the authority-side score system consumes (task
4); `brawlerRingout::RespawnSlotSystem` reads it too. Off-wire by construction: ring-out's `integrate` clears it
unconditionally at the top of every step, including every REPLAYED step of a resim, so it can neither arrive on a
correction nor survive a tick it was not recomputed on. That is what makes it safe to score from.

### 5.5 The reported-hits slice

[og-brawler-feature-separation A12b] Per-tick reported hits: the attacker's hit events of this tick and its
guard-blocked flag. The second element that is NOT a sub-simulation's own scratch. Each attack's detection system
appends its events in `preIntegrate`; in the SAME pass `brawlerHitRouting::System::preIntegrate` applies them and clears
every slice, so it is empty outside that pass. No integrate reads it. Routing's pre hook owns it, in the `OwnedDerived`
of `brawlerHitRouting::System::PreIntegrateDependencies` [og-brawler-feature-separation P4a, worded by P7; until P4a in
no `Dependencies`]. Off-wire (see D1), held by og-simulation's `SimulationDerivedComposite` (§5.1).

### 5.6 The ground sample

[og-brawler-feature-separation P3] The per-tick ground sample, APPENDED. Owned by the ground sub-simulation
(`brawlerGround::SubSimulation`, the first entry of `SubSimulations`), which writes it from the start-of-tick movement
`State`; the machine and the guard read it through their `ExternalDerived`. Until P3 it was computed in
`SimulatableBrawler::integrate` and held in the tick context. Off-wire (see D1), held by og-simulation's
`SimulationDerivedComposite` (§5.1).

## 6. `AllState`, `PlayerInput` and the neutral input

`AllState` holds one `State` and one `DerivedState`; `PlayerInput` is `SyncedPlayerInput`. `getZeroPlayerInput()` is
THE NEUTRAL INPUT, `PlayerInput::zero()`, the value the input resolution fills a missing tick with
(`BrawlerSyncedPlayerInput-rationale.md`).

## 7. `StaticData`'s constructor — the five movement parameters

⭐⭐ THE FIVE MOVEMENT PARAMETERS ARE PARAMETERS, AND THEY ARE DEFAULTED — [movement-sim task 16, 2026-09-08]. The
movement sub-sim's other constants are authored in the `m_movementStaticData` initializer (§8); the ring-out's in
`brawlerRingout::StaticData`'s constructor (§9); the radial and projectile attacks' in `RadialStaticData.h` and
`ProjectileStaticData.h`, owned here by `m_radial` and `m_projectile` [og-brawler-feature-separation A7, A8].

⛔ THE DEFAULTS ARE THE AUTHORED LITERALS, NOT A SECOND SET OF NUMBERS. Each one is the exact value this constructor
passed before task 16, so a default-constructed `StaticData` is BYTE-FOR-BYTE the object it was, and a test that builds
one measures the shipped constants rather than a parameter list. Most LLT rigs and test peers do. The callers that pass
arguments, on 2026-12-19:

* **Production:** `BrawlerSessionGameUImpl::makeStaticData()`, which initializes the session's `m_staticData`
  (og-sim-session's `SessionRuntime.h`, since og-ue-simulationcomponentandmanagersplit task 24a), fed by
  `AOGBrawlerSimulationManager::readMovementStaticDataCVars()`. The Std game's `BrawlerStdTraits::makeStaticData()`
  default-constructs.
* **Tests:** og-brawler-tests' `goldenTraceScenario::scenarioStaticData` (`GoldenTraceScenario.h`), which passes all
  five with the gravity scaled and builds the golden scenes, and `RuntimeTweakablesRefusedNamesTest.cpp`, which passes
  all five to prove they reach the sub-simulation.

That the defaults are the shipped literals is held by tests, not by this note: og-brawler-tests'
`StaticDataFieldOracleTest.cpp` pins every field of a default-constructed `StaticData`, and
`RuntimeTweakablesRefusedNamesTest.cpp` pins the defaulted movement values.

⚠ WHY THESE FIVE AND NOT THE OTHERS. Four are the cvars ruling #3 made a ONE-TIME read (`OGBrawler.MovementModel`,
`OGBrawler.MoveSpeed`, `OGBrawler.StepPeriodTicks`, `OGBrawler.StepSpeed`); the fifth is gravity, which is not a taste
knob but a value that MUST AGREE WITH THE ENGINE'S — see the `checkf` in `BrawlerSessionGameUImpl::beforeWorldBuild`.
The hover gains are deliberately NOT here: their valid region is two-dimensional and is checked, coupled, in
`brawlerMovementSimulation::StaticData`'s constructor. Read the `HoverFrequency` entry in
`DAttackMachineSimulationRuntimeTweakables.cpp`'s refused-name table before adding them.

## 8. The movement sub-simulation's authored constants

[movement-sim task 11] THE MOVEMENT SUB-SIM'S AUTHORED CONSTANTS, and the ONLY place any of them is spelled on the
simulation side: the `m_movementStaticData(...)` initializer. Its walk speed is the simulation's one walk-speed literal
(R-P1): 1 m/s, now the DEFAULT of `movementMaxWalkSpeed`. It is not the only one in the tree: the Unreal cvar
`OGBrawler.MoveSpeed` spells its own default, 100 (cm/s), three times in `MovementSchemeCVar.cpp` (the cvar's value, its
help text and the refusal fallback; `BrawlerMovementSimulation-rationale.md` §7, R0-04), and og-brawler-tests'
`GoldenTraceScenario.h` spells `kMaxWalkSpeed`.

⭐ [movement-sim task 16, 2026-09-08] FIVE OF THEM ARE NOW FORWARDED PARAMETERS — model, walk speed, step period, step
speed, gravity (§7). The sim-side walk-speed global and its named-pipe `MoveSpeed` case are DELETED;
`OGBrawler.MoveSpeed` survives as a console variable that is read ONCE, when this object is constructed (ruling #3), and
the named-pipe spelling is now refused loudly rather than ignored.

The call is positional, so every argument carries a parameter-name annotation in a block comment
(`BrawlerMovementSimulation-rationale.md` §7, "THE CONSTRUCTOR CALL SHIFTED"). It has **21** arguments.

### 8.1 The arguments, grouped by concern

Argument order is architecture §3.2's, grouped by concern (lengths in metres):

| group | arguments |
|---|---|
| model | `model` |
| ContinuousAccelBrake | `maxWalkSpeed` 1, `acceleration` 20.48, `brakingDeceleration` 20 |
| Cadence | `stepPeriodTicks` 20 (= 1/3 s at 60 Hz), `stepSpeed` 1 |
| attachment | `maxSlopeAngleDeg` 45 (`cosMaxSlope` is derived in the constructor) |
| gravity law | `gravity` -9.8 m/s² AUTHORED (the body's own `enableGravity` is FALSE — ruling #16 a), `terminalFallSpeed` 20 m/s |
| hover geometry | `rideHeight` 0.1, `snapDistance` 0.4 |
| hover servo | `hoverFrequency` 46 rad/s, `hoverDampingRatio` 0.62, `hoverMaxAccel` 300 m/s², `hoverPullDownAccel` 0 m/s² |
| knockback | `launchDecel` 40 |
| dash | `dashSpeed` 8, `dashTicks` 12 (0.2 s), `dashCancelTick` 8 |
| capsule | `capsuleRadius` 0.42, `capsuleHalfHeight` 0.96 |

### 8.2 Hover geometry — ruling #13

⭐ RULING #13, closed 2026-09-06 ON MEASUREMENT (task 9 q3: a 0.4 m drop at the exact edge of probe range — clearance
hit 0.5 == rideHeight + snapDistance — was still detected and caught in 6 ticks). These SUPERSEDE the revision-6 text's
20 / 150 (centimetres), and BOTH STAND under ruling #28.

### 8.3 The hover servo — rulings #28 and #29

The servo's law and both gains are the movement docs' (cited, not copied): `BrawlerMovementSimulation-rationale.md` §7,
`hoverDampingRatio` (∴D-03) and `hoverPullDownAccel` (∴D-04), and §19 for ruling #29. What the authored values here
add:

⭐⭐ RULING #29, 2026-09-07 (movement-sim task 57). The servo is ONE-SIDED: at or below ride height it is task 56's full
spring-damper; ABOVE ride height it is a bounded spring pull and nothing else, capped at `hoverPullDownAccel`. At the
shipped 0 that means gravity and nothing else -- SUPPORTED MEANS HELD UP, NEVER PULLED DOWN, which is what the user
asked for after walking off a ledge under task 56. ⚠ 0 IS PROVISIONAL, LIKE omega AND zeta: it is a FEEL knob, and the
user decides in PIE whether a step-down at gravity speed (0.4 m in ~17 ticks) is right or whether it wants the 9.8 that
makes it ~12. Read `hoverPullDownAccel` (∴D-04) in `BrawlerMovementSimulation-rationale.md` §7 before moving it.

⚠ `terminalFallSpeed` 20 IS ALSO STILL OPEN under #29: with the launch gone, a fall now needs ~1.75 s to reach it
instead of ~0.5 s, and the user is considering 30-40 m/s (games commonly cap there). Not task 57's to change.

⭐⭐ RULING #28, 2026-09-07 (movement-sim task 56). ONE vertical law: gravity on every tick, a spring-damper servo added
while `Supported`. `k = omega^2` and `c = 2*zeta*omega` are DERIVED in the movement `StaticData`'s constructor
(`hoverStiffness`, `hoverDamping`).

⛔ `maxSnapSpeed 4` (m/s) — ruling #13's dead-beat VELOCITY clamp — IS THE ARGUMENT THAT WAS REMOVED from this call.
Its measured value was 4 (task 54 read the clamp at 399.94 cm/s); the rev-6 text's 1.5 was superseded by #13 and is not
a second number. There is no dead-beat assignment left for a velocity clamp to bound. (The refused-name table refuses
`MaxSnapSpeed` as RETIRED.)

⚠ omega AND zeta ARE PROVISIONAL FEEL DEFAULTS, NOT MEASURED ONES. The LAW is ruled; the numbers are the user's to set
in PIE, and step 0's `[Warning][Movement.hover]` line prints them with the discrete critical zeta beside them so a
tuning session can see which side of the ringing threshold it is on. zeta 0.62 is the DISCRETE critical damping ratio at
omega 46 (`1 - omega*dt/2` = 0.6167), chosen by the user 2026-09-07 after the shipped zeta 1 was MEASURED to ring; read
`hoverDampingRatio` (∴D-03) in `BrawlerMovementSimulation-rationale.md` §7 before changing either value.

### 8.4 Knockback

`launchDecel` 40 — the LAW, and the only knockback constant left in this call. ⚠ [movement-sim task 27] `knockbackSpeed`
MOVED OUT of this call into `m_hitReactions`: it is per attack now. Travel distance is the closed form
`spec.knockbackSpeed² / (2·a)`, which at the authored 20 is 20²/80 = 5 m.

### 8.5 The capsule

0.42 / 0.96 — MUST equal `OGBrawlerUECharacter.cpp`'s `InitCapsuleSize(42, 96)` in UE centimetres. Nothing resizes the
authored capsule: `BrawlerJoltBindingUImpl::checkCapsuleContract` `checkf`s that the two agree at the first
registration, and `OGBrawlerUECharacter-guards.md` G-01 guards the Unreal side. Until og-session-runtime tasks 3–6
removed the Chaos configuration, its adopt-root factory made the same check.

## 9. `m_ringoutStaticData` — a member of its own

⛔⛔ [ringout task 2, 2026-09-13] A MEMBER OF ITS OWN, DELIBERATELY — the ring-out constants are NOT appended to the
21-argument `m_movementStaticData(...)` call, and that is the whole point of this member's shape. That list is
POSITIONAL: every further argument added to it is one more place a future tuning edit can silently shift a neighbour,
and a mis-slotted float there is a physics change that compiles clean. Ring-out's three constants (`killPlaneHeight`,
`respawnDelayTicks`, `spawnPoints`) are each DEFAULTED as a parameter of `brawlerRingout::StaticData`'s constructor, so
a default-constructed member IS the shipped object and each literal stays spelled in exactly one place — the same rule
the five forwarded movement parameters follow (§7). This constructor forwards nothing into it: task 3 seeds
`InitialConditions::spawnSlot`, which is per-character state, not authoring. The Unreal game writes `spawnPoints` after
construction, from the level (`BrawlerRosterUImpl::seedSpawnPointsFromLevel`; `BrawlerRingoutSimulation-rationale.md`
§5).

The constants themselves are `BrawlerRingoutSimulation-rationale.md` §3.

## 10. The constructor's body

[og-brawler-feature-separation A8] The reaction-count `OG_CHECK` that stood in the body is in
`brawlerRadial::StaticDataSet`'s constructor, which `m_radial` runs first. The body is empty.

## 11. Non-copyable, non-movable

Non-copyable / non-movable, compiler-enforced: the four copy and move operations are deleted. The reference members are
bound into this object's own `m_radial` and `m_projectile`, and `m_radial`'s sub-StaticData
(`m_attackSimulationStaticData`) holds references into `m_radial`'s own sibling members (`m_attackSequences` /
`m_attackCircle`) [og-brawler-feature-separation A8]; any copy or move would rebind those references to the source
instance and dangle once it is destroyed. This is the type-level guarantee behind the "constructed in place once, never
moved" ownership invariant documented in `OGBrawlerSimulationManager-rationale.md` §2 ("`m_staticData` is the ownership
root"). The canonical instance is the session's `m_staticData` (`SessionRuntime.h`).

## 12. The members

### 12.1 `m_radial` and `m_projectile` are the first two members

[og-brawler-feature-separation A8] Each attack's static data, as one set. Declared FIRST: members are constructed in
declaration order, and the reference members bind into these two.

No check holds this. The text here is the rule, and the header carries no tag for it: the wrong edit is a reorder of
the member list, which a tag beside one member cannot stop (the comment rule's §9.3, `no (ordering)`).

A compile-time form was tried by G3 and dropped on review. Do not retry it without answering all three of these:

* MSVC gives `__builtin_offsetof` of a reference member as 0 (measured by G3 on cl 14.38), so "declared before the
  reference members" cannot be compared. G3's assert stated "first and second" instead: `m_radial` at offset 0,
  `m_projectile` at `sizeof(brawlerRadial::StaticDataSet)`.
* `StaticData` is not standard-layout (it has reference members), and clang and GCC both warn on `offsetof` of such a
  type by default (`-Winvalid-offsetof`). Measured by the G3 review with clang-cl: with the assert the header gave
  two warnings in every translation unit that includes it, two errors under `-Werror`; without it, none.
* The "first and second" form fires on a correct order when the second member is over-aligned (an `alignas(16)`
  second member after an 88-byte first sits at offset 96, not 88; measured on MSVC and clang). It is also stricter
  than the rule: a member moved above `m_radial` fires even when nothing binds into it.

### 12.2 The read-only views

[og-brawler-feature-separation A8, A8b] Today's names, kept as read-only views into `m_radial` and `m_projectile` so
every reader still compiles; writes go through the sets. The seven `static_assert`s after the class hold it.

[movement-sim task 88] `m_projectileHitOnFlinchReaction` is the projectile's reaction when the target is already in
HitFlinch.

## 13. `PhysicsBodies`

[og-brawler-feature-separation G2a] THE BRAWLER'S PHYSICS BODIES: one declaration per body of a character, and the type
of `SimulatableBrawler::m_physics`. The list order is each slot's body order (the Jolt host numbers a slot's bodies in
it), so it sets every body's id. It is not `State`'s order and not `SubSimulations`' order. (G2a measured it: the guard
and radial entries swapped failed `PhysicsBodyOrderPinTest` and the six call journals, and G2a's record names nothing
else that failed. G2d deleted both, so no [@og] case pins this order today; G2f's rework recorded the same.)

One assertion per declaration in `PhysicsBodies` follows the alias. The concept is parameterised on the GAME's
aggregate `StaticData`, so this header, which declares both, is where it can be checked. A declaration that drops a
member, or whose bindings are not the shared `PhysicsRuntimeBindings`, fails at its assertion instead of hundreds of
lines deep inside a generic fold. The projectile's three pool slots are asserted individually:
`PhysicsDeclaration<Slot>` is a class template, so each instantiation is a separate type and only the ones named are
checked.

The assertions spell the concept `::PhysicsDeclaration`. The comment said the qualification was needed because the
unqualified spelling is ambiguous here; that is false. Measured by G3 (`probe.py`'s `unqualified_physdecl`): all six
compile unqualified, because `simulatableBrawler` declares no `PhysicsDeclaration` and the sub-simulation namespaces
that each define a struct of that name are not scopes this one encloses. The qualified spelling is kept; it is the one a
reader inside a sub-simulation's namespace would need (og-simulation's `PhysicsDeclaration-rationale.md` §2).

## 14. `SubSimulations` and `ExecutionOrder`

[og-brawler-feature-separation A23] THE BRAWLER'S SUB-SIMULATIONS, IN THE ORDER THEY RUN. This one list is both the
declared order and the run order: `SimulatableBrawler::integrate` hands it to og-simulation's `integrateSubSimulations`
(`OGSimulation/SubSimulationList.h`), which runs the entries in list order and refuses to compile a list that breaks an
edge:

* a `Dependencies` edge ("EXECUTION ORDER VIOLATION"): the machine before the radial and the projectile (it writes their
  initial conditions), before the guard and before movement (both read its `State`); ring-out before movement (it writes
  movement's teleport seed, which movement consumes in the same tick: `BrawlerRingoutSimulation-rationale.md` §7);
  [og-brawler-feature-separation P3] the ground sample before the machine and the guard (it owns the `GroundSample`
  slice of `DerivedState`, which both read);
* an `IntegratesBefore` edge ("SUB-SIMULATION ORDER"): the machine, the guard and the radial read the capsule's
  transform through the physics adapter, and movement moves the capsule on a teleport (spawn or respawn), so each
  declares `IntegratesBefore` = movement in its own `SubSimulation`. [og-brawler-feature-separation P3] The ground
  sample reads movement's `State` before movement integrates, and declares `IntegratesBefore` = movement too
  (`GroundSampleSubSimulation-rationale.md` says why og-simulation requires it).

Nothing sorts the list: two entries with no edge between them run in the order written.

Re-measured by G3 (`probe.py`: the two checks `integrateSubSimulations` makes, written out over this list in a probe
translation unit, since the list alone instantiates neither): ring-out after movement, the machine after the projectile,
the machine after the radial, the guard before the machine and the ground sample after the machine each stop the build
with "EXECUTION ORDER VIOLATION"; movement before the guard (after the machine and ring-out) fails the
`IntegratesBefore` predicate, `subSimulationDetail::declaredOrderHolds`; the radial before the projectile builds.

NO ORDER IS DECLARED BETWEEN THE PROJECTILE AND THE RADIAL: neither names the other's slices or reads the other's
bodies, and their order changes no result. Measured by task A23 on a scratch swap of the two entries: it builds; the
flat and slope goldens, the four reference scenes, all 34 `[GoldenTrace]` cases and the Jolt fingerprint are unchanged.
Only the call journal differs: every tick holds the same calls, and on 254 of 3590 journalled ticks their order
differs (first at flat tick 462: the projectile's body write against the radial's capsule read). (G3, 2026-12-19: the
call journal was deleted by og-brawler-feature-separation G2d.)

⚠ This is not the serialization order: `State` serializes in its own declaration order, with the ring-out slices
appended last (§3). The two orders are independent.

`ExecutionOrder` is `SubSimulationDependencies_t<SubSimulations>`: each entry's `Dependencies`, in list order. The
`static_assert` after it requires every entry's `Dependencies::InputType` to be a `BrawlerInputView`; its message says
what a view must be.

---

## R0. What the pre-conversion comments said that was not true

Checked by G3 on 2026-12-19 against og-brawler `f701b02` and its parents' trees. Each row's false text was corrected in
the section named; dated history that was true on its date stays as written. The evidence is a file of today's tree or a
G3 measurement (`probe.py` and its logs, in the task's workspace folder).

| § | the comment said | verdict | what is true, and the evidence |
|---|---|---|---|
| 2.2 | the include carries the inbound-hit signal | stale | since G2b it is `HitRoutingDerivedState.h`, both routing slices |
| 2.3 | the movement include is "LOAD-BEARING … do not drop it" | false | the header compiles without it (`no_movement_include`); `BrawlerRingoutSimulation.h` includes the movement header |
| 2.3 | the movement header "is 1600+ lines now" | stale | true at task 62; 1003 lines on 2026-12-19 |
| 2.3 | "see the FUTURE note in the leaf header" | false | the leaf header was converted by movement-sim task 78; the note is `BrawlerCharacterBindings-rationale.md` §6 |
| 2.3 | consumers see `CharacterBindings` "because the movement header includes that leaf" | incomplete | the machine header includes it too (`DAttackMachineSimulation.h`) |
| 2.4 | the ring-out include "adds no new external dependency" | imprecise | ring-out includes standard headers the movement header does not; it includes no other sub-simulation's header |
| 3.1 | "projectile slices appended last per Task 15" | false | the movement and ring-out slices follow them (the map itself) |
| G-01 | tasks 11/27/50 declined to bump `correctionStateBuffer::kWireFormatVersion` | stale name | true then; W3 moved the version to `SimulationStateVersion<simulatableBrawler::State>`, W4b deleted the constant |
| 5.1, 5.3, 5.5, 5.6 | "the alias above now enforces it", "held by the alias above" | position | og-simulation's `SimulationDerivedComposite` requires-clause; measured (`serializable_in_derived`, `C7602`) |
| 5.2 | the movement slice is "Empty at the skeleton" | stale | true at T1; five fields on 2026-12-19 (`brawlerMovementSimulation::DerivedState`) |
| 5.4 | the score system consumes `diedThisTick` | incomplete | `BrawlerRingoutRespawnSystem.h`'s respawn-slot system reads it too |
| 7 | a default-constructed `StaticData` "is what every LLT rig and every test peer builds" | false | `goldenTraceScenario::scenarioStaticData` and `RuntimeTweakablesRefusedNamesTest.cpp` pass all five |
| 7 | "THE ONE caller that passes anything is `AOGBrawlerSimulationManager::m_staticData`" | false | no such member since task 24a; `BrawlerSessionGameUImpl::makeStaticData()` (`BrawlerSessionGameUImpl.cpp`), plus the two test callers |
| 7 | gravity: "see the `checkf` in `AOGBrawlerSimulationManager::BeginPlay`" | false | `BrawlerSessionGameUImpl::beforeWorldBuild` (`BrawlerSessionGameUImpl.cpp`) |
| 8 | "the ONE walk-speed literal in the tree (R-P1)" | false | the simulation side's one; `MovementSchemeCVar.cpp` spells 100 cm/s three times, `GoldenTraceScenario.h` spells `kMaxWalkSpeed` (and `BrawlerMovementSimulation-rationale.md` R0-04) |
| 8.3 | "Read hoverPullDownAccel's comment in BrawlerMovementSimulation.h", "read `hoverDampingRatio`'s comment in BrawlerMovementSimulation.h" | dangling | that header was converted; `BrawlerMovementSimulation-rationale.md` §7, ∴D-04 and ∴D-03 (its guards doc's §C recorded the dangling pointers) |
| 8.5 | "the adopt-root factory checkf's agreement rather than resizing the authored capsule" | false | the Chaos factory is gone (og-session-runtime tasks 3–6); `BrawlerJoltBindingUImpl::checkCapsuleContract` checks it |
| 9 | the ring-out constants are not appended to "the 22-argument `m_movementStaticData(...)` call" | false | 21 arguments (count the parameter-name annotations) |
| 9 | the three constants are "each DEFAULTED at their own declaration in `brawlerRingout::StaticData`" | imprecise | each is a defaulted parameter of its constructor (`BrawlerRingoutSimulation.h`) |
| 9 | "Nothing forwards into it yet" | incomplete | the constructor forwards nothing; `BrawlerRosterUImpl::seedSpawnPointsFromLevel` writes `spawnPoints` after construction |
| 9 | the member note: "rather than five more positional arguments" | false | three (`killPlaneHeight`, `respawnDelayTicks`, `spawnPoints`), as the constructor note says |
| 11 | the invariant is "documented at `AOGBrawlerSimulationManager::m_staticData` (the canonical instance's home)" | false | the session's `m_staticData` (`SessionRuntime.h`); the doc is `OGBrawlerSimulationManager-rationale.md` §2 |
| 13 | "this header — the one place that knows both" | imprecise | every file that includes it knows both; it is the header that declares both |
| 13 | "the unqualified spelling is ambiguous here" | false | all six compile unqualified (`unqualified_physdecl`) |
| 14 | "Only the call journal differs" | dated | true at A23; the call journal was deleted by G2d |
