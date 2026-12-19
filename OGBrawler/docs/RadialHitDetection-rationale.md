<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: dAttackRadialSimulation::collisionCheck -- RETIRED by og-netcode-v2-field-defects task 9: the function this header's detectRadialHits replaces. It must NOT resolve; the day it does, detection has grown back into the radial's integrate -->
<!-- lint-external-ref: correctionStateBuffer::kWireFormatVersion -- deleted by og-brawler-feature-separation task W4b (og-simulation's correction-state constant; the brawler declares its state version since W3); kept in the history -->
<!-- lint-external-ref: BrawlerHitDetectionSystem.h -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's header, deleted when the two detection systems were listed; named in provenance and history. It must NOT resolve -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-guards.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's guards doc, deleted with it after every entry was re-homed; named where an entry says where it came from. It must NOT resolve -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-rationale.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's rationale doc, deleted with it after every section was re-homed; named where a section says where it came from. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::System -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system, split into brawlerRadial::HitDetectionSystem and brawlerProjectile::HitDetectionSystem; named in history. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::System::postIntegrate -- RETIRED by og-brawler-feature-separation task A10b with the old hit detection system (its pass ran in postIntegrate until og-netcode-v2-field-defects task 20); named in history. It must NOT resolve -->
<!-- lint-external-ref: BrawlerHitDetectionSystemTest.cpp -- DELETED by og-brawler-feature-separation task A24b: its cases are in Attacks/Radial/RadialHitDetectionSystemTest.cpp and Attacks/Interaction/InteractionHitDetectionSystemTest.cpp. Named in a dated record, kept as it stood. It must NOT resolve -->
# `RadialHitDetection.h` — rationale

The law, the provenance and the derivations of the melee detector. The **prohibitions** are in
`RadialHitDetection-guards.md`; nothing here is a fence.

**Provenance.** og-brawler-feature-separation task A9 (2026-12-07) moved the radial's hit detection out of
`BrawlerHitDetectionSystem.h` into this header verbatim, with its tags. Task A10a
(2026-12-09) gave the header this docs pair and re-homed the sections its tags point at, each verbatim after an R0 check
(the note at the end of each section): §1 (D-01) was §1 (D-01), §2 (D-02) was §2 (D-02), §3 (D-03) was §3 (D-03), §4 (D-04) was §4 (D-04), §5 (D-05) was §11 (D-07); each old id was retired in `BrawlerHitDetectionSystem-rationale.md`.
§6 is the header's one prose line, moved by A10a. Task A10b (2026-12-09) deleted the old system and its docs and
re-homed two of that doc's untagged sections here, about this header's code: §7 was its §9 (with its guards doc's
retired G-07), §8 was its §10. Blocks marked `<!-- DAttackRadialSimulation.h lines A-B at b572456 -->`
are the old `collisionCheck`'s own comments, carried VERBATIM from og-brawler `b572456`; their "above" and "below"
describe that file. A bare guard id names `RadialHitDetection-guards.md`.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. Why melee detection is a system ∴D-01

**The defect it closes (task 9, D1).** Detection used to run inside the ATTACKER's integrate, as
`dAttackRadialSimulation::collisionCheck`. It made two reads of another character's state
mid-tick: (a) whether the target's guard shape was query-enabled, which the target's guard
sub-simulation toggles in the target's own integrate, and (b) the target's guard transform, which
the same integrate writes. `SimulationIntegrationExecutor::integrateAll` walks an
`unordered_map`, so a peer that integrated the attacker first saw last tick's guard while a peer
that integrated the target first saw this tick's. On a target's first `Idle` tick after a stun,
that is the difference between the attacker recoiling (`GuardFlinch`) and the target being thrown
(`Knockback`). The field capture showed it tick-exact on 7 of 7 phantoms.

**The fix (task 9).** Detection ran in `brawlerHitDetection::System::postIntegrate`, which the
systems executor fires after EVERY character's integrate and before the physics step, on the
prediction path and on the resim replay path alike. By then every character's machine state, guard
toggle, guard transform and weapon pose for tick T are written on every peer, so both reads see the
same thing everywhere. The guard is queryable on T on every peer; that was the authority's behaviour
before, and it is now everyone's. Hit timing to the machine did not change: detected and routed on
T, consumed on T+1.

⭐ **Task 20 (2026-09-24) moved the pass to `preIntegrate` of T+1** (`RadialHitDetectionSystem-rationale.md` §3; `BrawlerHitDetectionSystem-rationale.md` §7 until A10b), where it runs now: detected
and routed at the start of T+1, over the end state of T, and consumed by `integrate(T+1)`. The
read-order argument above is unchanged: `preIntegrate(T+1)` also runs after every character's
`integrate(T)`. *(R0, task 29: this paragraph pair was written in the present tense of task 9.)*

**Measured.** `HitDetection.StunExitTickOutcomeIsIndependentOfIntegrateOrder` (read a) and
`HitDetection.DetectionSeesThisTicksGuardTransform` (read b) were RED on the pre-move tree
(target-first `GuardFlinch`, attacker-first `Knockback`) and are GREEN through this header.

**What moved, and the three places it is not verbatim.** `detectRadialHits` (slice level) is
`collisionCheck`'s body, statement for statement, except:
1. **The gate** (G-01). `collisionCheck` was CALLED only from the swing branch, so it needed no
   swing test. The detector is called for every character and reads the answer off the state
   `integrate` left. Some characters in storage have not been integrated yet, so the gate is
   all returns and asserts nothing until the pair has passed (G-01, task 9 Rework (1)).
2. **The timer** (G-04). `collisionCheck` read `state.attackTimer` before `integrate` advanced it.
   The detector reads it after, so it subtracts the step.
3. **The guard-block write.** `collisionCheck` set the radial State's `hasHitGuard`, which rode the
   wire. The detector sets the radial DerivedState's per-tick `guardBlockedThisTick`.
   `brawlerHitRouting::System` copies it onto the attacker's inbound slice as
   `wasGuardBlockedThisTick` (routing branch 5; since og-brawler-feature-separation task A12b `brawlerRadial::reportHits`
   reports it and routing writes it), and the machine's `Attacking` case reads that on
   T+1. A derived signal is recomputed on every replayed tick, so it never needs restoring. The
   removal took 1 B out of the MIDDLE of the state composite, so
   `correctionStateBuffer::kWireFormatVersion` went 3 -> 4.

The per-character overload reads the radial slices, bindings and `DerivedState` off a
`SimulatableBrawler` and calls the slice-level one. The single-character test rigs call the two
directly, after `integrate`, which is the production tick's order.

<!-- DAttackRadialSimulation.h lines 497-497 at b572456 -->
```
	// Update parent transforms before querying
```

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this section was `BrawlerHitDetectionSystem-rationale.md` §1, with id D-01. og-brawler-feature-separation task A9 moved the code it describes into this header verbatim; A10a moved the section here verbatim after an R0 check of every sentence against the tree. The two measured cases still exist and still run through `brawlerHitDetection::System`, which calls this header's `detectRadialHits`; "this header" in that paragraph was `BrawlerHitDetectionSystem.h`, where the detector was defined until A9. G-01 and G-04 are the same ids here. The per-character overload still reads the radial slices off a `SimulatableBrawler` and calls the slice-level one. Corrections: the heading's id is unchanged; "§7" is named with its file, `BrawlerHitDetectionSystem-rationale.md`, where that section stays.

---

## 2. Body and guard hits merge by actor ∴D-02

<!-- DAttackRadialSimulation.h lines 585-594 at b572456 -->
```
				// [hit-resolution T11] Merge body and guard hits by ACTOR-level identity
				// (rootBodyId). Both the hurtbox and the guard shape on a character now
				// report the same rootBodyId (the capsule), so the two shape hits merge
				// into ONE RootHitData with both bodyHitIndex and guardHitIndex set — the
				// guard directional check below then runs on the correct pairing.
				// The 1337 sentinels guard the body-only vs guard-case fork below
				// (`bodyHitIndex == 1337` continue; `guardHitIndex == 1337` body-only
				// branch). T10 fixed these initializers from 0 to 1337; T11 restores the
				// body+guard merge that pre-D8 relied on, so the sentinel path is no
				// longer load-bearing but is kept correct for standalone-body cases.
```

The order-swap rig in `RadialHitDetectionSystemTest.cpp` reports the target's body and guard
with the same root id, which is this merge's precondition.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this section was `BrawlerHitDetectionSystem-rationale.md` §2, with id D-02. og-brawler-feature-separation task A9 moved the code it describes into this header verbatim; A10a moved the section here verbatim after an R0 check of every sentence against the tree. The order-swap rig in `BrawlerHitDetectionSystemTest.cpp` still reports body and guard with one root id. No sentence needed a correction.

---

## 3. The guard-hit indicator position ∴D-03

<!-- DAttackRadialSimulation.h lines 668-678 at b572456 -->
```
			// Compute the indicator position on the attacker's weapon line. Two cases:
			//   1. If the weapon line (rootTranslation + t * currentDirection) crosses the
			//      opponent's inner circle, use the near intersection (entry side, closer
			//      to the attacker). Math: quadratic t² + 2bt + c = 0 with b = dot(v, d),
			//      c = |v|² - r², v = attacker - opponent; smaller root = -b - sqrt(...).
			//   2. If the weapon line misses the inner circle (guard hits can register via
			//      spatial overlap even when the weapon direction is off to one side), fall
			//      back to the closest point on the weapon line to the opponent — the foot
			//      of the perpendicular from opponent onto the line: t = dot(opponent - attacker, d).
			// In both cases t is clamped to the visible weapon segment [0, outerRadius] so
			// the indicator can never appear off the end of the blade or behind the attacker.
```

The two trailing comments on the branches of `t`, carried:

<!-- DAttackRadialSimulation.h lines 691-691 at b572456 -->
```
					t = -b - std::sqrt(discriminant); // near intersection on inner circle
```
<!-- DAttackRadialSimulation.h lines 693-693 at b572456 -->
```
					t = glm::dot(opponentXY - attackerXY, weaponDirXY); // closest point on weapon line
```

**In the swing's plane (og-ground-aligned-attacks task 7, design §3.3).** The solve above is the lambda
`weaponHitIndicatorPositionIn`, which takes the weapon direction, the attacker and the opponent as
arguments. `weaponHitIndicatorPosition` calls it. It reads the swing plane's up, `swingUp =
glm::mat3(initialRotation) * simFrame::kUp` (the rotated up of the radial IC; on a slope the ground
normal, `DAttackRadialSimulation-rationale.md` §5).
The solve runs on `surfaceFrame::tiltFromSurface(swingUp, ·)` of `currentDirection`, `rootTranslation` and
`hit.objectPosition`, the swing frame in which `swingUp` is `simFrame::kUp`, and its result is mapped back
with `surfaceFrame::tiltToSurface`.
* **Flat ground.** On a flat `swingUp` both tilts return their input's bits (og-simulation's
  `SurfaceFrame.h`, its guard G-01), so the solve runs on the three points themselves and returns today's
  marker. Until og-ground-aligned-attacks task 14 a flat `swingUp` took an early return into the solve on
  the untilted points; task 14 dropped it (user ruling 2026-11-01: "Add group 1 to task 14"), because the
  tilted path already gives the same bits there. `GroundAlignedMeleeBlockTest.cpp`'s flat marker case
  compares the marker with the pre-task expression bit for bit (839 markers, 0 mismatches, before and after task 14).
* **Slope.** The marker is then on the opponent's inner circle in the swing's plane,
  at the opponent's height along `swingUp`, as it is on flat ground along `simFrame::kUp`. The tilt is a
  rotation about the world origin, and the solve uses only differences and dot products, so rotating the
  points about the origin rather than about the attacker gives the same point up to rounding.
  `GroundAlignedMeleeBlockTest.cpp` measures it on the 30° plane (off the swing plane and off the inner
  circle by at most 2.4e-7 m).

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this section was `BrawlerHitDetectionSystem-rationale.md` §3, with id D-03. og-brawler-feature-separation task A9 moved the code it describes into this header verbatim; A10a moved the section here verbatim after an R0 check of every sentence against the tree. `weaponHitIndicatorPositionIn` and its tilt calls are as written. No sentence needed a correction.

---

## 4. The block classification is the shared pure predicate ∴D-04

<!-- DAttackRadialSimulation.h lines 698-702 at b572456 -->
```
			// Guard directional block classification now lives in the shared
			// dAttackRadialSimulation::wouldGuardBlock predicate (above) so the sim and
			// the attacker-side block-prediction viz cannot drift. Side effects stay at
			// the call site: weaponHitIndicatorPosition() depends on currentDirection,
			// which is not an input to the pure predicate.
```

Since og-brawler-feature-separation task A5 the detector asks the guard seam (`GuardSeam.h`):
`brawlerGuard::respond` with a `brawlerGuard::Swing` whose lane is `dAttackRadialSimulation::swingLaneOf` of the
active sequence. `respond` runs the predicate, `brawlerGuard::hold::wouldGuardBlock` in `HoldGuard.h`, which the
block-prediction visualisation reaches through the same seam. The guard pose is
`brawlerGuard::poseOf(hit.bodyId, physics)`, the transform read through the body adapter by the hit's own body id,
which is read (b) of §1:

<!-- DAttackRadialSimulation.h lines 665-665 at b572456 -->
```
			// Query guard body transform via PhysicsBodyAdapter using hit's BodyId
```

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this section was `BrawlerHitDetectionSystem-rationale.md` §4, with id D-04. og-brawler-feature-separation task A9 moved the code it describes into this header verbatim; A10a moved the section here verbatim after an R0 check of every sentence against the tree. The detector still calls `brawlerGuard::respond` with a `brawlerGuard::Swing` whose lane is `swingLaneOf` of the active sequence; "§1" is §1 of this file. No sentence needed a correction.

---

## 5. A melee swing hits when the band overlaps the target's capsule (og-ground-aligned-attacks task 20) ∴D-05

**The request.** The user, 2026-10-31: "If the radial attack overlaps the capsule, it should hit", at
creases and on same-normal ground at different heights. Until task 20 the detector tested ONE POINT
against the attack band: the report hit's `objectPosition`, which is the target root's position, the
centre of its movement capsule (Jolt's query adapter reports the root body's position for every slot
hit). The band is the solid of revolution about the swing axis through the attacker's radial body
(its root plus 0.3 m world up): inner radius 0.9 m < ρ < outer radius 3.0 m, |z| < half thickness
0.35 m. So a side swing on level ground reached a target only when the target's root was between
−0.05 m and +0.65 m relative to the attacker's root. A target one step up or down, or standing on the
other face of a crease, was missed while the weapon plainly passed through its capsule.

**The query does not change.** The radial's overlap runs its last volume, a 6 m sphere
(`outerRadius * 2.f`), with the `bodyAndGuard` mask; the movement capsule's `character` category is
fenced out of that mask by a `static_assert` in `CollisionCategoryConstants.h`. So each target in reach
reports its radial weapon sphere (`body`, 0.3 m) and, while the guard is up, its guard sphere
(`guard`, 0.4 m), both centred 0.3 m above its root and both carrying the same `objectPosition`. The
capsule is tested analytically from that position.

**The test, `capsuleOverlapsAttackBand`.** For the target capsule's segment (world up through the centre,
half length `h = halfHeight - radius`; the root is rotation-locked, so the capsule stays upright) it
takes `kCapsuleBandSamples` = 17 points `q`, at `s = h * capsuleBandSampleFraction(k)` from the centre,
and for each the exact distance from `q` to the band's cross-section rectangle in (ρ, z):
`dRho = max(max(inner − ρ, ρ − outer), 0)`, `dZ = max(|z| − halfThickness, 0)`. It returns true at the
first sample with `dRho² + dZ² < radius²`.
- Every true return is a real overlap: the band is a solid of revolution about the axis, so the
  distance from `q` to the band is the distance from (ρ, z) to the rectangle.
- The only error is between samples. The segment's distance to the band can dip below the samples'
  between two of them by at most the spacing's half, so a miss is at most `h / (N − 1)` = 0.034 m. It
  happens only when the segment is tilted against the band: a slope swing, or the overhead's vertical
  plane.
- An upright capsule against a world-horizontal swing (every side swing on flat ground) is exact. ρ is
  constant along the segment, so `dRho` is too, and z is linear in s. `dZ` is 0 on the part of the
  segment inside the band's thickness and grows away from it. That part either contains an endpoint
  (a sample), or lies inside the segment and is 0.7 m long, more than the 0.0675 m sample spacing, so
  it holds a sample too. If no point of the segment is inside, the smallest `dZ` is at an endpoint.
- Sample `(N − 1) / 2` is exactly the centre (`capsuleBandSampleFraction` gives 0 there; a
  `static_assert` pins it, and the endpoints at ∓1), and `h * 0 + height = height`. A centre that passes
  the old three comparisons gives `dRho = dZ = 0 < radius²`, so **every hit of the point test is still a
  hit**. `BrawlerAttackBand: every centre the point test admits is admitted` checks it on a grid.

On a flat side swing the reach becomes: relative height of the target's root in (−1.01, +1.61) m
(pivot 0.3 m, half thickness 0.35 m plus radius 0.42 m plus h 0.54 m either way), and the centre's
on-plane distance in (0.48, 3.42) m.

**Broadphase sufficiency.** A capsule that overlaps the band has a point within
`sqrt(outer² + halfThickness²)` = 3.020 m of the pivot, so its centre is within 3.020 + 0.42 + 0.54 m and
its weapon sphere's centre within 0.3 m more: 4.28 m. The query reports the weapon sphere when its
centre is within 6 m + 0.3 m. So the report holds every target the band test can admit, with 2 m to
spare; the band test needs no wider query. `BrawlerAttackBandTest.cpp` checks the inequality on the
shipped values.

**What stays.** The centre's on-plane direction still picks the segment (`hitDirectionOnRotationPlane`,
signed, G-12); the new zero gate (G-13) skips a centre with none, which the old inner-radius gate made
unreachable. The hit position, `swingTangentAt`, `wouldGuardBlock`, the markers and the per-root
grouping are unchanged. Full-body guarding is the old rule and stays: a root's guard entry (present iff
the guard is up) decides through `wouldGuardBlock` with that root's `objectPosition`. Both of a root's
entries carry the same centre, so they get the same band answer and no lookup is needed.

**The capsule.** `TargetCapsule` holds `radius` and `halfHeight`, where `halfHeight` is the TOTAL half
height including the caps (the CapsuleGeometry convention; Jolt builds its cylinder from
`halfHeight - radius`). The per-character overload takes it from the attacker's
`m_movementStaticData` through `brawlerMovement::targetCapsuleOf` (since og-brawler-feature-separation task A6, which
moved the struct to `MovementQueries.h`; this header spells it `brawlerMovement::TargetCapsule` since og-brawler-feature-separation task A24c removed the using-declaration A9 put in this header's `brawlerHitDetection`; A6's own was in a header A10b deleted, `MovementQueries-rationale.md` §1): every brawler shares one StaticData, so the attacker's copy describes every
target. The slice overload takes it as an argument, after the radial StaticData. The rigs that test
other properties of the old point test (the `glm::abs` and signed-projection cases) pass a point capsule
(radius 1e-6 m, `halfHeight` equal to it, so h = 0) and keep their margins.

**Wire.** The layout did not move, but two builds disagree on which swings hit, so the correction
version went 12 → 13 (`c13.r3.b3`).

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this section was `BrawlerHitDetectionSystem-rationale.md` §11, with id D-07. og-brawler-feature-separation task A9 moved the code it describes into this header verbatim; A10a moved the section here verbatim after an R0 check of every sentence against the tree. The band test, `kCapsuleBandSamples` (17) and `brawlerMovement::targetCapsuleOf` are as written, and `brawlerHitDetection::TargetCapsule` is still a using-declaration in this header. Corrections: the heading's number (11 → 5) and id (D-07 → D-05), and the guard ids it names: G-19 is G-12 here, G-20 is G-13.

---

## 6. The slice-level function's summary line

Until A10a the header carried one prose line above the slice-level `detectRadialHits`, where the ∴D-01 tag sits:

```
// One character's melee detection for the previous tick, read off the state its integrate left.
```

A10a moved it here verbatim, because the comment rule leaves only tags in the source. R0: it holds. The pass runs in
`preIntegrate` of T+1 (§1) over the radial `State` and `InitialConditions` that `integrate(T)` left (G-01), so "the
previous tick" is T and "its integrate" is the character's own.

---

## 7. The old system's retired G-07, kept (og-netcode-v2-field-defects task 27)

G-07 of the guards document (`BrawlerHitDetectionSystem-guards.md`) read "Every accepted hit is recorded TWICE: the per-swing ledger AND
the per-tick signal", tagged on the `registerAttackHit` lambda. Its fence, verbatim:

<!-- DAttackRadialSimulation.h lines 642-644 at b572456 -->
```
	// [movement-sim task 83] Every accepted hit is recorded TWICE, and the two containers mean
	// different things: attackHits is the per-swing dedup ledger the loop above reads back,
	// hitsThisTick is the one-tick signal hit routing consumes. See DerivedState.
```

Its "what breaks" read: *"Drop the ledger push and the same target is hit on every Damaging tick of
the swing. Drop the signal push and routing never sees the hit. Route from the ledger instead and
one hit re-fires on every remaining tick (the 13 m knockback of movement-sim task 83)."*

What is still true, and where it went: the ledger push left this header, because the ledger is
synced and its writer is the radial's `integrate` (radial G-07). "Drop the signal push" is G-11.
"Route from the ledger" was the old G-17 (G-11 here) until task 29 moved it to routing's branch 2, where the edit is
typed (`BrawlerHitRoutingSystem-guards.md` G-04; `RadialHitReport-guards.md` G-02 since og-brawler-feature-separation task A12b). The dedup key is G-10 and the cap is G-09.

The retirement record of that id, as `BrawlerHitDetectionSystem-guards.md` §R held it until og-brawler-feature-separation task A10b:

> ### G-07 — RETIRED by og-netcode-v2-field-defects task 27 (2026-09-26)
>
> **Was:** "Every accepted hit is recorded TWICE: the per-swing ledger AND the per-tick signal", on the
> `registerAttackHit` lambda. The lambda pushed to the radial's derived per-swing ledger and to
> `hitsThisTick`.
>
> **Why retired.** Its subject is gone. The derived ledger was deleted, and the per-swing record is the
> synced `State::hitTargets`, written by the radial's `integrate`. The lambda now records once. Its
> remaining prohibitions moved to new ids with a different subject: **G-17** (the lambda writes the
> per-tick signal only; "do not route from the ledger" moved on to `BrawlerHitRoutingSystem-guards.md`
> G-04 in task 29), **G-15** (the cap), **G-16** (the dedup key),
> and the radial's **G-07** (the ledger's writer). The shipped fence text and the rest of the entry are
> kept in `BrawlerHitDetectionSystem-rationale.md` §9. ⛔ The number 7 is spent.

**Re-homed (og-brawler-feature-separation task A10b, 2026-12-09).** Until A10b this section was `BrawlerHitDetectionSystem-rationale.md` §9, and the quoted record was that doc's §R entry for G-07; A10b deleted both docs with the old system. The section moved here because the lambda it describes, `registerAttackHit`, is in `RadialHitDetection.h`. Verbatim after an R0 check, except: the heading (9 → 7, and it names the old system), the guards document is named, and the old ids the section names are this file's ids now (G-17 is G-11, G-16 is G-10, G-15 is G-09, all in `RadialHitDetection-guards.md`). In the quoted record the ids are the old file's, as it stood.

---

## 8. The frame routing through `simFrame`

The guard-hit indicator (§3) is a circle-and-line intersection in the ground plane. It picks the
ground-plane coordinates of the weapon direction, the attacker and the opponent with
`simFrame::planar`, and builds the indicator with
`simFrame::compose(..., simFrame::height(hit.objectPosition))`. In the Z-up, centimetre frame they were routed in (the frame the simulation shipped in until og-sim-metres-yup tasks 17 and 19) those were
the replaced `(x, y)` picks and `(x, y, z)` build, bit for bit. The two sums
`attackerXY.x + t * weaponDirXY.x` and `attackerXY.y + t * weaponDirXY.y` are still written per
component, so they are the same float operations. The intersection uses only dot products in the
plane, so it gives the same point in either 2-D chart. On a slope (§3, og-ground-aligned-attacks task 7)
the same picks run on the three points carried into the swing frame by `surfaceFrame::tiltFromSurface`,
whose up is `simFrame::kUp`, and `surfaceFrame::tiltToSurface` carries the result back.

`currentDirection` (the root transform applied to `DAttackRadialSequence::defaultForward()`, which
returns `simFrame::kForward`) and the swing tangent (`swingTangentAt`, a cross product with the world
sequence axis, signed by the authored angular velocity) are frame-covariant formula code and need no
edit.

**Re-homed (og-brawler-feature-separation task A10b, 2026-12-09).** Until A10b this section was `BrawlerHitDetectionSystem-rationale.md` §10, an untagged section of the old system, which A10b deleted with its docs. It describes the guard-hit indicator in `RadialHitDetection.h` (§3 of this file, the same number as in the old doc). Verbatim after an R0 check: `simFrame::planar`, `simFrame::compose`, `surfaceFrame::tiltFromSurface`, `surfaceFrame::tiltToSurface` and `swingTangentAt` are as named. Correction: the heading's number (10 → 8).
