<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: DeclaredSimulationSystem -- renamed SimulationSystem by og-brawler-feature-separation task P7, when og-simulation retired the earlier system shape; named in history -->
<!-- lint-external-ref: BrawlerCompositionUImpl::Systems -- a member that exists: BrawlerCompositionUImpl is the alias BrawlerComposition<EngineTraits>, so this is og-brawler's BrawlerComposition::Systems over Unreal's engine traits; no code spells the qualified name since og-brawler-feature-separation task G2c deleted Unreal's Systems assert, so the lint cannot see it -->
# `BrawlerRingoutRespawnSystem.h` — rationale

`brawlerRingout::RespawnSlotSystem`, og-input-latency task 2d, 2026-11-11. It moves a respawn off a spawn point another
character occupies. The rule itself (`chooseRespawnSlot`, `spawnPointIsOccupied`, `kSpawnPointOccupiedRadius`) lives in
`BrawlerRingoutSimulation.h`, and its reasoning in `BrawlerRingoutSimulation-rationale.md` §11d. This file covers the
system that applies it.

The header states no prohibition in prose. Its two rules are code: a `static_assert` that the system is `AuthorityOnly`,
and an `OG_CHECK` that the rows are in id order. So it carries a one-path docs pointer and there is no guards doc.

## 1. What it does, on which tick

| hook | selects | why then |
|---|---|---|
| `postIntegrate` | every character whose `DerivedState::diedThisTick` is set: it died this tick | the earliest point the new slot can be known. It reaches each client with the first correction for this tick or a later one, about `respawnDelayTicks` (2 s) before the client predicts the respawn, so a moved slot causes no visible snap |
| `preIntegrate` | every character for which `respawnIsDue(state, tick)` holds: `integrate`'s respawn arm will teleport it later in this step | the occupancy may have changed during the countdown. If the slot chosen at death is still free this keeps it, so the slot changes only when it must |

For each selected character, in id order, it builds the occupants, calls `chooseRespawnSlot(spawnSlot, spawnPoints,
occupants)` and writes the result back into `InitialConditions::spawnSlot`. It logs one line per choice,
`[Ringout.respawnSlot] tick=… id=… at=death|respawn slot=<before>-><after> nearestOccupant=<m> radius=<m> occupied=0|1`
through `OGBLOG_G` (`LogOGBrawler`). With `occupied=1` the line starts `[Warning]`: every slot was occupied and the
character kept its own. It writes no line for an out-of-range slot, which the respawn arm already warns about.

## 2. The occupants

Every character except the one choosing:
- **alive** (`!isDead`): its body position, `brawlerMovementSimulation::State::bodyState.position`, or its teleport target
  `teleportPos` while `teleportPending` is set. A registration or a respawn seeds a teleport that the movement sub-sim has
  not consumed yet, so the position in the state is about to be replaced;
- **dead**: the point of its own `spawnSlot`, if that is in range. It will respawn there, so the point is reserved. Without
  this, a character that died at tick *t* could pick a dead character's point, and that one's respawn check would then
  move it a second time, on its respawn tick, which the clients would see as a snap.

Characters choosing in the same pass see the earlier ones' new slots, because the reservation reads the slot as it is
now. `RingoutRespawnSlot.TwoSimultaneousRespawnsDoNotShareAFreeSlot` pins it.

## 3. Why the authority, and why it may write a wire field

**The brief's rule (og-input-latency task 2d):** the authority chooses the slot, every peer applies the same one, and the
slot rides today's path, `InitialConditions::spawnSlot`. That field is already serialized and already authority-written
(the registration seed, `BrawlerRosterUImpl-rationale.md` §2). This system adds a second authority write of it.

**Why `AuthorityOnly` (the `static_assert`).** The choice reads the *other* characters' positions. On a client those are
predictions, and on a replayed tick they are a rewind's, so an `AllRoles` system would let each peer write its own slot and
the authority's correction would fight it on every respawn. On the authority the hook fires exactly once per tick and never
on a replay (the executor's `checkAuthorityOnlyStep` tripwire).

⚠ **This stretches `SystemRoleAffinity.h`'s description of an `AuthorityOnly` system** as one whose outputs live "beside
the simulation — no composite, no wire, never corrected". This system's output is in the composite and on the wire. What
the affinity guarantees, exactly-once on a role that never rewinds, is the property this write needs. The mismatch is in
og-simulation's prose, which this task does not own; it is reported in the task's impl notes.

**What a client sees.** A client predicts with the slot it last received. A slot moved at a death reaches it with the
first correction for that tick or later: its predicted `InitialConditions` differs, so `isSimilarTo` (which walks every
serialized field, `spawnSlot` included) reports a misprediction and the client resimulates with the new slot. That is long before the respawn tick. A slot moved at the respawn tick itself reaches the
client after it has already predicted the respawn to the old point, and the correction moves the character: one snap, only
when the occupancy changed during the countdown.

## 4. Determinism

`StorageView::forEachSimulatable` walks an unordered map. Two characters choosing in one pass can compete for one free
slot, so the walk order would decide the winner. The system takes its rows in id order: since og-brawler-feature-separation
task P6b `rowsInIdOrder` returns the view's `sortedById()`, which og-simulation sorts by id (until P6b the system sorted
its own rows). An `OG_CHECK(std::is_sorted…)` fails if `rowsInIdOrder` takes them any other way: collecting them in
storage order (`forEach`) fires it in `RingoutRespawnSlot.TwoSimultaneousRespawnsDoNotShareAFreeSlot`, with the ids added
in descending order (measured, P6b). The occupancy test is an "any" over the occupant list, so the list's own order does
not matter. The slot order is the table's index order.

## 5. Where it is wired

- The game: `BrawlerCompositionUImpl::Systems`, last, and its construction in `BrawlerSessionGameUImpl::emplaceSystems`
  (`BrawlerCompositionUImpl-rationale.md` §4).
- The golden harness: `goldenTraceScene::SystemsExec` and its constructor (`GoldenTraceScene.h`, og-brawler-tests), in the
  same order. Both goldens stayed exact with it, so no respawn in either scenario moved.

## 6. The declared shape (since og-brawler-feature-separation task P6b)

Since task P6b (2026-12-12) the system is in og-simulation's declared shape (`SystemDependencies-rationale.md`, in
og-simulation's docs). Each hook declares what it reads and writes; the executor builds each hook's `SystemView` from
that declaration, and the hook reaches nothing else. The declarations sit at namespace scope, named with the prefix
Respawn (`RespawnPreIntegrate`, `RespawnPostIntegrate`), since `brawlerRingout` also holds the score system's.

| hook | declaration | why |
|---|---|---|
| `preIntegrate` | `RespawnPreIntegrate`: against `SimulatableBrawler`, `External` holds ring-out's `InitialConditions` (`T&`) and ring-out's `State`, movement's `InitialConditions` and movement's `State` (each `const`); the other three lists are empty | the slot it writes (`spawnSlot`); `respawnIsDue` and `isDead` on the ring-out `State`; a teleport target and a body position for the occupants (§2) |
| `postIntegrate` | `RespawnPostIntegrate`: the same, and `ExternalDerived` holds ring-out's `DerivedState` (`const`) | the same, and the death edge `diedThisTick` |
| `onCharacterRegistered` | `SystemDependencies<>` | it checks the spawn radius against the movement static data and reads no character |

The empty `onCharacterUnregistered` and the `RequiredSimulatables` alias were deleted: og-simulation fires a hook only
when the system declares and defines it.

- **Why the pre hook may not read the derived slice.** Ring-out's `DerivedState` is owned by the ring-out
  sub-simulation, which integrates after the pre phase, so in `preIntegrate` it has not been written for this tick
  yet. og-simulation's timeline refuses the read (its R4): the pre declaration given that slice stops the build with
  `EXECUTION ORDER VIOLATION`, naming `brawlerRingout::DerivedState` and a pre-phase hook (measured, P6b). The pre
  selector never used it. Until P6b `chooseFor` handed each selector both slices and the pre selector ignored the
  derived one; the selector now takes the handle and reads the ring-out `State` only. This is P6b's one named change,
  and it is enforced: a pre selector that reads `DerivedState` through its handle stops the build with og-simulation's
  access error, `DEPENDENCIES: get<T>() / edit<T>() names a type this list does not declare` (measured, P6b).
- **The write.** `spawnSlot` is synced state, owned by the ring-out sub-simulation. A system owns no synced state; it
  writes it through `External` as `T&`, and og-simulation accepts that write: the slice has an owner (R6), and no
  system that the composition lists before this one reads it (R5). The system owns and writes no derived slice, so its
  `AuthorityOnly` role passes R7.
- **The handle is the row.** `rowsInIdOrder` returns the hook's `view.of<SimulatableBrawler>().sortedById()`.
  `occupantsOtherThan` is a template over the handle type and `chooseFor` over the hook's view; both read and write
  through each handle's `deps`. No handle is sorted, swapped or assigned: a `SystemHandle`'s copy assignment is deleted,
  because its `deps` hold references that an assignment would write through. The `deps` refer to the live state, so a
  slot written for one character is seen by the next one's occupancy read in the same pass (§2).
- **The declarations are minimal, measured.** Each of the pre declaration's four entries and the post declaration's
  five, removed in turn, stops the build with the access error at the read or the write that needs it (P6b).
- **The tripwire.** og-simulation runs `checkAuthorityOnlyStep` before a declared pre hook
  (`OGSimulation/SystemsExecutor.h`, `firePreIntegrate`), and it checks only `AuthorityOnly` systems. The score system
  has no pre hook since task P6a, so in the composition this hook is the only place it runs in the pre phase; P6b keeps
  the hook.
- **The header asserts `SimulationSystem`** at the definition, because the game's executor alias is in a UE module
  file the low-level-test target cannot compile. P6b asserted the concept under its name of the time,
  `DeclaredSimulationSystem`; og-simulation renamed it when it retired the old shape (task P7).
