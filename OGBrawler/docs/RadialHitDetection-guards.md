<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: impl/review_defect_9_rw1.md -- the task-9 Rework (1) review, in the og-netcode-v2-field-defects initiative workspace; that workspace is not part of this repository -->
<!-- lint-external-ref: BrawlerHitDetectionSystem.h -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's header, deleted when the two detection systems were listed; named in provenance and history. It must NOT resolve -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-guards.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's guards doc, deleted with it after every entry was re-homed; named where an entry says where it came from. It must NOT resolve -->
# `RadialHitDetection.h` — guards

Every prohibition for the melee detector: `detectRadialHits` at slice level and per character, and the capsule
band test it calls. Each entry has an **opaque, stable id**; in the header a single line `// ⛔G-nn` sits exactly
where the wrong edit would be typed.

**If this file and `RadialHitDetection.h` disagree, the header is authoritative and this file is stale.** Fix this
file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** Why melee detection is a system pass, and the derivations, live in
`RadialHitDetection-rationale.md`. The system that calls the detector has its own docs,
`RadialHitDetectionSystem-guards.md` (until task A10b, also the old system's, `BrawlerHitDetectionSystem-guards.md`).

**Provenance.** og-brawler-feature-separation task A9 (2026-12-07) moved the radial's hit detection out of
`BrawlerHitDetectionSystem.h` into this header verbatim, with its tags, which kept naming that header's docs. Task
A10a (2026-12-09) gave this header its own docs pair and re-homed those entries here verbatim, each after an R0 check
(the note at the end of each entry): G-01 was G-01, G-02 was G-02, G-03 was G-03, G-04 was G-04, G-05 was G-05, G-06 was G-06, G-07 was G-08, G-08 was G-13, G-09 was G-15, G-10 was G-16, G-11 was G-17, G-12 was G-19, G-13 was G-20; each old id was retired in `BrawlerHitDetectionSystem-guards.md`, which task A10b
(2026-12-09) deleted with the old system.
Fences quoted as `<!-- DAttackRadialSimulation.h lines A-B at b572456 -->` are the old `collisionCheck`'s comments,
carried verbatim from og-brawler `b572456`; their "above" and "below" describe that file, not this one. An entry's
bare id names an entry of this file; an id after a file name is that file's.

A **Score (§9.1)** line, and §9.1 elsewhere in an entry, cite §9.1 of the comment rule (tools/lint, "What earns a `yes`"), not a section of this file.

---

## G-01 — The swing gate is the sequence PAIR that `integrate` left, and it returns BEFORE anything asserts

**Tag site:** `RadialHitDetection.h`, on the `if (state.currenSequenceId == InvalidAttackSequenceId || initialConditions.activeAttackSequence == InvalidAttackSequenceId || state.currenSequenceId != initialConditions.activeAttackSequence || state.currenSequenceId >= staticData.getAttackSequences().size()) return;`
that opens the slice-level `detectRadialHits` (one statement over four lines), and the `OG_CHECK(state.attackTimer > 0.f, …)` beneath it.

**The prohibition.** Detection runs after the radial's `integrate` has returned (since task 20, in
`preIntegrate` of T+1, over the state `integrate(T)` left), so "was T a swing tick" must be read
off the state that `integrate` LEFT. In that state the radial's
`currenSequenceId` is valid if and only if `integrate` took its swing branch on T, which is
exactly the branch that used to call `collisionCheck`: the Hadouken sentinel, the two
`deactivate` exits and the idle pose all leave it `InvalidAttackSequenceId`. ⛔ Do not gate on
`activeAttackSequence` alone, and do not re-derive the answer from `attackTimer`: a swing's first
tick ends with `attackTimer == deltaSeconds`, and the sequence pair, not the timer, is the
semantic gate.

⛔ **Every condition is a `return`. Nothing is asserted until all of them have passed.** The
detector walks EVERY character in storage, and not every character in storage has been
integrated. A brawler that meets the detector before its first `integrate` still carries the
radial's default pair: State `currenSequenceId = 0`, InitialConditions
`activeAttackSequence = InvalidAttackSequenceId`. It reaches the detector in three ways:
* ⭐ **(task 20) every newly registered character, on its first tick.** The pass runs in
  `firePreIntegrate`, which precedes `integrateAll`, on a live tick and on a resim replay alike.
  This is the common path now, not a race;
* a client registers a pawn (the cache is created with NO slot) and the next physics frame opens
  with a resim. Every replayed tick is NoSlot for the new id, `integrateAll` skips it, and the
  systems executor still walks it;
* the game-thread registration tear: `storage.add` lands between two phases of one step, in any
  role.

⛔ Do not "fix" this by changing `dAttackRadialSimulation::State`'s default `currenSequenceId = 0`.
It is wire-visible initial state on both peers, so changing it is a separate decision, not part of
this guard.

**Verified 2026-09-23, from `dAttackRadialSimulation::integrate`.** The deactivate branch taken
when `attackTimer >= getDuration()` leaves the InitialConditions sequence VALID and sets the
State's to Invalid. A gate on the InitialConditions sequence would therefore detect once more on
every swing's deactivation tick, against the idle pose `deactivate` just wrote, which
`collisionCheck` never did.

**Verified 2026-09-24 (task 9 Rework (1)), the invariant behind the one remaining `OG_CHECK`.**
`integrate` ends in exactly one of these states:
* Hadouken sentinel → `currenSequenceId = Invalid`.
* InitialConditions Invalid, State active → `deactivate` → `attackTimer = 0`, `currenSequenceId = Invalid`.
* InitialConditions Invalid, State Invalid → the idle pose, still Invalid.
* `currenSequenceId != activeAttackSequence` → `setInitialConditions` (`attackTimer = 0`,
  `currenSequenceId = activeAttackSequence`), and the SAME call continues into one of the next two.
* The swing branch (`attackTimer < getDuration()`) → `attackTimer += deltaSeconds`, so
  `attackTimer >= deltaSeconds > 0`.
* `attackTimer >= getDuration()` → `deactivate` → Invalid.

So any pair that passes the gate after an `integrate` has `attackTimer > 0`, and the default pair
is stopped by the gate before the check. A correction restore writes an end-of-tick State and
InitialConditions, which is a state some `integrate` left, so it satisfies the same invariant.
The check is still live: a mid-swing pair with `attackTimer` forced to 0 fires it.

**Re-checked 2026-09-24 for task 20, the one new reading point.** At `preIntegrate(T+1)` the
detector reads the end-of-T pair, which is exactly what the post-integrate pass of T read: nothing
writes the radial `State` or `InitialConditions` between those two points (the systems write only
`DerivedState`; the physics step writes bodies; `captureBodyStatesAll` writes `bodyState`, not the
pair or the timer). The new case is the FIRST step of a replay, where the pair was not left by an
`integrate` in this process but restored by `prepareResimAll`. It still holds, for the reason the
task-9 Rework (1) review gave (`impl/review_defect_9_rw1.md` §2): the radial `InitialConditions` and
`State` are both wire slices of the same composite (`SimulatableBrawlerTypes.h`), restored together
from ONE authority tick; that tick's pair was left by the authority's `integrate`, so it obeys the
invariant; and `attackTimer` travels as raw float bytes (no quantisation, `SimulationSerialization.h`
Tier 3), so a restored `dt` cannot round to 0. A replay anchored on a tick where the authority had
not yet integrated the character carries the default pair, which the gate returns on. The restore
completes before `preIntegrate` of the first replayed step runs, so the detector never sees half
of it. Pinned before `integrate` by
`HitDetection.Behaviour.FreshCharacterMeetsTheDetectorBeforeItsFirstIntegrate` (live and resim).

**What breaks if the edit is made.**
* Gate on the InitialConditions sequence alone: an extra detection pass on each swing's last
  tick, against a weapon pose that is no longer the swing's. Nothing fails to compile and the
  existing hit tests mostly still pass, because their overlap schedules rarely reach the final tick.
* Gate on `currenSequenceId != InvalidAttackSequenceId` alone, or on that plus `attackTimer > 0`
  without the pair equality (task 20's spec step 1, superseded): the default `currenSequenceId = 0`
  is not Invalid, so the first form lets the default pair through and fires the
  `attackTimer > 0` check (a `checkf` in a UE Development build) on EVERY new character's first
  `preIntegrate`; the second returns on it but drops the pair equality, which is the semantic gate.
* Assert on the pair before the returns (the shape shipped in task 9): a **crash at join time**.
  The default pair fails `currenSequenceId == activeAttackSequence`, and `OG_CHECK` is a `checkf`
  in a UE Development build, so a client crashes when a pawn joins during a resim. Shipping
  compiles the check out and falls through to the return. Pinned by
  `HitDetection.Behaviour.NeverIntegratedBrawlerIsSkippedByTheDetector` (it goes RED with the
  checkf message) and `HitDetection.Behaviour.MidSwingBrawlerStillDetectsBehindTheGate` (the gate
  is not a no-op).

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-01. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The four-condition `return`, the `OG_CHECK` beneath it and every case the entry names is as written; the `OG_CHECK` message's "see G-01" still names this entry, whose number did not change. No sentence needed a correction.

---

## G-02 — The projection onto the swing plane uses the SIGNED axial distance

**Tag site:** `RadialHitDetection.h`, on `const float z = glm::dot(d, axis);` in `capsuleOverlapsAttackBand`
(since og-ground-aligned-attacks task 20; before it, on `const float signedDistanceAlongRotationAxis = glm::dot(...)` in
`detectRadialHits`).

**The fence, verbatim:**

<!-- DAttackRadialSimulation.h lines 527-538 at b572456 -->
```
		// [movement-sim task 33] SIGNED, AND IT MUST STAY SIGNED. This is hitDirection's
		// component ALONG the swing axis; subtracting it below is what projects the hit onto
		// the swing plane. This site used the ABSOLUTE value for that subtraction until task
		// 33, which is correct only for a hit ABOVE the plane -- for one BELOW it the axial
		// component is doubled AWAY from the plane instead of removed: (75, 0, -35) became
		// (75, 0, -70), not (75, 0, 0). hitDistance was therefore inflated for below-plane
		// hits only, and since it gates BOTH ends of the annulus the strike zone below the
		// plane was displaced INWARD -- the swing lost outward reach below the plane and
		// landed phantom hits inside the inner hole. A real behavioural fix, not hardening.
		// Pinned by DAttackRadialSwingPlaneTest.cpp
		// "DAttackRadial.MirroredHitsAreTheSameDistanceFromTheSwingAxis" (mirror-image hits
		// measured 75.0 above vs 102.5914 below before the fix; 75.0 / 75.0 after).
```

**Still pinned** by `DAttackRadial.MirroredHitsAreTheSameDistanceFromTheSwingAxis`, which since
task 9 drives this header's `detectRadialHits` after the radial's `integrate`.

⚠ **R0, og-ground-aligned-attacks task 20 (2026-11-03): the site moved.** The radius gate this fence
protects is no longer computed in `detectRadialHits`. `capsuleOverlapsAttackBand` measures each sample
point `q` of the target's capsule segment against the band, and its `z` is the signed axial distance
the fence asks for: `rho = glm::length(d - z * axis)` is the on-plane distance that gates both ends of
the annulus, so `z` is the line this edit would be typed on. The mirrored-hits case still pins it: it
now hands the detector a point capsule (radius 1e-6 m, no segment), so the band test reduces to the old
point test and the bisection still reads the on-plane distance (minus 1e-6 m). The signed dot that
stayed in `detectRadialHits` feeds only the centre's on-plane direction, and is G-12.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-02. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag sits on `const float z = glm::dot(d, axis);` in `capsuleOverlapsAttackBand`, and the mirrored-hits case still hands the detector a point capsule. Corrections: G-19 is G-12 here (the centre's signed dot).

---

## G-03 — `glm::abs`, never unqualified `abs`, and the magnitude feeds the half-thickness gate only

**Tag site:** `RadialHitDetection.h`, on `const float dZ = glm::max(glm::abs(z) - halfThickness, 0.f);` in
`capsuleOverlapsAttackBand` (since og-ground-aligned-attacks task 20; before it, on
`const float lengthAlongRotationAxis = glm::abs(...)` in `detectRadialHits`).

**The fence, verbatim:**

<!-- DAttackRadialSimulation.h lines 541-561 at b572456 -->
```
		// [movement-sim task 32] glm::abs, NOT unqualified abs. glm::dot returns a float
		// here, and an unqualified `abs` in a non-dependent expression binds at this
		// header's POINT OF DEFINITION -- so which overload wins is a property of the
		// include set, i.e. of the toolchain. og-brawler targets a Godot port and a Jolt
		// adapter where only C's `::abs(int)` may be in scope; under that overload this
		// line becomes `(float)abs((int)dot(...))` and throws away the FRACTION.
		// ⚠ This dot is a SIGNED DISTANCE in cm along the rotation axis, NOT a cosine:
		// hitDirection is a raw world-space delta, not a unit vector. Truncation therefore
		// bites at EVERY magnitude, not only inside (-1,1) -- 5.7 cm reads as 5 cm -- and the
		// value gates `< getHalfThickness()` below, so bodies the swing passes cleanly under
		// would start registering hits.
		// Task 32 measured that this was ALREADY binding the float overload on this
		// toolchain (MSVC 14.38), so the change is PORTABILITY HARDENING and not a
		// behaviour fix. glm::abs cannot resolve to an integer overload for a float.
		// Pinned by DAttackAbsQualificationTest.cpp
		// "DAttackAbs.RadialAxisDistanceKeepsItsFraction" (0 hits vs 1 under an int overload).
		// ⛔ [movement-sim task 33] The UNSIGNED magnitude, and it feeds the half-thickness
		// gate below and NOTHING else. A distance FROM a plane has no sign, so glm::abs is
		// correct there and was never the defect. Do not reuse this for the projection.
		// (Task 32's note above still describes this call; only the dot product it wraps
		// moved one declaration up, so the same operand reaches the same glm::abs.)
```

⚠ **R0, 2026-09-23.** "This header's POINT OF DEFINITION" now means `BrawlerHitDetectionSystem.h`,
whose include set is much richer than the radial header's (it includes `SimulatableBrawler.h`).
`DAttackAbsQualificationTest.cpp` says so at its include of this header. The prohibition is
unchanged and the qualified call makes the include set irrelevant.

⚠ **R0, og-ground-aligned-attacks task 20 (2026-11-03): the site moved.** `lengthAlongRotationAxis` is
gone. The half-thickness gate is now `dZ`, the distance from a sample point's `|z|` to the band's
half thickness, in `capsuleOverlapsAttackBand`, and the `glm::abs` moved with it. "The half-thickness
gate below" is now that line, and its magnitude still feeds nothing else: the projection uses the signed
`z` (G-02). `DAttackAbs.RadialAxisDistanceKeepsItsFraction` and
`DAttackRadial.SwingPlaneHalfThicknessGateStaysUnsigned` still pin it: both now hand the detector a
point capsule (radius 1e-6 m, no segment), so their millimetre margins are unchanged.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-03. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The note dated 2026-09-23 is history and is kept as written: since og-brawler-feature-separation task A9 the point of definition is this header, `RadialHitDetection.h`, which also includes `SimulatableBrawler.h`, so its include set is still the richer one, and `DAttackAbsQualificationTest.cpp` still includes `BrawlerHitDetectionSystem.h`, which includes this header. The prohibition is unchanged. No sentence needed a correction.

**R0 (og-brawler-feature-separation task A10b, 2026-12-09).** A10b deleted `BrawlerHitDetectionSystem.h`, and `DAttackAbsQualificationTest.cpp` now includes this header directly; its comment at that include names `brawlerHitDetection::detectRadialHits` and says this header includes `SimulatableBrawler.h`, which it does. So both notes above are true of this header: the point of definition is `RadialHitDetection.h`, its include set is the richer one, and the prohibition is unchanged.

---

## G-04 — The swing timer is the PRE-advance timer: `attackTimer - deltaSeconds`

**Tag site:** `RadialHitDetection.h`, on `const float swingTimer = state.attackTimer - deltaSeconds;`.

**The prohibition.** ⛔ Do not sample the sequence at `state.attackTimer`. `collisionCheck` ran
inside `integrate` BEFORE `state.attackTimer = state.attackTimer + deltaSeconds`; the detector
runs after it. The pose it tests was produced at the pre-advance timer, so that is the timer the
authored angular velocity must be read at.

**Task 20.** The detector now runs in `preIntegrate(T+1)`, so `deltaSeconds` is T+1's step. The
subtraction recovers T's pre-advance timer only because the step is fixed (the same
`SimulationTimeStep` delta on every tick of a session); a variable step would need T's own delta.

**What breaks if the edit is made.** The swing tangent's sign is read one tick into the future.
It flips wherever the authored angular velocity changes sign between two consecutive ticks, which
throws the target the wrong way on that tick.

**Measured, and what was not.** `DAttackRadial.SwingTangentFollowsTheSwingDirection` compares the
tangent's sign against `getAngularVelocity` sampled at the timer read BEFORE `integrate`, and
passes through this detector. ⚠ The subtraction can differ from the pre-advance value by float
rounding. Only the SIGN of the result is read, so that matters only at an exact zero crossing of
the authored angular velocity. That was not surveyed across the shipped sequences.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-04. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag site and the named case are as written; the step is still fixed per session. No sentence needed a correction.

---

## G-05 — Sign the tangent with the AUTHORED angular velocity, never the captured one

**Tag site:** `RadialHitDetection.h`, on `const float authoredAngularVelocity = activeAttackSequence.getAngularVelocity(swingTimer);`.

**The fence, verbatim:**

<!-- DAttackRadialSimulation.h lines 606-625 at b572456 -->
```
	// [movement-sim task 83] THE SWING TANGENT AT A HIT -- the direction the weapon is travelling
	// through the hit point, which is the direction the hit throws its target.
	//
	// cross(axis, r) is the direction of INCREASING angle: glm::rotate is right-handed and this
	// sim drives the weapon with setBodyAngularVelocity(axis * w) / addBodyTorque(axis * a * I),
	// so +w carries a radial vector r toward cross(axis, r). Signing that by the sequence's
	// angular velocity turns "the tangent" into "the direction of travel" -- the opposite sign
	// would throw the target INTO the weapon. Sequence 0 runs -pi/2 -> +3pi/8 (w > 0) and
	// sequence 1 mirrors it (w < 0), so left and right throws mirror without a second rule.
	//
	// AUTHORED w, NEVER the captured body angularVelocity. The captured value is produced by the
	// engine's own integration, so it differs between peers and between a live tick and its
	// replay; the table value is identical everywhere. A gameplay decision must not read an
	// engine number.
	//
	// Recomputed here from whichever query hit is actually pushed, rather than carried down from
	// the loop above: the body-only branch and the guard branch below push DIFFERENT hits, and a
	// tangent belonging to a different shape than the recorded position would be a silent lie.
	// The projection is the same one the annulus test uses, so the tangent is taken at the
	// target's own hit radius -- the direction the swing actually touched it.
```

⚠ **R0, 2026-09-23.** "the sequence's angular velocity" is now sampled at `swingTimer`, not at
`state.attackTimer`. See G-04 for why the two differ once `integrate` has advanced the timer.

⚠ **R0, og-sim-metres-yup task 26 (2026-10-26).** "Sequence 0 runs -pi/2 -> +3pi/8 (w > 0)" was
chart P. Task 26 negated every authored angle: sequence 0 now runs +π/2 → −3π/8 (w < 0) and
sequence 1 mirrors it (w > 0). The sequence axis, `simFrame::kTurnAxis`, became `+Y` with it, so
`cross(axis, r)` and `w` both changed sign and the direction of travel did not:
`DAttackRadial.SwingTangentFollowsTheSwingDirection` checks the same world tangents as before.

⚠ **R0, og-ground-aligned-attacks task 20 (2026-11-03).** "The annulus test" is now
`capsuleOverlapsAttackBand`, which tests the target's capsule segment, not the hit point. The tangent
is still taken from the hit's own `objectPosition` (the capsule centre), projected the way the report
loop projects it for the segment pick (G-12), so it is the direction of travel at the centre's radius,
which since task 20 may lie inside the inner radius or beyond the outer one.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-05. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag site is as written. Corrections: G-19 is G-12 here.

---

## G-06 — A hit on the rotation axis gets the ZERO tangent, never `normalize()`'s NaN

**Tag site:** `RadialHitDetection.h`, on the `if (glm::dot(onPlane, onPlane) <= 0.f)` early return inside `swingTangentAt`.

**The fence, verbatim:**

<!-- DAttackRadialSimulation.h lines 633-635 at b572456 -->
```
		// A hit sitting exactly on the rotation axis has no tangent. Return the zero vector
		// rather than normalize()'s NaN; hit routing reads that as degenerate and falls back to
		// the away-from-attacker direction.
```

**What breaks if the edit is made.** `DAttackHit::swingTangent`'s declaration promises the field
is never a NaN, and its one reader (routing branch 2; `brawlerRadial::reportHits` since og-brawler-feature-separation task A12b)
relies on that promise.

⚠ **R0, og-ground-aligned-attacks task 20 (2026-11-03).** The report loop now skips every hit whose
centre has no on-plane direction (G-13), and its projection is the same expression as this lambda's on
the same `objectPosition`, so a registered hit no longer reaches this branch [derived from the two
expressions; not run]. The branch stays as the tangent's own defence: it is the only guard here if
the loop's gate or projection ever changes.

⚠ **R0, 2026-09-23, read from `BrawlerHitRoutingSystem.h`.** Routing would survive a NaN today,
because of how its comparison is written, and the fence is what keeps that comparison's direction
from mattering. The note describes routing's code, so task 29 moved it, verbatim, to
`BrawlerHitRoutingSystem-rationale.md` §4.3 (og-brawler-feature-separation task A12b moved it on to
`HitDirection-rationale.md` §3).

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-06. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The early return inside `swingTangentAt` and the report loop's zero gate (G-13 here) are as written. Corrections: G-20 is G-13 here.

---

## G-07 — The `break` after a guard block is preserved AS-IS

**Tag site:** `RadialHitDetection.h`, on the `break;` that follows the guard-block push.

**The prohibition.** ⛔ Do not delete it and do not turn it into a `continue`. A blocked swing
stops evaluating EVERY remaining actor for that attacker on that tick, including actors the swing
would otherwise have hit. That is a quirk, and task 9 preserves it on purpose (its AC: "preserved
as-is and named in the notes"): a move that also changed behaviour could not be verified as a
move.

**What breaks if the edit is made.** Multi-target swings change outcome on the tick one target
blocks. The two actors' order in the overlap report then decides which of them the swing still
hits, and nothing in this header makes that order deterministic across peers. Retiring the quirk
needs its own ruling and its own test.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-08. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. "Nothing in this header" now reads as `RadialHitDetection.h`, and it still holds: the report's order is the query adapter's. No sentence needed a correction.

---

## G-08 — The detector clears its own per-tick outputs FIRST, before any return

**Tag site:** `RadialHitDetection.h`, on the three clears (`hitsThisTick`,
`guardBlockedThisTick`, `guardHits`) that open the slice-level `detectRadialHits`, above G-01.

**The prohibition.** ⛔ Do not move these below G-01 or any other `return`, and do not delete them
on the ground that the radial's `integrate` already clears two of them
(`DAttackRadialSimulation-guards.md` G-04, G-05). Every pass must publish exactly what it detected
for its character, and nothing left from an earlier pass.

**Why the detector must own them (task 20, 2026-09-24).** The pass runs in `preIntegrate(T+1)` and
the signals must live from there to the next pass:
* `guardHits` is what the visualization draws (the blue guard-hit sphere). The snapshot
  (`updateVisualizationAll`) is taken after T+1's physics step. A guard block makes the machine go
  `GuardFlinch` on T+1, and the radial's `deactivate` on T+1 used to clear `guardHits`, so after
  the move the sphere would have been erased before any snapshot saw it. `deactivate` no longer
  clears it; this clear is its only one.
* A character the replay does not integrate (the resim NoSlot row, task 9 behaviour review F9)
  never runs the radial's top-of-`integrate` clears, so its `hitsThisTick` from the previous pass
  would be routed a second time.
  ⚠ **R0, task 27 (user ruling 2026-09-26).** Since the ledger is synced and recorded only by
  `integrate`, a mid-swing NoSlot attacker RE-DETECTS its target on the next pass and routes it
  again anyway (`DAttackRadialSimulation-rationale.md` §4.4). What this clear still guarantees is
  ONE entry per pass instead of the stale one plus the new one.

**What breaks if the edit is made.** Both measured by poison (task 20): with the three clears
removed, `HitDetection.Behaviour.TheDetectorOwnsThePerTickSignalsItWrites` fails both sections —
`guardHits` stays 1 forever, and the un-integrated attacker's hit reaches the target's slice again
(`wasHit=1`). Re-measured after task 27, where the second section is re-pinned: `guardHits` 1, and
`hitsThisTick` holds 2 entries instead of 1. With `deactivate` still clearing `guardHits`, its first section fails instead
(`guardHits after integrate(T+1)=0`). The whole `[@og]` suite was green without the clears before
that case was written.

**The projectile outcome follows the same rule (task 17, 2026-09-24).** The projectile pass writes
each shooter's `brawlerProjectileSimulation::DerivedState::detectedThisTick`, and it resets every
shooter's entries before it queries anything. That reset has its own site and id in the other
header: `BrawlerProjectileHitDetection-guards.md` G-01 (it is a separate statement in a separate
file, so it cannot share this tag).

**R4's write-first rule (og-brawler-feature-separation task P5).** Since P5 `brawlerRadial::HitDetectionSystem`'s pre
hook declares this slice, `dAttackRadialSimulation::DerivedState&`, in its `ExternalDerived`: a write into a slice the
radial sub-simulation owns. og-simulation's timeline accepts that write only from a pre hook, because there it comes
before the owner integrates (its rule R4). The timeline orders the write; it does not check that the write replaces
what an earlier pass left. These clears are that half of the rule: each pass's write is the slice's whole per-tick
content. Re-measured by P5 (the three clears removed, `OGBrawlerTests` rebuilt, `[@og]` run, restored
byte-identical): 2 cases fail (3 assertions), `HitDetection.Behaviour.TheDetectorOwnsThePerTickSignalsItWrites` and
`DAttack.SameTickPrecedence.EveryReportIsEmptyAfterThePass`.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-13. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The three clears still open the slice-level `detectRadialHits`, above G-01; the projectile reset is still `BrawlerProjectileHitDetection-guards.md` G-01. No sentence needed a correction.

---

## G-09 — The cap reads the SYNCED ledger, and the pass stops at three

**Tag site:** `RadialHitDetection.h`, on `if (recordedTargets >= kMaxHitTargetsPerSwing) return;`
(og-netcode-v2-field-defects task 27).

**The prohibition.** The swing's hit count is the number of non-`None` entries in the radial's
synced `State::hitTargets`, read off the `State` that `integrate` left (the same read point as the
G-01 pair). Do not count anything derived instead: not `hitsThisTick`, not `guardHits`, and not a
per-character container kept in this system. A derived count is not restored by a correction or
adopted from the authority, which is the defect task 27 removed. Do not relax the comparison to `>`
and do not raise it: the cap is **exactly at most `kMaxHitTargetsPerSwing` (3) per swing, including
within one pass** (user ruling R3). The pass loop's `recordedTargets + hitsThisTick.size() >= kMaxHitTargetsPerSwing`
`break` is the in-pass half of the same rule.

**What breaks if the edit is made.** A wider cap, or dropping the in-pass `break`, makes the fourth
target of `HitDedup.ASwingHitsAtMostThreeDistinctTargets` register. Without the in-pass `break`, the
radial's `recordHitTargets` `OG_CHECK` ("more hits than the ledger holds") aborts on the
four-in-one-pass section (measured, task 27). A derived count brings back the replay and adoption
misses that `…BodyHitTickFlinchesTheTarget` ("frontier mid-swing") and
`HitDedup.AdoptingAnIdleAttackerMidSwingLetsTheNextSwingHit` pin.

**Score (§9.1):** substitution on the tagged comparison → `yes`. The in-pass `break` is a separate
statement, not covered (clause B). It is held by the test and the `OG_CHECK`, not by this tag.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-15. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag site, the in-pass `break` and the `recordHitTargets` message are as written. No sentence needed a correction.

---

## G-10 — Dedup is by the peer-stable `SimCharacterId`, and an unresolved root is not a character

**Tag site:** `RadialHitDetection.h`, on
`if (targetId == SimCharacterId::None || isRecorded(targetId)) continue;` in the report loop.

**The prohibition.** Skip a report hit whose root resolves to a target already in `hitTargets`, and
skip one whose root resolves to no registered character. ⛔ Do not dedup by `rootBodyId` (a
per-process engine handle; it is the pre-task-27 key), and do not register a hit with
`targetId == None`. Routing cannot deliver it (routing's own map has no entry for it), and the
radial's `recordHitTargets` `OG_CHECK`s that every recorded id is real.

**Behaviour change, recorded (task 27).** Before task 27 a hit on a body that was not a registered
character's capsule was still registered: it went into the derived ledger (using up a cap slot) and
into `hitsThisTick`, and routing then dropped it. It is now skipped here. Routing never delivered
it, so a target sees no difference, but it no longer consumes one of the swing's three slots.

**What breaks if the edit is made.** Dedup by `rootBodyId` against a ledger of ids compares
unrelated numbers, so the same target would be registered on every Damaging tick, and the radial's
duplicate check would abort (derived, not run). Letting `None` through aborts on the radial's
`None` check (derived, not run).

**Score (§9.1):** substitution on the tagged condition → `yes`.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-16. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag site and the radial's two `recordHitTargets` checks are as written. No sentence needed a correction.

---

## G-11 — `registerAttackHit` writes the per-tick signal ONLY

**Tag site:** `RadialHitDetection.h`, on the `registerAttackHit` lambda (task 27; it replaces
the old system's retired G-07 at the same site, whose record is `RadialHitDetection-rationale.md` §7).

**The prohibition.** The lambda pushes to `hitsThisTick` and nothing else. ⛔ Do not add a write to
the radial's `State::hitTargets` here, or to any other ledger. A system never writes wire state.
The ledger's only writer is the radial's own `integrate` (`DAttackRadialSimulation-guards.md` G-07),
which records `hitsThisTick[].targetId` on the attacker's next integrate.

⚠ **Moved by task 29.** This entry also said "⛔ Do not route from the ledger either". That edit is
typed in routing's branch 2, not at this tag (§9.1 `no (elsewhere)`), so it is now
`BrawlerHitRoutingSystem-guards.md` G-04, at the loop it forbids (`RadialHitReport-guards.md` G-02 since
og-brawler-feature-separation task A12b, with the loop). This id keeps its own edit.

**What breaks if the edit is made.** A second writer here would record the target a tick early and
twice. The radial's `recordHitTargets` would then `OG_CHECK` on the duplicate ("the detector
registered a target the ledger already holds"; derived, not run). It would also change the NoSlot behaviour the user
ruled on (`DAttackRadialSimulation-rationale.md` §4.4): an attacker the step does not integrate
would record its hits.

**Score (§9.1):** addition on the tagged statement → `yes`.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-17. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The lambda still pushes to `hitsThisTick` only, and the duplicate check's message ("the detector registered a target the ledger already holds") is in `recordHitTargets` as quoted. Corrections: the retired G-07 it replaced is named with its file, `BrawlerHitDetectionSystem-guards.md`, where it stays retired.

---

## G-12 — The centre's on-plane direction is projected with the SIGNED axial distance too

**Tag site:** `RadialHitDetection.h`, on `const float signedDistanceAlongRotationAxis = glm::dot(...)` in
`detectRadialHits` (og-ground-aligned-attacks task 20; this was G-02's site until then).

**The prohibition.** `hitDirectionOnRotationPlane` removes the centre's axial component with the
signed dot. ⛔ Do not take `glm::abs` of it, and do not reuse a magnitude from the band test here. The
same mistake G-02 records for the radius gate applies to the direction: for a centre below the swing
plane, `hitDirection - |z| * axis` doubles the axial component instead of removing it.

**What breaks if the edit is made.** The direction keeps an axial part for every centre below the
plane. `glm::normalize` then gives a vector out of the swing plane, `getAttackSegment` reads a skewed
angle, and a below-plane target can be matched to the wrong segment: missed while the swing is over
it, or hit by a segment that has not reached it. The band test itself is unaffected (it has its own
signed `z`, G-02) [derived; not run].

⚠ **Not pinned by a test since task 20.** The tests that pinned the signed projection
(`DAttackRadial.MirroredHitsAreTheSameDistanceFromTheSwingAxis` and its neighbours) use a sequence
whose one segment spans more than a full turn, so every direction picks the same segment and this
line cannot change their outcome. They pin G-02.

**Score (§9.1):** substitution on the tagged token → `yes`.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-19. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag site is as written; G-02 is still G-02 here. No sentence needed a correction.

---

## G-13 — A centre with no on-plane direction is NOT a hit

**Tag site:** `RadialHitDetection.h`, on `if (glm::dot(hitDirectionOnRotationPlane, hitDirectionOnRotationPlane) <= 0.f) continue;`
in `detectRadialHits`, after the band test and before `glm::normalize`.

**The prohibition.** A report hit whose centre lies on the swing axis is skipped. ⛔ Do not remove the
gate, do not move it after the `glm::normalize`, and do not replace it with a fallback direction.
The segment pick needs a direction in the swing plane, and a centre on the axis has none, so there
is no segment it can belong to.

**Why it is reachable now.** Until og-ground-aligned-attacks task 20 the gate was the point test's
`hitDistance > innerRadius`, which kept every registered centre at least 0.9 m off the axis. The
capsule test admits a capsule whose segment overlaps the band while its centre sits on the axis. With
the shipped values (inner radius 0.9 m, half thickness 0.35 m, capsule radius 0.42 m, segment half
length h = 0.54 m) that needs the overhead's horizontal axis. A sample `s` above or below a centre on
the axis is `|s| sin θ` from it, for an axis θ from vertical:
- a vertical axis (θ = 0) keeps every sample on it, 0.9 m inside the inner radius;
- a side swing on the 30° slope (θ = 30°) reaches 0.27 m from it, 0.63 m from the band;
- the overhead (θ = 90°) reaches 0.54 m, 0.36 m from the band, which is less than 0.42 m. Its centre's
  axial distance must then be under 0.35 + sqrt(0.42² − 0.36²) = 0.566 m, so the target overlaps the
  attacker's own body. The case is degenerate, but reachable.

**What breaks if the edit is made.** `glm::normalize` of the zero vector is a NaN direction, which
`getAttackSegment` reads as an angle. Pinned by `BrawlerAttackBand: a centre on the swing axis is no
hit and makes no NaN` in `BrawlerAttackBandTest.cpp`: an overhead swing with the target's centre on
its axis, whose capsule the band test admits. Measured by poison (task 20, the gate deleted, the test
target rebuilt and run, restored): the NaN direction matched the swing's current segment, so the
detector registered the hit on all 10 arms (5 points along the axis, guard down and up: `1 == 0`, and
with the guard up it was not blocked either). The hit's tangent stayed finite only because
`swingTangentAt` returns zero for the same centre (G-06).

**Score (§9.1):** deletion of the tagged statement → `yes`.

**Re-homed (og-brawler-feature-separation task A10a, 2026-12-09).** Until A10a this entry was `BrawlerHitDetectionSystem-guards.md` G-20. og-brawler-feature-separation task A9 moved its tagged statement into this header verbatim; A10a moved the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag site and the named case in `BrawlerAttackBandTest.cpp` are as written; G-06 is still G-06 here. No sentence needed a correction.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
