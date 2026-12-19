<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `HitEvent.h` — rationale

Source: `OGBrawler/Attack/HitEvent.h`. The **prohibitions** are in `HitEvent-guards.md`; nothing here is a fence.

**Provenance.** og-brawler-feature-separation task A12a (2026-12-09), the first half of task A12 ("Hit events: routing
names no weapon"). The design is that initiative's Revision 3, §5.6 ("Routing: one core system that names no weapon"),
in its workspace outside this repository. A12a adds the core pieces with no reader. Task A12b (2026-12-09) made the
two weapons report events from their detection systems, put `ReportedHits` in the DerivedState composite and made
the routing system apply them. Since og-brawler-feature-separation task G2b (2026-12-18) `ReportedHits` and its
reservation are routing's, in `HitRoutingDerivedState.h` (`HitRoutingDerivedState-rationale.md` §5 and §6).

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. What it holds

* **`brawlerAttack::HitEvent`**: one reaction a weapon reports for one target in one tick.
  * `targetRootBodyId`: the struck character's root body, its capsule (`CharacterBindings::capsuleBodyId`).
  * `spec`: the core reaction row the weapon chose. Its `sameTickPrecedence` is the event's precedence (§3).
  * `directionXY` and `directionWorld`: the two directions `resolveHitReaction` takes today.
  * `attackId`: the id the machine's `m_activeAttackSequence` uses for the attack, from the reporting feature's own
    id range.
  Every member has a default, so a value-initialised event is all zeros with a `Normal`, `Stun` row.
* **`brawlerAttack::AttackerHitEvent`**: an event and the id of the attacker that reported it. The routing system gathers
  every attacker's events into these, because the order (§3) needs the attacker id and the event does not carry it.
* **`brawlerAttack::orderForApplication`**: the order in which the routing system applies the gathered events (§3).

An attacker's events of one tick are routing's `brawlerHitRouting::derivedState::ReportedHits`
(`HitRoutingDerivedState-rationale.md` §5), in `HitRoutingDerivedState.h`, which includes this header.

The header names no weapon. Each weapon's report function (A12b) builds the events from its own rows; a melee row
contributes only its core `reaction` (design OQ6): the row may hold more, and its direction members stay with
the weapon.

## 2. The reservation (moved)

Since og-brawler-feature-separation task G2b `kReportedHitsReservation` is in `HitRoutingDerivedState.h`, with
`ReportedHits`: `HitRoutingDerivedState-rationale.md` §6.

## 3. The order of application

`orderForApplication` sorts the gathered events, ascending, by three keys, and keeps events that are equal in all three
in the order they were gathered (`std::stable_sort`). The routing system applies them in that order, and the last
event applied to a target is the reaction it takes (`resolveHitReaction` assigns the whole slice).

| key | why |
|---|---|
| 1. `spec.sameTickPrecedence`, by its underlying value | every `Overriding` event is applied after every `Normal` one, so an `Overriding` reaction replaces every `Normal` reaction on the same target in the same tick |
| 2. the attacker id | among events of one precedence, the higher attacker id's is applied last: today's rule (`BrawlerHitRoutingSystem-rationale.md` §6) |
| 3. `attackId` | one attacker's events of one precedence from two different attacks are ordered by their attack, not by which detection system fired first |
| reported order (stability) | one attack's events with equal keys (for example two projectile slots of one shooter that hit one target) keep their weapon's order: today the higher slot index is routed last |

The keys are total across weapons and do not read the order of the `Systems` list, so swapping two detection systems
cannot change the outcome. With the projectile's two rows at `Overriding` (A12b), the order reproduces the routing of
before A12b exactly: every radial event in attacker order, then every projectile event in attacker and slot order
(until A12b `BrawlerHitRoutingSystem.h`'s `preIntegrate` applied every swing hit before every shot hit;
`BrawlerHitRoutingSystem-rationale.md` §3 has the equivalence). A12b measured the swap of the two detection
systems: every outcome equal, and only the call journal's order differs.

It keeps today's outcome; it does not rule on it. `BrawlerHitRoutingSystem-rationale.md` §6 records "the last writer wins"
as observed and awaiting a user ruling. The design's question Q22 ruled only the form: a named precedence on the
reaction row, with two levels.

`HitEventOrderTest.cpp` pins each key and the stability. In A12a nothing called the function outside that test; since A12b the routing system
calls it once per pass, and `SameTickPrecedenceTest.cpp` pins the outcome across the two weapons.
