<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerProjectileSimulation.h` — guards

Every prohibition that governs a line of `BrawlerProjectileSimulation.h`. Each entry has an **opaque, stable id**; in
the header a single line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `BrawlerProjectileSimulation.h` disagree, the header is authoritative and this file is stale.** Fix
this file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to [§R,
Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** The narrative, the provenance and the facts that forbid no particular edit
are in `BrawlerProjectileSimulation-rationale.md`.

**Provenance.** og-brawler-feature-separation task G3b (2026-12-19), with the header's conversion. The census (§C) lists
every prohibition the pre-conversion header stated and where each went.

---

## G-01 — A slot's equality compares the wire fields only, never `bodyState`

**Tag site:** `BrawlerProjectileSimulation.h`, in `ProjectileSlot::operator==`, on its `return` statement.

**The prohibition, moved from the header.** Two comments, in their own words; the one change is the bracketed R0 note.

Equality compares ONLY the closed-form launch/end parameters — the transient `bodyState` is local scratch and excluded
by design.

(On `bodyState`:) Deliberately EXCLUDED from `SerializableFields` so it never hits the wire and never participates in
correction/similarity. [R0, G3b: it is out of the similarity this entry guards, but the rewind push,
`SimulationIntegrationExecutor::pushCorrectedBodyStatesAll`, does write it back onto the body.]

**The edit it forbids.** Adding `bodyState` (or any of its fields) to the comparison in the tagged statement.

**What breaks if the edit is made.** `State::isSimilarTo` folds `ProjectileSlot::operator==` over the slots, and that is
the slice's verdict in og-simulation's correction cache (`StateCorrectionCache`'s `predictionWasCorrect`, through the
composite's `compositeDetail::compareElement`, which takes a slice's own `isSimilarTo` over the field-wise one). The
authority never sends `bodyState`, so the state a correction carries has a `bodyState` the prediction's captured one
does not match: the verdict would report a misprediction on ticks where no wire field differs, and every such tick would
rewind and replay. (Read, not measured: G3b did not run the edit.)

**Score (§9.1):** addition on the tagged statement (the `return` runs to its `;`, so every operand line is covered) →
`yes`.

---

## G-02 — The indicator prune compares in signed arithmetic

**Tag site:** `BrawlerProjectileSimulation.h`, in `integrate`'s prune block, on
`auto isExpired = [nowTick, persistTicks](const ProjectileIndicator& e) {`.

**The prohibition, moved from the header.** The comment's words (T30), the clause the guard keeps:

Signed-difference compare so a resim cursor landing on an earlier tick than an entry's stamp does not underflow into a
spurious prune.

**The edit it forbids.** Computing the expiry test in unsigned arithmetic: `currentTick - e.tickStamp` as `uint32_t`,
whether by rewriting the lambda on the raw fields or by dropping the `int64_t` conversions of `nowTick` and of
`e.tickStamp`.

**What breaks if the edit is made.** When the tick `integrate` runs is earlier than an indicator's stamp (the comment's
case: a resim cursor landing on an earlier tick), `currentTick - tickStamp` wraps to about 4 × 10⁹ in unsigned
arithmetic, which is at least `indicatorPersistTicks`, so the marker is pruned at once instead of drawing for its
remaining ticks. No test replays below a stamp: the three persistence cases
(`BrawlerProjectile.HitIndicatorPersistsForPersistTicks` and its block and accumulate twins) only move forward, so the
edit stays green. (Read, not measured.)

**Score (§9.1):** one edit, two realizations (clause C). Rewriting the lambda is typed inside the tagged statement (the
lambda's braces belong to the expression statement): `yes`. Dropping the conversions types the `nowTick` declaration,
the code line just before the tag, together with the lambda's cast (both are needed: with either conversion left, the
difference is still signed): contiguous lines, one on the tagged statement, so `yes`. Both `yes`: the entry scores
`yes`.

---

## C. Census — every prohibition the pre-conversion header stated

Closed, so nobody reads a missing id as a deletion. "Measured" means G3b compiled the forbidden edit on a shadow copy of
the header (`probe.py`, in the task's workspace folder, with the `OGBrawlerTests` flags).

| # | prohibition (pre-conversion text) | disposition | shape |
|---|---|---|---|
| 1 | equality "excluded by design" of `bodyState`; `bodyState` "never participates in … similarity" | **G-01** | addition on the tagged statement |
| 2 | the prune's "Signed-difference compare" | **G-02** | one edit, two realizations (clause C): rewriting the lambda, in the tagged statement; dropping both `int64_t` conversions, one of them (the lambda's cast) in it |
| 3 | `bodyState` "Deliberately EXCLUDED from SerializableFields so it never hits the wire" (twice) | **test-held, at compile time**: `BrawlerProjectile.WireFootprint`'s `static_assert(slotSize == 33u)`, `ProjectileWireSize.TheProjectileSlicesAndWireSyncSize`, and `GroundAlignedProjectileBlockTest.cpp`'s five-field `static_assert`. Rationale §8.5, §20 | addition |
| 4 | R-T5: launch parameters "append-only once a slot is live"; "we only ever write spawnTick on a FREE slot" | **test-held**: `BrawlerProjectile.SpawnDroppedWhenPoolFull` (a full pool keeps every `spawnTick`). Rationale §8.1, §18.10 | deletion |
| 5 | "This is the ONLY place the default literal (3) is declared" (R-P1) | **lint-held**: the configurability lint's `projectilePoolSize` entry. Rationale §5.2 | addition elsewhere |
| 6 | the capacity "must be compile-time-stable"; a pool of another capacity | **compiler-held, measured**: `BrawlerProjectileHitDetection.h`'s `static_assert` on the capacity (`capacity_4_with_composition`, C2338). Rationale §3 | substitution |
| 7 | "0 < projectilePoolSize <= kMaxProjectilePoolSize" | a constraint on a configured value, not an edit to this header; the upper bound is clamped at run time. Rationale §3, §5.2 | — |
| 8 | `DerivedState`, `ProjectileIndicator`, `SlotDetection`: "NOT serialized", "never on the wire", "never serialized, never compared" | **compiler-held, measured**: C7602 at `SimulatableBrawlerTypes.h`'s `SimulationDerivedComposite` (`projectile_derived_serializable`). Rationale §11–§13 | addition |
| 9 | `RuntimeBindings` is the shared type: a field-identical copy "does not conform" | **compiler-held, measured**: C2607 ×3 (`projectile_bindings_copy`). Rationale §7 | substitution |
| 10 | `staticDataOf` is "A member TEMPLATE deliberately" | **compiler-held, measured**: C2039 (`projectile_staticdataof_nontemplate`). Rationale §16 | substitution |
| 11 | "No query adapter … integrate cannot query even by accident" | **compiler-held**: `IntegrationUtils` holds no query adapter. Rationale §14 | — |
| 12 | "This integrate stays the ONLY writer of the wire slot" | **compiler-held** for the pass: `brawlerProjectile::ProjectileShooter` holds the `State` through a pointer to const. Rationale §18.6 | — |
| 13 | the utils are "a named local: SimulationAllInput refuses a temporary" (A22) | **compiler-held**: the deleted constructors of `SimulationAllInput`, measured on the guard's identical call (C2280). Rationale §19 | substitution |
| 14 | "Drop `projectile` from this mask if pass-through semantics are preferred" | a permission, not a prohibition. Rationale §6.2 | — |
| 15 | advance the alive slots "BEFORE consuming the spawn request" | an ordering fact with no consequence named; rationale text, no tag. Rationale §18.4 | reorder |
| 16 | the `endReason` codes 2–4 are `SlotOutcome`'s values | **compiler-held**: the `static_assert` after `SlotOutcome` (unchanged). Rationale §12.1 | substitution |
| 17 | `detectedThisTick` "Written ONLY by brawlerHitDetection's projectile pass" | true today, held by nothing: rationale text, no tag. The pass is the only product writer (its reset and `detectionAt`, in `BrawlerProjectileHitDetection.h`); `reportHits` reads the array with `get` and `integrate` through a const reference. But `integrate` holds the whole `DerivedState` writable (`ownedDerived.edit<DerivedState>()`, for `hits` and `blocks`), so the write could be typed anywhere in it: there is no one site to tag. Rationale §13 | addition elsewhere |

**By shape:** 2 tagged (G-01, G-02). 8 compiler-held (4 measured by G3b on this header, 1 on the guard's identical
call). 2 test-held. 1 lint-held. 1 constraint on a configured value. 1 permission. 1 ordering fact and 1 only-writer
claim, rationale text with no tag.

**Tally (§9.1):** 2 entries, 2 `yes`, 0 uncertain, 0 no.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
