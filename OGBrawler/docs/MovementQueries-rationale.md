<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: brawlerMovement::kInputFlagHoldGuard -- a RETIRED token -- og-brawler-feature-separation task A19 deleted this re-export from this header; the prose records its history -->
<!-- lint-external-ref: BrawlerHitDetectionSystem.h -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's header, deleted when the two detection systems were listed; named in provenance and history. It must NOT resolve -->
# `MovementQueries.h` — rationale

Source: `OGBrawler/Movement/MovementQueries.h`. This file has no guards document: nothing in the header carries a `⛔` tag.

**Provenance.** og-brawler-feature-separation task A6 (2026-12-07), the movement queries. The design is that initiative's
roles addendum, §R4.2, in its workspace outside this repository.

## 1. What it is

The attack code, the hit systems, the guard seam and the composite read the movement through these names, in namespace
`brawlerMovement`, and do not name `brawlerMovementSimulation`. Each query is one line over the read its caller made
before A6, the same expression, so every caller gets the bits it got before (§2).

| name | replaces | caller |
|---|---|---|
| `brawlerMovement::positionOf(brawler)` | `brawler.getAllState().getState().get<brawlerMovementSimulation::State>().bodyState.position`, which `brawlerRadial::directionAwayFromAttacker` read twice until og-brawler-feature-separation task P5 (it now reads both positions through its handles' `deps`) | none since og-brawler-feature-separation task P5, which made the radial report read both positions through its handles (`RadialHitReport-rationale.md` §1); the radial report's away-from-attacker fallback until then (§4.1 there; routing's when A6 wrote this row) |
| `brawlerMovement::targetCapsuleOf(sd)` | `TargetCapsule{ sd.capsuleRadius, sd.capsuleHalfHeight }` in the per-character `brawlerHitDetection::detectRadialHits` | the radial detector, and the test helper `shippedCapsule()` in `BrawlerAttackBandTest.cpp` |
| `brawlerMovement::knockbackDwell(sd, knockbackSpeed, lockoutDuration)` | `glm::max(spec.lockoutDuration, spec.knockbackSpeed / launchDecel)` and the `OG_CHECK` on `launchDecel > 0` in `brawlerHitRouting::System::resolveHitReaction` | `resolveHitReaction` (§3) |
| `brawlerMovement::attackGroundOf(state, sd, bindings, query)` | the call `brawlerMovementSimulation::sampleAttackGround(state, sd, bindings, query)` in `SimulatableBrawler::integrate` | the ground sample's sub-simulation `brawlerGround::SubSimulation`, once per tick before the machine (`GroundSampleSubSimulation-rationale.md`); the composite until og-brawler-feature-separation task P3 (`BrawlerGroundFrame-rationale.md`) |
| `brawlerMovement::rootTransformOf(bindings, physics)` | `physics.getBodyTransform(characterBindings.capsuleBodyId)` in `dAttackMachineSimulation::launchHadouken` | the projectile's launch; declared in `MovementRootQuery.h` (§4) |
| `brawlerMovement::desiredPlanarVelocity` | a using-declaration of `brawlerMovementSimulation::desiredPlanarVelocity` | the movement's own free branch calls the original (§5) |

`brawlerMovement::TargetCapsule` holds `radius` and `halfHeight`, where `halfHeight` is the total half height including the
caps (the paragraph "The capsule" in `RadialHitDetection-rationale.md` §5). It was declared in `brawlerHitDetection` until
A6. A using-declaration of it then stayed in that namespace (in `BrawlerHitDetectionSystem.h` from A6 until
og-brawler-feature-separation task A10b deleted that header; A9 repeated it in the detector's header,
`RadialHitDetection.h`) for the five test files that spelled the old name. og-brawler-feature-separation task A24c
re-spelled them `brawlerMovement::TargetCapsule` and removed the declaration.

## 2. Bit-exact with what it replaced

* `positionOf`, `targetCapsuleOf` and `rootTransformOf` are reads: they return the value the caller read, through the
  same accessor. `positionOf` returns a reference, and both of routing's locals copy it as before.
* `knockbackDwell` evaluates the same `glm::max` of the same two floats, with the same division.
* `attackGroundOf` returns what `sampleAttackGround` returns for the same arguments.
* The goldens (`[GoldenTrace]`, exact), A0's byte oracle and call journal, A0's reference scenes and the Jolt fingerprint were
  equal before and after A6. `BrawlerAttackBandTest.cpp` reads the shipped capsule through `targetCapsuleOf`, so a wrong
  capsule from the query fails it.

## 3. `knockbackDwell` and its check

The `OG_CHECK` was the first statement of `resolveHitReaction`, so it ran for every reaction, a Stun included, before the
slice was written. `resolveHitReaction` now calls `knockbackDwell` as its first statement, for every reaction, keeps the
value in a local, and writes it only for a Knockback (a Stun's dwell is its lockout, as before). The check therefore still
runs on every reaction and in the same place. Computing the value for a Stun has no effect on the slice. The check's
message names the statement it replaced.

`HitRouting.KnockbackDwellIsTheLockoutWhenItOutlastsTheTravel` (og-brawler-tests) pins the `max`: without it the dwell is
the travel alone and the case fails.

## 4. Why `rootTransformOf` is declared in `MovementRootQuery.h`

`BrawlerMovementSimulation.h` includes `DAttackMachineSimulation.h`, because the movement reads the machine's State. The
machine calls `rootTransformOf`, so it cannot include this header: this header includes the movement simulation, and a
translation unit that reached the movement simulation first would then read this header's uses of the movement's types
before the movement had declared them. `MovementRootQuery.h` needs only the character bindings, so the machine
includes it, and this header includes it too, so every caller of the queries sees all of them.

`positionOf` is a function template over the brawler type for a related reason: `SimulatableBrawler.h` reaches this
header through `SimulatableBrawlerTypes.h` and `GroundSampleSubSimulation.h` (for `attackGroundOf`; until
og-brawler-feature-separation task P3 it included it directly), so this header cannot include `SimulatableBrawler.h` to
name the class. Its only
instantiation was `SimulatableBrawler`, until og-brawler-feature-separation task P5 removed its last caller (§1).

## 5. `desiredPlanarVelocity`

The function is `brawlerMovementSimulation::desiredPlanarVelocity` in `BrawlerMovementSimulation.h`. Its body is the
`switch (sd.model)` that sat in the free branch of the movement's `integrate` (step 3) until A6, moved without a change
to any statement. `integrate` calls it at the same place, with the same arguments, and assigns its result to the same
local. `BrawlerMovementSimulation-rationale.md` keeps the rule for adding a movement model. This header only re-exports
the name, so the attacks have one namespace to read.

## 6. The hold-guard bit

From A6 to og-brawler-feature-separation task A19 this header re-exported `kInputFlagHoldGuard` as
`brawlerMovement::kInputFlagHoldGuard`, for one user: the guard seam's `rootsCharacter`. Before A6 `GuardSeam.h` included
the whole movement simulation for that one constant; from A6 it included this header instead.

A19 moved the constant and its `static_assert` to `BrawlerSyncedPlayerInput.h`, the flags byte's own header, keeping the
name and the namespace `brawlerMovementSimulation` (`BrawlerSyncedPlayerInput-rationale.md` §9). `GuardSeam.h` reaches it
there and spells it `brawlerMovementSimulation::kInputFlagHoldGuard`, so nothing used the re-export any more, and A19
deleted it. The value did not change.
