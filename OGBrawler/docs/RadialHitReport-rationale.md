<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `RadialHitReport.h` — rationale

<!-- lint-external-ref: hasHitGuard -- RETIRED by og-netcode-v2-field-defects task 9: the radial State's wire flag branch 5 replaced. It must NOT resolve -->

Source: `OGBrawler/Attacks/Radial/RadialHitReport.h`. The **prohibitions** are in `RadialHitReport-guards.md`;
nothing here is a fence.

**Provenance.** og-brawler-feature-separation task A11 (2026-12-07) moved the melee half of hit routing out of
`BrawlerHitRoutingSystem.h` into this header verbatim: branch 2 (the radial hits), branch 5 (the guard block) and
the direction helpers. Task A12b (2026-12-09) made branch 2 and branch 5's reading the report function
`brawlerRadial::reportHits` (§1), gave the header this docs pair, and moved the text that describes it here from
`BrawlerHitRoutingSystem-rationale.md`, verbatim after an R0 check of every sentence against the tree: §2's ledger
row (§2 here), §3.2 and §3.5 (§3.1 and §3.2), §4.2 and §4.4 without its shot row (§4.1 and §4.2), §9 without the
ground-plane pick (§4.3), rows 5 and 7 to 10 of §8 with two of its checked items (§5), and the archive runs that
name this attack (§A). A bare section number or guard id in the moved text is the routing system's docs; each moved
section ends with its corrections. The design is the initiative's Revision 3, "Routing: one core system that names
no weapon", in its workspace outside this repository.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The report (og-brawler-feature-separation task A12b)

`brawlerRadial::reportHits(attacker, targets, staticData, reported)` turns what the radial detector wrote into the
attacker's `brawlerHitRouting::derivedState::ReportedHits` (`HitRoutingDerivedState-rationale.md` §5).
`brawlerRadial::HitDetectionSystem` calls it at the end of its `preIntegrate`, after the detection walk, for every
attacker in ascending id, with one `brawlerAttack::HitTargets` built from the same sorted list
(`HitTargets-rationale.md` §1). The routing system, listed after it, applies the reports and clears them
(`BrawlerHitRoutingSystem-rationale.md` §3).

* **The guard block (branch 5's reading).** When the radial `DerivedState`'s `guardBlockedThisTick` is set, the report
  sets `attackerGuardBlocked`, before either early return, so a blocked swing that hit nobody still reports it
  (guards G-04). Routing writes it onto the attacker's inbound slice after the reset (`BrawlerHitRoutingSystem-guards.md`
  G-11).
* **The hits (branch 2).** One `brawlerAttack::HitEvent` per entry of `getHitsThisTick()`, in the detector's order:
  * `targetRootBodyId`: the hit's `hitRootBodyId`;
  * `spec`: the core `reaction` of the swing's row, `staticData.m_hitReactions[currenSequenceId]`. The row's
    direction members stay here (design OQ6): they choose the direction, which the event carries;
  * `directionXY`: `normalisedXY(hit.swingTangent, directionAwayFromAttacker(attacker, *target))` (guards G-03);
  * `directionWorld`: `meleeDirectionWorld(spec, hit.swingTangent, attacker, *target)` (guards G-01, §4.2);
  * `attackId`: the swing's sequence id, `currenSequenceId`, the id the machine's `m_activeAttackSequence` uses.
* **Handles (og-brawler-feature-separation task P5).** `attacker` and each target are handles of the radial system's
  pre-hook declaration (`RadialHitDetectionSystem-rationale.md` §5): the report and its four helpers are function
  templates over the handle type, and read the IC, the radial `State` and `DerivedState` and the movement `State`
  through each handle's `deps`, the values they read through the character until then.
* **The two skips** of the old branch: a hit whose root body `HitTargets` does not find, and a hit on the attacker
  itself, report nothing. Routing keeps both skips too, with its own map. Since P5 the second compares the target's
  id with the attacker's (`target->id == attacker.id`; their addresses until then). The two are equivalent: the
  storage holds one character per id, and `HitTargets` hands out a handle of the same list the attacker comes from,
  so the two name one character exactly when their ids are equal. Routing's own skip hides this one from every
  routed case, so `RadialReport.AHitOnTheAttackerIsNotReported` reads the report before routing: P5 saw it fail with
  this skip removed, and no other case.
* **The row check.** The `OG_CHECK` on the sequence id is the old branch's, its message naming `reportHits`: a hit
  under the other attack's marker (`brawlerRadial::kOtherAttackStarted`), or a reaction table that stopped matching the sequences, is a defect, and the
  attacker reports no hit. `RadialStaticData.h`'s count check names this function as the one that would fail.
* **It reads and does not write a target**, and makes no adapter call: A12b's call journal is equal to A0's pin.
* **Precedence.** Every melee row is `SameTickPrecedence::Normal`, so routing applies these events, in attacker
  order, before every `Overriding` event of the tick (`BrawlerHitRoutingSystem-rationale.md` §6). Two swings on one
  target: the higher attacker id's reaction stands (`DAttack.SameTickPrecedence.TwoSwingsOnOneTickTakeTheHigherAttackerId`).

**Branch numbers.** Other documents cite the routing system's old branches; this header holds two of them. Branch 2
is the loop over `getHitsThisTick()` in `reportHits`; branch 5's reading of the detector is the guard-block copy above,
and its write is routing's.

---

## 2. Held by the compiler

| property | what holds it | the edit, and the error |
|---|---|---|
| branch 2 iterating the per-swing ledger in place of `hitsThisTick`, literally | the element types: a ledger entry is a `SimCharacterId` | `C2228`, left of `.hitRootBodyId` must have class type. A rewrite would compile, so guards G-04 stands |

Moved from `BrawlerHitRoutingSystem-rationale.md` §2 by A12b. Corrections: "guards G-04" is G-02 here; the substitution
is in `reportHits`' loop since A12b, and gives the same error (`hit.hitRootBodyId` is the event's first member).

The empty-aim fallback axis is held by a `static_assert` on its bits (§4.3).

---

## 3. The two branches

### 3.1 Branch 2 — radial hits (T3, movement-sim tasks 83 and 86)

Each entry of an attacker's `hitsThisTick` names the struck character by its root body id (the
capsule, `SpatialQueryHit::rootBodyId`) and carries the swing tangent at the hit. Since
og-netcode-v2-field-defects task 27 it also carries `targetId`, the peer-stable `SimCharacterId`
the detector resolved through its own map; routing does not read it and resolves the root id through
`m_byRootBodyId` (§7). The reaction comes from `m_hitReactions[currenSequenceId]`, guarded by an
`OG_CHECK` whose message is the rule: a hit under `brawlerRadial::kOtherAttackStarted`, or a table that stopped
matching the sequences, is a defect.

**Per tick, never per swing** (guards G-04). Movement-sim task 83 found routing iterating the
per-swing ledger. One hit then re-fired on every remaining tick of the swing: the velocity was
re-assigned at full launch speed for the ~0.4 s left (8.0 m), then decayed (5.17 m), 13.2 m against
an authored 5 m. The lockout restarted every tick, the stun re-entered every tick, and the direction
was re-resolved from positions that had moved, so the throw curved. Both containers still exist and
both are still needed. Branch 3 has had the same shape since og-netcode-v2-field-defects task 17: a
per-pass outcome the detector resets, never the slot's persistent `endReason`. (The 8.0 / 5.17 m
figures are task 83's; they were not re-measured here. 5.17 m is the explicit per-tick decay from
20 m/s at 40 m/s² and 60 Hz.)

⚠ R0: the pristine says each hit "fires exactly once". It fires once per DETECTION. Since task 27 a
mid-swing attacker that a resim does not integrate (NoSlot) re-detects its target on each skipped
pass, and each of those detections is routed (accepted by the user 2026-09-26,
`DAttackRadialSimulation-rationale.md` §4.4).

Moved from `BrawlerHitRoutingSystem-rationale.md` §3.2 by A12b. Since A12b the report resolves each hit's root id
through `HitTargets` to build the event, and routing resolves the event's root id again through `m_byRootBodyId`
(its §7); routing still does not read `targetId`. Corrections: "guards G-04" is G-02 here; "Branch 3" is
`ProjectileHitReport-rationale.md` §2; `DAttackRadialSimulation-rationale.md` §4.4 is as cited.

### 3.2 Branch 5 — melee guard-blocks (og-netcode-v2-field-defects task 9)

An attacker whose swing the detector found blocked by a guard (the radial `DerivedState`'s
`guardBlockedThisTick`) gets a recoil routed to itself, exactly as branch 4 did for a projectile
until og-attackstatetransition-cleanup task 4.
The flag is derived and recomputed on every replayed tick, including the first one after a restore,
since task 20 put this pass inside the consuming tick. It replaces the radial `State`'s
`hasHitGuard`, which rode the wire. It must be copied here rather than written by the detector:
guards G-07. ⚠ R0: the pristine says blocked "in the produced tick". There is no produced-tick
notion since task 17; the detector reads the state `integrate(T)` left.

Moved from `BrawlerHitRoutingSystem-rationale.md` §3.5 by A12b. Since A12b "copied here" is two steps: this report
copies the flag into `ReportedHits::attackerGuardBlocked`, and routing writes it onto the slice after its reset
(`BrawlerHitRoutingSystem-guards.md` G-11). Corrections: "guards G-07" is G-04 here and routing's G-11; "branch 4" is
`ProjectileHitReport-rationale.md` §3.

---

## 4. The direction

### 4.1 Branch 2's direction: the swing tangent, falling back to away-from-attacker (movement-sim task 83)

The direction is the swing tangent: the way the weapon was travelling through the hit, the user's
"orthogonal to the weapon at the moment of the hit". The detector computes it where the projection
onto the swing plane and the authored angular velocity are already in hand, and routing does not
re-derive it. Movement-sim task 27's away-from-attacker rule (target minus attacker position, in the
ground plane, falling back to the attacker's initial aim) is the fallback when the tangent's ground-plane projection is
degenerate (guards G-05). Both arguments are always evaluated; that buys a rule that cannot be
reached with a half-initialised fallback.

⚠ R0 (task 29):
* the pristine says the fallback costs "two wire reads". It reads three `State` values: both
  characters' movement `bodyState.position` and the attacker's radial `InitialConditions` (for the
  aim fallback).
* the pristine says the fallback "is still load-bearing" because a horizontal-axis swing has a
  vertical tangent. That mechanism is real but no shipped Knockback row reaches it: rows 0-3 rotate
  about local Z, the aim rotation axis is ±Z (`dAttackMachineSimulation::setRadialSimulationInitialConditions`;
  in the frame's terms both are vertical: the rows turn about `simFrame::kTurnAxis` and the aim axis is
  ± it, `aimFallbackAxis` `(0, -1, 0)` inside the near-pole band, §9),
  so their tangent is a horizontal unit vector (the detector normalises the centre's in-plane direction, and
  skips a centre that has none: `RadialHitDetection-guards.md` G-13; until og-ground-aligned-attacks task 20
  the annulus gate kept that radius above the 0.9 m inner radius). Row 4, the only local-Y sequence, is a Stun, and its direction is discarded.
  The fallback is reached today only by a planted vertical tangent
  (`HitRouting.KnockbackDirectionIsTheSwingTangentWithFallback`, section 3, whose own comment says
  the geometry is not reachable through the shipped table) or a NaN tangent (§4.3). A re-tune of row 4
  to a Knockback makes it load-bearing at once, so the guard stays.

Moved from `BrawlerHitRoutingSystem-rationale.md` §4.2 by A12b. Corrections: "guards G-05" is G-03 here; "§9" is
§4.3 here; "§4.3" is `HitDirection-rationale.md` §3; routing does not re-derive the tangent, and neither does the
report.

### 4.2 The 3-D direction `hitDirectionWorld` and the authored row source (og-ground-aligned-attacks task 9)

The og-ground-aligned-attacks design, §3.6 (user rulings OQ6 and OQ15, 2026-10-28):
a knockback goes along the ATTACKER's swing tangent in 3-D, so a hit across a crease can launch the
target. Routing resolves that direction beside `hitDirectionXY`; since task 9b the movement reads it
(`BrawlerMovementSimulation-rationale.md` §26.1). Until the flip, task 10, the shipped build had the
knob off and nothing read it, so task 9 was bit-identical by construction (both goldens exact); task 14
retired the knob.

| source | `hitDirectionWorld` |
|---|---|
| melee, `HitDirectionSource::SwingTangent` (every shipped row) | `glm::normalize(hit.swingTangent)`; when the tangent's ground-plane projection is zero, `simFrame::compose(<the away-from-attacker fallback>, 0.f)` (guards G-08) |
| melee, `HitDirectionSource::AuthoredInSwingFrame` | `glm::normalize(glm::mat3(attackerAimRotation(attacker)) * spec.authoredDirection)` |

* **The authored direction is in swing-frame coordinates**: `simFrame::kForward` is the attacker's aim
  and `simFrame::kUp` its ground normal, because `attackerAimRotation` is the rotation the radial IC
  stores (off flat ground, the machine's tilt times its local turn: og-ground-aligned-attacks task 5,
  switched on by task 10's flip). It shares
  the empty-axis fallback `attackerAimXY` uses (§9), so a value-initialised IC gives the identity, not
  a NaN. A zero `authoredDirection` on an authored row fails an `OG_CHECK` whose message is the rule and
  falls back to the tangent. It is the overhead's "possibility to launch" seam (OQ6): the overhead row
  stays `{ HitReactionKind::Stun, 0.f, 0.72f }`, a Stun writes a zero direction, and no shipped row uses
  the authored source (`GroundAlignedHitRouting.ShippedRowsKeepTheSwingTangentSource`).
* **`hitDirectionXY` is computed exactly as before**: the two `resolveHitReaction` calls keep their
  `normalisedXY(…)` arguments verbatim, and the extraction of `attackerAimRotation` out of `attackerAimXY`
  keeps its operations. Measured by task 9: eleven routed hits (tangent, vertical tangent, every aim
  fallback, Stuns, projectiles incl. a vertical and a zero `spawnDir`) printed `hitDirectionXY`, speed and
  dwell bits before and after the change, identical; `GroundAlignedHitRouting.DirectionXYIsTodaysOnEveryFallbackPath`
  compares them with a copy of the pre-task-9 formula.
* **The melee row's two direction members have defaults**, so a row that authors only its core reaction keeps
  the tangent. Task 9 appended them to the core reaction row; og-brawler-feature-separation task A12a (OQ6) moved them
  to the radial's melee row, which holds the core row. They live in StaticData and are never serialized.
* **Pinned** by `RadialGroundAlignedHitRoutingTest.cpp`: the authored `{ { Knockback, 20, 0 }, AuthoredInSwingFrame,
  normalize(kForward + kUp) }` row on a 30° attacker writes `R_ic · dir`, 45° forward-up in the attacker's
  ground frame, within 1e-6. Measured by poison (task 9, `directionSource` ignored): that case goes RED with
  12 failed assertions, `|world - R_ic dir| = 0.965926` at heading 0.

Moved from `BrawlerHitRoutingSystem-rationale.md` §4.4 by A12b, without the table's shot row
(`ProjectileHitReport-rationale.md` §4). "Routing resolves that direction" is the report since A12b
(`meleeDirectionWorld`, called for each event), and the two `resolveHitReaction` calls are two events' constructions
(the shot's is `ProjectileHitReport.h`'s). Corrections: "guards G-08" is G-01 here; "§9" is §4.3 here.

### 4.3 The aim through `simFrame`

The direction picks and the aim fallback go through og-simulation's frame vocabulary, `simFrame`
(`OGSimulation/SimulationFrame.h`). In the Z-up, centimetre frame they were routed in (the frame the simulation shipped in until og-sim-metres-yup tasks 17 and 19) each routed expression gave the same
bits as the literal it replaced.

* **`attackerAimXY`** rotates `forward4`, `simFrame::kForward` with a zero w, by the attacker's
  initial aim, `attackerAimRotation` (extracted by og-ground-aligned-attacks task 9 so the authored
  direction of §4.4 shares it). When the stored axis is zero that rotation falls back to `aimFallbackAxis`, `(0, -1, 0)`, the
  same constant the machine turns about inside its near-pole band (`DAttackMachineSimulation-rationale.md` §16): the turn axis of
  chart P, kept when og-sim-metres-yup task 26 made `simFrame::kTurnAxis` `+Y`. It is not always the stored
  axis: since og-ground-aligned-attacks task 14b the machine stores the axis of its swing-frame round trip
  on every ground, which is `(0, -1, 0)` inside the band but `+Y` on an exact ±forward aim. A `static_assert` after
  the declaration pins its bits (`simFrameDetail::sameBits` against `glm::vec3(0.f, -1.f, 0.f)`):
  `simFrame::kTurnAxis` there fails to compile (error C2338, measured by the task 26 rework). Both are
  `constexpr` locals, the constant-folding form for a vocabulary constant that enters arithmetic.
  The same section says what that form does not fix: the zero signs of the stored aim axis this
  branch reads, which depend on how the compiler optimises the machine, not on its source.
* **What a different fallback would break, and when it is reached.** `simTrig::rotate(angle, +Y)` is
  `simTrig::rotate(-angle, -Y)`, so for any non-zero stored angle a `+Y` fallback mirrors the aim that
  `directionAwayFromAttacker` falls back to, and a knockback on that path goes the other way. A negated
  axis (`-simFrame::kUp`) has `-0` components where this one has `+0` (the signed-zero rule). With the
  shipped machine the branch is never taken with a non-zero angle: the machine writes `initialAimAngle`
  and `initialAimRotationAxis` together, and `surfaceFrame::toAngleAxis` never returns a zero axis (when
  its `s > 0.f` test fails it returns `simFrame::kUp`), so a zero axis comes only from a value-initialised
  `InitialConditions`, whose angle is also 0, and a rotation by 0 is the identity about either axis (up to
  the signs of zeros). The value becomes load-bearing the day anything stores an angle without its axis.
  Measured by poison (task 26, this axis re-pointed at `kTurnAxis` together with the machine's and the
  guard's, restored byte-identical): no hit-routing case and no golden field changed, as expected.

Moved from `BrawlerHitRoutingSystem-rationale.md` §9 by A12b, without its first bullet, the ground-plane pick of
`normalisedXY`, which is `HitDirection-rationale.md` §4 since A12b. "This branch" is `attackerAimRotation`'s fallback.
Corrections: "§4.4" is §4.2 here.

---

## 5. R0: the moved rows

The rows of `BrawlerHitRoutingSystem-rationale.md` §8 (every false claim task 29 found in the routing header) that
describe this header's text, under their numbers there:

| # | where (pristine) | the claim | what is true |
|---|---|---|---|
| 5 | 112-113 | a radial hit "fires exactly once per hit" | once per detection; the NoSlot residual re-detects (§3.2) |
| 7 | 122-123, 173-174, 318 | "the produced tick" | no such tick since task 17; the detector reads the end state `integrate(T)` left (§3.5) |
| 8 | 172 | hitsThisTick carries "the stable root body id" | a per-process `BodyId`, stable over a registered lifetime only; the peer-stable id is `targetId`, which routing does not read (§3.2) |
| 9 | 232-234 | the fallback "is still load-bearing" for a horizontal swing axis | no shipped Knockback row has one; a re-tune of row 4 would (§4.2) |
| 10 | 235 | the fallback "costs two wire reads" | three (§4.2) |

Moved by A12b. Corrections: "§3.2" is §3.1 here, "§3.5" is §3.2, "§4.2" is §4.1. Row 6 is
`ProjectileHitReport-rationale.md` §5.

Two of the routing doc's checked-and-true items describe this header: the task-83 arithmetic (8.0 + 5.17 = 13.17 m)
and `hasHitGuard` having ridden the wire.

---

## §A The removed comments, VERBATIM

The runs of the routing header's archive (`BrawlerHitRoutingSystem-rationale.md` §A, the shipped bytes of
`BrawlerHitRoutingSystem.h` at md5 `db7ce95d…`) whose content lives in this header. A12b moved them here verbatim;
two are parts of a longer run there. ⚠ Several are false: read the section, not the archive (§5).

<!-- pristine lines 111-113 --> → §3.1 (corrected: §5 row 5). Part of the run 105-139.
```
        //   2. Radial swing hits (T3): route HitFlinch to the struck character.
        //      [movement-sim task 83] Fires exactly once per hit — the per-TICK
        //      hitsThisTick[], never the per-SWING hit ledger.
```

<!-- pristine lines 121-124 --> → §3.2 (corrected: §5 row 7). Part of the run 105-139.
```
        //   5. Radial guard-blocks (og-netcode-v2-field-defects task 9): route
        //      GuardFlinch to the attacker whose swing was blocked in the produced tick
        //      (self-flag; no map lookup). The block itself is DETECTED by
        //      brawlerHitDetection::System, which fires before this system.
```

<!-- pristine lines 171-193 --> → §3.1 and guards G-02 (corrected: §5 rows 7, 8)
```
            // 2. Radial swing hits — each attacker's hitsThisTick[] (written by the
            //    detector earlier in this pass) carries the stable root body id of
            //    every character its weapon registered a hit on in the PRODUCED
            //    tick, and the direction the weapon was
            //    travelling through each of those hits.
            //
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
            //    ⭐ Branch 3 below has the same shape since og-netcode-v2-field-defects
            //    task 17: a per-pass outcome the detector resets, never the slot's
            //    persistent endReason.
```

<!-- pristine lines 226-236 --> → §4.1 and guards G-03 (corrected: §5 rows 9, 10)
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

<!-- pristine lines 317-327 --> → §3.2 and guards G-04 (corrected: §5 row 7)
```
            // 5. [og-netcode-v2-field-defects task 9] Radial guard-blocks — an attacker whose
            //    swing brawlerHitDetection::System found blocked by a guard in the produced tick (the
            //    radial DerivedState's per-tick guardBlockedThisTick) gets GuardFlinch routed
            //    to itself, exactly as branch 4 does for a blocked projectile. Self-directed,
            //    so no map lookup and no self-hit filter. The flag it copies is derived and
            //    is recomputed on every replayed tick — including the first one after a
            //    restore, since task 20 put this pass inside the consuming tick; the radial
            //    State's hasHitGuard, which this replaces, rode the wire.
            //    ⛔ It must be COPIED here, not written onto the slice by the detector: branch
            //    1 above resets the whole slice every tick, and detection fires before routing,
            //    so a bit the detector set on the slice would be wiped before anyone read it.
```
