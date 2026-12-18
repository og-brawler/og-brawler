<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `GroundSampleSubSimulation.h` — rationale

Source: `OGBrawler/Movement/GroundSampleSubSimulation.h`. This file has no guards document: nothing in the header
carries a `⛔` tag. What the header must keep is held by og-simulation's checks on its declarations (§4).

**Provenance.** og-brawler-feature-separation task P3 (2026-12-11). The design is in that initiative's workspace,
outside this repository.

## 1. What it is

`brawlerGround::SubSimulation` is the brawler's first sub-simulation: the first entry of
`simulatableBrawler::SubSimulations` (`SimulatableBrawlerTypes.h`), before the machine. Once per tick it takes the
brawler's ground sample, the one normal every attack quantity is built in (`BrawlerGroundFrame-rationale.md`), and
writes it into the composite's `DerivedState`, whose eighth slice is `brawlerGround::GroundSample`. The machine and the
guard read that slice through their `ExternalDerived`.

Until P3 the sample was a pre-step of `SimulatableBrawler::integrate`: the function made the same call, held the result
in a `const` local, and handed it to the machine and the guard through the tick context's `ground` member
(`TickContext-rationale.md` §2). The value is the same: the same call on the same arguments, at the same point of the
tick (before the machine, with movement's `State` as the tick finds it). The goldens, the call journal and the byte
oracle are equal before and after P3.

## 2. The declarations

Each list is the least the one call needs; removing any entry stops the build (§4).

| declaration | value | why |
|---|---|---|
| `Owned` | `OwnedDeps<>` | it owns no wire state |
| `External` | `ExternalDeps<const brawlerMovementSimulation::State&>` | the call reads movement's `State` (the capsule's position), read only |
| `OwnedDerived` | `OwnedDeps<GroundSample>` | it writes the sample, and it is the slice's only owner |
| `ExternalDerived` | `ExternalDeps<>` | it reads no other derived slice |
| `InputType` | `brawlerGround::PlayerInputView` | its own empty view (below) |
| `PhysicsDeclarations` | `PhysicsDeclarationList<brawlerMovementSimulation::PhysicsDeclaration>` | the call takes movement's static data and the capsule's bindings |
| `IntegratesBefore` | `SubSimulationList<brawlerMovementSimulation::SubSimulation>` | its read of movement's `State` comes before movement writes it (below) |

* **The input view is empty.** og-simulation builds every sub-simulation's `ctx.input` from `InputType::from(input)`.
  The sample reads no input, so `PlayerInputView::from` takes the brawler's `SyncedPlayerInput` and returns an empty
  struct. Borrowing another sub-simulation's view would declare a read that does not happen.
* **It shares movement's declaration.** The sample is a function of the capsule, which movement's declaration names; it
  declares no body of its own. og-simulation's `ctx.staticData()` reads the first declaration's `staticDataOf`, which
  for movement's is `m_movementStaticData`, and `ctx.bindings()` (the one-declaration form) returns the capsule's
  bindings: the two arguments the pre-step passed. The brawler's physics composite (`m_physics` in
  `SimulatableBrawler.h`) lists each declaration once, so the render snapshot's `BodiesPerSlotOf`
  (`BrawlerComposition.h`) gains nothing from it: it is 7 (6 until X1b added Pulse's emitter); og-brawler-tests'
  `SubSimulationOrderTest.cpp` checks that it equals the number of distinct declarations of the list.
* **`IntegratesBefore` movement.** The sample is taken from movement's `State` at the start of the tick, before movement
  integrates. og-simulation's list check accepts a `const` read of a synced slice whose owner integrates later only from
  a reader that lists that owner in `IntegratesBefore` (og-simulation's `SubSimulationList.h`, task P1); the reader then sees the
  value from the start of the tick, which is the value the pre-step read. Without the declaration the list is refused
  with `EXECUTION ORDER VIOLATION`, naming `brawlerMovementSimulation::State`.

## 3. The call

`integrate(ctx)` makes the pre-step's one call and assigns its result to the owned slice:

```
ctx.deps.ownedDerived.edit<GroundSample>() =
    brawlerMovement::attackGroundOf(<movement's State from ctx.deps.external>, ctx.staticData(), ctx.bindings(), ctx.game.query);
```

`attackGroundOf` (`MovementQueries.h`) is `brawlerMovementSimulation::sampleAttackGround`, which returns
`estimateSupport(state, sd, bindings, query).faceNormal`: the exact face normal on a face contact, and `simFrame::kUp`
on a `Lip` or no support (`BrawlerMovementSimulation-rationale.md` §29). Off walkable ground the sample is therefore
`kUp`, which is also `GroundSample`'s default. Until og-ground-aligned-attacks task 14 a compile-time knob could make
the sample the default with no query; task 14 retired it (`BrawlerGroundFrame-rationale.md` §3).

The call issues one or two sweeps, the same ones movement makes in its own step 2 (`BrawlerMovementSimulation-guards.md`
G-25 and G-28). Its place in the call journal is unchanged by P3: first in the character's integrate, before the
machine's reads.

## 4. Held by the compiler

* **The order.** The machine and the guard declare `ExternalDerived<const brawlerGround::GroundSample&>`, so the sample
  must integrate before both. A list with the sample after the machine is refused with `EXECUTION ORDER VIOLATION`
  naming `brawlerGround::GroundSample`, by `integrateSubSimulations` in `SimulatableBrawler::integrate` and, since P3,
  by the timeline check of og-simulation's systems executor (below).
* **The declarations.** A `get` or `edit` of an undeclared slice fails with og-simulation's named message
  (`DEPENDENCIES: get<T>() / edit<T>() names a type this list does not declare`): removing movement's `State` from
  `External`, or the sample from the machine's or the guard's `ExternalDerived`, stops the build. Removing
  `OwnedDerived` leaves the machine's and the guard's reads with no owner, which og-simulation refuses
  (`UNOWNED EXTERNAL REF`). Removing movement's declaration from `PhysicsDeclarations` leaves `ctx.staticData()` and
  `ctx.bindings()` nothing to read; the build stops with og-simulation's `SUB-SIMULATION CONTRACT` message for
  `staticData()`.
* **The timeline.** P3 also gave `SimulatableBrawler` its member alias `SubSimulations` (the list), and passes
  `SubSimulations{}` to `integrateSubSimulations`. With the alias, og-simulation's systems executor checks, for every
  executor that lists the brawler, the brawler's sub-simulations together with the declared hooks of its systems
  (og-simulation's `SystemDependencies.h`, task P2b). No brawler system declares hooks yet, so the check covers the
  list alone.

## 5. Tests

og-brawler-tests: `Character.SubSimulationIntegrate.GroundEqualsTheDirectCall` (`SubSimulationIntegrateTest.cpp`) runs
the sub-simulation through `integrateSubSimulation` and the pre-step's direct call on two lanes whose queries report the
same tilted floor, and requires the same journal, State bytes and DerivedState; `SubSimulationOrderTest.cpp` pins the
list, the sample's `IntegratesBefore` and the distinct body count; `SimulatableBrawlerTest.cpp` pins the slice in the
`DerivedState` composite and off the wire.
