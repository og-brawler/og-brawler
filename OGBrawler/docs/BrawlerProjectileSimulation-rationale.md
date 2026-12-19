<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: hitRootBodyId -- RETIRED by og-netcode-v2-field-defects task 17: the projectile slot field routing branch 3 read; named in §8.4's dated history. It must NOT resolve -->
# `BrawlerProjectileSimulation.h` — rationale

Source: `OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h`. The projectile (Hadouken) sub-simulation: the pool
capacity `kMaxProjectilePoolSize`, `kParkHeight`, `StaticData`, `PhysicsSetup`, `RuntimeBindings`, `ProjectileSlot`,
`State`, `InitialConditions`, `ProjectileIndicator`, `SlotOutcome`, `SlotDetection`, `DerivedState`, `PlayerInputView`,
`IntegrationUtils`, `AllInput`, `elapsedSecondsAt`, `closedFormPosition`, `PhysicsDeclaration<Slot>`, `Dependencies`,
`integrate` and `SubSimulation`, the `SerializableFields` specialisations of its slices, and `wireSyncSize`. The
**prohibitions** are in `BrawlerProjectileSimulation-guards.md` (two live guards: G-01 on `ProjectileSlot::operator==`,
G-02 on `integrate`'s expiry test); nothing here is a fence.

**If this file and `BrawlerProjectileSimulation.h` disagree, the header is authoritative and this file is stale.** Fix
this file.

**Provenance.** Converted by og-brawler-feature-separation task G3b (2026-12-19). The pre-conversion header is
og-brawler `5f08895`: 713 lines, 188 of them full-line comments (the SPDX line and 14 section banners among them) and 17
trailing comments, md5 `3fd585df…`. Every one of its comments is here, in `BrawlerProjectileSimulation-guards.md`, or
held by the compiler, a test or a lint; the guards doc's census (§C) says which. The text below is the comments' own
words, with three kinds of change: a false sentence is corrected (each is listed in §R0 with its evidence), a position
word ("above", "below", "here") is replaced by the name it pointed at, and lines are rewrapped. Bracketed task tags
(`[hit-resolution T13]`) and bare ones (`T30 —`) are the comments' own and keep their dates. The banners carried no
words and were deleted; the line under the last one, `// SerializableFields specializations`, is §20's title, and the
trailing labels on the includes, the slot's fields, `SlotDetection`'s fields and two `integrate` lines are §2, §8.3,
§12.2 and §18.8. G3b changed no code.

The feature's other docs hold what this header calls: the hit detection pass is `BrawlerProjectileHitDetection-*` and
`ProjectileHitDetectionSystem-*`, the hit report (routing's "branch 3") is `ProjectileHitReport-*`, the machine's
Hadouken hooks are `ProjectileMachine-*`, the ring and the block predicate are `HoldGuard-*`, and the park height is
`BrawlerBodyParking-rationale.md`.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. What the header is

The closed-form projectile pool: each character owns `kMaxProjectilePoolSize` slots; a slot on the wire is its launch
parameters and its end, and every tick `integrate` derives the position from them, snaps the slot's body there, ends it
on lifetime expiry or on the outcome the hit detection pass recorded, and consumes the spawn request the attack machine
left in `InitialConditions`.

## 2. The includes

`<algorithm>` is for `std::remove_if` (the erase-remove prune, §18.1); glm/geometric.hpp is for `dot`.

## 3. `kMaxProjectilePoolSize` — the compile-time capacity

Compile-time CAPACITY of the projectile pool. It sizes the `std::array<RuntimeBindings, N>` of `integrate`'s bindings,
the slots of `State` (its constructor), `DerivedState::detectedThisTick`, and the `SIM_VECTOR` wire-buffer capacity —
all of which must be compile-time-stable. The RUNTIME number of usable slots is the configurable
`StaticData::projectilePoolSize` field (R-P1: a sizing knob is read from a config struct, never a second literal).
`projectilePoolSize` must satisfy 0 < `projectilePoolSize` <= `kMaxProjectilePoolSize`.

The comment said the capacity "Drives the template-instantiation count (PhysicsDeclaration<0..N-1>)". It does not: the
three declarations are spelled by hand, in `SubSimulation::PhysicsDeclarations`, in `SubSimulation::integrate`'s
`projectileBindings`, in `PhysicsDeclaration::name` and in `brawlerProjectile::projectileShooterOf`. Measured by G3b: a
capacity of 4 compiles the brawler composite; the build stops only where the composition is included, on
`BrawlerProjectileHitDetection.h`'s `static_assert(brawlerProjectileSimulation::kMaxProjectilePoolSize == 3, …)`
(C2338), which is the capacity's one pin. Its message says what a different capacity must also change.

The runtime size changes no byte on the wire: the `SIM_VECTOR` always carries the capacity (§9). Nothing checks the
lower bound: `integrate` clamps the upper one (§18.2) and the pass takes `std::min`, and a pool size of 0 drops every
spawn request (`[Projectile.poolFull]`).

## 4. `kParkHeight`

Off-world parking position — far below the playfield so parked bodies never interact. It is
`brawlerBodyParking::kParkHeight` (−1000 m), whose doc says what parking is and when the projectile parks a body
(`BrawlerBodyParking-rationale.md` §1 and §2).

## 5. `StaticData`

### 5.1 `indicatorPersistTicks`

T30 — how long (in sim ticks) a hit/block indicator persists in `DerivedState` before `integrate` prunes it (§18.1). 20
≈ 0.333 s at 60 Hz (how long its block sphere is drawn: `BrawlerProjectileVisualization.h` derives each indicator's
residual draw lifetime from it). Gameplay/viz tuning — not TimeConfig-governed, no R-P1 entry.

### 5.2 `projectilePoolSize`

R-P1 (Synthesis Addendum Correction 5): the runtime pool size is a config-struct field, the single source of truth read
at runtime via `sd.projectilePoolSize`. This is the ONLY place the default literal (3) is declared — the configurability
lint (the root repository's `configurability_lint.ps1`) flags a second `projectilePoolSize = 3` anywhere under
`Plugins/` or `Source/` outside this header. Must stay 0 < `projectilePoolSize` <= `kMaxProjectilePoolSize` (`integrate`
clamps the upper bound defensively; §3).

`BrawlerProjectile.RuntimePoolSizeGatesActiveSlots` runs a pool size of 1 under the capacity of 3.

## 6. `PhysicsSetup`

### 6.1 The body's own collision category

[hit-resolution T13] Projectile body has its own collision category so a projectile-vs-projectile overlap can be
distinguished from a projectile-vs-character-body overlap. Before T13 this was `collisionCategory::body`, causing the
projectile-projectile case to fall through the character-body branch and route a HitFlinch to each owning character via
T3/T11 rootBodyId lookup.

### 6.2 The query mask

[hit-resolution T13] Include the projectile category so projectiles still detect each other (both cancel with
`endReason` = 3: since og-netcode-v2-field-defects task 17 the pair is decided by the hit detection pass,
`brawlerProjectile::detectProjectileHits` in `BrawlerProjectileHitDetection.h`). Drop `projectile` from this mask if
pass-through semantics are preferred over mutual cancellation.

That still holds: the pass cancels a slot only when the first non-parent entry of its overlap carries
`collisionCategory::projectile`, and the overlap reports only the mask's categories. Both slots of a pair end:
`BrawlerProjectileHitDetection-guards.md` G-04.

## 7. `RuntimeBindings`

The one shared definition lives in `OGSimulation/PhysicsDeclaration.h`. The `PhysicsDeclaration` concept requires
`same_as<PhysicsRuntimeBindings&>`, so a field-identical per-sim copy is a DISTINCT type and does not conform; this
alias keeps every existing `brawlerProjectileSimulation::RuntimeBindings` spelling valid while making the type the
shared one.

⭐ **Compiler-held, measured by G3b:** a field-identical struct in place of the alias stops the build at the three
`static_assert(::PhysicsDeclaration<brawlerProjectileSimulation::PhysicsDeclaration<N>, …>)` in
`SimulatableBrawlerTypes.h`, each with C2607.

## 8. `ProjectileSlot`

### 8.1 The closed form

Closed-form trajectory slot (Task 13). The on-wire state carries ONLY the launch parameters; the per-tick world position
is DERIVED from the formula

    pos(t) = spawnPos + spawnDir * projectileSpeed * dt * (currentTick - spawnTick)

and snapped onto the physics body each tick. This (a) shrinks the per-slot wire footprint, (b) makes the projectile
fully deterministic from launch (no per-tick position to re-sync during resim), and (c) honors R-T5 — `spawnTick` /
`spawnPos` / `spawnDir` are append-only once a slot is live (never revised while the slot is active; §18.10).

### 8.2 The free sentinel

`spawnTick == 0` is the FREE sentinel (never spawned, or already recycled). Production sim ticks are >= 1, so tick 0 is
reserved and a projectile is never spawned on tick 0. (The authority's `ServerTickClock` starts at 0 and
`SimulationManager::onGameSimulationAuthority` advances it before each step, so its first step is tick 1.)

### 8.3 The fields

*  `spawnTick`: 0 == free slot (never spawned / recycled).
*  `spawnDir`: unit vector; velocity = `spawnDir * projectileSpeed`.
*  `endTick`: 0 == still alive; > 0 == ended at this tick.
*  `endReason`: 0 = alive, 1 = lifetimeExpired, 2 = hit, 3 = cancelledByProjectile [T13], 4 = blockedByGuard [T14].
  Codes 2 to 4 are `SlotOutcome`'s values, held by the `static_assert` after `SlotOutcome` (§12.1).

### 8.4 `hitRootBodyId` left the wire

[og-netcode-v2-field-defects task 17] `hitRootBodyId` (4 B) LEFT THE WIRE here. Its one reader was hit routing's branch
3, which now takes the struck character from `DerivedState::detectedThisTick` in the same pass that detected it. Since
og-brawler-feature-separation A12b that reader is the projectile's hit report, `brawlerProjectile::reportHits`
(`ProjectileHitReport.h`; `ProjectileHitReport-rationale.md` §2).

### 8.5 `bodyState`

Transient, LOCAL-ONLY body state. Recomputed each tick from the closed form. og-simulation's
`SimulationIntegrationExecutor::captureBodyStatesAll` writes it after the solve, which needs a `PhysicsBodyState` lvalue
via `PhysicsDeclaration::bodyStateOf`; `SimulationIntegrationExecutor::pushCorrectedBodyStatesAll` pushes it back onto
the body when a correction rewinds the engine; and the visualization (`BrawlerProjectileVisualization.h`) draws a live
slot at its position. Deliberately EXCLUDED from `SerializableFields` so it never hits the wire and never participates
in similarity (§8.7). The rewind push does use it: the push of a LOCAL transient is the window
`DAttackGuardSimulation-rationale.md` §6.1 describes for the guard.

### 8.6 `isAlive` and `isFree`

A slot is alive iff it was spawned and the current tick is before its end. A slot is free for reuse iff it never
spawned, or it has ended and the current tick has reached its end tick.

### 8.7 Equality

Equality compares ONLY the closed-form launch/end parameters — the transient `bodyState` is local scratch and excluded
by design. The prohibition is `BrawlerProjectileSimulation-guards.md` G-01.

## 9. `State`

Sized to compile-time CAPACITY; `integrate` gates the active range by the runtime `StaticData::projectilePoolSize`.

The comment ended "Wire cost is watermark-trimmed to the used slots". It is not: `SIM_VECTOR`'s wire layout is a
`uint32` count followed by `MaxCount` elements (`SimulationFieldDescriptors.h`), and `slots` always holds the capacity,
so all three slots go on the wire whatever the pool size: 4 + 3 × 33 = 103 B
(`ProjectileWireSize.TheProjectileSlicesAndWireSyncSize`).

## 10. `InitialConditions`

`spawnDir` is the unit launch direction; velocity is derived in the sim as `spawnDir * sd.projectileSpeed` so speed
stays tunable via `StaticData` without revising captured trajectories.

## 11. `ProjectileIndicator`

T30 — tick-stamped indicator entry. `tickStamp` is the sim tick the hit/block occurred on; `integrate` prunes the entry
once `currentTick - tickStamp` reaches `sd.indicatorPersistTicks`, and the viz derives its residual draw lifetime from
it. `DerivedState` is NOT serialized (local scratch), so this POD never hits the wire.

`rootBodyId` is the actor-level id of the struck character. The comment called it a "viz-only tag"; no product code
reads it, the visualization included (it draws the position).

## 12. `SlotOutcome` and `SlotDetection`

### 12.1 `SlotOutcome`

[og-netcode-v2-field-defects task 17] What the projectile's hit detection pass (`BrawlerProjectileHitDetection.h`) found
for one slot in THIS step's pre-integrate pass. The values are the `endReason` codes the slot is ended with, so
`integrate` stores them unchanged. The `static_assert` after the enum holds the codes; its message says why.

### 12.2 `SlotDetection`'s fields

*  `struckRootBodyId`: Hit / BlockedByGuard: the struck character's root body id.
*  `objectPosition`: Hit / BlockedByGuard: the struck shape's position.
*  `targetRootPosition`: BlockedByGuard: the guard body's translation. The comment added "(the character root)"; the
  guard body sits at the capsule's translation plus the guard's attachment offset, 0.3 m up
  (`dAttackGuardSimulation::PhysicsDeclaration::attachmentOffset`), where the guard's last `integrate` put it. The pass
  writes it from `brawlerGuard::poseOf` (`BrawlerProjectileHitDetection.h`).
*  `guardUp`: Guard hits: `surfaceFrame::surfaceUpOf`(the guard body's transform), the up of the plane the block test
  and the block marker work in [og-ground-aligned-attacks task 8]. `kUp` otherwise. `DerivedState` only, like every
  field here: never serialized, never compared.

## 13. `DerivedState`

*  `hits`: Damage hits — body hits, and guard hits OUTSIDE the front block cone. Each entry placed at the impacted
  object's position (`SlotDetection::objectPosition`).
*  `blocks`: T29/T30 — blocked hits: guard hits INSIDE the front block cone. Position is the launch-ray vs inner-circle
  intersection facing the shooter (T30), not the character root (§18.9). Persisted across ticks (pruned by `tickStamp`),
  wire-free.
*  `detectedThisTick`: [og-netcode-v2-field-defects task 17] One entry per pool slot, indexed like `State::slots`.
  Written ONLY by the hit detection pass (`brawlerProjectile::detectProjectileHits`), which resets every entry at the
  top of every pass; read in the same step by the hit report (`brawlerProjectile::reportHits`, Hit outcomes only;
  routing's branch 4, blocks, retired: `ProjectileHitReport-rationale.md` §3) and by `integrate`, which ends the slot.
  Never on the wire: a resim replay recomputes it from the restored slot.

That the derived slice stays off the wire is held by the compiler: a `SerializableFields` specialisation for
`brawlerProjectileSimulation::DerivedState` stops the build at `SimulatableBrawlerTypes.h`'s
`SimulationDerivedComposite` with C7602 (measured by G3b).

## 14. `IntegrationUtils`

[og-netcode-v2-field-defects task 17] No query adapter: detection left this sub-simulation for the hit detection system,
so `integrate` cannot query even by accident.

`getCurrentTick`: the current simulation tick — drives the closed-form trajectory derivation and the alive/free slot
predicates. Mirrors `getDeltaTime`; plumbed in from `SimulationTimeStep` at the `SimulatableBrawler::integrate` call
site (T15). Since og-brawler-feature-separation A22 the call site is `SubSimulation::integrate`, which builds the utils
from `ctx.game.tick`.

## 15. `elapsedSecondsAt` and `closedFormPosition`

[og-netcode-v2-field-defects task 17] The closed-form position of a slot on `tick`, shared by `integrate` (which snaps
the body there) and the detector (which queries there), so the two can never sample different points. For
`tick < slot.spawnTick` the unsigned difference WRAPS to an elapsed time far above `maxLifetime`; nothing clamps it in
`elapsedSecondsAt`. The detector never passes such a tick: it skips those slots explicitly and goes through
`brawlerProjectile::elapsedSecondsFromSpawn` (`BrawlerProjectileHitDetection.h`), so its gate is not this wrap
(`BrawlerProjectileHitDetection-guards.md` G-07 and G-08). `integrate` CAN pass one (read, not measured): a resim NoSlot
character keeps its un-restored frontier state, and its first replayed integrate may precede a slot's spawn tick.
`integrate` then ends that slot as a lifetime expiry, as it did before task 17. (Task 17's reading; G3b did not re-check
it.)

## 16. `PhysicsDeclaration<Slot>`

`template <int Slot> PhysicsDeclaration` — one instantiation per pool slot. `StateType` is always
`brawlerProjectileSimulation::State`; `bodyStateOf` indexes `slots[Slot]`. `name` is `"Projectile0"`, `"Projectile1"`,
and `"Projectile2"` for every other slot.

`staticDataOf`: Maps the GAME's aggregate static data to this sub-simulation's own slice. This is what makes body
creation generic: the engine-side fold asks each declaration for its slice instead of branching on the declaration type.
A member TEMPLATE deliberately — this header cannot name `simulatableBrawler::StaticData`, because the aggregate
includes this header (an include cycle). `GameStaticDataType` is deduced at the call site, where the aggregate is
complete. All three pool slots share the one projectile slice (`m_projectileStaticData`).

⭐ **Compiler-held, measured by G3b:** a non-template `staticDataOf` taking `const simulatableBrawler::StaticData&` stops
the build with C2039 (`'StaticData': is not a member of 'simulatableBrawler'`).

## 17. `Dependencies`

[og-brawler-feature-separation A28] Its own derived slice, off the wire: `integrate` takes it from `deps.ownedDerived`
(§13 for the compiler's hold).

## 18. `integrate`

### 18.1 The prune

T30 — prune expired indicator entries at the TOP of `integrate`. This replaces the old "DerivedState reset each tick"
assumption: hit/block markers now persist for `sd.indicatorPersistTicks` ticks so the viz can keep redrawing them
(timed-sphere persistence). The signed-difference compare is `BrawlerProjectileSimulation-guards.md` G-02.

`BrawlerProjectile.HitIndicatorPersistsForPersistTicks`, `BrawlerProjectile.BlockIndicatorPersistsForPersistTicks` and
`BrawlerProjectile.MultipleIndicatorsAccumulate` pin the window on ticks that only move forward.

### 18.2 The pool size

R-P1: the runtime pool size comes from `StaticData` (single source of truth), clamped to the compile-time capacity that
sizes `bindings` and `state.slots`.

### 18.3 `snapBody`

Snap a body to a world position with the derived launch velocity.

### 18.4 Advance before the spawn

Advance each alive slot from its closed-form trajectory BEFORE consuming the spawn request, so a slot spawned this tick
is not advanced until next frame. Closed form: pos(t) = spawnPos + spawnDir * speed * dt * (currentTick - spawnTick).
The transient `bodyState.position` is kept in sync with the snapped position for viz/capture.

### 18.5 Lifetime expiry

Lifetime expiry: `elapsedSeconds >= sd.maxLifetime` ends the slot with `endReason` 1 and parks its body. The pass skips
a slot that expires on this tick (`BrawlerProjectileHitDetection-guards.md` G-02), so expiry wins over a contact on the
same tick (`BrawlerProjectile.LifetimeExpiryWinsOverContactOnTheSameTick`).

### 18.6 Detection is not in `integrate` any more

[og-netcode-v2-field-defects task 17] DETECTION IS NOT HERE ANY MORE. The overlap, the projectile-vs-projectile cancel
and the guard classification run in the projectile hit detection system's pre-integrate pass of THIS step
(`BrawlerProjectileHitDetection.h`), at this same closed-form position (`closedFormPosition`, §15), over the state every
character's previous integrate left; so no peer's outcome depends on which character integrated first. This `integrate`
stays the ONLY writer of the wire slot: it reads the pass's outcome and ends the slot on this, the contact, tick.
`derivedPos` IS the contact position, not a step past it, and the viz draws no slot whose `endTick` is set.

The pass cannot write the slot by accident: it holds each shooter's `State` through a pointer to const
(`brawlerProjectile::ProjectileShooter`).

### 18.7 Cancellation by an opposing projectile

[hit-resolution T13] Projectile-vs-projectile cancellation: ended WITHOUT a routable hit (routing branch 3 routes Hit
only: `brawlerProjectile::reportHits` skips every other outcome), so neither owning character enters HitFlinch. The pass
cancels BOTH slots of an overlapping pair on the same tick, whichever character integrates first
(`BrawlerProjectileHitDetection-guards.md` G-04). `parkBody` + `endTick = currentTick` despawn the projectile the same
way a regular hit does; the viz's `spawnTick`/`endTick` guard skips rendering. The slot recycles naturally on the next
tick per `isFree(currentTick)` (`endTick != 0 && currentTick >= endTick`).

### 18.8 Hit or block

T29 — the pass classified guard hits inside the front cone as BLOCKS; everything else (guard outside the cone, or a
plain body hit) is a hit. `charPos` is `detected.targetRootPosition`, the guard body's translation (§12.2; the comment's
trailing label called it the "target character root").

[hit-resolution T14] Distinguish blocked vs unblocked at the `endReason` level so T3 routing (which routes Hit only)
does NOT fire HitFlinch on a target whose guard successfully absorbed the projectile. The `endReason` written is 4
blockedByGuard or 2 hit.

### 18.9 The block marker on the inner circle

T30 — place the block marker on the inner circle where the launch ray enters it (the edge facing the shooter), not at
the character root. Solve |O + t*D - C|^2 = r^2 in the guard's plane (O = `spawnPos`, D = `spawnDir`, C = `charPos`, r =
`brawlerGuard::ringRadiusOf()`). Pick the smaller positive root — the entry point. Fallback to the struck shape's
position if the ray misses. [og-ground-aligned-attacks task 8] The guard's plane is the one perpendicular to
`detected.guardUp`: the three points are tilted into the guard's local frame (`tiltFromSurface`), whose planar picks are
the guard's plane. t is the parameter along the 3-D ray, so the marker stays on the ray. [task 14] No flat branch: on a
flat guard up `tiltFromSurface` returns its input's bits (SurfaceFrame G-01, og-simulation's `SurfaceFrame-guards.md`),
so the horizontal-plane picks are today's (user ruling 2026-11-01, "Add group 1 to task 14").

The marker is a point on the launch ray: the flight is straight in its launch plane by design (a horizontal launch keeps
its height). The ring is `HoldGuard-rationale.md` §3. `BrawlerProjectile.BlockIndicatorAtInnerCircle` pins the marker.

### 18.10 The spawn

Consume spawn request — find lowest free slot. NOTE (R-T5): we only ever write `spawnTick` on a FREE slot (never spawned
or already recycled). An active slot's `spawnTick` is never revised. `BrawlerProjectile.SpawnDroppedWhenPoolFull` pins
it: a full pool keeps every slot's `spawnTick`.

Snap the body to the launch pose so it is correctly placed on the spawn tick (elapsed == 0 ⇒ derivedPos == spawnPos).

## 19. `SubSimulation`

[og-brawler-feature-separation A22] What is left of the projectile's block in `SimulatableBrawler::integrate`:
og-simulation's `integrateSubSimulation` builds the dependencies, the input view and the static data from the
declarations in `SubSimulation`; `integrate(ctx)` builds the utils (a named local: `SimulationAllInput` refuses a
temporary, measured for the guard's identical call: `DAttackGuardSimulation-rationale.md` §10), the array of the three
pool slots' bindings, one per declaration in slot order, and makes the one call, qualified, with the block's arguments.

## 20. The `SerializableFields` specialisations

Closed-form wire shape: launch parameters + end markers ONLY. `bodyState` is a transient local-only field (recomputed
each tick from the closed form) and is deliberately EXCLUDED so it never hits the wire and never drives correction.
Per-slot wire size = 4 (`spawnTick`) + 12 (`spawnPos`) + 12 (`spawnDir`) + 4 (`endTick`) + 1 (`endReason`) = 33 bytes.
[og-netcode-v2-field-defects task 17] 37 -> 33: `hitRootBodyId` (4 B) left the wire; the struck character now travels in
`DerivedState::detectedThisTick`, inside one step.

"Never drives correction" is true of the correction verdict, which compares only the wire fields (G-01); the rewind push
does write `bodyState` back (§8.5). `BrawlerProjectile.WireFootprint` pins 33 B per slot with a `static_assert` in the
test.

## 21. `wireSyncSize`

[og-brawler-feature-separation A24c] The projectile's bytes on the wire: og-simulation's `compositeSyncSize` of the two
slices the brawler's state composite carries for it, its `InitialConditions` and its `State`. It holds no number. The
expected size is pinned in the projectile's test folder (`ProjectileWireSizeTest.cpp`); the composite's size pins add it
to the core's `kCoreBytes` and to the other feature's `wireSyncSize()`.

---

## R0. What the pre-conversion comments said that was not true

Checked by G3b on 2026-12-19 against og-brawler `5f08895` and its parents' trees. Each row's false text was corrected in
the section named; dated history that was true on its date stays as written. The evidence is a file of today's tree or a
G3b measurement (`probe.py`, in the task's workspace folder: a shadow copy of the header compiled with the
`OGBrawlerTests` flags).

| § | the comment said | verdict | what is true, and the evidence |
|---|---|---|---|
| 3 | the capacity "Drives the template-instantiation count (PhysicsDeclaration<0..N-1>)" | false | the declarations are spelled by hand; a capacity of 4 compiles the composite (`cand_projectile_capacity_4`) and stops only on `BrawlerProjectileHitDetection.h`'s `static_assert` (`capacity_4_with_composition`, C2338) |
| 3 | the capacity sizes the bindings array and the `SIM_VECTOR` | incomplete | it also sizes `State::slots` and `DerivedState::detectedThisTick` |
| 3 | "R-P1: a wire-affecting sizing knob" | imprecise | the runtime pool size changes no wire byte (§9); it gates the slots `integrate` and the pass use |
| 3, 5.2 | "must satisfy 0 < projectilePoolSize <= kMaxProjectilePoolSize" | incomplete | only the upper bound is enforced, by clamping (`integrate`, and `std::min` in `brawlerProjectile::detectProjectileHits`); 0 drops every spawn |
| 5.2 | "the configurability lint … flags any second declaration" | imprecise | it flags a second `projectilePoolSize = 3` under `Plugins/` or `Source/` outside this file (the lint's `projectilePoolSize` entry) |
| 6.2 | "the pair is decided by brawlerHitDetection's projectile pass" | stale name | `brawlerProjectile::detectProjectileHits` since og-brawler-feature-separation A10a (`BrawlerProjectileHitDetection-rationale.md` §7) |
| 8.4 | "Its one reader was hit routing's branch 3" | dated | true at task 17; the reader of the outcome is `brawlerProjectile::reportHits` since A12b |
| 8.5 | `bodyState` is "used by the physics composite's captureBodyStatesAll() … and by the visualization layer" | incomplete | the capture writes it; `SimulationIntegrationExecutor::pushCorrectedBodyStatesAll` reads it |
| 8.5 | it "never participates in correction/similarity" | false | it is out of the similarity (`operator==`), but the rewind push writes it back onto the body (`SimulationIntegrationExecutor.h`) |
| 9 | "Wire cost is watermark-trimmed to the used slots" | false | the `SIM_VECTOR` layout is a count plus `MaxCount` elements, and `slots` always holds the capacity: 103 B (`ProjectileWireSize.TheProjectileSlicesAndWireSyncSize`) |
| 11 | `rootBodyId` is a "viz-only tag" | false | no product code reads it; the visualization draws only the position (`BrawlerProjectileVisualization.h`) |
| 12.2, 18.8 | `targetRootPosition` is "the guard body's translation (the character root)"; `charPos` is the "target character root" | false | the guard body is 0.3 m above the capsule (`dAttackGuardSimulation::PhysicsDeclaration::attachmentOffset`), written from `brawlerGuard::poseOf` |
| 13 | `detectedThisTick` "Written ONLY by brawlerHitDetection's projectile pass" | stale name | `brawlerProjectile::detectProjectileHits` |
| 13 | "read … by hit routing (branches 3 and 4) and by integrate below" | stale | branch 4 is retired (`ProjectileHitReport-rationale.md` §3); the readers are `brawlerProjectile::reportHits` and `integrate` |
| 14 | "plumbed in from SimulationTimeStep at the SimulatableBrawler::integrate call site (T15)" | stale | since A22, `SubSimulation::integrate` builds the utils from `ctx.game.tick` |
| 15 | "nothing clamps it here", "integrate below" and the like | position | named: `elapsedSecondsAt`, `integrate`, `closedFormPosition` |
| 15 | "a resim NoSlot character" (read, not measured) | unverified | kept as task 17's reading, marked; G3b did not re-check it |
| 18.6 | "derivedPos above IS the contact position", "closedFormPosition above" | position | named |

Checked true and moved as written (a sample): the closed form and its formula (`closedFormPosition`,
`elapsedSecondsAt`); the free sentinel and the first authority tick 1 (`ServerTickClock`); the `endReason` codes (the
`SlotOutcome` `static_assert` and `integrate`'s `endReason = 1`); 33 B per slot (`BrawlerProjectile.WireFootprint`); 20
ticks ≈ 0.333 s at 60 Hz and its reader (`BrawlerProjectileVisualization.h`); no `indicatorPersistTicks` entry in the
configurability lint; the one default literal 3 (no other `projectilePoolSize = 3` in the tree); the query mask decides
cancellation (the pass's `collisionCategory::projectile` test); routing routes Hit only (`ProjectileHitReport.h`); the
viz's `spawnTick`/`endTick` guard; `brawlerGuard::ringRadiusOf`; SurfaceFrame G-01; the alias, the member template and
the off-wire derived slice (compiler-held, measured: C2607, C2039, C7602); `kParkHeight` is `brawlerBodyParking`'s
(−1000 m); `kCoreBytes` and both features' `wireSyncSize()` in the composite's size pins
(`BrawlerRingoutScoreSystemTest.cpp`); the A22 bindings array, one per declaration in slot order.
