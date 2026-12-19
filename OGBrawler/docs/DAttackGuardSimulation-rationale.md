<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: attackTimer -- the guard State's phantom field, removed by movement-sim task 29; named in §11.3's dated history. It must NOT resolve -->
# `DAttackGuardSimulation.h` — rationale

Source: `OGBrawler/Guard/DAttackGuardSimulation.h`. The guard sub-simulation: its `StaticData`, `PhysicsSetup`,
`RuntimeBindings`, `DerivedState`, `PlayerInputView`, `IntegrationUtils`, `AllInput`, `InitialConditions`, `State`,
`PhysicsDeclaration`, `Dependencies`, `integrate` and `SubSimulation`, and the `SerializableFields` specialisations of
its two slices. The **prohibitions** are in `DAttackGuardSimulation-guards.md` (two live guards: G-01 on the near-pole
band's `glm::abs`, G-02 on `SubSimulation::IntegratesBefore`); nothing here is a fence.

**If this file and `DAttackGuardSimulation.h` disagree, the header is authoritative and this file is stale.** Fix this
file.

**Provenance.** Converted by og-brawler-feature-separation task G3b (2026-12-19). The pre-conversion header is
og-brawler `5f08895`: 414 lines, 138 of them full-line comments (the SPDX line and 13 section banners among them) and 3
trailing comments, md5 `43864c22…`. Every one of its comments is here, in `DAttackGuardSimulation-guards.md`, or held by
the compiler or a test; the guards doc's census (§C) says which. The text below is the comments' own words, with three
kinds of change: a false sentence is corrected (each is listed in §R0 with its evidence), a position word ("above",
"below", "at the bottom of this file") is replaced by the name it pointed at, and lines are rewrapped. Bracketed task
tags (`[movement-sim task 29]`) are the comments' own and keep their dates. The banners carried no words and were
deleted; the trailing `// shapes` became the annotation `/*shapes*/` (§3), as in `DAttackRadialSimulation.h`. G3b
changed no code.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. What the header is

The guard is a query-only sphere that hangs off the character's capsule. Its pose is rebuilt every tick from the capsule
and this tick's aim, it puts nothing on the wire, and its query shapes are on only while the attack machine is `Idle`
(`brawlerGuard::raised`). Who asks the guard what, and through which names, is `GuardSeam-rationale.md` §1; the arcs,
the ring and the block predicates are `HoldGuard-rationale.md`.

## 2. The forward declaration of movement's `SubSimulation`

[og-brawler-feature-separation A23] For `SubSimulation::IntegratesBefore` (§10): the guard names movement's
`brawlerMovementSimulation::SubSimulation` there, and declares it ahead instead of including the movement header.

The comment gave the reason "an include would cycle (movement includes the machine)". Movement does include the machine
header, which this header includes too, but there is no cycle: G3b replaced the declaration with
`#include "OGBrawler/Movement/BrawlerMovementSimulation.h"` among the other includes and the header compiled with the
guard header, the movement header, the machine header or the brawler composite entered first (§R0). The declaration is
kept, because G3b changed no code; an include would do as well.

## 3. `PhysicsSetup`

All physics setup descriptors for the guard simulation. It holds one: `body`, a sphere of radius 0.4 m in the `guard`
collision category, simulated, with gravity off. The guard has no query volumes of its own
(`PhysicsDeclaration::queryVolumes` returns none); its shape is what the attackers' queries hit.

`/*shapes*/` labels the positional second member of the `PhysicalObjectDescriptor` aggregate (the rule's §6 annotation
form); it replaced a trailing `// shapes`.

## 4. `RuntimeBindings`

The one shared definition lives in `OGSimulation/PhysicsDeclaration.h`. The `PhysicsDeclaration` concept requires
`same_as<PhysicsRuntimeBindings&>`, so a field-identical per-sim copy is a DISTINCT type and does not conform; this
alias keeps every existing `dAttackGuardSimulation::RuntimeBindings` spelling valid while making the type the shared
one.

⭐ **Compiler-held, measured by G3b:** a field-identical struct in place of the alias stops the build at
`SimulatableBrawlerTypes.h`'s `static_assert(::PhysicsDeclaration<dAttackGuardSimulation::PhysicsDeclaration, …>)` with
C2607.

## 5. `DerivedState`

Kept as an empty class for structural consistency: since og-brawler-feature-separation A28 every sub-simulation owns a
derived slice (§8), and the guard's holds nothing. The comment said the guard "has no mutable scratch data"; it has one
piece, `State::bodyState` (§6), which lives in `State`, not here.

## 6. `State::bodyState` — transient and off the wire

[movement-sim task 29] TRANSIENT, LOCAL-ONLY body state — the projectile pattern.

Every field of the guard's pose is a CLOSED FORM over state that is already replicated: position = parent capsule
position + attachmentOffset, rotation = f(this tick's aim input, this tick's ground sample) — the sample is a pure
function of the restored capsule position and static geometry (og-ground-aligned-attacks task 6). Nothing is integrated
— the guard writes no torque and no angular velocity — so replicating it carried 52 B that told the receiver nothing it
could not recompute. It is EXCLUDED from `SerializableFields` (the empty specialisation
`SerializableFields<dAttackGuardSimulation::State>`, §11) and survives only as scratch. og-simulation's
`SimulationIntegrationExecutor::captureBodyStatesAll` writes it after the solve, which is why it must be a
`PhysicsBodyState` lvalue reachable through `PhysicsDeclaration::bodyStateOf`;
`SimulationIntegrationExecutor::pushCorrectedBodyStatesAll` reads it back (§6.1); the visualizations read it through
`brawlerGuard::vizPoseOf` (`DAttackTargetVisualizationTwo.h`, and `dAttackVisualizationUtils::guardBodyUp` and
`dAttackVisualizationUtils::aimIndicatorUp`, which the block prediction, the aim visualization, the presentations and
Unreal's simulatable component call); and `BrawlerPresentation.h` reads its rotation directly for the facing.
`integrate` keeps it in step with the transform it writes (§9.7), so the two cannot disagree WITHIN a tick.

`DAttackGuard.StateIsEntirelyOffTheWire` pins the 0 B, with a `static_assert` in the test.

### 6.1 ⚠ Soundness caveat — a stale transient at the anchor frame

⚠ SOUNDNESS CAVEAT — STALE TRANSIENT AT THE ANCHOR FRAME, stated rather than discovered later. A correction rewinds the
engine by pushing `bodyStateOf(state)` back onto the body; for an off-wire field that pushes the LOCAL transient, i.e.
the pose this client last derived, not the authority's. The next integrate re-snaps it from the (corrected) parent and
aim, so the staleness lasts exactly one frame — but on that anchor frame the guard shape is query-enabled whenever the
machine is `Idle`, so an attack resolved against the stale guard position is possible in principle. This is the SAME
window `brawlerProjectileSimulation` already accepts for its own off-wire slot `bodyState`
(`BrawlerProjectileSimulation-rationale.md` §8.5). Closing it generically needs a live-state-aware widenForPush (task-28
note §2b), not a change here.

Today the attacks' detection runs in the systems' pre-integrate pass, which og-simulation's `SimulationManager` fires
before `integrateAll` on every step kind, a replayed one included, so it runs before the guard's `integrate` re-snaps
the pose: the window is that pass's. widenForPush is a proposed name from that note (outside this repository); no such
function exists in the tree on 2026-12-19.

## 7. `PhysicsDeclaration::staticDataOf`

Maps the GAME's aggregate static data to this sub-simulation's own slice. This is what makes body creation generic: the
engine-side fold asks each declaration for its slice instead of branching on the declaration type. A member TEMPLATE
deliberately — this header cannot name `simulatableBrawler::StaticData`, because the aggregate includes this header (an
include cycle). `GameStaticDataType` is deduced at the call site, where the aggregate is complete.

⭐ **Compiler-held, measured by G3b:** a non-template `staticDataOf` taking `const simulatableBrawler::StaticData&` stops
the build with C2039 (`'StaticData': is not a member of 'simulatableBrawler'`).

## 8. `Dependencies`

[Task 62] Dependencies — OwnedDeps/ExternalDeps layout.

[og-brawler-feature-separation A28] Its own derived slice, off the wire: `integrate` takes it from `deps.ownedDerived`.
That a derived slice stays off the wire is held by the compiler: a `SerializableFields` specialisation for
`dAttackGuardSimulation::DerivedState` stops the build at `SimulatableBrawlerTypes.h`'s `SimulationDerivedComposite`
with C7602 (measured by G3b; `SimulatableBrawlerTypes-rationale.md` §5.1).

## 9. `integrate`

### 9.1 The ground frame

[og-ground-aligned-attacks task 6] The pose is built in the ground frame of this tick's sample: the aim is read as a
local heading (the world aim taken into the frame, then flattened — `rawAim`), the band/acos/cross that follow (§9.4)
run on that heading exactly as before, and the rotation is tilted onto the ground last (§9.6). On a flat normal
`tiltFromSurface` returns its input's bits (SurfaceFrame G-01, og-simulation's `SurfaceFrame-guards.md`), so the heading
is the world aim's, and the tilt multiplies by an exact identity.

`DAttackGuardGroundFrame.FlatSampleReproducesTodaysGuardPose` and
`DAttackGuardGroundFrame.GuardPoseLiesInTheGroundPlane` pin both halves.

### 9.2 One parent read and one write

[NP-6] Explicit attachment math — replaces updateLinearAttachmentToOwner(). [movement-sim task 29, F-G3] ONE PARENT READ
AND ONE WRITE. This used to be a parent read, an OWN read and a write, followed further down by a SECOND own read and a
SECOND write that re-used the translation the first write had just put there. The two compose into a single transform,
so they are composed here instead: five adapter round-trips per character per tick became two.

`DAttackGuard.WritesTheBodyTransformExactlyOnce` counts them, in `Idle` and in `Attacking`: one own write, no own read,
one parent read.

### 9.3 The zero-aim fallback

When there is no aim input, fall back to default forward to avoid NaN from normalizing a zero vector
(`aimLen > 0.0001f`). `DAttackGuard.ZeroAimFallsBackToDefaultForward` and `DAttackGuard.DegenerateAimsNeverProduceNaN`
pin it.

### 9.4 `glm::abs`, and the near-pole band

The prohibition — `glm::abs`, never an unqualified `abs` — is `DAttackGuardSimulation-guards.md` G-01, in the comment's
own words. The band itself:

THE BAND, and why it tests `|aimDot|` rather than `aimDot`: `cross(defaultForward, aim)` is the ZERO VECTOR at BOTH
poles, and `glm::normalize` of it divides by zero. `acos` returns an UNSIGNED angle, so at the antiparallel pole every
axis normal to the horizontal plane gives the same rotation and `aimFallbackAxis` is a legitimate substitute. On a slope
all of this runs in the LOCAL (pre-tilt) frame, on the local heading, so the band, its fallback axis and the mirror it
accepts are unchanged; the tilt comes after. Inside the band (an aim within ~0.81 degrees of ±forward) the sign of the
tiny residual angle is therefore NOT preserved — accepted deliberately: 0.81 degrees of facing on a sphere of radius 0.4
m, against a NaN-free normalize. Pinned by `DAttackGuard.NearPoleAimTakesTheEpsilonBandBranch`, which asserts the band
branch is the one a near-pole aim takes, and on a slope by
`DAttackGuardGroundFrame.NearPoleLocalHeadingTakesTheBandBranch`.

The 0.81 degrees: the band is `|1 - |aimDot|| < 1e-4`, and `acos(1 - 1e-4)` is 0.01414 rad.

`aimFallbackAxis`'s value and why it is not `simFrame::kTurnAxis` or `-simFrame::kUp` are the `static_assert` message
after its declaration.

### 9.5 The one write

[F-G3] THE ONE WRITE. Composition order is preserved from the two-write form: the rotation is built about the origin and
the translation is dropped into column 3 afterwards, so no translation is ever rotated.

Written UNCONDITIONALLY, before the shape toggle (§9.8) and with no early return, so the body follows the parent in
every machine state. The POSITION is identical to what the old [NP-6] block wrote on both branches; the only difference
is that a non-Idle tick now also refreshes the ROTATION where it used to keep a stale one. That is unobservable to the
simulation: the shapes are disabled on those ticks, so no query reaches the guard, and the block tests read the guard's
pose only for a query's hit on it (`brawlerGuard::poseOf`, in the melee and projectile detection and the block
prediction visualization). The visualizations read the pose through `brawlerGuard::vizPoseOf` and so draw the fresh
rotation; `DAttackTargetVisualizationTwo.h`'s two draw calls on the guard transform are commented out. Keeping the pose
fresh is what makes the FIRST Idle tick after an attack correct with no special case.

`DAttackGuard.BodyFollowsTheParentInEveryMachineState` pins the write in `Idle`, `Attacking`, `GuardFlinch` and
`HitFlinch`, and `DAttackGuard.WritesTheBodyTransformExactlyOnce` pins one write per tick.

### 9.6 The tilt

[og-ground-aligned-attacks task 6] G(n)·A(h): the tilt is applied to the rotation before the translation goes in, so the
translation is still never rotated. [task 14] Taken on every tick, flat ground included (user ruling 2026-11-01: "Add
group 1 to task 14"): on a flat normal `tiltMatrix` is the exact identity, so the product changes no value; it may only
turn a -0 into +0, and the pose is off the wire. Measured in task 14: no zero changed sign (the flat pose pin, 370 aims
bit for bit, and a probe of 50,400 pose components on seven flat normals, 2,688 of them -0).

### 9.7 The transient

[F-G1] Keep the off-wire transient in step with the transform just written, so the visualization and the post-solve
capture cannot disagree within a tick. `DAttackGuard.TransientBodyStateMatchesTheWrittenTransform` and
`DAttackGuardGroundFrame.SlopePoseKeepsTheTranslationAndTheTransient` pin it.

### 9.8 The shape toggle — unconditional on purpose

[movement-sim task 29, F-G5] UNCONDITIONAL ON PURPOSE — idempotent and resim-safe. Edge-triggering this would need a
"last written" bit, and that bit would have to survive resim: off-wire state resets on nothing, so a replay that changed
the machine state would leave the toggle desynced from it. The write is idempotent, so it is simply done every tick.

The comment said the write "is a SetQueryEnabled on the physics thread"; that was Chaos, removed by og-session-runtime
SR1. On Jolt, `JoltSpatialQueryAdapter::enableShape` and `JoltSpatialQueryAdapter::disableShape` set or clear one bit of
the world's shape-enable table (`JoltConfigSidecar.h`), on the step thread, and are idempotent. The Jolt world also
saves those bits with each saved tick and restores them (`JoltWorld.cpp`); G3b did not re-derive task 29's resim
argument against that.

`DAttackGuard.ShapesToggleEveryTickFromTheMachineState` pins one enable in `Idle` and one disable in each other state,
on a single tick. It would not see an edge trigger whose first write always happens: the prohibition is recorded here,
with no tag (the guards doc's census, row 5, says why).

## 10. `SubSimulation`

[og-brawler-feature-separation A22] What is left of the guard's block in `SimulatableBrawler::integrate`:
og-simulation's `integrateSubSimulation` builds the dependencies, the input view, the static data and the one body's
bindings from the declarations in `SubSimulation`; `integrate(ctx)` builds the utils (a named local:
`SimulationAllInput` refuses a temporary) and makes the one call, qualified, with the block's arguments.

⭐ **Compiler-held, measured by G3b:** handing `AllInput` a temporary `IntegrationUtils` stops the build with C2280 on
`SimulationAllInput`'s deleted constructor.

`IntegratesBefore` is the hidden edge E2: `DAttackGuardSimulation-guards.md` G-02.

## 11. The `SerializableFields` specialisations

### 11.1 Origin

[Task 39] `SerializableFields` specializations for `dAttackGuardSimulation` types.

### 11.2 `InitialConditions`

[Task 47] Empty `SerializableFields` for `InitialConditions` — zero serialized fields.

### 11.3 `State` — empty, deliberately

[movement-sim task 29] EMPTY, deliberately — the guard puts NOTHING on the wire. -56 B: the phantom `attackTimer` (4 B,
never written by this simulation) and the derivable `bodyState` (52 B). See the caveat on `State::bodyState` (§6.1). The
guard's `InitialConditions` has been empty since Task 47, so the whole sub-simulation is now a 0-byte slice of
`simulatableBrawler::State`.

`DAttackGuard.StateIsEntirelyOffTheWire` pins both slices at 0 B: `State` with a `static_assert`, `InitialConditions`
with a run-time `REQUIRE`. A field put back on the wire in either slice also changes the core's size, so two more
`static_assert`s fire: `DAttack.SimulatableBrawler.CoreWireBytes`'s (the core's slices, the guard's two named in its
list, against the literal `kCoreBytes`, 111 B) and `RingoutScore.TheAwardCostsTheCompositeNothing`'s
(`BrawlerRingoutScoreSystemTest.cpp`: the whole composite against `kCoreBytes` and both features' `wireSyncSize()`). For
`InitialConditions` they are what stops the `OGBrawlerTests` build.

---

## R0. What the pre-conversion comments said that was not true

Checked by G3b on 2026-12-19 against og-brawler `5f08895` and its parents' trees. Each row's false text was corrected in
the section named; dated history that was true on its date stays as written. The evidence is a file of today's tree or a
G3b measurement (`probe.py`, in the task's workspace folder: a shadow copy of the header compiled with the
`OGBrawlerTests` flags).

| § | the comment said | verdict | what is true, and the evidence |
|---|---|---|---|
| 2 | the forward declaration: "an include would cycle (movement includes the machine)" | false | the movement header does include the machine's, but the include in place of the declaration compiles with the guard, movement or machine header or the composite entered first (four `guard_include_movement_top` probes) |
| 5 | the guard "has no mutable scratch data" | false | `State::bodyState` is mutable scratch (§6, the header's own `State` comment) |
| 6 | "see the empty specialization at the bottom of this file" | position | `SerializableFields<dAttackGuardSimulation::State>` |
| 6 | `bodyState` survives "as scratch for two readers": the capture and the legacy-arcs visualization | incomplete | the capture writes it (`SimulationIntegrationExecutor::captureBodyStatesAll`); `SimulationIntegrationExecutor::pushCorrectedBodyStatesAll` reads it; the visualizations read it through `brawlerGuard::vizPoseOf` (`GuardSeam.h`, and its callers named in §6), and `BrawlerPresentation.h` reads its rotation |
| 6 | "no torque and no angular velocity is ever written" | imprecise | the guard writes none; the correction push does write the captured angular velocity back (`SimulationIntegrationExecutor.h`) |
| 6.1 | "on that anchor frame the guard shape is query-enabled" | imprecise | only while the machine is `Idle` (`brawlerGuard::raised`, `HoldGuard.h`) |
| 6.1 | "a live-state-aware widenForPush (task-28 note §2b)" | dangling | no such function in the tree; a proposed name from a note outside this repository |
| 9.1 | the ground-frame comment stood above `initialConditions` and pointed at "the band/acos/cross below" and "the tilt below" | position | it describes `rawAim`; the band is §9.4, the tilt §9.6 |
| 9.4 | "og-brawler targets a Godot port and a Jolt adapter, i.e. other toolchains" | false | no Godot port exists (Godot is named in og-brawler's docs only as a possible host); Jolt is the only backend and builds with the same MSVC here; og-brawler-bevy compiles these headers in its own CMake build. The point stands: other compilers reach this header |
| 9.4 | "0.81 degrees of facing on a 0.4 m sphere" | imprecise | `SphereGeometry{0.4f}` is the radius; a sphere of radius 0.4 m |
| 9.5 | "the only reader of the guard rotation (DAttackTargetVisualizationTwo.h) has its two draw calls commented out" | false | the block tests read it through `brawlerGuard::poseOf` (only on a hit, so only while the shape is enabled), and the visualizations through `brawlerGuard::vizPoseOf`; the two commented-out draw calls are true (`DAttackTargetVisualizationTwo.h`) |
| 9.5 | "That is unobservable" | imprecise | unobservable to the simulation; the visualizations draw the fresh rotation |
| 9.8 | "The write is a SetQueryEnabled on the physics thread" | stale | Chaos is gone; on Jolt a bit of `JoltConfigSidecar`'s shape-enable table, set on the step thread (`JoltSpatialQueryAdapter.cpp`) |
| G-02 | "the six Jolt golden traces fail at tick 1, the six call journals fail" (seen in A23) | dated | true at A23; G2d deleted the six unsplit goldens and the call journals, so the run would differ today (not re-run) |
| 11.3 | "See the caveat on State::bodyState above" | position | §6.1 |

Checked true and moved as written (a sample): 52 B (`PhysicsBodyState.h`: 12 + 16 + 12 + 12); the 0 B slices
(`DAttackGuard.StateIsEntirelyOffTheWire`); the alias, the member template and the deleted temporary (compiler-held,
measured: C2607, C2039, C2280); the off-wire derived slice (C7602); the test case names cited; `brawlerGuard::raised`
returns `Idle` (`HoldGuard.h`); SurfaceFrame G-01 is the flat early-return that returns its input's bits;
`BrawlerRoster::writeSpawnTeleport` exists;
`SimulatableBrawler.RespawnAttachment.TheRespawnTickAttachesAtThePreTeleportCapsule` exists; og-simulation's
`SUB-SIMULATION ORDER` message (`SubSimulationList.h`); 0.81 degrees.
