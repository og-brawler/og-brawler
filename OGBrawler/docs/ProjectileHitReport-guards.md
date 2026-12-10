<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `ProjectileHitReport.h` — guards

Every prohibition for the projectile's hit report, `brawlerProjectile::reportHits`. Each entry has an **opaque, stable
id**; in the header a single line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `ProjectileHitReport.h` disagree, the header is authoritative and this file is stale.** Fix this
file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** What the header holds and why is in `ProjectileHitReport-rationale.md`.
"Branch N" is the hit routing system's old numbering, which that document's §1 maps onto this header.

**Provenance.** og-brawler-feature-separation task A11 (2026-12-07) moved the projectile half of hit routing (branch
3) out of `BrawlerHitRoutingSystem.h` into this header verbatim, with its tag, which still named the routing system's
guards. Task A12b (2026-12-09) made the routing function the report function `brawlerProjectile::reportHits`, gave
this header its own docs pair and re-homed the entry here after an R0 check (the note at its end): G-01 was
`BrawlerHitRoutingSystem-guards.md` G-06. Quoted fence text is the shipped bytes of the routing header as committed at
og-brawler `967a958` (md5 `db7ce95d…`), cited as `<!-- pristine lines A-B -->` (that header's lines); the archive is
`ProjectileHitReport-rationale.md` §A.

A **Score (§9.1)** line cites §9.1 of the comment rule (tools/lint, "What earns a `yes`"), not a section of this file.

---

## G-01 — "Already flinching" means `HitFlinch` only

**Tag site:** `ProjectileHitReport.h`, on `const bool targetFlinching = …;`, branch 3.

**The fence, verbatim:**

<!-- pristine lines 271-275 -->
```
                    // [movement-sim task 88] A target ALREADY in HitFlinch (either reaction
                    // kind, user ruling 2026-09-21) is LAUNCHED rather than re-stunned; the
                    // machine's cross-kind rules (design_hit_reactions.md §3) do the rest.
                    // ⛔ m_currentState ONLY: GuardFlinch is a separate enumerator, so a
                    // guard-flinching target still takes the authored Stun.
```

**The prohibition.** ⛔ Compare `m_currentState` with `DAttackState::HitFlinch` and nothing else. A
target in `GuardFlinch` is not "already flinching" (movement-sim task 88, user ruling 2026-09-21):
it takes the authored projectile Stun. Do not widen the test to `!= Idle`, to `GuardFlinch`, or to
the dwell, and do not read the target's `m_hitReaction`: either reaction kind of a `HitFlinch`
launches.

**What breaks if the edit is made.** A projectile on a guard-flinching (or attacking) target
launches it at `m_projectileHitOnFlinchReaction`'s speed instead of stunning it in place.
Measured by poison (task 29, the real header swapped in, LLT rebuilt, `[@og]` run, restored): widening the test to `!= DAttackState::Idle` fails 1 case, `HitRouting.ProjectileOnFlinchLaunchesElseStuns`.

**The start of the tick, never this tick's routing (og-brawler-feature-separation task A12b, design m13).** ⛔ Read
the target's machine `State`, which is the state the tick starts from: no `integrate` has run in this pass. Do not
read the target's inbound slice or anything else routing writes, and do not move the choice into routing. This
function runs before routing in the same pass, so the slice it would read is the previous pass's, and a choice in
routing would depend on the events applied before it. Measured (A12b's arm 4, the test replaced by the target's
inbound `wasHitThisTick`, `OGBrawlerTests` rebuilt, restored byte-identical):
`DAttack.SameTickPrecedence.AShotOnATargetFlinchingAtTheStartOfTheTickTakesTheOnFlinchRow` fails
(`flinching.target.reactionKind == staticData.m_projectileHitOnFlinchReaction.kind`, `0 == 1`), with the swapped-order
pin of the same file, `HitRouting.ProjectileOnFlinchLaunchesElseStuns`,
`HitRouting.ProjectileOnFlinchSameTickStaysAStun`, `HitRouting.ProjectileOnStunnedTargetLaunchesEndToEnd` and
`GroundAlignedHitRouting.ProjectileOnFlinchKnockbackWritesTheSpawnDirection`.

**Score (§9.1):** substitution on the tagged statement → `yes`.

**Re-homed (og-brawler-feature-separation task A12b, 2026-12-09).** Until A12b this entry was
`BrawlerHitRoutingSystem-guards.md` G-06. A11 moved its tagged statement into this header; A12b moved the entry here
verbatim, with only its id and the additions below changed, after an R0 check of every sentence against the tree.
The tag site, the comparison and the named case are as written; the case reaches this function through the report
since A12b (its rig calls `brawlerProjectile::reportHits` before routing) and still passes. A12b added the paragraph on
the start of the tick: the old branch read the same machine `State`, inside routing; the choice now runs in another
system, before routing, and the design's m13 makes that start-of-tick reading a rule.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
