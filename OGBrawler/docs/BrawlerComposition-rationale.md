<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: FiresBefore -- retired by og-brawler-feature-separation task P7 with og-simulation's earlier system shape (the order now follows from the hooks' declarations); named in history -->
# `BrawlerComposition.h` — rationale

Companion to og-brawler's `OGBrawler/BrawlerComposition.h` (og-brawler-bevy task 1). Prohibitions: `BrawlerComposition-guards.md`.

**If this file and the header disagree, the header is authoritative and this file is stale.**

* **§1** says what the struct template is and who instantiates it.
* **§2** is its members.
* **§3** is the compile-time checks on it.
* **§4** is the systems list.
* **§5** is where it came from and what stayed in Unreal.
* **§6** is the test.

---

## §1 What it is

`template <typename EngineTraitsT> struct BrawlerComposition` is the brawler's composition: the simulatable pack, the storage, the
three peers, the integration and systems executors, the systems list and the manager built from them. It names
no engine type. Of its parameter it reads two member types, the physics adapters `EngineTraitsT::BodyAdapter` and
`EngineTraitsT::QueryAdapter`, and nothing else, so an engine traits type needs only those two for the composition (a session needs
more of it).

| who | instantiates it over |
|---|---|
| Unreal, root `Source/OGBrawlerUnreal/BrawlerCompositionUImpl.h` | `EngineTraits`, the Jolt traits `BrawlerSessionTraitsUImpl.h` names: `using BrawlerCompositionUImpl = BrawlerComposition<EngineTraits>;` |
| og-brawler-tests, `BrawlerCompositionTest.cpp` | `brawlerCompositionTest::JoltEngineTraits`, which holds the two Jolt adapter aliases and nothing else |

It is a struct and not a namespace so that the whole composition passes as **one template argument**: a session's traits type
names it as its `Composition`, and og-sim-session's `SessionRuntime` reads `Simulatables`, `Systems` and the core aliases through
it (§3). Of the composition, only the template's name reaches file scope (`⛔G-01`); beside it, since og-brawler-feature-separation
task A23, is the namespace `brawlerComposition` with the two traits that count the bodies per slot (§2).

The header includes og-simulation's and og-brawler's own headers and three standard headers (`<cstddef>`, `<type_traits>`,
`<utility>`, for those traits) only: no engine, og-simulation-jolt, og-tickdriver, og-sim-net or og-net header. Nothing in it is a
function, so it has no `OGSIM_OPTIMIZE_OFF` pair.

## §2 What it holds

Member aliases in this order, two of them alias templates (`IntegrationExecFor` and the systems' expander `SystemsExecFor`), and
no `static_assert` (§3; the one it held went in og-brawler-feature-separation task A10b):

| member | what |
|---|---|
| `Simulatables` | `SimulatableList<SimulatableBrawler>`, the pack |
| `Storage`, `NetSync`, `InputResolution`, `Reconciliation` | og-simulation's storage and three peers, `apply_t` of the pack |
| `RenderSnapshot` | `RenderSnapshotT<kMaxSimulatableSlots * apply_t<brawlerComposition::BodiesPerSlotOf, Simulatables>::value>`: 6 bodies per slot |
| `IntegrationExecFor`, `IntegrationExec` | the integration executor's bind wrapper and the executor over the pack |
| `Systems` | the five systems in firing order (§4) |
| `SystemsExecFor`, `SystemsExec` | the systems executor's bind wrapper and the executor over `Systems` |
| `Manager` | og-simulation's `SimulationManager` over the integration executor, the three peers, the systems executor, the storage and the static data |

**`Simulatables` is the single source of truth for the pack.** The storage, the three peers, the integration executor and the
systems executor are all derived from it, and the manager from them; widen it and they all follow (`⛔G-01`). The og-simulation
primitives are named unqualified because og-simulation's core lives in the global namespace.

**`IntegrationExecFor` is a bind wrapper.** `SimulationIntegrationExecutor`'s leading three parameters are engine- and game-specific
(the static data and the two physics adapters), so `apply_t` cannot unpack the pack marker into them. The wrapper fixes those three
slots first, and `apply_t` then applies the pack, which keeps `Simulatables` the single source of truth. Its two adapter slots are
the template's only use of `EngineTraitsT`, with the two hit detection systems' in `Systems`.

**`SystemsExec`'s template order is the systems' firing order** (og-simulation's systems executor: firing order is template
parameter order), and that order is the order of the `Systems` list it is built from (§4). Each detection system must fire before routing in
the same `preIntegrate` pass; og-simulation's assert of the order each declares holds that (§3). The roles each system fires on are not set here: each
system declares its own role affinity (`kRoleAffinity`), and the executor gates every hook on the role the manager hands it.

**The bodies per slot in `RenderSnapshot`** are the number of declarations in the physics composite of the one simulatable in
`Simulatables`, today 6. Until og-brawler-feature-separation task A23 the alias spelled it as the literal 6; since A23,
`brawlerComposition::BodiesPerSlotOf`, above the struct, derives it as og-simulation-jolt's `JoltTickWorldHost` sizes its shadow
state slots: the size of the `SimulationComposite` that the simulatable's `getPhysicsComposite()` returns. It is applied to
`Simulatables` with `apply_t`, so the pack is still spelled only there (`⛔G-01`), and a pack of more than one simulatable fails
its `static_assert` until it is given its own body count. The class-scope `static_assert` in og-tickdriver's `TickDriverPresenter`
checks the result: the snapshot's `kMaxBodies` must equal `kMaxSimulatableSlots` times the presenter's `kDeclarationsPerSlot`
(`declarationCountOf` the source's `PhysicsComposite`, the brawler's physics composite). og-brawler-tests'
`SubSimulationOrderTest.cpp` pins the value, 6, and that it equals the bodies the sub-simulation list declares.

## §3 The compile-time checks

* **Each detection system fires before routing, and routing is listed.** Since og-brawler-feature-separation task P5
  it follows from the data: each detection system's pre hook declares a write of
  `brawlerHitRouting::derivedState::ReportedHits`, the slice routing's pre hook owns, and og-simulation's timeline
  check, run for every instantiation (Unreal's, the tests' and og-brawler-bevy's), refuses routing listed first
  (EXECUTION ORDER VIOLATION) and a list without routing (UNOWNED EXTERNAL REF), each naming that slice
  (`RadialHitDetectionSystem-rationale.md` §5). *Seen failing (P5):* routing moved first in `Systems`, and routing
  removed from a test executor, each stopped `OGBrawlerTests` at that message. From A10b until P5 both detection
  systems declared `FiresBefore` and `Requires` naming `brawlerHitRouting::System`, and og-simulation's systems
  executor asserted every declared order and requirement, with the requirement's roles (`SYSTEM ORDER:`, `SYSTEM
  REQUIRED:`; the header comment of
  `OGSimulation/SystemsExecutor.h` until task P7, which retired both). *Seen failing (og-brawler-feature-separation task A10b):*
  with routing listed between the two detection systems in `Systems`, og-brawler-tests failed to compile at `SYSTEM ORDER:`;
  with routing removed, at `SYSTEM REQUIRED:`. Until A10b the check was a `static_assert` under `SystemsExec` on og-brawler's
  own order helper, a member of the class template with the message it carried in the Unreal header; og-brawler-bevy task 1
  saw it fail with routing listed before detection, in og-brawler-tests and in the Unreal Editor build. A10b deleted it with
  the helper (`RadialHitDetectionSystem-rationale.md` §4).
* **The systems list has one pin; Unreal keeps its manager.** og-brawler-tests' `BrawlerCompositionTest.cpp` (§6)
  asserts that `Systems`, over that test's Jolt traits, is the five systems in their order, and this template spells the
  list the same way for every traits type, so that assert is the list's one pin for every engine. A list that keeps each
  detection system before routing but changes any other position passes og-simulation's timeline check and fails that
  assert; that includes the two detection systems swapped, an order nothing declares and A10b measured free
  (`RadialHitDetectionSystem-rationale.md` §5, from the retired `RadialHitDetectionSystem-guards.md` G-06). The assert
  stops the `OGBrawlerTests` build (the test's translation unit includes no Unreal header), and so every og-brawler
  `[@og]` run. An Editor-only build of og-brawler-unreal no longer catches such a reorder, and og-brawler-bevy's C++
  build, which spells no systems list, never did. *Seen (og-brawler-feature-separation task G2c):* the two detection
  systems swapped stopped `OGBrawlerTests` on that assert, and the `OGBrawlerUnrealEditor` target built (rc 0; its unity
  unit holding the composition's users recompiled against the swapped list). One `static_assert` in root
  `Source/OGBrawlerUnreal/BrawlerCompositionUImpl.h` compares Unreal's `Manager` with the manager spelled out over the
  composition's own `SystemsExec`: it pins the pack, the three peers, the storage and the argument order, and names no
  system. *History:* from og-brawler-bevy task 1 until G2c that header held three asserts, the order fence at the Unreal
  site: `Systems` with the five systems in their order (the four of before the move until A10b split the hit detection),
  `SystemsExec` with the executor over them, and `Manager` with the manager over that executor. *Seen failing (task 1):*
  the score and respawn-slot systems swapped (the first two asserts fail), and the manager's net-sync and
  input-resolution arguments swapped (the third fails). G2c deleted the first two (user ruling, 2026-12-17): Unreal
  registers no system, yet every system added, removed or reordered edited its header.
* **The session's core systems and executors are og-simulation's.** og-sim-session's `SessionRuntime::compositionContractsHold`
  asserts that the session's own `Storage`, `Reconciliation`, `InputResolution`, `NetSync`, `ManagerType`, `IntegrationExec` and
  `SystemsExec` are its traits' `Composition`'s (user ruling 2026-10-24: a game uses og-simulation's own core systems and executors).
  The session spells the two executors itself, from this struct's `Simulatables` and `Systems`, so a reordered `Systems` list changes
  both sides and passes those rows; og-simulation's timeline check (routing before a detection system) and
  `BrawlerCompositionTest.cpp`'s assert (any reorder) are what fail it.

## §4 The systems list

`Systems` is og-simulation's `SystemList` (`SimulatableList.h`) of `brawlerRadial::HitDetectionSystem` and
`brawlerProjectile::HitDetectionSystem`, each over the two adapters, then `brawlerHitRouting::System`,
`brawlerRingout::ScoreSystem` and `brawlerRingout::RespawnSlotSystem`, one per line, with a blank line after each attack's
(og-brawler-feature-separation task A10b; one hit detection system for both attacks until then), and `SystemsExec` is `apply_t<SystemsExecFor, Systems>`, the shape
of `IntegrationExec` (§2). A session spells its own `SystemsExec` from `Systems`, so a game hands the session its list, not an
executor.

**The respawn-slot system.** `brawlerRingout::RespawnSlotSystem` (`BrawlerRingoutRespawnSystem.h`) is `AuthorityOnly`. It moves a respawn
off a spawn point another character occupies, by rewriting the wire-carried `brawlerRingout::InitialConditions::spawnSlot` in its
`preIntegrate` (the respawn tick) and `postIntegrate` (the death tick). Its position in the list is free: no other system reads or
writes `spawnSlot`, and the score system reads only the ring-out `State` and `DerivedState`, which it does not write. The golden
harness (`GoldenTraceScene.h`, og-brawler-tests) takes this struct's `SystemsExec` since A10b, so it carries the same five
systems in the same order.

**Why og-simulation's `SystemList`, not `SimulatableList`.** `SimulatableList` is the simulatable pack: the systems executor takes
the simulatables through it, and its `IsSimulatableList` concept gates the list `SimulationObjectStorage::projectTo` takes,
through which each declared hook's view is built (until og-brawler-feature-separation task P7, which retired that shape, it
also gated each system's `RequiredSimulatables`). A list of systems spelled as a `SimulatableList` would model that concept
and read as a list of simulatables. `SimulatableList.h` asserts that `SystemList` does not model `IsSimulatableList`.

**The text gate (og-brawler-feature-separation task P7).** No hook reaches a `SimulatableBrawler`: each takes a `SystemView`
of what it declares. Outside og-simulation and test code, no system file names `makeSystemView`, `projectTo<`, or a
`SimulatableBrawler` reference or pointer. The gate is one command over a set of files, and it holds when it prints nothing:

```
grep -nE 'makeSystemView|projectTo<|SimulatableBrawler *[&*]' <the set>
```

The set is the five system headers and the headers their hooks call into, under og-brawler's `OGBrawler/`:
`Attack/BrawlerHitRoutingSystem.h`, `Attack/HitTargets.h`, `Attacks/Radial/RadialHitDetectionSystem.h`,
`Attacks/Radial/RadialHitReport.h`, `Attacks/Radial/RadialHitDetection.h`,
`Attacks/Projectile/ProjectileHitDetectionSystem.h`, `Attacks/Projectile/ProjectileHitReport.h`,
`Attacks/Projectile/BrawlerProjectileHitDetection.h`, `BrawlerRingoutScoreSystem.h` and `BrawlerRingoutRespawnSystem.h`.
A new system's header, and any header a hook starts to call into, joins the set. P7 saw it fail: a line naming
`SimulatableBrawler*` added to one system header was printed.

**Why inside the struct.** Only the template's name reaches file scope (`⛔G-01`), so the expander `SystemsExecFor` is a member alias
template, as `IntegrationExecFor` is.

**`SystemsExecFor` is the systems' bind wrapper.** Like `IntegrationExecFor` (§2), it fixes the executor's leading parameters (the
simulatable list and the static data), and `apply_t` applies the list's pack to it through the `apply<F, SystemList<Ts...>>`
specialization.

**The order.** Firing order is template order (§2), so the list's order is the order the systems fire in. Each detection system
before routing follows from what it and routing declare, checked by og-simulation (since og-brawler-feature-separation
task P5); the two detection systems' order is free, and measured so (A10b's swap,
`RadialHitDetectionSystem-rationale.md` §5); any other order is the game's choice (the user's ruling, 2026-10-24: a game chooses its systems and their order,
its static data, its engine through its traits, and its physics backend). `BrawlerCompositionTest.cpp`'s assert (§3) pins
today's order for every engine, so changing it is an edit of that assert too; Unreal repeats no list since
og-brawler-feature-separation task G2c.

**Who builds the executor.** `BrawlerSessionGame::emplaceSystems<CompositionT>(systemsExec, bodyAdapter, queryAdapter)` (og-brawler's
`BrawlerSessionGame.h`) emplaces it with og-simulation's `systemsFromServices` and the two adapters it is handed: each listed
system that can be built from them is (the two detection systems), and the others (routing, score and respawn slot) are
default-constructed. It names no system (since A10b).

## §5 Where it came from (og-brawler-bevy task 1)

Until og-brawler-bevy task 1 the composition was `struct BrawlerCompositionUImpl` in root `Source/OGBrawlerUnreal/`, over Unreal's
global `EngineTraits` alias. The task moved it here in two steps:

* **(a) the move, verbatim.** The includes and the struct, byte for byte, into this header; the Unreal header included it.
* **(b) the adaptation.** The struct became this class template over `EngineTraitsT`; its four `EngineTraits::` names became
  `typename EngineTraitsT::` (two in `IntegrationExecFor`, two in the hit detector's alias, which A10b deleted when it listed the
two detection systems in `Systems`, each with its own two); the G-01 tag points at this file's guards.
  The Unreal header became the alias `BrawlerCompositionUImpl = BrawlerComposition<EngineTraits>` and the order fence (§3),
  three asserts; og-brawler-feature-separation task G2c deleted the two that spelled the systems out.

**`using`, not a derived struct.** Unreal names the composition as an alias, so `BrawlerCompositionUImpl` and
`BrawlerComposition<EngineTraits>` are one type and every member is the instantiation's own. A derived struct would have been a second
type with the same members. No file declares `BrawlerCompositionUImpl` ahead of its definition, so the alias keeps every existing
spelling compiling.

## §6 Tests

og-brawler-tests' `BrawlerCompositionTest.cpp` (`[SimulatableBrawler]`, in the `[@og]` set) includes this header first, so the
header compiles without any engine header before it. It instantiates the composition over `brawlerCompositionTest::JoltEngineTraits`
(the two Jolt adapter aliases), asserts its `Systems` and `IntegrationExec` at compile time, and in
`BrawlerComposition.ItsSystemsExecutorIsEmplacedOverJoltAdaptersWithoutUnreal` builds a Jolt world and the two adapters, emplaces the
systems executor through `BrawlerSessionGame::emplaceSystems`, and checks that both hit detection systems hold those two adapters
and that the score system starts with no entry. Its `Systems` assert is the systems list's one pin for every engine since
og-brawler-feature-separation task G2c (§3); its message says so.
