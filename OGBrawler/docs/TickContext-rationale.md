<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `TickContext.h` — rationale

<!-- lint-external-ref: derivedState.edit<brawlerInboundHit::DerivedState>() -- history spelled with the inbound-hit slice's name before og-brawler-feature-separation task G2b renamed it (now brawlerHitRouting::derivedState::InboundHit). It must NOT resolve -->
<!-- lint-external-ref: edit<brawlerInboundHit::DerivedState>() -- history spelled with the inbound-hit slice's name before og-brawler-feature-separation task G2b renamed it (now brawlerHitRouting::derivedState::InboundHit). It must NOT resolve -->

Source: `OGBrawler/Character/TickContext.h`. This file has no guards document: nothing in the header carries a `⛔` tag.
What the header must keep is held by its two `static_assert`s (§3).

**Provenance.** og-brawler-feature-separation task A22 (2026-12-10). The design is that initiative's Revision 3, §5.9
("`SubSimulation::integrate(ctx)`, one list and one loop"), in its workspace outside this repository.

## 1. What it is

`brawlerCharacter::TickContext<PhysT, QueryT, GameStaticDataT, PhysicsCompositeT>` is the brawler's context for one
character's tick. `SimulatableBrawler::integrate` builds one, as a named local, after its one pre-step (`rooted`), and
hands it with the list `simulatableBrawler::SubSimulations` to og-simulation's `integrateSubSimulations`, which runs each
of the seven sub-simulations through `integrateSubSimulation` in list order: ground sample, machine, guard, projectile,
radial, ring-out, movement. Until og-brawler-feature-separation task P3 the ground sample was a second pre-step, and the
list had six entries.

* **Five members are og-simulation's, by name:** `state`, `input`, `derived`, `staticData` and `bodies`. og-simulation's
  `SubSimulationContext` (`SubSimulationList.h`) reads them to build each sub-simulation's `ctx.deps`, `ctx.input`,
  `ctx.staticData()` and `ctx.bindings()`. Renaming one is a compile error with a `SUB-SIMULATION CONTRACT` message.
* **The rest are the game's own**, read by a sub-simulation as `ctx.game.<member>`: `dt`, `tick`, `physics`, `query`,
  `characterBindings` and `rooted`. No declaration of og-simulation covers them: each sub-simulation's utils
  takes some of them, and the machine and movement take the extras their calls had before A22.
* **`PhysicsAdapter` and `QueryAdapter`** name the two adapter types, so a `SubSimulation::integrate(ctx)` can spell
  its utils and `AllInput` as `IntegrationUtils<typename CtxT::Game::PhysicsAdapter, …>` without naming the brawler.

## 2. The members, and the access each had before A22

Each member carries exactly the access `SimulatableBrawler::integrate`'s blocks had before A22, when they were six
blocks of that function (og-brawler `536f40e`). The context hands a sub-simulation no write access it did not have.

| member | type | before A22 |
|---|---|---|
| `state` | `simulatableBrawler::State&` | `auto& state = m_allState.editState()`: the dependencies of every block were built from it, with write access to their owned and written slices |
| `input` | `const simulatableBrawler::PlayerInput&` | the function's `const` parameter, read by every view's `from()` |
| `derived` | `simulatableBrawler::DerivedState&` | `auto& derivedState = m_allState.editDerivedState()`: five blocks built their dependencies from it (each own slice since A28), and the machine's call was handed `derivedState.edit<brawlerInboundHit::DerivedState>()` |
| `staticData` | `const GameStaticDataT&` | the function's `const` parameter |
| `bodies` | `const PhysicsCompositeT&` | `m_physics`, read only: the bindings were taken as `const auto&` or copied into the projectile's array |
| `dt` | `const float` | `const float dt = step.getDeltaSeconds()` |
| `tick` | `const std::uint32_t` | `const uint32_t currentTick = step.getTick()` |
| `physics` | `PhysT&` | the function's adapter parameter, handed to every utils that takes one |
| `query` | `QueryT&` | the same, for the guard's and movement's utils |
| `characterBindings` | `const simulatableBrawler::CharacterBindings&` | `m_characterBindings`, passed to `integrate3`'s `const` parameter |
| `rooted` | `const bool` | the `const` local `rooted = brawlerGuard::rootsCharacter(input)`, passed to movement by value |

* **`derived` stays writable** because og-simulation builds the dependencies of a sub-simulation that lists a derived
  slice from it, with write access to that slice, as the blocks did. Until og-brawler-feature-separation task P4b the
  machine's call was also handed `edit<brawlerInboundHit::DerivedState>()`, as its block was (`integrate3` took that
  slice by `const&`, so the call wrote nothing through it); since P4b the machine and movement read it through their
  `ExternalDerived`, as `const`, and no call names it.
* **`rooted` is a value, not a reference.** The context is built from the pre-step's local, after it is computed; a
  copy is the same value the block read.
* **No `ground` member since P3.** From A22 to P3 the context also carried `ground`, a `const brawlerGround::GroundSample`
  copied from the ground pre-step's local and passed to the machine's and the guard's `const&` parameters. P3 made the
  sample the slice `brawlerGround::GroundSample` of `derived`, written by `brawlerGround::SubSimulation`
  (`GroundSampleSubSimulation-rationale.md`) and read by the machine and the guard through their `ExternalDerived`.

## 3. Held by the compiler

* Two `static_assert`s in the struct hold the constness of §2: `dt`, `tick` and `rooted` are `const` members, and `input`, `staticData`, `bodies` and `characterBindings` are references to `const`. A widened member
  fails the build with a message that names this task.
* The order of construction is held by the aggregate: `rooted` is a `const` member, so it is set when the context is
  built and cannot be set after it. `SimulatableBrawler::integrate` builds the context after the pre-step.
* og-simulation's `SubSimulationContext` refuses a context without `state` or `input`, a sub-simulation whose
  `Dependencies` lists a derived slice on a context without `derived`, and a `bindings<D>()` for a declaration the
  sub-simulation does not list, each with a `SUB-SIMULATION CONTRACT` message.

## 4. What the context does not do

* **It runs nothing.** `SimulatableBrawler::integrate` makes one call, `integrateSubSimulations`, over the list
  `simulatableBrawler::SubSimulations` in `SimulatableBrawlerTypes.h`: the ground sample first (since P3), then the
  order the six blocks ran. Until og-brawler-feature-separation task A23 it made six `integrateSubSimulation` calls, by
  name, in that order.
* **It builds no dependencies, view or bindings.** og-simulation does, per sub-simulation, from the declarations on its
  `SubSimulation` (`Dependencies`, `PhysicsDeclarations`, ring-out's own `staticDataOf`). Each
  `SubSimulation::integrate(ctx)` builds only its utils, as a named `const` local, and makes its one call.
* **It is not a test seam.** `SubSimulationIntegrateTest.cpp` in og-brawler-tests builds its own `TickContext` over
  journaling adapters, and pins that one tick through `integrateSubSimulation` equals the old direct call of each
  narrow `integrate`, and that `SimulatableBrawler::integrate`'s context carries `rooted == rootsCharacter(input)`.
