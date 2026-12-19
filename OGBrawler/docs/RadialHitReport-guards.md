<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `RadialHitReport.h` — guards

<!-- lint-external-ref: brawlerRadial::flagGuardBlockedAttackers -- deleted by og-brawler-feature-separation task A12b, which split branch 5 into the report and routing's flag write; kept in the history of the re-homing. It must NOT resolve -->

Every prohibition for the radial's hit report: `brawlerRadial::reportHits` and the direction helpers it calls. Each
entry has an **opaque, stable id**; in the header a single line `// ⛔G-nn` sits exactly where the wrong edit would be
typed.

**If this file and `RadialHitReport.h` disagree, the header is authoritative and this file is stale.** Fix this file;
do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** What the header holds and why is in `RadialHitReport-rationale.md`.
"Branch N" is the hit routing system's old numbering, which that document's §1 maps onto this header.

**Provenance.** og-brawler-feature-separation task A11 (2026-12-07) moved the melee half of hit routing (branches 2
and 5, and the direction helpers) out of `BrawlerHitRoutingSystem.h` into this header verbatim, with its tags, which
still named the routing system's guards. Task A12b (2026-12-09) made the routing function the report function
`brawlerRadial::reportHits`, gave this header its own docs pair and re-homed the four entries here after an R0 check
(the note at the end of each): G-01 was `BrawlerHitRoutingSystem-guards.md` G-08, G-02 was its G-04, G-03 its G-05,
and G-04 is the first half of its G-07 (the second half is that file's G-11). Quoted fence text is the shipped bytes
of the routing header as committed at og-brawler `967a958` (md5 `db7ce95d…`), cited as
`<!-- pristine lines A-B -->` (that header's lines); the archive is `RadialHitReport-rationale.md` §A.

**Not here, because a check holds it:** branch 2's literal substitution of the ledger for the per-tick signal does not
compile (rationale §2), but a rewrite would, so G-02 stands; the empty-aim fallback axis in `attackerAimRotation` is
held by a `static_assert` on its bits (og-sim-metres-yup task 26, rationale §4.4).

A **Score (§9.1)** line cites §9.1 of the comment rule (tools/lint, "What earns a `yes`"), not a section of this file.

---

## G-01 — The 3-D direction falls back on the tangent's GROUND-PLANE length, never its 3-D length

**Tag site:** `RadialHitReport.h`, on the `return glm::dot(xy, xy) > 0.f ? glm::normalize(swingTangent) : simFrame::compose(…)`
statement in `meleeDirectionWorld` (og-ground-aligned-attacks task 9, design §3.6).

**The prohibition.** ⛔ Key the fallback on `xy = simFrame::planar(swingTangent)`, the same test
`normalisedXY` makes for `hitDirectionXY` (G-03), and fall back to `simFrame::compose(directionAwayFromAttacker(…), 0.f)`.
Do not test the tangent's 3-D length, and do not normalise the tangent unconditionally: a tangent
with no ground-plane projection is exactly the case where `hitDirectionXY` already fell back.

**What breaks if the edit is made.** A vertical tangent (a horizontal-axis swing, G-03's case) writes
a vertical `hitDirectionWorld` while `hitDirectionXY` holds the away-from-attacker fallback: the two
directions of one hit disagree, and once the movement writes `hitDirectionWorld` times the speed into
the velocity (og-ground-aligned-attacks task 9b), the target is launched straight up instead of pushed away. A zero tangent is caught either
way; the planar test also keeps a NaN tangent on the fallback, as `normalisedXY` does (`HitDirection-rationale.md` §3).
Not reachable with the shipped table: rows 0-3 swing in the attacker's ground plane, so on flat ground
their tangent is horizontal (G-03's R0) and on a 30° plane its ground-plane length is at least cos 30° of its length.
Measured by poison (task 9, the test changed to `glm::dot(swingTangent, swingTangent) > 0.f`):
`GroundAlignedHitRouting.MeleeTangentWithNoGroundProjectionWritesTheHorizontalFallback` goes RED,
`sameBits(slice.hitDirectionWorld, simFrame::compose(xy, 0.f))` false and
`simFrame::height(slice.hitDirectionWorld) == 0.f` with expansion `1.0f == 0.0f`.

**Score (§9.1):** substitution on the tagged statement → `yes`.

**Re-homed (og-brawler-feature-separation task A12b, 2026-12-09).** Until A12b this entry was
`BrawlerHitRoutingSystem-guards.md` G-08. A11 moved its tagged statement into this header; A12b moved the entry here
verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree.
The tag site, `simFrame::planar`, the fallback and the named case are as written; the case now reaches this function
through the report (its rig calls `brawlerRadial::reportHits` before routing since A12b) and still passes.
Corrections: the guard ids (G-05 is G-03 here), and the NaN note's home (routing rationale §4.3 then, now
`HitDirection-rationale.md` §3, beside `normalisedXY`).

---

## G-02 — Branch 2 routes the per-TICK signal, never the per-SWING ledger

**Tag site:** `RadialHitReport.h`, on `for (const auto& hit : radialDerived.getHitsThisTick())`,
branch 2.

**The fence, verbatim:**

<!-- pristine lines 177-190 -->
```
            // ⭐⭐ [movement-sim task 83] hitsThisTick, NOT THE PER-SWING LEDGER, AND
            //    THE DIFFERENCE IS THE WHOLE OF THE USER'S 12 METRES. The ledger (a
            //    derived vector then; the synced State::hitTargets of target ids since
            //    og-netcode-v2-field-defects task 27) accumulates for the whole swing
            //    and is cleared only in deactivate(). Iterating it here meant
            //    ONE hit re-fired on EVERY remaining tick of the swing — the target's
            //    velocity was re-assigned at full launch speed with no decay for the
            //    ~0.4 s the swing had left (8.0 m of constant travel, then 5.17 m of
            //    decay = 13.2 m against an authored 5 m), the lockout timer restarted
            //    every tick, a stun re-entered every tick, and the direction was
            //    re-resolved from positions that had MOVED, so the throw curved.
            //    ⛔ The bug was not that the container was wrong; it was that the
            //    per-SWING container was being read as a per-TICK signal. Both still
            //    exist and both are still needed.
```

**The prohibition.** ⛔ Route from `hitsThisTick` only. Do not iterate the radial's per-swing ledger
(`dAttackRadialSimulation::State::hitTargets`, synced since og-netcode-v2-field-defects task 27),
and do not iterate anything else that accumulates over a swing. The ledger is the detector's dedup
record; the per-tick signal is the only thing that says a hit landed THIS pass.

**What breaks if the edit is made.** One hit re-fires on every remaining tick of the swing: movement-sim
task 83's 13 m throw against an authored 5 m, a lockout restarted every tick and a stun re-entered
every tick. `HitRouting.RadialHitFiresOnceAcrossTheSwing` is the end-to-end pin. ⚠ Measured by
compiling (rationale §2): the literal substitution does not compile, because a ledger entry is a
`SimCharacterId` and has no `hitRootBodyId` (C2228). A rewrite that resolves the id to a character
would compile, which is why this entry stands.

**Moved here by task 29.** The same edit ("do not route from the ledger") was a clause of
the old hit detection system's guard G-17 (`RadialHitDetection-guards.md` G-11 since og-brawler-feature-separation
task A10a), tagged on the detector's `registerAttackHit`. That is a
line in another file from where the edit is typed (§9.1 `no (elsewhere)`), so the clause moved to
this site and G-17 keeps its own edit.

**Score (§9.1):** substitution on the tagged range expression → `yes`.

**Re-homed (og-brawler-feature-separation task A12b, 2026-12-09).** Until A12b this entry was
`BrawlerHitRoutingSystem-guards.md` G-04. A11 moved its tagged loop into this header; A12b moved the entry here
verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree.
The tag site, the ledger's type and member, the C2228 measurement and the named case are as written. "Route" reads
"report" since A12b: the loop builds the events routing applies (one per hit), and routing applies each once, in the
same pass. A ledger walked here would report every recorded target on every tick, and routing would apply each one.
Corrections: "rationale §2" is this header's rationale, where the measurement row moved.

---

## G-03 — The knockback direction is the swing tangent WITH the away-from-attacker fallback

**Tag site:** `RadialHitReport.h`, on the `reported.events.push_back(brawlerAttack::HitEvent{…})` statement in
`reportHits`, branch 2, whose third member is `normalisedXY(hit.swingTangent, directionAwayFromAttacker(attacker, *target))`.

**The fence, verbatim:**

<!-- pristine lines 226-236 -->
```
                    // ⭐ [movement-sim task 83] THE DIRECTION IS THE SWING TANGENT — the way
                    // the weapon was travelling through the hit, which is the user's "orthogonal
                    // to the weapon at the moment of the hit". It is computed at the push site,
                    // where the projection onto the swing plane and the sequence's authored
                    // angular velocity are both already in hand; nothing here re-derives it.
                    // ⛔ The away-from-attacker rule task 27 shipped is now the FALLBACK, and it
                    // is still load-bearing: a swing whose axis is horizontal has a VERTICAL
                    // tangent whose XY projection is degenerate, and normalisedXY would otherwise
                    // hand a NaN straight into a velocity that never leaves the body. Both
                    // arguments are evaluated, which costs two wire reads and buys a rule that
                    // cannot be reached with a half-initialised fallback.
```

**The prohibition.** ⛔ Keep `directionAwayFromAttacker` as `normalisedXY`'s fallback. Do not
normalise the tangent directly, and do not drop the fallback because the detector already returns
a zero tangent for a degenerate hit (`RadialHitDetection-guards.md` G-06): a zero ground-plane
projection is exactly the case the fallback exists for.

**What breaks if the edit is made.** A tangent whose ground-plane projection is zero (or NaN) normalises to
NaN. That NaN becomes the slice's `hitDirectionXY`, which the Legacy movement law multiplied into the
knockback velocity until og-ground-aligned-attacks task 37 deleted that law; today the golden trace's
`hit.inboundDirection` field and the routing tests read it. ⚠ **R0, task 29: not reachable with the shipped table.** The tangent's
ground-plane projection is degenerate only for a swing whose world axis is not vertical. Sequences 0-3, the
Knockback rows, rotate about the turn axis, and the machine's aim rotation axis is ±`simFrame::kTurnAxis`, so their
tangent is a horizontal unit vector (the detector skips a hit whose centre has no in-plane direction,
`RadialHitDetection-guards.md` G-13). The only horizontal-axis sequence, 4
(forward/overhead), is a Stun, and `resolveHitReaction` discards a Stun's direction. The fence
becomes load-bearing the day row 4 is re-tuned to a Knockback, which is a one-line data edit
(rationale §4.2). `HitRouting.KnockbackDirectionIsTheSwingTangentWithFallback` drives the fallback
with a planted vertical tangent. Measured by poison (task 29, the real header swapped in, LLT rebuilt, `[@og]` run, restored): normalising the tangent's XY directly fails 3 cases: `HitRouting.KnockbackDirectionIsTheSwingTangentWithFallback`, `HitRouting.KnockbackDirectionFromPositionsWithAimFallback` and `HitRouting.PerAttackReactionTableIsAuthoritative`, all on planted tangents.

**Score (§9.1):** substitution on the tagged statement (its continuation lines, clause B) → `yes`.

**Re-homed (og-brawler-feature-separation task A12b, 2026-12-09).** Until A12b this entry was
`BrawlerHitRoutingSystem-guards.md` G-05. A11 moved its tagged statement into this header; A12b moved the entry here
verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree.
The fallback, the two detector ids, the R0 and the three named cases are as written; the cases reach this function
through the report since A12b and still pass. `resolveHitReaction` is the routing system's, which applies this
event. Corrections: the tag site (A12b made the `resolveHitReaction(…)` call an event's construction, whose third
member is the same `normalisedXY(…)` with the attacker as a reference), and "rationale §4.2" is this header's
rationale.

---

## G-04 — The report COPIES the guard block into the attacker's report; it never writes the inbound slice

**Tag site:** `RadialHitReport.h`, on `reported.attackerGuardBlocked = true;` in `reportHits`, branch 5's half that
reads the detector.

**The fence, verbatim:**

<!-- pristine lines 325-327 -->
```
            //    ⛔ It must be COPIED here, not written onto the slice by the detector: branch
            //    1 above resets the whole slice every tick, and detection fires before routing,
            //    so a bit the detector set on the slice would be wiped before anyone read it.
```

**The prohibition.** ⛔ Do not write `wasGuardBlockedThisTick` onto the attacker's inbound slice here, or anywhere
in `brawlerRadial::HitDetectionSystem`, and do not delete this copy. This function runs in that system's
`preIntegrate`, which fires before routing (compile-held: og-simulation's timeline since og-brawler-feature-separation
task P5, `RadialHitDetectionSystem-rationale.md` §5; the retired `RadialHitDetectionSystem-guards.md` G-06's
declaration until then), and routing's
first step resets the whole slice after that (`BrawlerHitRoutingSystem-guards.md` G-03), so a bit set on the slice
here would be wiped before the machine read it. The detector's output is the radial `DerivedState`'s
`guardBlockedThisTick`; this copy into `brawlerHitRouting::derivedState::ReportedHits::attackerGuardBlocked` and
routing's write of it (`BrawlerHitRoutingSystem-guards.md` G-11) are the only path from it to the machine. The copy
stands before the early returns, so an attacker whose swing was blocked and hit nobody still reports it.

**What breaks if the edit is made.** No melee guard block ever recoils the attacker: the machine's
`Attacking` case never sees `wasGuardBlockedThisTick`. Measured by poison (og-brawler-feature-separation task A12b,
the copy replaced by `(void)reported;`, `OGBrawlerTests` rebuilt, `[@og]` run, restored byte-identical): 17 cases
fail (37 assertions), among them `HitDetection.GuardBlockRoutesThroughTheInboundSlice`,
`HitDetection.StunExitTickOutcomeIsIndependentOfIntegrateOrder` and
`HitDedup.GuardBlockEndsTheSwingAndTheTargetIsNotHitLaterInIt`, both byte oracles, four call journals and five
goldens; the Std suite passes. Task 29 measured the same three cases RED with branch 5 disabled, 6 cases then.

**Score (§9.1):** a write onto the slice is a substitution of the tagged statement → `yes`; deletion → `yes`.

**Re-homed and split (og-brawler-feature-separation task A12b, 2026-12-09).** Until A12b this was the first half of
`BrawlerHitRoutingSystem-guards.md` G-07, *Branch 5 COPIES the guard block onto the slice; the detector never writes
it*, tagged on routing's write of the slice in `brawlerRadial::flagGuardBlockedAttackers` (A11 had moved branch 5 into
this header). A12b split branch 5: this function reads the detector and reports the flag, and routing writes the
slice after it has applied every event. The fence and the rule it states are G-07's, verbatim; the prohibition is
G-07's, re-aimed at the new site (the old site was the slice write, which is routing's again), and the poison was
measured again on the new code. Routing's half is `BrawlerHitRoutingSystem-guards.md` G-11.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
