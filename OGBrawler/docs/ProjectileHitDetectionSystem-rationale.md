<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `ProjectileHitDetectionSystem.h` — rationale

`brawlerProjectile::HitDetectionSystem`: the og-simulation system that runs the projectile detection pass. The **prohibitions** are in
`ProjectileHitDetectionSystem-guards.md`; nothing here is a fence.

**Provenance.** og-brawler-feature-separation task A10a (2026-12-09). §1 is `BrawlerHitDetectionSystem-rationale.md` §5
(D-05), copied verbatim after an R0 check (the note at its end); the old section stays with the old system until
task A10b. §2 is new. A bare guard id names this header's guards file.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The system: order, roles, adapters ∴D-01

* **Firing order.** `SimulationSystemsExecutor` fires systems in template order. The manager's
  `BrawlerSystemsExec` lists this system FIRST, before `brawlerHitRouting::System`, whose branch 2
  reads the `hitsThisTick` written here and whose branch 5 reads `guardBlockedThisTick`. Both
  fire in `preIntegrate` since task 20, so the order holds in that pass.
  `OGBrawlerSimulationManager.h` pins the order with a `static_assert` on `firesBefore` (`BrawlerHitDetectionSystem-rationale.md` §6), and that
  assert was seen to FAIL on a swapped order.
* **Roles.** `AllRoles`, see G-01.
* **Adapters.** The executor constructs each system from the matching argument of its
  `std::piecewise_construct` constructor. The manager passes a constructed `System` built from
  `*m_physAdapter` and `*m_queryAdapter`, which are the same two adapters `m_integrationLayer` uses.
  They are `std::optional`s emplaced per role, so the executor is too (G-02 here, G-01 in
  `UESimulationSession-guards.md`, OGSimulationUnreal's; G-75 in `OGBrawlerSimulationManager-guards.md` until og-ue-simulationcomponentandmanagersplit task 24a). The system holds POINTERS rather than references so it
  stays copy- and move-assignable inside the executor's tuple.
* **Lifecycle hooks** fill and drain one map (task 27): `m_targetIdByRootBodyId`, the capsule
  `BodyId` of every registered character to its `SimCharacterId` (the storage key, `BrawlerHitDetectionSystem-guards.md` G-18). It is the
  same shape as routing's `m_byRootBodyId`. The detector resolves each report hit's root through it,
  and `DAttackHit::targetId` carries the result. Unregistration erases by value. The map is
  per-process and never on the wire; only the id it yields is. Until task 27 the hooks were empty
  and the per-swing ledger was the radial's derived vector, keyed by `BodyId`. The ledger is now the
  radial's synced `State::hitTargets` (`DAttackRadialSimulation-rationale.md` §4.4), which this
  system only reads. ⚠ R0 (task 20): the visualisation reads `guardHits`, not the ledger;
  `guardHits` is per-tick since task 20 and cleared here (`RadialHitDetection-guards.md` G-08).
* **What the radial is after this.** The radial poses its own weapon (task 2 will make that pose a
  closed-form function of wire state), does the attachment math and runs `deactivate`. It no longer
  takes a query adapter at all: `dAttackRadialSimulation::IntegrationUtils` lost its
  `SpatialQueryAdapterType` parameter, because detection was the only thing that queried.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09).** This section is `BrawlerHitDetectionSystem-rationale.md` §5 (D-05), which stays with the old system until og-brawler-feature-separation task A10b deletes it. A10a copied it here verbatim, with only the corrections below changed, after an R0 check of every sentence against the tree. The section describes `brawlerHitDetection::System` and stays true of it. For this system: it is listed in no executor yet, and A10b lists it; its order and requirement are declared to og-simulation (`FiresBefore`, `Requires`) instead of by a `static_assert` on `firesBefore`, whose `static_assert` is in `BrawlerComposition.h` today, not `OGBrawlerSimulationManager.h`; A10a's scratch executor builds it with `systemsFromServices`, not `std::piecewise_construct` (§2). Its lifecycle hooks are empty: the projectile pass names no target id, so the map is the melee system's (`RadialHitDetectionSystem-guards.md` G-05). Corrections: the heading's number (5 → 1) and id (D-05 → D-01); "§6" is named with its file, `BrawlerHitDetectionSystem-rationale.md`; G-09 is G-01 here and G-10 is G-02; G-18 is `BrawlerHitDetectionSystem-guards.md` G-18; G-13 is named with its file, `RadialHitDetection-guards.md` G-08, where A10a re-homed it.

---

## 2. What A10a copied, and what differs

The class is the projectile half of `brawlerHitDetection::System`, statement for statement: the same template
parameters, constructor, adapter accessors, shooter list built from `projectileShooterOf`, and call into
`detectProjectileHits` with the step's own tick (G-04). A10a's impl notes give the copied-line share. What differs:
* **The walk's order** comes from og-simulation's `StorageView::sortedById<SimulatableBrawler>()` (task S3), the
  pairs in ascending id, instead of a vector filled by `forEachSimulatable` and sorted with `std::sort` (G-03).
* **The order and the requirement are declared** (`FiresBefore`, `Requires`, G-05 and G-06) and asserted by
  og-simulation for every executor that lists the system.
* **No melee pass and no target-id map.** Its lifecycle hooks are empty; the melee half, and the map, are
  `brawlerRadial::HitDetectionSystem` (`RadialHitDetectionSystem.h`).
* **Its namespace** is `brawlerProjectile`, the projectile pass's since A10a (`BrawlerProjectileHitDetection-rationale.md`
  §7), so it calls the pass unqualified.

**Where it is listed.** As `RadialHitDetectionSystem-rationale.md` §2 says for the melee system: only in
og-brawler-tests' scratch executor, until task A10b.
