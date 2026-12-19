<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `HitRoutingDerivedState.h` — rationale

<!-- lint-external-ref: hasHitGuard -- RETIRED by og-netcode-v2-field-defects task 9: the radial State's wire flag wasGuardBlockedThisTick replaced. It must NOT resolve -->
<!-- lint-external-ref: wasProjectileBlockedThisTick -- RETIRED by og-attackstatetransition-cleanup task 4: the slice field that carried a projectile block to its shooter; the machine was its only reader. It must NOT resolve -->
<!-- lint-external-ref: BrawlerInboundHit.h -- DELETED by og-brawler-feature-separation task G2b (2026-12-18): the inbound-hit slice is in HitRoutingDerivedState.h since; kept in dated history and R0 records. It must NOT resolve -->
<!-- lint-external-ref: brawlerInboundHit::DerivedState -- RENAMED by og-brawler-feature-separation task G2b (2026-12-18): now brawlerHitRouting::derivedState::InboundHit; kept in dated history. It must NOT resolve -->
<!-- lint-external-ref: brawlerAttack::ReportedHits -- RENAMED by og-brawler-feature-separation task G2b (2026-12-18): now brawlerHitRouting::derivedState::ReportedHits; kept where a dated record (a measured error message, a retired guard, the provenance) names the old spelling. It must NOT resolve -->
<!-- lint-external-ref: BrawlerInboundHit-rationale.md -- DELETED by og-brawler-feature-separation task G2b (2026-12-18): merged into this file. It must NOT resolve -->

Source: `OGBrawler/Attack/HitRoutingDerivedState.h`. Routing's two derived slices, in the namespace
`brawlerHitRouting::derivedState`: `InboundHit`, each character's inbound combat signal of the tick (§1 to §4), and
`ReportedHits`, the hit events an attacker's detection systems report in the tick (§5, §6). `brawlerHitRouting::System`
owns both: its pre hook's `OwnedDerived` lists them. The **prohibitions** are in `HitRoutingDerivedState-guards.md`,
which has no live guard: every prohibition these slices carry is held by the compiler (§3, §6). Routing's own
prohibitions, including the whole-slice reset and the clear, are in `BrawlerHitRoutingSystem-guards.md`.

**Provenance.**
* **The names** (og-brawler-feature-separation task G2b, 2026-12-18). Until G2b the inbound slice was
  `brawlerInboundHit::DerivedState`, alone in `BrawlerInboundHit.h`, and the reported hits were
  `brawlerAttack::ReportedHits`, with `kReportedHitsReservation`, in `HitEvent.h`. The user noticed that routing's
  `OwnedDerived` spelled its two slices in two patterns: the inbound slice in the sub-simulations' pattern, a class
  named DerivedState in its owner's namespace (og-brawler `8e8f30e`, 2026-07-06), which fits one slice per owner, and
  the reported hits by their content (task A12a). Routing owns two, so the user ruled, after comparing a struct with a
  namespace, one lowerCamel namespace that holds both. Members and behaviour are unchanged. This file merges
  `BrawlerInboundHit-rationale.md` (§1 to §4 and §A, under the same numbers) and the reported-hits parts of
  `HitEvent-rationale.md` (its §1 entry and its §2, here §5 and §6).
* **`InboundHit`.** Converted by og-netcode-v2-field-defects task 29 (2026-09-26). The header, as committed at
  og-brawler `967a958`, was 72 lines, md5 `e7c30776…`, and carried 54 comment lines in 4 runs (the SPDX line aside):
  one 51-line block and three trailing labels. They are kept VERBATIM in [§A](#a-the-removed-comments-verbatim).
  **Where a section and §A disagree, the section wins.**
* **`ReportedHits`.** og-brawler-feature-separation task A12a (2026-12-09) added it to `HitEvent.h` with no reader.
  Task A12b (2026-12-09) put it in the DerivedState composite, made the two weapons' detection systems write it and
  made the routing system apply it. The design is that initiative's Revision 3, §5.6 ("Routing: one core system that
  names no weapon"), in its workspace outside this repository.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. What the inbound-hit slice is

`brawlerHitRouting::derivedState::InboundHit` is each character's per-tick inbound combat signal: the hits and
blocks other characters' actions caused it this tick, and the reaction resolved for a hit. It is an
element of the off-wire `simulatableBrawler::DerivedState` composite.

`brawlerHitRouting::System::preIntegrate` resets and fills it once per tick (hit-resolution T3 and
T15, og-netcode-v2-field-defects task 9), from what the two detection systems found earlier in the
same pass: for melee, in the end state the previous tick's `integrate` left; for a projectile, at its
closed-form position on this tick (og-netcode-v2-field-defects task 17). It is consumed in the SAME
tick by that character's `integrate`. So it is produced and consumed inside one tick
(og-netcode-v2-field-defects task 20), a resim replay recomputes it on its first replayed tick from
the restored state, and nothing about it crosses a tick boundary off the wire.

It has the shape of the sub-simulations' own `DerivedState` classes (`dAttackGuardSimulation::DerivedState` is an
intentionally empty one, kept for symmetry); this one is not empty, and since G2b it is not named like them. It is one
of the two elements of the derived composite that are not a sub-simulation's own scratch (the reported-hits slice,
`ReportedHits` (§5), is the other, since og-brawler-feature-separation task A12b): routing, a system, owns its
lifecycle. Since task P4a routing's pre hook declares it in its `OwnedDerived`; since task P4b the machine
(`integrate3`) and movement (`brawlerMovementSimulation::integrate`) declare it in their `ExternalDerived`, as a
`const` reference, and read it from their `deps`, so an executor over brawlers must list routing
(`BrawlerHitRoutingSystem-rationale.md` §7.1). Until P4b both took it as a plain by-reference parameter rather than
through their `Dependencies` (§3).

---

## 2. The inbound-hit slice's fields

| field | set by (routing branch, `BrawlerHitRoutingSystem-rationale.md` §3) | read by | effect |
|---|---|---|---|
| `wasHitThisTick` (T3) | 2 (a radial hit in `hitsThisTick`) or 3 (a projectile slot the detector found `Hit`) | `dAttackMachineSimulation::integrate3`; `brawlerMovementSimulation::integrate` | machine: any state → `HitFlinch`, taking the reaction kind and dwell. Movement: a committed hit tick writes `hitDirectionWorld * knockbackSpeed` (`BrawlerMovementSimulation-rationale.md` §34; until og-ground-aligned-attacks task 37 the Legacy law launched at `hitDirectionXY * knockbackSpeed`) |
| `wasProjectileBlockedThisTick` (T15) — **REMOVED by og-attackstatetransition-cleanup task 4** | was 4 (a slot this character owns, found `BlockedByGuard`; `integrate` ends it with `endReason` 4, which it still does) | was `integrate3` | was any state except `GuardFlinch` → `GuardFlinch` (`DAttackMachineSimulation-guards.md` G-04, now retired). The user ruled (2026-10-03) that a blocked projectile does not recoil its shooter. The machine was the field's only reader, so the field and its routing branch were deleted |
| `wasGuardBlockedThisTick` (og-netcode-v2-field-defects task 9) | 5 (copied from the radial `DerivedState`'s `guardBlockedThisTick`, which the detector wrote: this character's swing was blocked by another's guard in the state the previous tick left) | `integrate3`, `Attacking` case only | `Attacking` → `GuardFlinch`. Replaces the radial `State`'s `hasHitGuard`, which rode the wire |
| `reactionKind`, `knockbackSpeed`, `flinchDuration`, `hitDirectionXY` (movement-sim task 27) | 2 and 3, through `resolveHitReaction` (`BrawlerHitRoutingSystem-rationale.md` §4) | `integrate3` (kind, dwell); movement (speed). `hitDirectionXY`'s readers since og-ground-aligned-attacks task 37 are the golden trace's `hit.inboundDirection` field and the tests; the movement reads `hitDirectionWorld` | the whole reaction, resolved where both the attack table and `launchDecel` are in hand |
| `hitDirectionWorld` (og-ground-aligned-attacks task 9) | 2 and 3, through `resolveHitReaction` (`RadialHitReport-rationale.md` §4.2, `ProjectileHitReport-rationale.md` §4): the normalised 3-D swing tangent, an authored row's swing-frame direction rotated by the attacker's radial IC, or the shot's normalised `spawnDir`; zero for a Stun | the movement's hit-tick knockback write (`writesKnockbackVelocity`, og-ground-aligned-attacks task 9b; `BrawlerMovementSimulation-rationale.md` §26.1); until the flip, task 10, the shipped knob was off and nothing read it (task 14 retired the knob) | the attacker's knockback direction in 3-D, so a hit can leave the target's ground (design OQ6). Off the wire like the rest of the slice; the whole-slice reset clears it (`BrawlerHitRoutingSystem-guards.md` G-03) |

Since og-brawler-feature-separation task A12b routing sets every field from the hit events the attacks report, in its
step 4 (`BrawlerHitRoutingSystem-rationale.md` §3): branch 2 is `brawlerRadial::reportHits`' hit loop, branch 3 is
`brawlerProjectile::reportHits`, and branch 5's copy is the radial report's flag, which routing writes after
applying the events. The values are the branches' (A12b's equivalence, the same section).

The three bools are one-shot: routing's branch 1 resets the whole slice to its value-initialised
state every pass (`BrawlerHitRoutingSystem-guards.md` G-03), and every default above means "no
signal". ⚠ Two bools since og-attackstatetransition-cleanup task 4.

⚠ When a hit and a projectile block land on one tick, `integrate3` applies both in order: `HitFlinch`,
then `GuardFlinch` (`DAttackMachineSimulation-guards.md` G-04, a task-18 finding; moot since
og-attackstatetransition-cleanup task 4 retired G-04, so the hit stands). When two hits reach
one target in one pass, the reaction fields hold the one routed last
(`BrawlerHitRoutingSystem-rationale.md` §6, observed and awaiting a ruling; since A12b the order is each reaction's
same-tick precedence, then the attacker id).

---

## 3. Held by the compiler: the inbound-hit slice

Measured by compiling (task 29 unless noted), under the standalone flags and the `OGBrawlerTests`
LLT flags:

| the pristine's rule | what holds it | the edit, and the error |
|---|---|---|
| off-wire: "no SerializableFields specialization, zero bytes on the FSimulationStateSyncBuffer" | `SimulationDerivedComposite`'s `requires (!(Serializable<Ts> \|\| ...))` (og-simulation, movement-sim task 23), plus `STATIC_REQUIRE_FALSE(Serializable<brawlerHitRouting::derivedState::InboundHit>)` in two brawler test files | add a `SerializableFields` specialization → `C7602` at the `DerivedState` alias in `SimulatableBrawlerTypes.h` |
| "Lives on simulatableBrawler::DerivedState (NOT serialized State)" (its decision D1) | the `State` composite's `isSimilarTo` and serialization helpers require every element to be `Serializable` | move the slice onto `simulatableBrawler::State` → `C7500` at the correction gate's `isSimilarTo`, which every production build instantiates. ⚠ The alias itself still compiles; the error is at the first use |
| "NOT an ExternalDep" (its decision D7) | `ExternalDeps` resolves out of the serialized `State` composite | add it to `dAttackMachineSimulation`'s `Dependencies::External` → `C2338` "UNOWNED EXTERNAL REF" (measured by task 18, `DAttackMachineSimulation-rationale.md` §1) |

⚠ The "NOT an ExternalDep" row is task 18's measurement of `Dependencies::External`, kept as history. The rule
no longer describes the code: since og-brawler-feature-separation task P4b the machine and movement list the slice
in `ExternalDerived`, which resolves out of the `DerivedState` composite (§1).

"No kWireFormatVersion bump" was history: the slice never took wire bytes, so nothing about it ever
bumped the version.

---

## 4. R0 — what task 29 found false in the inbound-hit slice's header, and what is true

| # | where (pristine) | the claim | what is true |
|---|---|---|---|
| 1 | 14-15 | the slice is "consumed in the SAME tick by dAttackMachineSimulation::integrate3" | also by `brawlerMovementSimulation::integrate`, which reads `wasHitThisTick`, `hitDirectionXY` and `knockbackSpeed` (§2); since og-ground-aligned-attacks task 37 it reads `hitDirectionWorld` instead of `hitDirectionXY` |
| 2 | 15, 54-55 | the reasons are at "current_state.md §D7" and "§D1" | an initiative workspace file outside this repository; both reasons are compile errors (§3) |
| 3 | 20 | "Three signals, one slice" | three signals and the resolved reaction, four more fields, since movement-sim task 27 (§2); two signals since og-attackstatetransition-cleanup task 4 |
| 4 | 28-29 | `wasHitThisTick` "Drives the Idle/Attacking/GuardFlinch -> HitFlinch transition" | from EVERY state, `HitFlinch` included: a re-hit restarts the dwell (§2) |
| 5 | 34 | `wasProjectileBlockedThisTick` "Drives any-state -> GuardFlinch" | every state except `GuardFlinch` (§2). The field is gone since og-attackstatetransition-cleanup task 4 |

**Checked and true:** routing fills it in `preIntegrate` from what the detector found earlier in the
pass; the projectile's closed-form position on this tick; same-tick consumption and replay
recomputation; `endReason` 4 on a blocked slot; the `Attacking`-only melee recoil; `hasHitGuard` having
ridden the wire; `dAttackGuardSimulation::DerivedState` being empty; `integrate3` taking the slice by
reference.

---

## 5. The reported-hits slice: `ReportedHits`

`brawlerHitRouting::derivedState::ReportedHits` holds one attacker's events of this tick (`brawlerAttack::HitEvent`,
`HitEvent-rationale.md` §1) and `attackerGuardBlocked`. Since A12b it is a core DerivedState slice, off the wire, that
no `integrate` reads. Each attack's detection system appends its attacker's events in its pre hook, which declares the
slice as a write into routing's (`RadialHitDetectionSystem-rationale.md` §5,
`ProjectileHitDetectionSystem-rationale.md` §4); in the same pass routing applies the events and clears every slice
(`BrawlerHitRoutingSystem-rationale.md` §3), so it is empty outside that pass.

Off the wire: the `DerivedState` composite's requires-clause refuses a `Serializable` element, and
`DAttack.SimulatableBrawler.DerivedStateIsOffWire` pins `Serializable<brawlerHitRouting::derivedState::ReportedHits>`
false (`BrawlerHitRoutingSystem-rationale.md` §2).

## 6. The reservation: `kReportedHitsReservation`

`ReportedHits`' constructor reserves `kReportedHitsReservation` (8) events once, so a tick with a few hits does not
allocate. **8 is a reservation that may grow, not a cap** (the user's ruling on design review M7/U10): a ninth event is
appended and the vector grows. With 8 brawlers, one attacker can report up to 7 swing hits (one per other character)
and 3 projectile hits (the projectile pool's 3 slots) in one tick, 10 events.

Today the radial also stops a swing at 3 targets (`kMaxHitTargetsPerSwing`), so the most one attacker reports today is
6. The core constant does not read a weapon's cap, and it names no weapon's constant: a weapon whose cap changes, or a
new weapon, needs no edit here.

The `static_assert` under `ReportedHits` keeps `events` a `std::vector<brawlerAttack::HitEvent>`, so the reservation
cannot become a fixed-size container's capacity by a type change. A copy of a `ReportedHits` copies its events; a
`std::vector` copy reserves only what it holds, so the copy's reservation is not 8. That costs an allocation on the
copy's first append, and nothing else.

`HitEventOrder.ReportedHitsReservesAndGrowsPastTheReservation` checks the reservation and a ninth append.

---

## §A The removed comments, VERBATIM

Each run is the shipped bytes of the inbound-hit slice's header at md5 `e7c30776…`, with the section its content
now lives in. ⚠ Several are false: read the section, not the archive (§4). Since og-brawler-feature-separation task P4b
so is the "by-ref parameter (NOT an ExternalDep …)" line (§1).

<!-- pristine lines 9-59 --> → §1, §2 and §3 (corrected: §4)
```
    // Per-character inbound-signal slice for cross-character combat events.
    // Populated once per tick by brawlerHitRouting::System::preIntegrate (T3, T15,
    // og-netcode-v2-field-defects task 9) from what brawlerHitDetection::System
    // found earlier in the same pass (the previous tick's end state; for a
    // projectile, its closed-form position on this tick, task 17), and
    // consumed in the SAME tick by dAttackMachineSimulation::integrate3 as a plain
    // by-ref parameter (NOT an ExternalDep — see current_state.md §D7). Produced
    // and consumed inside one tick (task 20), so a resim replay recomputes it on
    // its first replayed tick from the restored state; nothing about it crosses a
    // tick boundary off the wire.
    //
    // Three signals, one slice — same routing shape, different transitions:
    //
    //   wasHitThisTick               (T3)  — this character was struck by an
    //                                        opposing attacker's damaging hit
    //                                        (radial hitsThisTick[], or a projectile
    //                                        slot the detector found Hit this
    //                                        step, og-netcode-v2-field-defects
    //                                        task 17). Drives the
    //                                        Idle/Attacking/GuardFlinch ->
    //                                        HitFlinch transition.
    //   wasProjectileBlockedThisTick (T15) — this character owns a projectile
    //                                        slot the detector found blocked by a
    //                                        guard this step (BlockedByGuard; the
    //                                        slot ends with endReason=4).
    //                                        Drives any-state -> GuardFlinch,
    //                                        mirroring the radial swing's
    //                                        attacker-side guard-block recoil
    //                                        (wasGuardBlockedThisTick below).
    //                                        Fires from Idle too, because a
    //                                        projectile can be blocked long
    //                                        after the shooter's Hadouken
    //                                        commitment window has expired.
    //   wasGuardBlockedThisTick (og-netcode-v2-field-defects task 9)
    //                                      — this character's radial swing was
    //                                        blocked by another character's
    //                                        guard in the previous tick. Set by routing
    //                                        from the radial DerivedState's
    //                                        guardBlockedThisTick, which
    //                                        brawlerHitDetection::System wrote.
    //                                        Drives Attacking -> GuardFlinch
    //                                        only (the Attacking case reads it).
    //                                        Replaces the radial State's
    //                                        hasHitGuard, which rode the wire.
    //
    // Lives on simulatableBrawler::DerivedState (NOT serialized State) per
    // architectural decision D1 — see current_state.md §D1 for why. Follows the
    // same shape convention as dAttackGuardSimulation::DerivedState (an
    // intentionally-empty class kept for structural symmetry); this one is just
    // non-empty. Off-wire: no SerializableFields specialization, zero bytes on
    // the FSimulationStateSyncBuffer, no kWireFormatVersion bump.
```

<!-- pristine lines 63-63 --> → §2 (the provenance in the field column)
```
        bool wasHitThisTick               = false;   // T3
```

<!-- pristine lines 64-64 --> → §2 (the provenance in the field column)
```
        bool wasProjectileBlockedThisTick = false;   // T15
```

<!-- pristine lines 65-65 --> → §2 (the provenance in the field column)
```
        bool wasGuardBlockedThisTick      = false;   // og-netcode-v2-field-defects task 9
```
