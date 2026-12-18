<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `PulseHitDetectionSystem.h` — rationale

`brawlerPulse::HitDetectionSystem`: the og-simulation system that turns a Pulse fire into reported hits. This file has
no guards document: nothing in the header needs a `⛔` tag.

**Provenance.** og-brawler-feature-separation task X1 (2026-12-15). Pulse is a temporary test feature
(`PulseSimulation-rationale.md`); task X2 removes it. Task X1b (2026-12-18) replaced the horizontal distance loop with
an overlap of Pulse's query volume.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The pass

The pre hook walks the characters in id order (`sortedById`). For each character whose Pulse `State` says it fired on
the tick before this one (`fired` and `firedTick + 1 == tick`), it reports one `brawlerAttack::HitEvent` into that
character's `brawlerAttack::ReportedHits` for every **other** character the query finds:

* **The query** is the spatial query adapter's `overlap` of the firer's query volumes (one: a sphere of
  `StaticDataSet::radius` searching the `body` category), each volume's parent transform first set to the centre with
  `setVolumeParentTransform`. The query is placed at `State::centre`, the position recorded at the fire, not at the
  emitter body's pose on the tick it runs. Reach is 3D: a target above the centre beyond the radius is not hit, which
  X1's horizontal test would have hit. A target is found when the sphere overlaps its `body` shape (the radial's
  0.3 m sphere above the capsule), so a capsule a little beyond the radius can still be hit.
* **One event per root:** the hits are sorted by root body id (stable), the firer's root (its
  `simulatableBrawler::CharacterBindings::capsuleBodyId`) is skipped, and a root equal to the previous hit's is
  skipped, so the events are in ascending root body id with one per target.
* **The event** carries the hit's root body id, Pulse's reaction row, the direction from the centre to the hit's
  object position (`brawlerAttack::normalisedXY`, with the projectile's fallback when the horizontal offset is zero,
  and its world form from `simFrame::compose`), and `brawlerPulse::kAttackIds`' first id.
* No guard check and no other condition.

A fire integrated on tick T is reported in the pre phase of T + 1, the pass in which routing applies it to the target's
inbound hit, which the target's integrate of T + 1 reads: the same tick the projectile's and the radial's hits take.

**The firer is skipped by root body id.** The Jolt adapter already leaves out the root a volume was registered with,
and routing also skips an event whose target is its attacker, so neither a Jolt scene nor the executor can show this
skip; `PulseReport.AHitOnTheFirerIsNotReported` scripts a hit on the firer through a stub adapter and reads the report
itself, as the projectile's and the radial's self-hit cases do since task P5.

## 2. What it declares

One pre-hook declaration over `SimulatableBrawler`: Pulse's `State`, const; a write to `brawlerAttack::ReportedHits`;
Pulse's physics declaration (for the query volume ids in its bindings); and the `CharacterBindings` constant. It has no
register or unregister hook. Since X1b it no longer reads movement's `State`: positions come from the query.

**The adapters.** The system is a class template over the physics reader and the spatial query adapter, constructed
from both, as the radial's is, so `systemsFromServices` builds it from the same two services; it keeps a pointer to the
query adapter only, since it reads no body. `BrawlerComposition::Systems` spells it over the engine traits' adapters.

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
caller and about thirty lines, and it needs nothing beyond what this header includes. The projectile's report is a file
of its own; it reads the machine's state and the projectile's per-slot outcomes, and has a helper of its own.
