<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `MoveMagnitude.h` — rationale

Source: `Attack/MoveMagnitude.h`, in the old convention: its one comment line stays in the header, verbatim, and it has
no docs pointer. This file has no guards document; the header states no prohibition.

**Provenance.** og-brawler-feature-separation task A14 (2026-12-08) moved `dAttackDirection::kMoveMagnitudeEpsilon` verbatim,
with its comment line, out of `Attacks/Radial/DAttackDirectionClassifier.h` into this core header. The name, the namespace
and the value (`0.00001f`) are unchanged.

**Renamed (og-brawler-feature-separation task A24d, 2026-12-10).** The constant moved from namespace `dAttackDirection`,
the radial classifier's namespace, into `brawlerAttack`, the core's attack namespace, in this header. Its type, value and
comment line are unchanged, and no alias is left: `brawlerAttack::kMoveMagnitudeEpsilon` is its one name. This is the
separate change §3 named until then.

## 1. What it is

The length of a move stick below which there is no direction. Two readers: the radial's classifier
(`dAttackDirection::classify`, which calls a shorter stick the forward swing) and the projectile's held trigger
(`dAttackMachineSimulation::wantsHeldProjectile`, through `inputSequence::stickMatchesStep`, `ProjectileMachine-guards.md`
G-01). The client zeroes the stick under its deadzone before it reaches either, so the epsilon only has to reject that
zero.

## 2. Why a core header

Until A14 the projectile's machine header included the radial's classifier for this one constant: a cross-feature
include, marked temporary by A13. Both features read it, so it belongs to neither. Moving it here keeps one definition
(the held trigger and the classifier still agree on "no direction") and lets the projectile include nothing from
`Attacks/Radial/`.

## 3. Why the namespace is `brawlerAttack`

Both features read the value, so its name belongs to neither. A14 kept the classifier's namespace, `dAttackDirection`,
so that the tests and docs that named it compiled and read unchanged, and called renaming it a separate change. That
left the projectile's held trigger spelling a radial name, which the feature separation's folder grep found (A24d).
A24d made the change: the constant is in `brawlerAttack`, the namespace of the core's other attack vocabulary
(`brawlerAttack::AttackIdRange` in `AttackId.h`, and `HitDirection.h`, `HitEvent.h`, `HitTargets.h`). Every reader is
re-spelled: the classifier, the held trigger, and four lines of og-brawler-tests (the legacy machine oracle, the
transition test's zero-stick case, and two in the stick routing test).
