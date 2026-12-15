<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `PulseHitDetectionSystem.h` — rationale

`brawlerPulse::HitDetectionSystem`: the og-simulation system that turns a Pulse fire into reported hits. This file has
no guards document: nothing in the header needs a `⛔` tag.

**Provenance.** og-brawler-feature-separation task X1 (2026-12-15). Pulse is a temporary test feature
(`PulseSimulation-rationale.md`); task X2 removes it.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The pass

The pre hook walks the characters in id order (`sortedById`). For each character whose Pulse `State` says it fired on
the tick before this one (`fired` and `firedTick + 1 == tick`), it reports one `brawlerAttack::HitEvent` into that
character's `brawlerAttack::ReportedHits` for every **other** character whose movement position is within
`StaticDataSet::radius` of the centre:

* **Within** is measured in the horizontal plane: the offset is reduced with `simFrame::planar`, and a squared length
  equal to the squared radius is within. Height is ignored.
* **The event** carries the target's root body id (its `simulatableBrawler::CharacterBindings` constant, as
  `brawlerAttack::HitTargets` gives it), Pulse's reaction row, the direction from the centre to the target
  (`brawlerAttack::normalisedXY`, with the projectile's fallback when the horizontal offset is zero, and its world
  form from `simFrame::compose`), and `brawlerPulse::kAttackIds`' first id.
* No guard check and no other condition.

A fire integrated on tick T is reported in the pre phase of T + 1, the pass in which routing applies it to the target's
inbound hit, which the target's integrate of T + 1 reads: the same tick the projectile's and the radial's hits take.

**The firer is skipped by id.** Routing also skips an event whose target is its attacker, so at the executor's level
removing this skip changes nothing; `PulseReport.AHitOnTheFirerIsNotReported` reads the report itself, as the
projectile's and the radial's self-hit cases do since task P5.

## 2. What it declares

One pre-hook declaration over `SimulatableBrawler`: Pulse's `State` and movement's `State`, both const; a write to
`brawlerAttack::ReportedHits`; and the `CharacterBindings` constant. It has no register or unregister hook: the root
body ids are read from the handles the pre hook already has, and `HitTargets` keeps no map.

## 3. Order and role

The system writes `ReportedHits`, which routing owns, so og-simulation's timeline puts it before routing and refuses an
executor that lists routing first (EXECUTION ORDER VIOLATION). `BrawlerComposition::Systems` lists it after the
projectile's detection system and before routing. The radial's system resets nothing Pulse reads, and routing clears
each report after applying it.

The role is `AllRoles`, like both detection systems. The brief asked for `AuthorityOnly`, but routing is `AllRoles` and
owns `ReportedHits`, and og-simulation refuses an `AuthorityOnly` system that writes a derived slice an `AllRoles`
system reads (SYSTEM ROLE, its rule R7).

## 4. Why the report is in this header

The report helper, `brawlerPulse::reportHits`, stays in this header rather than in a report header of its own: it has one
caller and about twenty lines, and it needs nothing beyond what this header includes. The projectile's report is a file
of its own; it reads the machine's state and the projectile's per-slot outcomes, and has a helper of its own.
