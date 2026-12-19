<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `DAttackGuardSimulation.h` — guards

Every prohibition that governs a line of `DAttackGuardSimulation.h`. Each entry has an **opaque, stable id**; in the
header a single line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `DAttackGuardSimulation.h` disagree, the header is authoritative and this file is stale.** Fix this
file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to [§R,
Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** The narrative, the provenance and the facts that forbid no particular edit
are in `DAttackGuardSimulation-rationale.md`.

**Provenance.** og-brawler-feature-separation task G3b (2026-12-19), with the header's conversion. The census (§C) lists
every prohibition the pre-conversion header stated and where each went.

---

## G-01 — `glm::abs`, never an unqualified `abs`, in the near-pole band test

**Tag site:** `DAttackGuardSimulation.h`, in `integrate`, on
`const bool aimEqualsForward = glm::abs(glm::abs(aimDot) - 1.f) < 0.0001f;`.

**The prohibition, moved from the header.** The comment's words; the one change is the bracketed R0 note.

[movement-sim task 29, F-G4] `glm::abs`, NOT unqualified `abs`.

`aimDot` is a float, and an unqualified `abs` here binds to whatever is in scope at THIS header's point of definition.
MEASURED on this toolchain (MSVC 14.38, `DAttackGuardSimulationTest.cpp`'s
`DAttackGuard.NearPoleAimTakesTheEpsilonBandBranch`, which is GREEN on the pre-fix header): it was ALREADY binding the
float overload, so this is PORTABILITY HARDENING and not a behaviour fix. It matters because og-brawler targets a Godot
port and a Jolt adapter, i.e. other toolchains [R0, G3b: no Godot port exists, and Jolt builds with the same MSVC here;
the other build that compiles this header is og-brawler-bevy's own CMake build], where only the integer `::abs` overload
may be visible — and under it the whole expression truncates to `|aimDot| == 1` EXACTLY, silently deleting the epsilon
band. `glm::abs` cannot resolve to an integer overload for a float argument.

**The edit it forbids.** Replacing either `glm::abs` in the tagged statement with an unqualified `abs`.

**What breaks if the edit is made.** On a toolchain where C's `::abs(int)` is the overload that binds at this point of
definition, the band test collapses to `|aimDot| == 1` exactly: the 1e-4 band disappears, and a near-pole aim reaches
`glm::normalize(glm::cross(defaultForward, aimDirection))` with a near-zero vector (the band is
`DAttackGuardSimulation-rationale.md` §9.4). On this toolchain the edit compiles and every test stays green, because
MSVC already binds the float overload, so nothing here fails on it. The machine's twin of this site is
`RadialMachine-guards.md` G-01.

**Score (§9.1):** substitution on the tagged token → `yes`.

---

## G-02 — The guard integrates before movement: `IntegratesBefore` is the hidden edge E2

**Tag site:** `DAttackGuardSimulation.h`, `struct SubSimulation`, on
`using IntegratesBefore = SubSimulationList<brawlerMovementSimulation::SubSimulation>;`.

**The prohibition, moved from the header.** The comment's words; the one change is the bracketed R0 note.

⛔ [og-brawler-feature-separation A23] DO NOT REMOVE: the hidden edge E2. `integrate` reads its parent, the capsule,
through the physics adapter (`physics.getBodyTransform(bindings.parentBodyId)`), and movement moves the capsule on a
teleport: the first tick after `BrawlerRoster::writeSpawnTeleport`, and a respawn tick. Run after movement, the guard
would attach at the teleport's target on those ticks instead of where the capsule was. No `Dependencies` entry names a
body, so this declaration is the edge, and og-simulation's `integrateSubSimulations` refuses a list that breaks it
("SUB-SIMULATION ORDER"). Without it, moving the guard after movement builds, and (seen in A23) the six Jolt golden
traces fail at tick 1, the six call journals fail, and
`SimulatableBrawler.RespawnAttachment.TheRespawnTickAttachesAtThePreTeleportCapsule` fails. [R0, G3b: the six unsplit
golden traces and the call journals were deleted by og-brawler-feature-separation G2d; A23's run is history, and G3b did
not re-run it.]

**The edit it forbids.** Deleting this declaration.

**What breaks if the edit is made.** Nothing at once: the list's order is unchanged, so every build and test stays
green. The next edit that lists the guard after movement in `simulatableBrawler::SubSimulations` then builds instead of
stopping on `SUB-SIMULATION ORDER`, and on a teleport tick the guard attaches at the teleport's target instead of at the
capsule's position before it; `SimulatableBrawler.RespawnAttachment.TheRespawnTickAttachesAtThePreTeleportCapsule` sees
that on the respawn tick. The radial weapon's twin is `DAttackRadialSimulation-guards.md` G-08.

**Score (§9.1):** deletion of the tagged statement → `yes`.

---

## C. Census — every prohibition the pre-conversion header stated

Closed, so nobody reads a missing id as a deletion. "Measured" means G3b compiled the forbidden edit on a shadow copy of
the header (`probe.py`, in the task's workspace folder, with the `OGBrawlerTests` flags).

| # | prohibition (pre-conversion text) | disposition | shape |
|---|---|---|---|
| 1 | "`glm::abs`, NOT unqualified `abs`" (F-G4) | **G-01** | substitution on the tagged token |
| 2 | ⛔ "DO NOT REMOVE: the hidden edge E2" (`IntegratesBefore`) | **G-02** | deletion of the tagged statement |
| 3 | the one write is "Written UNCONDITIONALLY, before the shape toggle … and with no early return" (F-G3) | **test-held**: `DAttackGuard.BodyFollowsTheParentInEveryMachineState` (the write in all four machine states) and `DAttackGuard.WritesTheBodyTransformExactlyOnce`. Rationale §9.5 | addition |
| 4 | ONE PARENT READ AND ONE WRITE (F-G3): no second own read or write | **test-held**: `DAttackGuard.WritesTheBodyTransformExactlyOnce` (one own set, no own get, one parent get). Rationale §9.2 | addition |
| 5 | the shape toggle is "UNCONDITIONAL ON PURPOSE"; edge-triggering it would desync on a replay (F-G5) | **rationale text, no tag** (§9.3): scored by §9.1 clause C, an edge trigger's means, the "last written" bit, is typed outside the tagged statement and has no single site (`State`, `DerivedState`, a static), so `no (elsewhere)` with no site to move to, treated as `no (ordering)`. Partly test-held: `DAttackGuard.ShapesToggleEveryTickFromTheMachineState` (one toggle per state on one tick). Rationale §9.8 | addition elsewhere |
| 6 | `State` is "EXCLUDED from SerializableFields"; the `State` specialisation is "EMPTY, deliberately — the guard puts NOTHING on the wire" | **test-held, at compile time**: `DAttackGuard.StateIsEntirelyOffTheWire`'s `static_assert(syncSize<dAttackGuardSimulation::State>() == 0u)` stops the `OGBrawlerTests` build. Rationale §6, §11.3 | addition |
| 7 | the derived slice is "off the wire" (A28) | **compiler-held, measured**: C7602 at `SimulatableBrawlerTypes.h`'s `SimulationDerivedComposite` (`guard_derived_serializable`). Rationale §8 | addition |
| 8 | `RuntimeBindings` is the shared type: a field-identical copy "does not conform" | **compiler-held, measured**: C2607 (`guard_bindings_copy`). Rationale §4 | substitution |
| 9 | `staticDataOf` is "A member TEMPLATE deliberately — this header cannot name `simulatableBrawler::StaticData`" | **compiler-held, measured**: C2039 (`guard_staticdataof_nontemplate`). Rationale §7 | substitution |
| 10 | the utils are "a named local: `SimulationAllInput` refuses a temporary" (A22) | **compiler-held, measured**: C2280 (`allinput_temporary_instantiated`). Rationale §10 | substitution |
| 11 | the movement forward declaration: "an include would cycle" | **measured false**: the include compiles in four include orders (`guard_include_movement_top*`). Rationale §2 | — |
| 12 | ⚠ the soundness caveat: a stale transient at the anchor frame; "not a change here" | a hazard with no forbidden edit in this header; the fix it names is og-simulation's. Rationale §6.1 | — |
| 13 | keep the transient in step with the written transform (F-G1) | **test-held**: `DAttackGuard.TransientBodyStateMatchesTheWrittenTransform`. Rationale §9.7 | deletion |

**By shape:** 2 tagged (G-01, G-02). 4 compiler-held, measured. 4 test-held (one at compile time). 1 rationale text with
no tag (an edit typed elsewhere with no single site). 1 measured false. 1 hazard with no forbidden edit.

**Tally (§9.1):** 2 entries, 2 `yes`, 0 uncertain, 0 no.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
