<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `HitDirection.h` — rationale

Source: `OGBrawler/Attack/HitDirection.h`. This file has no guards document: nothing in the header carries a `⛔` tag.

**Provenance.** og-brawler-feature-separation task A11 (2026-12-07), hit routing's move step. The design is that
initiative's Revision 3, "Routing: one core system that names no weapon", in its workspace outside this repository.
Task A12b (2026-12-09) moved here the two passages of `BrawlerHitRoutingSystem-rationale.md` that describe this
function (§3 and §4), verbatim after an R0 check.

## 1. What it is

`brawlerAttack::normalisedXY(v, fallback)` takes the ground-plane coordinates of `v` with `simFrame::planar(v)` and
returns them scaled to unit length. When their squared length is not greater than zero it returns `fallback` instead.

Until A11 it was the routing system's private static `normalisedXY`. A11 moved it here as a free function. Its body is
the routing system's text, dedented, so every caller gets the bits it got before.

## 2. Why it is a core header

Both weapons call it, and neither weapon's header includes the other's:

| caller | header |
|---|---|
| `brawlerRadial::attackerAimXY` | `RadialHitReport.h` |
| `brawlerRadial::directionAwayFromAttacker` | `RadialHitReport.h` |
| `brawlerRadial::reportHits`, for the `directionXY` of a melee hit's event | `RadialHitReport.h` |
| `brawlerProjectile::reportHits`, for the `directionXY` of a projectile hit's event | `ProjectileHitReport.h` |

The two report functions replaced the two routing functions A11 moved (og-brawler-feature-separation task A12b); the
calls and their arguments are the same.

The fallbacks they pass:
- `attackerAimXY` and the projectile pass the chart's forward, `(1, 0)`;
- `directionAwayFromAttacker` passes the attacker's aim, `attackerAimXY`;
- the melee hit passes the direction away from the attacker, `directionAwayFromAttacker`.

Each of the two emit headers declares `using brawlerAttack::normalisedXY;` inside its own namespace, so the moved calls
are spelled as they were in the routing system. The routing system itself no longer calls it.

## 3. A NaN falls back (moved from the routing system's rationale, §4.3)

The detector's G-06 carried this note about this header's code. Task 29 moved it here, verbatim:

> ⚠ **R0, 2026-09-23, read from `BrawlerHitRoutingSystem.h`.** Routing would survive a NaN TODAY,
> by accident: `normalisedXY` returns its fallback unless `lengthSq > 0.f`, and that comparison is
> false for a NaN. The equivalent rewrite `lengthSq <= 0.f ? fallback : ...` would not fall back,
> and the NaN would reach the target's knockback velocity. The fence is what keeps routing's
> comparison direction from mattering.

Re-verified by task 29 against the header. `attackerAimXY` ends in the same `normalisedXY`, so a NaN
aim angle there falls back to the chart's forward, `(1, 0)` (`simFrame::kForward`, −Z in the shipped frame), the same way.

Moved from `BrawlerHitRoutingSystem-rationale.md` §4.3 by A12b, as A11's note in this file said it would be. The
comparison the quote describes is this function's since A11, unchanged: it returns the fallback unless
`lengthSq > 0.f`. "The detector's G-06" is `RadialHitDetection-guards.md` G-06; "this header" in the quote is the
routing header, where the function was then; `attackerAimXY` is `RadialHitReport.h`'s.

## 4. The ground-plane pick through `simFrame` (moved from the routing system's rationale, §9)

The direction picks and the aim fallback go through og-simulation's frame vocabulary, `simFrame`
(`OGSimulation/SimulationFrame.h`). In the Z-up, centimetre frame they were routed in (the frame the simulation shipped in until og-sim-metres-yup tasks 17 and 19) each routed expression gave the same
bits as the literal it replaced.

* **`normalisedXY` picks the ground-plane coordinates with `simFrame::planar(v)`**, the shipped
  `(-v.z, -v.x)`. `hitDirectionXY` is a 2-D chart value, (forward, left) since og-sim-metres-yup task 26
  ((forward, right) under chart P before it). The movement sub-simulation
  writes it into its tangent basis, and that basis carries the chart orientation
  (`BrawlerMovementSimulation-rationale.md` §18), so the two stay aligned when the frame changes.
  The fallback `glm::vec2(1.f, 0.f)` is the chart's forward and is not a frame literal.

Moved from `BrawlerHitRoutingSystem-rationale.md` §9 by A12b, its introduction and its first bullet; the rest of that
section, the aim, is `RadialHitReport-rationale.md` §4.3. The pick is `simFrame::planar(v)` in this header.
