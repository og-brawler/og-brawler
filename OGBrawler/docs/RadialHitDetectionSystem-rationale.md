<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-rationale.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's rationale doc, deleted with it after every section was re-homed; named where a section says where it came from. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::System -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system, split into brawlerRadial::HitDetectionSystem and brawlerProjectile::HitDetectionSystem; named in history. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::firesBefore -- RETIRED by og-brawler-feature-separation task A10b: og-brawler's order helper, replaced by og-simulation's declared order; named in history. It must NOT resolve -->
<!-- lint-external-ref: firesBefore -- RETIRED by og-brawler-feature-separation task A10b: og-brawler's order helper, replaced by the FiresBefore and Requires each detection system declared to og-simulation from A10b until P5 (og-simulation retired both in P7); named in history. It must NOT resolve -->
<!-- lint-external-ref: BrawlerSystemsExec -- RETIRED name: the Unreal manager's alias of the systems executor (until og-ue-simulationcomponentandmanagersplit task 24a); the order assert's message named it until og-brawler-feature-separation task A10b deleted the assert. It must NOT resolve -->
<!-- lint-external-ref: HitDetection.FiresBeforeTraitSeesTheExecutorOrder -- RENAMED by og-brawler-feature-separation task A10b to HitDetection.TheShippedSystemsOrderBuilds (its reversed and missing sections became seen-failing arms); named in a quoted retired section. It must NOT resolve -->
<!-- lint-external-ref: wasProjectileBlockedThisTick -- RETIRED by og-attackstatetransition-cleanup task 4: named here as one of the three signals task 20 moved. It must NOT resolve -->
<!-- lint-external-ref: ActorInstanceHandle.cpp -- Unreal Engine 5.6 source (Engine/Source/Runtime/Engine/Private/Engine/), outside every scan root; read with gh api at commit cdda65ce -->
<!-- lint-external-ref: HitDetectionSystemsTest.cpp -- DELETED by og-brawler-feature-separation task A24b: its cases are in Attacks/Radial/RadialHitDetectionSystemsTest.cpp and Attacks/Interaction/InteractionHitDetectionSystemsTest.cpp. Named in a dated record, kept as it stood. It must NOT resolve -->
<!-- lint-external-ref: HitDetectionSystemsTest-rationale.md -- DELETED by og-brawler-feature-separation task A24b: split with its source into the two feature files' rationale docs; the record of A10b's deleted comparison cases is in InteractionHitDetectionSystemsTest-rationale.md. Named in a dated record, kept as it stood. It must NOT resolve -->
<!-- lint-external-ref: brawlerAttack::ReportedHits -- RENAMED by og-brawler-feature-separation task G2b (2026-12-18): now brawlerHitRouting::derivedState::ReportedHits; kept where a dated record (a measured error message, a retired guard, the provenance) names the old spelling. It must NOT resolve -->
# `RadialHitDetectionSystem.h` — rationale

`brawlerRadial::HitDetectionSystem`: the og-simulation system that runs the melee detection pass. The **prohibitions** are in
`RadialHitDetectionSystem-guards.md`; nothing here is a fence.

**Provenance.** og-brawler-feature-separation task A10a (2026-12-09). §1 is `BrawlerHitDetectionSystem-rationale.md` §5
(D-05), copied verbatim after an R0 check (the note at its end); the old section stayed with the old system until
task A10b (2026-12-09), which listed this system, deleted the old one and its docs, retired their ids and made
§1 true of this system (the notes at its end). §2 is new, and §5 is og-brawler-feature-separation task P5's. A10b re-homed two sections of the deleted doc: §3 was its
§7 (untagged), and §4 records its §6 (D-06, retired). A bare guard id names this header's guards file.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The system: order, roles, adapters ∴D-01

* **Firing order.** `SimulationSystemsExecutor` fires systems in template order.
  `BrawlerComposition::Systems` lists this system FIRST, before `brawlerHitRouting::System`, which applies the
  reports this system's pass ends with (since og-brawler-feature-separation task A12b; until then routing's branch 2
  read the `hitsThisTick` written here and its branch 5 `guardBlockedThisTick`). Both
  fire in `preIntegrate` since task 20, so the order holds in that pass.
  Since og-brawler-feature-separation task P5 the order follows from what the systems declare (§5): this system's
  pre hook writes `brawlerHitRouting::derivedState::ReportedHits`, which routing's pre hook owns, and og-simulation's
  timeline refuses an executor that lists routing first (EXECUTION ORDER VIOLATION). From A10b until P5 this system
  declared the order itself (`FiresBefore`, the retired G-06); §4 records the helper that declaration replaced.
* **Roles.** `AllRoles`, see G-01. Routing must be listed and fire on every role this system fires on: without
  routing nothing owns the slice the pre hook writes (UNOWNED EXTERNAL REF), and an `AuthorityOnly` routing would
  own a slice this `AllRoles` system writes (SYSTEM ROLE, og-simulation's R7) (§5). From A10b until P5 this system
  declared routing in `Requires` (the retired G-07).
* **The report (og-brawler-feature-separation task A12b).** After the walk, `preIntegrate` builds one
  `brawlerAttack::HitTargets` from the same sorted list and calls `brawlerRadial::reportHits` for every attacker in
  id order, into the attacker's `brawlerHitRouting::derivedState::ReportedHits` (`RadialHitReport-rationale.md` §1).
  Routing applies and clears the reports (`BrawlerHitRoutingSystem-rationale.md` §3); the pre hook declares the
  attacker's `ReportedHits` as a write into routing's slice for that reason (§5). The report makes no adapter call.
* **Adapters.** The brawler's executor is built with og-simulation's `systemsFromServices`:
  `BrawlerSessionGame::emplaceSystems` emplaces it from the session's body adapter and query adapter, and each
  listed system that can be built from those two is. The session passes `*m_physAdapter` and `*m_queryAdapter`,
  which are the same two adapters `m_integrationLayer` is emplaced with (`SessionRuntime.h`).
  They are `std::optional`s emplaced per role, so the executor is too (G-02 here, G-01 in
  `UESimulationSession-guards.md`, OGSimulationUnreal's; G-75 in `OGBrawlerSimulationManager-guards.md` until og-ue-simulationcomponentandmanagersplit task 24a). The system holds POINTERS rather than references so it
  stays copy- and move-assignable inside the executor's tuple.
* **Lifecycle hooks** fill and drain one map (task 27): `m_targetIdByRootBodyId`, the capsule
  `BodyId` of every registered character to its `SimCharacterId` (the storage key, G-05). It is the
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

**Copied (og-brawler-feature-separation task A10a, 2026-12-09).** This section is `BrawlerHitDetectionSystem-rationale.md` §5 (D-05), which stays with the old system until og-brawler-feature-separation task A10b deletes it. A10a copied it here verbatim, with only the corrections below changed, after an R0 check of every sentence against the tree. The section describes `brawlerHitDetection::System` and stays true of it. For this system: it is listed in no executor yet, and A10b lists it; its order and requirement are declared to og-simulation (`FiresBefore`, `Requires`) instead of by a `static_assert` on `firesBefore`, whose `static_assert` is in `BrawlerComposition.h` today, not `OGBrawlerSimulationManager.h`; A10a's scratch executor builds it with `systemsFromServices`, not `std::piecewise_construct` (§2). Its lifecycle hooks fill and drain the map as described (G-05). Corrections: the heading's number (5 → 1) and id (D-05 → D-01); "§6" is named with its file, `BrawlerHitDetectionSystem-rationale.md`; G-09 is G-01 here and G-10 is G-02; G-18 is G-05; G-13 is named with its file, `RadialHitDetection-guards.md` G-08, where A10a re-homed it.

**Made true of this system (og-brawler-feature-separation task A10b, 2026-12-09).** A10b listed this system and deleted `brawlerHitDetection::System`, so the section, which until then described the old system, now describes this one. Corrections: the firing-order bullet named the manager's `BrawlerSystemsExec` and said `OGBrawlerSimulationManager.h` pins the order with a `static_assert` on `firesBefore`; that assert was in `BrawlerComposition.h` since og-brawler-bevy task 1 (A10a's R0 finding (b)), and A10b deleted it with the helper (§4). The bullet now names the list and og-simulation's declared order. The roles bullet names routing's role, which og-simulation's `Requires` check covers; the deleted assert checked the order only. The adapters bullet said the executor constructs each system from its `std::piecewise_construct` argument and the manager passes a constructed `System`; the session now emplaces the executor with `systemsFromServices`. The pointers, the per-role optionals and the guard ids are as written.

---

## 2. What A10a copied, and what differs

A10a wrote the class as the melee half of `brawlerHitDetection::System`, statement for statement: the same template parameters,
constructor, adapter accessors, `resolveTargetId`, call into `brawlerHitDetection::detectRadialHits`, empty
`postIntegrate` (P5 deleted it, §5), and lifecycle hooks over `m_targetIdByRootBodyId`. A10a's impl notes give the copied-line share.
What differs:
* **The walk's order** came from og-simulation's `StorageView::sortedById<SimulatableBrawler>()` (task S3), the
  pairs in ascending id, instead of a vector filled by `forEachSimulatable` and sorted with `std::sort`. Both give
  ascending id (G-03). Since og-brawler-feature-separation task P5 it comes from
  `view.of<SimulatableBrawler>().sortedById()`, the pre hook's handles in the same order (§5).
* **The order and the requirement were declared** (`FiresBefore`, `Requires`, G-06 and G-07, both retired) and
  asserted by og-simulation for every executor that lists the system, instead of the old header's `firesBefore`
  helper and the composition's `static_assert` (§4). Since og-brawler-feature-separation task P5 both follow from
  the declared data (§5).
* **No projectile pass.** That half is `brawlerProjectile::HitDetectionSystem` (`ProjectileHitDetectionSystem.h`).
* **The `OG_CHECK` message** names this class.

**Where it is listed.** First in `BrawlerComposition::Systems`, since og-brawler-feature-separation task A10b (2026-12-09), which
listed the two systems in the brawler's executor and deleted the old one; the session builds the executor with
`systemsFromServices` (each system that can be built from the physics and query adapters is, the rest are
default-constructed). Until then og-brawler-tests' `HitDetectionSystemsTest.cpp` listed it, the projectile system
and routing in a scratch executor and checked that the three produced the old system's detection logs, query
calls and routing results; A10b deleted those comparison cases with the old system
(`HitDetectionSystemsTest-rationale.md`).

---

## 3. The pass runs in `preIntegrate` of T+1 (og-netcode-v2-field-defects task 20)

```
before:  integrate(T) -> postIntegrate(T): detect+route -> [physics step T] -> integrate(T+1): machine reacts
after:   integrate(T) -> [physics step T] -> preIntegrate(T+1): detect+route -> integrate(T+1): machine reacts
```

**Why.** Every inbound-slice bit was written in the post-integrate pass of T and read by
`integrate(T+1)`: state carried across a tick boundary off the wire. A resim replay starts at T+1,
so a replay anchored at the end of T never re-ran T's pass and read the frontier's stale slice (the
task 9 behaviour review's F7 for the guard block; the same hole in `wasHitThisTick` since T3 and in
`wasProjectileBlockedThisTick` since T15, a flag og-attackstatetransition-cleanup task 4 deleted). After the move the signal is produced and consumed inside
T+1 and is recomputed from the restored end-of-T state. The machine reacts on the same tick as
before: no added latency. og-simulation fires `preIntegrate` before `integrateAll` on the
prediction, authority and resim step functions alike (`SimulationManager.h`), so it needed no edit.
Measured RED -> GREEN: `HitDetection.Behaviour.ReplayAnchoredAtTheEndOfThe{Block,BodyHit,ProjectileBlock}Tick…`.

**What the gate reads.** The pair `integrate(T)` left, the same values the post-integrate pass read
(`RadialHitDetection-guards.md` G-01, with the check for the correction-restored first replay step).

**What the reads sample.**
* LLT rigs: body transforms and query answers are fakes written by the sub-simulations during
  `integrate`. Identical at both points; the rigs schedule contact, so they cannot show a
  physics-step difference.
* UE in the former Chaos configuration, removed by og-session-runtime tasks 3–6 (code read, not
  measured in PIE; the two UE bullets are that configuration's record and were not re-analysed for
  Jolt, whose reads come from the step's own world: `JoltPhysicsBodyAdapter-rationale.md` §3,
  `JoltSpatialQueryAdapter-rationale.md` §9). ChaosPhysicsBodyAdapter::getBodyTransform read the
  physics-thread handle's `GetX()`/`GetR()`. At `postIntegrate(T)` that was the weapon pose
  `integrate(T)` wrote: translation re-attached to the capsule, rotation as physics step T-1
  committed it. At `preIntegrate(T+1)` it is the pose physics step T committed. Until task 2 poses
  the weapon closed-form it is TORQUE-driven, so its rotation is one step further along, and a
  contact first reached during step T is detected one pass earlier: reacted to on T+1 instead of
  T+2. That is earlier, never later, relative to the swing edge, and it is the same on every peer.
  The weapon's translation is whatever step T left, which can trail the capsule by one step of the
  capsule's own motion.
* UE (the same former configuration), the candidate set and target positions: ChaosSpatialQueryAdapter::overlap swept
  FPhysicsInterface::GeomSweepMulti against the world's scene-query structure, which the game
  thread updates, and took `objectPosition` from `FHitResult::HitObjectHandle.GetLocation()`,
  which is `AActor::GetActorLocation()` (UE 5.6 `ActorInstanceHandle.cpp`, lines 220-231 at
  commit `cdda65ce`). Neither sees a physics-thread write made mid-frame, at either point. On a resim
  every replayed step runs inside one physics-thread burst, so the query answers from the same
  frontier-era game-thread view in both designs, while the weapon pose is the Chaos-rewound one
  (task 10: UE rewinds its own recording; OG's anchor push is not read). The move changes neither
  source's staleness.

**Timing, measured in the LLT rigs** (the contact tick is scheduled in both, so these pin that the
move shifted nothing in the rig; the UE shift above is not visible to them):

| rig | swing edge | contact | reaction | before | after |
|---|---|---|---|---|---|
| order-swap (`StunExitTickOutcomeIsIndependentOfIntegrateOrder`) | 15 | 39 (swing tick 24) | `GuardFlinch` 40 | same | same |
| task 86 follow-up (`HitRouting.StunHitFiresOnce`) | 0 | 18 | `HitFlinch` 19 → 58; follow-up damaging 52; slack 6 | same | same |
| task 87 projectile (HitRouting.ProjectilePointBlankFollowUpWindow, follow-up half retired 2026-10-04) | fire 1 | 2 | follow-up damaging 38; stun ends 42; slack 4 | same | same |

⚠ **R0, task 29: both rows are the values on the day of task 20, and both have since moved.**
Re-measured 2026-09-26 (`-s` on the committed tree): the stun follow-up now reads `HitFlinch` 19 → 63,
follow-up damaging 52, slack 11, because the user re-tuned the forward/overhead stun from 0.65 to
0.72 s (og-brawler `b8f6086`, re-pinned by task 28). The projectile row now reads stun ends 41, slack
3, because task 17 moved the projectile's reaction one tick earlier
(`BrawlerProjectileHitDetection-rationale.md` §3). "Same | same" still holds for what the table was
built to show: task 20's move shifted nothing in the rigs.

⚠ **The projectile row's follow-up is gone (og-attackstatetransition-cleanup task 4, user ruling
2026-10-04).** That task lengthened the Hadouken commitment to 0.875 s, so the shooter's follow-up
swing connected on tick 73, 32 ticks after the stun ends on tick 41, and the user dropped that combo.
At today's 0.74167 s (45 ticks, the same initiative's task 6) it connects on tick 65, still 24 ticks
late. The case kept its shot-only half, renamed `HitRouting.ProjectilePointBlankHitStunsOnce`
(contact 2, `HitFlinch` 2 → 41). The row stays as the record of task 20's measurement.

**Which tick the pass reduces.** The melee pass reads whatever end state the timeline holds,
whatever the step kind. ⚠ Task 20 Rework (1) made routing branches 3 and 4 match a projectile slot's
`endTick` against the tick integrated last (`step.getTick() - 1`, or `- 2` on a graduated Skip);
task 17 removed that at the user's ruling, and no system in this pass uses tick arithmetic any more
(`ProjectileHitDetectionSystem-rationale.md` §3).

**Where the per-tick signals live.** Cleared and filled by the detector (`RadialHitDetection-guards.md` G-08), read by this system's report
(`brawlerRadial::reportHits`, since og-brawler-feature-separation task A12b; by routing until then) in the same pass,
visible until the next pass. The radial still clears `hitsThisTick` and
`guardBlockedThisTick` at the top of `integrate` (its G-04, G-05), after the report has read them.

**What it did not fix, and task 27 did.** A BODY hit on the anchor tick was re-detected on the
replay only when the attacker's frontier ledger (then derived, not restored) did not hold the
target. Mid-swing, the stale ledger suppressed it, and `…BodyHitTickFlinchesTheTarget`, section
"frontier mid-swing", pinned the target `Idle`. Task 27 (candidate A of the initiative's hit-dedup
design) put the ledger on the wire: the restore brings back end-of-T's empty ledger, and the
section now reads `HitFlinch`, equal to live (RED on the tree before task 27, GREEN after). The
guard block is not affected: a blocked swing never records the target (the `break` of `RadialHitDetection-guards.md` G-07 precedes
`registerAttackHit`), and it ends the swing anyway.

**Re-homed (og-brawler-feature-separation task A10b, 2026-12-09).** Until A10b this section was `BrawlerHitDetectionSystem-rationale.md` §7, an untagged section of the old system, which A10b deleted with its docs. It moved here verbatim, after an R0 check of every name against the tree, because this system runs the melee half of the pass it describes; the projectile half is `ProjectileHitDetectionSystem-rationale.md` §3. The pass still runs in `preIntegrate` of T+1: both detection systems and routing fire there, in `BrawlerComposition::Systems` order, and every LLT rig named here still passes unchanged. The timing table and its two R0 notes are records of their dates and are kept as written. Corrections: the heading's number (7 → 3), and the ids it names with their file: G-01 is `RadialHitDetection-guards.md` G-01, G-13 is G-08 there, G-08 is G-07 there; "§8" is `ProjectileHitDetectionSystem-rationale.md` §3.

---

## 4. The order helper the declarations replaced (the old D-06, retired)

Until og-brawler-feature-separation task A10b the order of detection and routing was checked by a helper in the old system's header, `brawlerHitDetection::firesBefore`, and a `static_assert` on it in `BrawlerComposition.h`. A10b deleted both with the old system and retired the derivation (`BrawlerHitDetectionSystem-rationale.md` D-06, deleted with that doc). What replaces it is og-simulation's own check, documented in the header comment of `OGSimulation/SystemsExecutor.h` (og-simulation's `SystemsExecutor` doc; that header has no `.md`): its FIRING ORDER and REQUIREMENT paragraphs, asserted for every executor (`SYSTEM ORDER:`, `SYSTEM REQUIRED:`). This system declared both (G-06, G-07) until og-brawler-feature-separation task P5, which deleted the two aliases
and retired both ids (§5). The retired section, as it stood:

> ## 6. `firesBefore` lives here, not in og-simulation ∴D-06
>
> The natural home for "does executor type X fire system A before system B" is
> `OGSimulation/SystemsExecutor.h`, next to the executor. Task 9 was allowed exactly one
> og-simulation edit (the wire-format version), so the trait lives beside its only user. It
> pattern-matches the executor's template arguments and never instantiates the executor. Both arms
> are proved in `HitDetection.FiresBeforeTraitSeesTheExecutorOrder`: the shipped order reads true,
> the reversed and the missing orders read false.

The `static_assert`'s message, as A10b deleted it from `BrawlerComposition.h` (the failure it names is the retired G-06's "what breaks", which §5 keeps):

```
"BrawlerSystemsExec must fire brawlerHitDetection::System BEFORE brawlerHitRouting::System "
"(firing order is template order): both run in preIntegrate, and routing branch 2 reads "
"the hitsThisTick the detector writes earlier in the SAME pass, branch 5 the guard block. "
"Reversed, routing reads them after the radial's integrate cleared them and before the "
"detector refilled them, so NO melee hit and NO guard block is ever routed - "
"og-netcode-v2-field-defects tasks 9 and 20."
```

---

## 5. The declared shape (og-brawler-feature-separation task P5)

Since P5 the system is in og-simulation's declared shape (`OGSimulation/SystemDependencies.h`): a `kRoleAffinity` and
three hooks, each with its declaration, and none of the earlier shape's `RequiredSimulatables`, `FiresBefore` or `Requires`
(og-simulation retired that shape in task P7). The empty
`postIntegrate` went, since a hook is optional in this shape. The declarations are at namespace scope, so a rig names
them without the adapter parameters, and the class aliases them.

| hook | declaration | why each entry |
|---|---|---|
| `preIntegrate` | `brawlerRadial::HitDetectionPreIntegrate`, against `SimulatableBrawler`: `External` the radial `InitialConditions` and `State` and the movement `State`, all `const`; `ExternalDerived` the radial `DerivedState` and `brawlerHitRouting::derivedState::ReportedHits`, both writable; `PhysicsDeclarations` the radial's `PhysicsDeclaration`; `Constants` `simulatableBrawler::CharacterBindings` | the detector reads the IC, the radial `State` and the radial bindings (its query volumes) and writes the radial `DerivedState` (`brawlerHitDetection::detectRadialHits`, its handle overload); the report reads the IC (the aim), the radial `State` (the sequence id), the radial `DerivedState` (the hits and the guard block) and both characters' movement `State` (the away-from-attacker fallback), and writes `ReportedHits` (`RadialHitReport-rationale.md` §1); `HitTargets` reads each character's capsule id |
| `onCharacterRegistered` | `brawlerRadial::HitDetectionOnCharacterRegistered`: `Constants` `simulatableBrawler::CharacterBindings`, against `SimulatableBrawler` | it reads the capsule id into the map (G-05) |
| `onCharacterUnregistered` | `SystemDependencies<>` | it erases by id and reads no character |

Each declaration is minimal: P5 removed each entry in turn, and each removal stopped the build with og-simulation's
named message (`DEPENDENCIES: get<T>() / edit<T>() names a type this list does not declare` for a list entry, and
the `bindings<D>()`, `constant<C>()` or `of<SimT>()` message for the others). The static data the hooks read is
handed whole to every hook and is not declared.

**The order follows from the data.** The pre hook's `brawlerHitRouting::derivedState::ReportedHits&` is a write into a
slice routing's pre hook owns, so og-simulation's timeline wants this hook before routing's in the same phase. Measured
by P5, MSVC, `OGBrawlerTests` built:
* routing moved before both detection systems in `BrawlerComposition::Systems` → EXECUTION ORDER VIOLATION, naming
  `brawlerAttack::ReportedHits`; the same build also fails `BrawlerCompositionTest.cpp`'s own check of the list, "BrawlerComposition
  over a non-Unreal engine traits type builds the brawler's five systems over that type's adapters";
* routing removed from `RadialHitDetectionSystemTest.cpp`'s executor → UNOWNED EXTERNAL REF, naming the same slice;
* this hook reading the guard's `State`, which it does not declare → the `DEPENDENCIES:` access error.

The failure the reversed order would bring, as the retired G-06 named it: since A12b routing would apply and clear
every report before this pass writes it, so each report would wait a whole step, through the `integrate` it was meant
for, and every melee hit and guard block would land one step late [derived; not run]. Until A12b routing read each
attacker's slices before this pass wrote them, after the radial's `integrate` cleared them, so NO melee hit and NO
guard block would ever be routed.

**The radial `DerivedState` is written first (R4).** The pre hook writes a slice the radial sub-simulation owns,
which og-simulation's timeline accepts only from a pre hook, because the write comes before the owner integrates. The
detector's clears make that write the slice's whole per-tick content (`RadialHitDetection-guards.md` G-08).

**The other attack's detection system.** Moved from the retired G-06, as it stood:

> **No order against the other attack's detection system, and that is measured (A10b).** This system declares no order against `brawlerProjectile::HitDetectionSystem`, and the brawler's list fires the radial's system first only because it is written in that order. With the two swapped in a scratch `BrawlerComposition::Systems` (og-brawler-feature-separation task A10b, 2026-12-09), the flat and slope goldens, A0's four scenarios (core, radial, projectile, interaction), all 34 golden-trace cases, the Jolt fingerprint and the drift rig's hashes for both anchors were unchanged, so nothing either pass reads is written by the other. Only the call journal differed: the two passes' query calls, interleaved in the other order within a pass, with every call and its result the same. That is the order the journal records, not an outcome. A difference in that set would be an undeclared dependency between the two attacks and would need a ruling and a declared edge, never one declared by a feature on the other. Repeated by og-brawler-feature-separation task A12b (2026-12-09), with each system ending its pass in its report: the same set equal, and the call journal's entries the same multiset on every tick of all six journalled scenes, in another order on 5 flat, 4 slope and 43 interaction ticks.

Since P5 neither system declares an order: each pre hook writes its own attack's derived slice and both write
`ReportedHits`, and neither reads what the other writes, so the timeline puts neither before the other.
`SameTickPrecedenceTest.cpp`'s swapped executor builds and its cases pass.

**Handles.** The walk takes `view.of<SimulatableBrawler>().sortedById()`, the pre hook's handles in ascending id
(G-03), and passes each handle to `detectRadialHits` and to the report; `HitTargets` is built from the same list
(`HitTargets-rationale.md` §1). The register hook reads the capsule id through the handle's `constant`. The walk's
list is not `const`, since a handle's writable references are reached through non-`const` members. The report's
self-hit skip compares ids since P5 (`RadialHitReport-rationale.md` §1).
