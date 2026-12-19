<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `ProjectileHitReport.h` — rationale

Source: `OGBrawler/Attacks/Projectile/ProjectileHitReport.h`. The **prohibitions** are in
`ProjectileHitReport-guards.md`; nothing here is a fence.

**Provenance.** og-brawler-feature-separation task A11 (2026-12-07) moved the projectile half of hit routing out of
`BrawlerHitRoutingSystem.h` into this header verbatim: branch 3 (the shot hits). Task A12b (2026-12-09) made it the
report function `brawlerProjectile::reportHits` (§1), gave the header this docs pair, and moved the text that
describes it here from `BrawlerHitRoutingSystem-rationale.md`, verbatim after an R0 check of every sentence against
the tree: §3.3 and §3.4 (§2 and §3 here), the shot row of §4.4's table (§4), the shot cases of §6 (§5), row 6 of §8
with three of its checked items (§6), and the archive runs that name this attack (§A). A bare section number or guard
id in the moved text is the routing system's docs; each moved section ends with its corrections. The design is the
initiative's Revision 3, "Routing: one core system that names no weapon", in its workspace outside this repository.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The report (og-brawler-feature-separation task A12b)

`brawlerProjectile::reportHits(attacker, targets, staticData, reported)` turns what the projectile pass wrote into the
shooter's `brawlerHitRouting::derivedState::ReportedHits` (`HitRoutingDerivedState-rationale.md` §5).
`brawlerProjectile::HitDetectionSystem` calls it at the end of its `preIntegrate`, after `detectProjectileHits`, for
every shooter in ascending id, with one `brawlerAttack::HitTargets` built from the same sorted list. The routing system,
listed after it, applies the reports and clears them (`BrawlerHitRoutingSystem-rationale.md` §3).

* **One event per slot whose outcome this pass is `SlotOutcome::Hit`**, in slot order:
  * `targetRootBodyId`: the slot detection's `struckRootBodyId`;
  * `spec`: `m_projectileHitOnFlinchReaction` when the target's machine `State` is `HitFlinch` at the start of the
    tick, else `m_projectileHitReaction` (guards G-01; §2);
  * `directionXY`: `normalisedXY(slot.spawnDir, glm::vec2(1.f, 0.f))`;
  * `directionWorld`: `projectileDirectionWorld(slot.spawnDir)` (§4);
  * `attackId`: `kAttackIds.first`, the projectile's one attack id, the value of the old sentinel
    `kHadoukenSequenceSentinel` (`ProjectileMachine.h`).
* **Handles (og-brawler-feature-separation task P5).** `attacker` and each target are handles of the projectile
  system's pre-hook declaration (`ProjectileHitDetectionSystem-rationale.md` §4): the report is a function template
  over the handle type, and reads the projectile `State` and `DerivedState` and the target's machine `State`
  through each handle's `deps`, the values it read through the character until then.
* **The two skips** of the old branch: a root body `HitTargets` does not find, and the shooter itself, report nothing.
  Routing keeps both skips too, with its own map. Since P5 the second compares the target's id with the shooter's
  (`target->id == attacker.id`; their addresses until then). The two are equivalent: the storage holds one character
  per id, and `HitTargets` hands out a handle of the same list the shooter comes from, so the two name one character
  exactly when their ids are equal. Routing's own skip hides this one from every routed case, so
  `ProjectileReport.AHitOnTheShooterIsNotReported` reads the report before routing: P5 saw it fail with this skip
  removed, and no other case.
* **No guard-block flag.** A blocked shot does not recoil its shooter (og-attackstatetransition-cleanup task 4, §3), so
  the report never sets `attackerGuardBlocked`.
* **It reads and does not write a target**, and makes no adapter call: A12b's call journal is equal to A0's pin.

**The rows are `Overriding` (A12b).** Both projectile rows (`ProjectileStaticData.h`) carry
`SameTickPrecedence::Overriding`, so routing applies a shot's event after every `Normal` event of the tick, and a shot
replaces a same-tick swing's reaction on the same target. That was the outcome before A12b by the order of the
branches (§5); the precedence makes it the rows' own. The static data field oracle changed in exactly those two
records (`m_projectileHitReaction.sameTickPrecedence` and `m_projectileHitOnFlinchReaction.sameTickPrecedence`,
0 → 1). Pinned across the two attacks by `DAttack.SameTickPrecedence.ASwingAndAShotOnOneTickTakeTheShot` (the shooter's
id lower than the swinger's) and `DAttack.SameTickPrecedence.TheDetectionSystemsInTheOtherOrderGiveTheSameReactions`;
seen failing with both rows at `Normal` (A12b's arm 1).

**Branch numbers.** Other documents cite the routing system's old branches. Branch 3 is the slot loop in
`reportHits`; branch 4 was retired by og-attackstatetransition-cleanup task 4 (§3).

---

## 2. Branch 3 — projectile hits (T3, movement-sim task 88)

A slot the detector found `Hit` in this pass routes a hit to the struck character. It is one-shot
because the detector resets `detectedThisTick` at the top of every pass
(`BrawlerProjectileHitDetection-guards.md` G-01) and the shooter's own `integrate` ends the slot in
the same step. ⚠ R0: "once" needs the shooter to be integrated. A NoSlot shooter on a resim replay is
detected and routed again on each skipped pass, the accepted residual of
`BrawlerProjectileHitDetection-rationale.md` §4. Until task 17 the branch matched the wire slot's
`endTick` (and `endReason` 2) against the tick integrated last.

**Stun, or launch a target already flinching** (movement-sim task 88; guards G-06). The spec is
`m_projectileHitReaction` (a Stun), or `m_projectileHitOnFlinchReaction` (a Knockback) when the target
is in `HitFlinch`, whatever its reaction kind (user ruling 2026-09-21); the machine's cross-kind
rules do the rest. The direction is the shot's `spawnDir` projected to the ground plane, falling back to forward (`(1, 0)`); a Stun
discards it. The 3-D `hitDirectionWorld` is the normalised `spawnDir` (§4.4); a projectile row has no direction
source (design OQ15; since og-brawler-feature-separation task A12a, OQ6, the source is a member of the melee row only). The target's machine state is read in THIS pass, before any `integrate`, so a melee hit
routed in the same pass has not reached the target's machine yet and a same-pass projectile sees the
pre-hit state and stays a Stun (pinned by `HitRouting.ProjectileOnFlinchSameTickStaysAStun`). Both
inputs are on the wire, so a resim reproduces the choice. See §6 for what that pass does to the
melee hit's reaction.

**The on-flinch speed.** The Knockback row's 17.89 m/s (`ProjectileStaticData.h`) is the user's re-tune of task 88's
20 m/s, which was the melee knockback's speed; the radial's side swings (sequences 0 to 3) still knock back at 20 m/s
(`RadialStaticData.h`). Until og-brawler-feature-separation task A24d the projectile's comment said "the melee
knockback's"; A24d moved the comparison here, so the projectile's files state only their own value.

Moved from `BrawlerHitRoutingSystem-rationale.md` §3.3 by A12b. Since A12b the choice runs in the report, in the
projectile detection system's pass, still before any `integrate`, and the machine `State` it reads is the state the
tick starts from (design m13, guards G-01): `DAttack.SameTickPrecedence.AShotOnATargetFlinchingAtTheStartOfTheTickTakesTheOnFlinchRow`
pins it beside `HitRouting.ProjectileOnFlinchSameTickStaysAStun`. Since A12a the direction source is a member of the
melee row (`brawlerRadial::MeleeHitReactionSpec`). Corrections: "guards G-06" is G-01 here; "§4.4" is §4 here; "§6"
is §5 here.

---

## 3. Branch 4 — projectile guard-blocks (T15), retired

A slot the detector found `BlockedByGuard` routes a recoil to its own shooter: the slot's owner is
the character being iterated, so there is no lookup and no self-hit filter (self is the target). The
machine turns it into `GuardFlinch` from any state but `GuardFlinch`, because a projectile can be
blocked long after its shooter's Hadouken commitment has ended (`DAttackMachineSimulation-guards.md`
G-04). The pristine's "T14's blockedByGuard" is `endReason` 4, which `integrate` still writes from
the outcome.

⚠ **Retired by og-attackstatetransition-cleanup task 4 (2026-10-04).** The user ruled (2026-10-03)
that a blocked projectile does not recoil its shooter; the punish window comes from the shooter's
longer Hadouken commitment instead (`DAttackMachineSimulation-rationale.md` §15). The machine was
the flag's only reader, so the loop, the flag and machine guard G-04 were deleted together. The
detector still reports `BlockedByGuard`, and the projectile integrate still ends the slot with
`endReason` 4 and places the block indicator. Pinned by `HitRouting.ProjectileOutcomeIsRoutedWhateverTheStepKind`
(a block leaves its shooter's slice untouched on every step kind) and
`DAttack.AttackTransitions.ProjectileBlockDoesNotFlinchShooter`.

Moved from `BrawlerHitRoutingSystem-rationale.md` §3.4 by A12b. The detector still reports `BlockedByGuard`; the
report reads only `Hit` and reports nothing for a block. Both named cases pass.

---

## 4. The 3-D direction

The shot row of the 3-D direction table (`RadialHitReport-rationale.md` §4.2 holds the melee rows and the section):

| source | `hitDirectionWorld` |
|---|---|
| projectile (either row) | `glm::normalize(slot.spawnDir)`; a zero `spawnDir` gives `simFrame::compose(glm::vec2(1.f, 0.f), 0.f)`, the 3-D form of the XY fallback |

Moved from `BrawlerHitRoutingSystem-rationale.md` §4.4 by A12b. It is `projectileDirectionWorld(slot.spawnDir)`, a
helper of this header since A11. A Stun writes a zero direction (`resolveHitReaction`, the routing system's §4.1), so
the shot's direction reaches the slice only through the on-flinch row, a Knockback.

---

## 5. Two hits on one target in one tick

Moved from `BrawlerHitRoutingSystem-rationale.md` §6 by A12b, the two bullets that describe this attack:

* **melee then projectile.** Branch 3 runs after branch 2 for every character, so a projectile hit
  overwrites a same-pass melee hit's reaction: a knockback becomes the projectile's Stun (0.65 s),
  because the projectile reads the pre-hit machine state (§3.3). Measured and pinned as observed in
  `HitRouting.ProjectileOnFlinchSameTickStaysAStun`, section 2 (kind Stun, speed 0, dwell 0.65).
* **two projectiles.** Within branch 3, the higher shooter id, then the higher slot index.

Since A12b the same outcomes come from `brawlerAttack::orderForApplication` (`HitEvent-rationale.md` §3): the shot's
`Overriding` event is applied after the swing's `Normal` one, and one shooter's two slots on one target keep their slot
order (the order is stable), so the higher slot index is still applied last; two shooters' events are ordered by
attacker id. Corrections: "Branch 3 runs after branch 2 for every character" is the precedence since A12b; "§3.3" is
§2 here.

---

## 6. R0: the moved row

The row of `BrawlerHitRoutingSystem-rationale.md` §8 (every false claim task 29 found in the routing header) that
describes this header's text, under its number there:

| # | where (pristine) | the claim | what is true |
|---|---|---|---|
| 6 | 115-116, 247-249 | a projectile hit "fires once" | only when the shooter is integrated on the step (§3.3) |

Moved by A12b. Corrections: "§3.3" is §2 here.

Three of the routing doc's checked-and-true items describe this attack: `HitRouting.ProjectileOnFlinchSameTickStaysAStun`,
`m_projectileHitReaction` being a Stun, and branch 4 needing no lookup.

---

## §A The removed comments, VERBATIM

The runs of the routing header's archive (`BrawlerHitRoutingSystem-rationale.md` §A, the shipped bytes of
`BrawlerHitRoutingSystem.h` at md5 `db7ce95d…`) whose content lives in this header, or that name its simulation. A12b
moved them here verbatim; two are parts of a longer run there. ⚠ Several are false: read the section, not the archive
(§6).

<!-- pristine lines 25-25 --> → the routing system's §1 (its dependency list; corrected: its §8 row 12). Part of the run 4-46: the one line that names this attack's simulation header, which A11 moved here with branch 3.
```
// SimulatableBrawler, BrawlerProjectileSimulation, brawlerInboundHit, and the
```

<!-- pristine lines 114-120 --> → §2 and §3 (corrected: §6 row 6). Part of the run 105-139.
```
        //   3. Projectile damage hits (T3; SlotOutcome::Hit): route HitFlinch to the
        //      struck character. Fires once: the detector resets the outcome every
        //      pass, and the shooter's integrate ends the slot in the same step.
        //      [movement-sim task 88] The spec is m_projectileHitReaction (Stun), or
        //      m_projectileHitOnFlinchReaction (Knockback) when the target is in HitFlinch.
        //   4. Projectile guard-blocks (T15; SlotOutcome::BlockedByGuard): route
        //      GuardFlinch to the shooter (self-flag; no map lookup).
```

<!-- pristine lines 246-251 --> → §2 (corrected: §6 row 6)
```
            // 3. Projectile damage hits — a slot the detector found HIT in this pass
            //    routes a one-shot inbound hit to the struck character. One-shot
            //    because the detector resets detectedThisTick at the top of every pass
            //    and the shooter's integrate ends the slot in this same step.
            //    [og-netcode-v2-field-defects task 17] It used to match the wire slot's
            //    endTick (and endReason 2) against the tick integrated last.
```

<!-- pristine lines 271-280 --> → §2 and guards G-01
```
                    // [movement-sim task 88] A target ALREADY in HitFlinch (either reaction
                    // kind, user ruling 2026-09-21) is LAUNCHED rather than re-stunned; the
                    // machine's cross-kind rules (design_hit_reactions.md §3) do the rest.
                    // ⛔ m_currentState ONLY: GuardFlinch is a separate enumerator, so a
                    // guard-flinching target still takes the authored Stun.
                    // ⭐ Read in THIS pass, before any integrate: a melee hit routed in the same
                    // pass has not reached the target's machine yet, so a same-pass projectile
                    // still sees the pre-hit state and stays a Stun (pinned in
                    // HitRouting.ProjectileOnFlinchSameTickStaysAStun). Both inputs are on the
                    // wire, so a resim reproduces the choice.
```

<!-- pristine lines 285-286 --> → §2
```
                    // The direction below is the projectile's travel direction; a Stun
                    // discards it, a Knockback launches along it.
```

<!-- pristine lines 297-302 --> → §3
```
            // 4. [T15] Shooter-side projectile-blocked routing — any projectile
            //    slot the detector found BLOCKED by a guard in this pass (T14's
            //    blockedByGuard) routes a GuardFlinch trigger to the slot's OWNING
            //    character (the shooter). No map lookup — the shooter IS the
            //    attacker whose sim is being iterated. No self-hit filter: self is
            //    exactly the right target here.
```
