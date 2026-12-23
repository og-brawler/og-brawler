<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `GroundSampleSubSimulation.h` — rationale

Source: `OGBrawler/Movement/GroundSampleSubSimulation.h`. This file has no guards document: nothing in the header
carries a `⛔` tag. What the header must keep is held by og-simulation's checks on its declarations (§5).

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

Each list is the least the one call needs; removing any entry stops the build (§5).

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
  bindings: the two arguments the pre-step passed. The brawler's physics composite (`simulatableBrawler::PhysicsBodies`
  in `SimulatableBrawlerTypes.h`) lists each declaration once, so the render snapshot's `BodiesPerSlotOf`
  (`BrawlerComposition.h`) is still 6; og-brawler-tests' `SubSimulationOrderTest.cpp` checks that it equals the number
  of distinct declarations of the list.
* **`IntegratesBefore` movement.** The sample is taken from movement's `State` at the start of the tick, before movement
  integrates. og-simulation's list check accepts a `const` read of a synced slice whose owner integrates later only from
  a reader that lists that owner in `IntegratesBefore` (og-simulation's `SubSimulationList.h`, task P1); the reader then sees the
  value from the start of the tick, which is the value the pre-step read. Without the declaration the list is refused
  with `EXECUTION ORDER VIOLATION`, naming `brawlerMovementSimulation::State`.

## 3. The call

`integrate(ctx)` makes the pre-step's one call, `brawlerMovement::attackGroundOf` on movement's `State`, and writes its result
into the owned slice together with the last two changes of the normal (§4).

`attackGroundOf` (`MovementQueries.h`) is `brawlerMovementSimulation::sampleAttackGround`, which returns the normal and the
contact point of one `estimateSupport` call. The normal is its `faceNormal`: the exact face normal on a face contact, and
`simFrame::kUp` on a `Lip` or no support (`BrawlerMovementSimulation-rationale.md` §29). Off walkable ground the sample is
therefore `kUp`, which is also `GroundSample`'s default. Until og-ground-aligned-attacks task 14 a compile-time knob could
make the sample the default with no query; task 14 retired it (`BrawlerGroundFrame-rationale.md` §3).

The call issues one or two sweeps, the same ones movement makes in its own step 2 (`BrawlerMovementSimulation-guards.md`
G-25 and G-28). Its place in the call journal is unchanged by P3: first in the character's integrate, before the
machine's reads.

## 4. When the ground changed

`withChangesSince(previous, now, root, sd, tick)` carries the last two changes of the normal over from the previous tick's
sample. It is the only place that writes them, and only the presentation reads them (`BrawlerPresentationInput-rationale.md`
§2), so no gameplay value depends on it.

* **What counts as a change.** A new normal more than `kLeastNormalChange` away from the previous tick's: a chord of 0.001745,
  0.1° of turn. On planar ground the normal is exact, so walking on one face gives a difference of 0 and any edge gives far
  more. Leaving a slope and landing on one count too, because the normal is up in the air. Ground that bends by less than 0.1°
  a tick never records a change.
* **The tick** is the first with the new normal. **The normal before** is the previous sample's.
* **The height before** is the root's distance straight down to the old plane. It is taken from the root at the start of the
  change tick, which is where the previous tick ended, so it is the height the presentation showed on that tick. It is empty
  when the previous sample had no contact point, or when the root is below that plane or further above it than the probe
  reaches: after a teleport the old plane is not the ground the character stood on. The reach grows with the slope, because a
  round capsule bottom touches a slope beside its lowest point: at 40° the root can be 13 cm higher than on level ground.
* **The point before** is the previous sample's contact point, in world space, and it is empty whenever the height is. With
  the normal before it gives the whole old plane, so a renderer can put a foot on either face of an edge.
* **Two changes, not one.** A second change can come before a renderer has finished easing the first, on a kerb or a narrow
  ridge. With both, it can go on from the ground it was showing.
* **A tick simulated again takes its own changes back first.** The derived state is not restored by a correction, so on the
  first resimulated tick the previous sample is the newest one the client had. Changes on that tick or later are removed, and
  the normal, the height and the point they started from are used instead.

**What a rollback can still get wrong.** A change from before the resimulated ticks is kept, right or wrong, and the sample
has no record of a normal it never saw. With inputs predicted 6 ticks wrong (`GroundChangeTest.cpp`):

| The client | After the resimulation |
|---|---|
| restored before the true change, with none predicted before the restored tick | the true tick, normal, height and old plane; the point before can lie elsewhere on that plane when the change comes on the first resimulated tick, because it is the point of the client's newest tick |
| missed the change, restored after it | the change is dated to the first resimulated tick, so it is late by the ticks between |
| predicted the change too early, restored two ticks or more before the true one | an extra pair: back at the first resimulated tick, then the true change at its true tick |
| predicted the change too early, restored one tick before the true one or later | the change keeps its early tick, with no extra pair: the first resimulated tick has the normal the client already had |

The normal itself is right in all four. Only an ease is off, for as long as it lasts.

## 5. Held by the compiler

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

## 6. Tests

og-brawler-tests: `Character.SubSimulationIntegrate.GroundEqualsTheDirectCall` (`SubSimulationIntegrateTest.cpp`) runs
the sub-simulation through `integrateSubSimulation` and the pre-step's direct call on two lanes whose queries report the
same tilted floor, and requires the same journal, State bytes and DerivedState; `SubSimulationOrderTest.cpp` pins the
list, the sample's `IntegratesBefore` and the distinct body count; `GroundChangeTest.cpp` pins §4;
`SimulatableBrawlerTest.cpp` pins the slice in the
`DerivedState` composite and off the wire.
