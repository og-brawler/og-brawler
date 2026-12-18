<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-guards.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's guards doc, deleted with it after every entry was re-homed; named where an entry says where it came from. It must NOT resolve -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-rationale.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's rationale doc, deleted with it after every section was re-homed; named where a section says where it came from. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::System -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system, split into brawlerRadial::HitDetectionSystem and brawlerProjectile::HitDetectionSystem; named in history. It must NOT resolve -->
<!-- lint-external-ref: firesBefore -- RETIRED by og-brawler-feature-separation task A10b: og-brawler's order helper, replaced by the FiresBefore and Requires each detection system declared to og-simulation from A10b until P5 (og-simulation retired both in P7); named in history. It must NOT resolve -->
<!-- lint-external-ref: BrawlerSystemsExec -- RETIRED name: the Unreal manager's alias of the systems executor (until og-ue-simulationcomponentandmanagersplit task 24a); the order assert's message named it until og-brawler-feature-separation task A10b deleted the assert. It must NOT resolve -->
<!-- lint-external-ref: brawlerAttack::ReportedHits -- RENAMED by og-brawler-feature-separation task G2b (2026-12-18): now brawlerHitRouting::derivedState::ReportedHits; kept where a dated record (a measured error message, a retired guard, the provenance) names the old spelling. It must NOT resolve -->
# `ProjectileHitDetectionSystem.h` — rationale

`brawlerProjectile::HitDetectionSystem`: the og-simulation system that runs the projectile detection pass. The **prohibitions** are in
`ProjectileHitDetectionSystem-guards.md`; nothing here is a fence.

**Provenance.** og-brawler-feature-separation task A10a (2026-12-09). §1 is `BrawlerHitDetectionSystem-rationale.md` §5
(D-05), copied verbatim after an R0 check (the note at its end); the old section stayed with the old system until
task A10b (2026-12-09), which listed this system, deleted the old one and its docs, retired their ids and made
§1 true of this system (the notes at its end). §2 is new. A10b re-homed the deleted doc's untagged §8 here as §3. §4 is og-brawler-feature-separation task P5's. A bare guard id names this header's guards file.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The system: order, roles, adapters ∴D-01

* **Firing order.** `SimulationSystemsExecutor` fires systems in template order.
  `BrawlerComposition::Systems` lists this system after `brawlerRadial::HitDetectionSystem` and before
  `brawlerHitRouting::System`, which applies the reports this system's pass ends with (since
  og-brawler-feature-separation task A12b; until then routing's branches 3 and 4 read the `detectedThisTick` written
  here). Both
  fire in `preIntegrate` since task 20, so the order holds in that pass.
  Since og-brawler-feature-separation task P5 the order follows from what the systems declare (§4): this system's
  pre hook writes `brawlerHitRouting::derivedState::ReportedHits`, which routing's pre hook owns, and og-simulation's
  timeline refuses an executor that lists routing first (EXECUTION ORDER VIOLATION). From A10b until P5 this system
  declared the order itself (`FiresBefore`, the retired G-05), and A10b's arm 1 saw og-simulation's `SYSTEM ORDER:`
  assert FAIL on a list with routing before this system. Its place after the radial's system is not an order (§4).
* **Roles.** `AllRoles`, see G-01. Routing must be listed and fire on every role this system fires on: without
  routing nothing owns the slice the pre hook writes (UNOWNED EXTERNAL REF), and an `AuthorityOnly` routing would
  own a slice this `AllRoles` system writes (SYSTEM ROLE, og-simulation's R7) (§4). From A10b until P5 this system
  declared routing in `Requires` (the retired G-06).
* **The report (og-brawler-feature-separation task A12b).** After `detectProjectileHits`, `preIntegrate` builds one
  `brawlerAttack::HitTargets` from the same sorted list and calls `brawlerProjectile::reportHits` for every shooter
  in id order, into the shooter's `brawlerHitRouting::derivedState::ReportedHits` (`ProjectileHitReport-rationale.md`
  §1). Routing applies and clears the reports (`BrawlerHitRoutingSystem-rationale.md` §3); the pre hook declares the
  shooter's `ReportedHits` as a write into routing's slice for that reason (§4). The report makes no adapter call.
* **Adapters.** The brawler's executor is built with og-simulation's `systemsFromServices`:
  `BrawlerSessionGame::emplaceSystems` emplaces it from the session's body adapter and query adapter, and each
  listed system that can be built from those two is. The session passes `*m_physAdapter` and `*m_queryAdapter`,
  which are the same two adapters `m_integrationLayer` is emplaced with (`SessionRuntime.h`).
  They are `std::optional`s emplaced per role, so the executor is too (G-02 here, G-01 in
  `UESimulationSession-guards.md`, OGSimulationUnreal's; G-75 in `OGBrawlerSimulationManager-guards.md` until og-ue-simulationcomponentandmanagersplit task 24a). The system holds POINTERS rather than references so it
  stays copy- and move-assignable inside the executor's tuple.
* **Lifecycle hooks:** none since og-brawler-feature-separation task P5, which deleted the two empty ones (§4):
  the projectile pass names no target id. The map task 27 added,
  `m_targetIdByRootBodyId`, is the melee system's, with the rest of this bullet as it stood
  (`RadialHitDetectionSystem-rationale.md` §1, `RadialHitDetectionSystem-guards.md` G-05).
* **What the radial is after this.** The radial poses its own weapon (task 2 will make that pose a
  closed-form function of wire state), does the attachment math and runs `deactivate`. It no longer
  takes a query adapter at all: `dAttackRadialSimulation::IntegrationUtils` lost its
  `SpatialQueryAdapterType` parameter, because detection was the only thing that queried.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09).** This section is `BrawlerHitDetectionSystem-rationale.md` §5 (D-05), which stays with the old system until og-brawler-feature-separation task A10b deletes it. A10a copied it here verbatim, with only the corrections below changed, after an R0 check of every sentence against the tree. The section describes `brawlerHitDetection::System` and stays true of it. For this system: it is listed in no executor yet, and A10b lists it; its order and requirement are declared to og-simulation (`FiresBefore`, `Requires`) instead of by a `static_assert` on `firesBefore`, whose `static_assert` is in `BrawlerComposition.h` today, not `OGBrawlerSimulationManager.h`; A10a's scratch executor builds it with `systemsFromServices`, not `std::piecewise_construct` (§2). Its lifecycle hooks are empty: the projectile pass names no target id, so the map is the melee system's (`RadialHitDetectionSystem-guards.md` G-05). Corrections: the heading's number (5 → 1) and id (D-05 → D-01); "§6" is named with its file, `BrawlerHitDetectionSystem-rationale.md`; G-09 is G-01 here and G-10 is G-02; G-18 is `BrawlerHitDetectionSystem-guards.md` G-18; G-13 is named with its file, `RadialHitDetection-guards.md` G-08, where A10a re-homed it.

**Made true of this system (og-brawler-feature-separation task A10b, 2026-12-09).** A10b listed this system and deleted `brawlerHitDetection::System`, so the section, which until then described the old system, now describes this one. Corrections: the firing-order bullet named the manager's `BrawlerSystemsExec` and said `OGBrawlerSimulationManager.h` pins the order with a `static_assert` on `firesBefore`; that assert was in `BrawlerComposition.h` since og-brawler-bevy task 1 (A10a's R0 finding (b)), and A10b deleted it with the helper (§4). The bullet now names the list and og-simulation's declared order. The roles bullet names routing's role, which og-simulation's `Requires` check covers; the deleted assert checked the order only. The adapters bullet said the executor constructs each system from its `std::piecewise_construct` argument and the manager passes a constructed `System`; the session now emplaces the executor with `systemsFromServices`. The lifecycle-hooks bullet described the old system's map, which is the melee system's; it now says the hooks are empty and points there, where the bullet is kept whole. The firing-order bullet named the melee branches 2 and 5, which read the melee system's slices; it now names branches 3 and 4. The pointers, the per-role optionals and the guard ids are as written.

---

## 2. What A10a copied, and what differs

A10a wrote the class as the projectile half of `brawlerHitDetection::System`, statement for statement: the same template
parameters, constructor, adapter accessors, shooter list built from `projectileShooterOf`, and call into
`detectProjectileHits` with the step's own tick (G-04). A10a's impl notes give the copied-line share. What differs:
* **The walk's order** came from og-simulation's `StorageView::sortedById<SimulatableBrawler>()` (task S3), the
  pairs in ascending id, instead of a vector filled by `forEachSimulatable` and sorted with `std::sort` (G-03).
  Since og-brawler-feature-separation task P5 it comes from `view.of<SimulatableBrawler>().sortedById()`, the pre
  hook's handles in the same order (§4).
* **The order and the requirement were declared** (`FiresBefore`, `Requires`, G-05 and G-06, both retired) and
  asserted by og-simulation for every executor that lists the system. Since og-brawler-feature-separation task P5
  both follow from the declared data (§4).
* **No melee pass and no target-id map.** It has no lifecycle hook since P5 (its two were empty); the melee half, and the map, are
  `brawlerRadial::HitDetectionSystem` (`RadialHitDetectionSystem.h`).
* **Its namespace** is `brawlerProjectile`, the projectile pass's since A10a (`BrawlerProjectileHitDetection-rationale.md`
  §7), so it calls the pass unqualified.

**Where it is listed.** Second in `BrawlerComposition::Systems`, after the melee system and before routing,
since og-brawler-feature-separation task A10b (2026-12-09); until then only in og-brawler-tests' scratch executor, as
`RadialHitDetectionSystem-rationale.md` §2 says for the melee system.

---

## 3. The projectile pass (og-netcode-v2-field-defects task 17)

`preIntegrate` calls `detectProjectileHits` (`BrawlerProjectileHitDetection.h`) after the melee
loop, over the same sorted `ordered` walk. One system, two passes: the lead's recommendation,
discussed with the user. The two passes write disjoint `DerivedState` slices (radial and
projectile), so their order decides nothing today; melee first keeps the existing pass unchanged.

* **What it is.** The projectile's per-slot overlap, projectile-vs-projectile cancel and guard
  classification, moved out of the SHOOTER's `integrate`, where they read the target's guard and
  the other shots mid-tick (the same class as the melee phantom). Its law, timing and limits are in
  `BrawlerProjectileHitDetection-rationale.md`.
* **Its tick.** The step's own tick (G-04). The shot is tested where this step's `integrate`
  puts it, and the reaction lands in this step: one tick earlier than when the shooter's
  `integrate` detected it, which aligns the projectile with melee's latency.
* **What it hands on.** Each shooter's `brawlerProjectileSimulation::DerivedState::detectedThisTick`.
  Routing branches 3 and 4 read it in the same pass (`firesBefore` still pins detection before
  routing), and the shooter's `integrate` ends the slot from it. The sub-simulation stays the only
  writer of its wire slot (user ruling R1 (b)).
* **Adapters.** The same two this system was constructed with (G-02). The pass reads the guard
  transform through the read-only body adapter and parents only the projectile's own query volumes.

**Re-homed (og-brawler-feature-separation task A10b, 2026-12-09).** Until A10b this section was `BrawlerHitDetectionSystem-rationale.md` §8, an untagged section of the old system, which A10b deleted with its docs. It moved here verbatim, after an R0 check of every name against the tree. Its first paragraph is the record of task 17's design, one system with two passes: since A10b the two passes are two systems, `brawlerRadial::HitDetectionSystem` and this one, listed in that order in `BrawlerComposition::Systems`, and this system walks the shooters in its own `sortedById` order (G-03). Their order still decides nothing: the two passes write disjoint slices, and A10b measured the swap (`ProjectileHitDetectionSystem-guards.md`, the paragraph on the other attack's system). Where the section says `firesBefore` pins detection before routing, this system's declared `FiresBefore` does it now (G-05). Corrections: the heading's number (8 → 3), and the guard ids: G-14 is G-04 here, G-10 is G-02. Since og-brawler-feature-separation task A12b this system's own report, `brawlerProjectile::reportHits`, reads `detectedThisTick` in the same pass, after `detectProjectileHits`, and routing applies what it reports.

---

## 4. The declared shape (og-brawler-feature-separation task P5)

Since P5 the system is in og-simulation's declared shape (`OGSimulation/SystemDependencies.h`): a `kRoleAffinity` and
one hook, `preIntegrate`, with its declaration, and none of the earlier shape's `RequiredSimulatables`, `FiresBefore` or
`Requires` (og-simulation retired that shape in task P7). The three
empty hooks (`postIntegrate` and the two lifecycle hooks) went, since a hook is optional in this shape. The declaration
is at namespace scope, so a rig names it without the adapter parameters, and the class aliases it.

| hook | declaration | why each entry |
|---|---|---|
| `preIntegrate` | `brawlerProjectile::HitDetectionPreIntegrate`, against `SimulatableBrawler`: `External` the projectile `State` and the machine `State`, both `const`; `ExternalDerived` the projectile `DerivedState` and `brawlerHitRouting::derivedState::ReportedHits`, both writable; `PhysicsDeclarations` the projectile's three `PhysicsDeclaration<0>`, `<1>` and `<2>`; `Constants` `simulatableBrawler::CharacterBindings` | the pass reads each shooter's projectile `State` and its three slots' bindings and writes its `DerivedState` (`projectileShooterOf`); the report reads the projectile `State` (the slots), the `DerivedState` (the outcomes) and the target's machine `State` (the flinch choice, `ProjectileHitReport-guards.md` G-01), and writes `ReportedHits` (`ProjectileHitReport-rationale.md` §1); `HitTargets` reads each character's capsule id |

The declaration is minimal: P5 removed each entry in turn, and each removal stopped the build with og-simulation's
named message (`DEPENDENCIES: get<T>() / edit<T>() names a type this list does not declare` for a list entry, and
the `bindings<D>()`, `constant<C>()` or `of<SimT>()` message for the others). The static data the hook reads is
handed whole to every hook and is not declared.

**The order follows from the data.** The pre hook's `brawlerHitRouting::derivedState::ReportedHits&` is a write into a
slice routing's pre hook owns, so og-simulation's timeline wants this hook before routing's in the same phase, as for
the radial's system (`RadialHitDetectionSystem-rationale.md` §5, which records P5's arms: routing moved before both
detection systems in `BrawlerComposition::Systems` → EXECUTION ORDER VIOLATION naming `brawlerAttack::ReportedHits`). A
list without routing leaves the slice with no owner (UNOWNED EXTERNAL REF) [derived from the radial's arm; not run on
this system]. The failure the reversed order would bring, as the retired G-05 named it: routing would apply the PREVIOUS
pass's reports, and every projectile reaction would be routed one step after the step whose `integrate` ended the shot
[derived; not run].

**The projectile `DerivedState` is written first (R4).** The pre hook writes a slice the projectile sub-simulation
owns, which og-simulation's timeline accepts only from a pre hook, because the write comes before the owner
integrates. The pass's reset makes that write the slice's whole per-tick content
(`BrawlerProjectileHitDetection-guards.md` G-01).

**The other attack's detection system.** Moved from the retired G-05, as it stood:

> **No order against the other attack's detection system, and that is measured (A10b).** This system declares no order against `brawlerRadial::HitDetectionSystem`, and the brawler's list fires the radial's system first only because it is written in that order. With the two swapped in a scratch `BrawlerComposition::Systems` (og-brawler-feature-separation task A10b, 2026-12-09), the flat and slope goldens, A0's four scenarios (core, radial, projectile, interaction), all 34 golden-trace cases, the Jolt fingerprint and the drift rig's hashes for both anchors were unchanged, so nothing either pass reads is written by the other. Only the call journal differed: the two passes' query calls, interleaved in the other order within a pass, with every call and its result the same. That is the order the journal records, not an outcome. A difference in that set would be an undeclared dependency between the two attacks and would need a ruling and a declared edge, never one declared by a feature on the other. Repeated by og-brawler-feature-separation task A12b (2026-12-09), with each system ending its pass in its report: the same set equal, and the call journal's entries the same multiset on every tick of all six journalled scenes, in another order on 5 flat, 4 slope and 43 interaction ticks.

Since P5 neither system declares an order: each pre hook writes its own attack's derived slice and both write
`ReportedHits`, and neither reads what the other writes, so the timeline puts neither before the other.
`SameTickPrecedenceTest.cpp`'s swapped executor builds and its cases pass.

**Handles.** The walk takes `view.of<SimulatableBrawler>().sortedById()`, the pre hook's handles in ascending id
(G-03); `projectileShooterOf` builds each shooter from its handle, and `HitTargets` is built from the same list
(`HitTargets-rationale.md` §1). The walk's list is not `const`, since a handle's writable references are reached
through non-`const` members. The report's self-hit skip compares ids since P5 (`ProjectileHitReport-rationale.md`
§1).
