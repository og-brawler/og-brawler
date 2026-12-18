<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerHitRoutingSystem.h` — rationale

<!-- lint-external-ref: FiresBefore -- retired by og-brawler-feature-separation task P7 with og-simulation's earlier system shape (the order now follows from the hooks' declarations); named in history -->
<!-- lint-external-ref: DeclaredSimulationSystem -- renamed SimulationSystem by og-brawler-feature-separation task P7, when og-simulation retired the earlier system shape; named in history -->
<!-- lint-external-ref: BrawlerHitRouter.h -- RETIRED by the OGSim system-API initiative (T10): the free-function routing pass this system replaced. It must NOT resolve -->
<!-- lint-external-ref: routeInboundHitsAll -- RETIRED with BrawlerHitRouter.h. It must NOT resolve -->
<!-- lint-external-ref: ASimulationManagerUImpl::m_byRootBodyId -- RETIRED by the OGSim system-API initiative (T8): the adapter-owned map this system's map replaced. It must NOT resolve -->
<!-- lint-external-ref: brawlerAttack::ReportedHits -- RENAMED by og-brawler-feature-separation task G2b (2026-12-18): now brawlerHitRouting::derivedState::ReportedHits; kept where a dated record (a measured error message, a retired guard, the provenance) names the old spelling. It must NOT resolve -->

The law, the pass, the provenance and the history of the hit-routing system. The
**prohibitions** are in `BrawlerHitRoutingSystem-guards.md`, and nothing here is a fence except §6,
which is observed behaviour recorded at the user's request, not a rule.

**Provenance.** Converted by og-netcode-v2-field-defects task 29 (2026-09-26). The header, as
committed at og-brawler `967a958`, was 442 lines, md5 `db7ce95d…`, and carried 204 comment lines in
25 runs (the SPDX line aside), plus one inline `/* BodyId.value */` label. All of them except the
namespace closer are kept VERBATIM in [§A](#a-the-removed-comments-verbatim), each tagged
`<!-- pristine lines A-B -->` with the section its content now lives in. **Where a section and §A
disagree, the section wins.** §A is the shipped text, including the parts task 29 found false (§8).

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the
tests win.

**Re-homed by og-brawler-feature-separation task A12b (2026-12-09).** Task A11 moved the attacks' branches (2, 3 and
5's reading) and their direction helpers into the two attack report headers; A12b made this system apply the hit
events those headers report (§3), and moved the text that describes them to their rationales: §3.2 to §3.5, §4.2,
§4.4, §9 and rows 5 to 10 of §8, with the archive runs that name an attack. The NaN note of §4.3 and the ground-plane
pick of §9 went to `HitDirection-rationale.md`, beside `normalisedXY`. Each moved section names its source and its
corrections there. Since A12b this file names no attack.

⚠ **Pending with the user.** `brawler-movement-simulation` has an open question about two hits on one target in one
pass (§6). Since A12b its answer is data: each reaction row's same-tick precedence, and the order of application.

---

## 1. What the system is

`brawlerHitRouting::System` is the cross-character half of combat: it applies the hit events every attack's detection
system reported in this pass (`brawlerHitRouting::derivedState::ReportedHits`, since og-brawler-feature-separation task
A12b; until then it read what the detectors wrote itself) onto each character's inbound-hit slice
(`brawlerHitRouting::derivedState::InboundHit`, on the off-wire `DerivedState` composite; both slices are this system's,
in `HitRoutingDerivedState.h`). The struck character's machine reads that slice to enter `HitFlinch`, its movement
sub-simulation reads it for the knockback, and an attacker's machine reads it to recoil into `GuardFlinch` from a
blocked attack. It began as a free function, `routeInboundHitsAll` in `BrawlerHitRouter.h` (hit-resolution T16), which
the engine adapter called with a map it owned. It became this system when the OGSim system API landed (og-brawler
`361b274`), and the map moved into it (§7).

**When it runs.** In `preIntegrate` of tick T+1, after `integrate(T)` and physics step T and before
`integrate(T+1)`. og-simulation fires `preIntegrate` before `integrateAll` on the prediction,
authority and resim step functions alike (`SimulationManager.h`). The slice is produced and consumed
inside T+1, so a resim replay of T+1 recomputes it from the restored end-of-T state. Until
og-netcode-v2-field-defects task 20 it was a post-integrate pass of T consumed by T+1, which a replay
starting at T+1 never re-ran. The detection systems fire before it in the same `preIntegrate` (§2), so the reports
it applies are this pass's.

**Shape (since og-brawler-feature-separation task P4a).** It is a system in og-simulation's declared shape,
`SimulationSystem<T, StaticDataT>` (`OGSimulation/SystemsExecutor.h`; named `DeclaredSimulationSystem` until task P7,
which retired the other shape) with `StaticDataT = simulatableBrawler::StaticData`: a `kRoleAffinity` and three hooks,
each with its declaration (§7.1). The executor builds each hook's `SystemView` from that hook's declaration (`makeSystemView`),
and a rig that calls a hook directly builds it the same way. Until P4a it was in today's shape: a
`RequiredSimulatables` list (the executor projected the storage down to it before each hook) and four hooks, with
`postIntegrate` empty because the concept required all four; P4a deleted it. `kRoleAffinity` is `AllRoles` for the same
reason as each detection system's (each one's guards G-01): clients predict the reactions
and a resim replay re-routes through this pass. It has no guard of its own because the header never
carried one; an `AuthorityOnly` routing would silently route nothing on a client.

**Layer.** og-brawler core: engine-agnostic, game-specific, no UE or Godot symbols. The OGSim
primitives (`SystemView`, `SystemDependencies`, `OwnedDeps`, `SimulationTimeStep`; until task P4a `SimulatableList`
and `StorageView`) are named unqualified because
the whole OGSim core lives in the global namespace (lead decision D12 of the OGSim system-API
initiative; that design's `ogsim::` prefix was schematic). The header does not include
`OGSimulation/SystemsExecutor.h`, and needs no `OGSIM_OPTIMIZE_OFF` / `OGSIM_OPTIMIZE_ON` pair (§8,
row 2).

---

## 2. Held by the compiler, so neither a comment nor a guard

Each measured by compiling a probe TU against a shadow copy of the header, under the standalone flags
and the `OGBrawlerTests` LLT flags, unless the row says otherwise.

| property | what holds it | the edit, and the error |
|---|---|---|
| each hook is defined exactly when it is declared (until og-brawler-feature-separation task P4a: the four hooks, the pristine "present to satisfy the four-hook `SimulationSystem` concept") | og-simulation's `systemsDetail::SystemContract` (`OGSimulation/SystemDependencies.h`), asserted by every executor that lists routing | a hook without its declaration, or a declaration without its hook → `SYSTEM HOOKS:`, measured on og-simulation's neutral systems by its task P2a, not on routing. Until P4a: delete `postIntegrate` → `C2027`, use of the undefined primary template |
| each hook reads and writes only what its declaration lists (P4a, §7.1) | a hook's handles carry only the declared slices and constant: `OwnedDeps` / `ExternalDeps` `get` and `edit` of another type, `constant<C>()` of an undeclared constant and `of<SimT>()` of an undeclared simulatable each fail a named `static_assert` (`OGSimulation/SimulationDependencies.h`, `OGSimulation/SystemDependencies.h`) | measured by P4a, `OGBrawlerTests` built: a read of the ground sample in the pre hook, or either slice removed from `PreIntegrate` → `DEPENDENCIES: get<T>() / edit<T>() names a type this list does not declare`; the constant removed from `OnCharacterRegistered` → `SYSTEM DEPENDENCIES: constant<C>() names a per-character constant …`; the simulatable removed from it → `SYSTEM DEPENDENCIES: of<SimT>() names a simulatable type …` |
| detection fires BEFORE routing in the same `preIntegrate` (the pass applies what the detection systems reported in this pass) | since og-brawler-feature-separation task P5, each detection system's pre hook declares `brawlerHitRouting::derivedState::ReportedHits&` in its `ExternalDerived`, a write into the slice this pass owns, and og-simulation's timeline check orders it before this pass in every executor that lists both (`RadialHitDetectionSystem-rationale.md` §5, `ProjectileHitDetectionSystem-rationale.md` §4). From A10b until P5 each detection system's `FiresBefore` alias naming routing, asserted by og-simulation (`SYSTEM ORDER:`) | routing listed before the detection systems → EXECUTION ORDER VIOLATION naming `brawlerAttack::ReportedHits`, and the radial's detection without routing → UNOWNED EXTERNAL REF naming it (P5's arms 1 and 2). Until P5 routing listed before a detection system failed `SYSTEM ORDER:`, seen by og-brawler-feature-separation task A10b's arm 1. Until A10b the check was a `static_assert` on og-brawler's own order helper and a trait case, seen to fail by task 9 |
| the slice stays off the wire | `SimulationDerivedComposite`'s `requires (!(Serializable<Ts> \|\| ...))`; moving it onto the `State` composite fails at the correction gate's `isSimilarTo` | a `SerializableFields` specialization → `C7602`; the slice on `simulatableBrawler::State` → `C7500` (`HitRoutingDerivedState-rationale.md` §3) |
| the reported-hits slice stays off the wire (og-brawler-feature-separation task A12b) | the same requires-clause; `DAttack.SimulatableBrawler.DerivedStateIsOffWire` pins `Serializable<brawlerHitRouting::derivedState::ReportedHits>` false | a `SerializableFields` specialization fails the clause, as the inbound slice's does [derived from the inbound slice's row; not run] |
| a member added to `brawlerHitRouting::derivedState::ReportedHits` is cleared with the rest (A12b) | the clear binds the slice as `auto& [reportedEvents, reportedGuardBlocked]` (guards G-09) | a third member → `C3448`, the number of identifiers must match; measured by A12b with a scratch member in `HitEvent.h`, `OGBrawlerTests` built, restored byte-identical |

⚠ The shape's other requirement, a valid `kRoleAffinity` (and `RequiredSimulatables` until task P4a), is held the same
way; neither was ever a comment here. Until A12b a fifth row held branch 2's ledger substitution (`C2228`); it moved
with branch 2's text.

---

## 3. The pass (og-brawler-feature-separation task A12b)

`preIntegrate` takes its view's characters once, in ascending id (`view.of<SimulatableBrawler>().sortedById()`: since
og-brawler-feature-separation task P4a, handles over each character's two declared slices; `view.sortedById<SimulatableBrawler>()`
over the storage view until then; §5, guards G-02), and walks them four times, with one ordering step between:

| step | what it reads | what it writes | guard |
|---|---|---|---|
| 1. reset (branch 1) | nothing | every character's slice := `brawlerHitRouting::derivedState::InboundHit{}` | G-03 |
| 2. gather | every attacker's `ReportedHits::events`, attackers ascending | a local list of `brawlerAttack::AttackerHitEvent` | G-02 |
| 3. order | the gathered events | their order, `brawlerAttack::orderForApplication` (§6) | `HitEvent-guards.md` G-01 |
| 4. apply | each event's `targetRootBodyId`, resolved through `m_byRootBodyId` (§7) to a character id; a self-hit is skipped | the target's slice, through its handle (`view.of<SimulatableBrawler>().at(id)`, P4a) and `resolveHitReaction` (§4) | G-10 |
| 5. flag (branch 5's write) | every attacker's `ReportedHits::attackerGuardBlocked` | the attacker's own `wasGuardBlockedThisTick` | G-11 |
| 6. clear | — | every attacker's `ReportedHits`: no events, the flag false | G-09 |

**The reports.** Each attack's detection system ends its `preIntegrate` with that attack's report function, which
turns what it detected into `brawlerAttack::HitEvent`s (the target's root body, the reaction row, both directions, the
attack id) and the attacker's guard-block flag, in the attacker's `ReportedHits` (`HitRoutingDerivedState-rationale.md`
§5). The detection systems fire before routing in the same pass (§2), and routing is the only reader of the reports and
the only code that clears them (G-09; since og-brawler-feature-separation task P5 each detection system's pre hook
declares the slice it writes as this pass's, §7.1; its `Requires` entry said so until then). This header includes no
attack header and calls no attack function.

**The branch numbers.** Until A12b the pass ran five numbered loops, and other documents still cite them ("routing
branch 5"). Branch 1 is step 1. Branch 2 (the swing hits), branch 3 (the shot hits) and branch 5's reading of the
detector are the attack report functions since A11 and A12b, and their rationales keep the numbers. Branch 5's write
onto the attacker's slice is step 5. Branch 4 was retired by og-attackstatetransition-cleanup task 4: a blocked shot
no longer recoils its shooter (user ruling 2026-10-03), so nothing read the flag it wrote. Its number is never reused.

**The same outcome as the branches (A12b).** With every swing row `Normal` and both shot rows `Overriding`, the
order of application is: every swing event, attackers ascending, each attacker's in its detector's order; then every
shot event, shooters ascending, each in slot order. That is the order branches 2 and 3 applied them in. The events
carry what the branches computed, from the same inputs, because nothing between detection and routing writes a
position or a machine `State`. Both skips stay, in the reports and here. A12b measured every golden, A0's four
scenarios, the byte oracle, the call journal and the Jolt fingerprint equal.

**The self-hit filter** compares the resolved character id with the attacker's (og-brawler-feature-separation task
P4a; until P4a the resolved `SimulatableBrawler*` with the attacker's, the pristine "D5 … pointer identity, not
rootBodyId"). The two are equivalent: a registered id names one character in the storage, and the map holds, for a
root body, the id of the character its pointer named. The reports apply the same filter through `HitTargets`, so a
self-hit is never reported; this one stays for the line-for-line equivalence (G-10). ⚠ R0: comparing root body ids
instead would be equivalent today. The map holds one key per character, its capsule id, so the
resolved id is the attacker's exactly when the event's root id is the attacker's capsule id.

**Step 5 after step 4.** `resolveHitReaction` (§4.1) writes `wasHitThisTick`, the reaction kind, the speed, both
directions and the dwell, never `wasGuardBlockedThisTick`, so the flag's place among the events is not observable.
It stays after them, where branch 5 ran after branches 2 and 3 (G-11).

**What each consumer does** (`HitRoutingDerivedState-rationale.md` §2 for the full table): the
machine enters `HitFlinch` from any state on `wasHitThisTick`, and `GuardFlinch` from `Attacking` only on
`wasGuardBlockedThisTick`. The movement sub-simulation launches a committed hit tick with
`hitDirectionWorld * knockbackSpeed` (until og-ground-aligned-attacks task 37 the Legacy law used
`hitDirectionXY * knockbackSpeed`). ⚠ The shooter's block-recoil transition is gone since
og-attackstatetransition-cleanup task 4. Every event carries the 3-D `hitDirectionWorld`
(og-ground-aligned-attacks task 9). The movement's hit-tick write reads it
(og-ground-aligned-attacks task 9b, `BrawlerMovementSimulation-rationale.md` §26.1). Until the flip,
task 10, the shipped build had the knob off and nothing read it; task 14 retired the knob.

### 3.1 Branch 1 — the whole-slice reset (movement-sim task 27)

Routing owns the slice's reset and set, so every tick's signal is fresh and the machine never sees
a stale flag. Movement-sim task 27 added the resolved reaction (kind, speed, dwell, direction) beside
the bools and made the reset a whole-slice assignment, because a reset that names fields misses the
next field added. ⚠ R0: the pristine says "beside the two bools"; there have been three since
og-netcode-v2-field-defects task 9 added `wasGuardBlockedThisTick`, and two again since
og-attackstatetransition-cleanup task 4 removed the projectile-block flag.

**§3.2 to §3.5** (branches 2 to 5) moved with A12b to the attack report rationales; step 5 above is branch 5's write.

---

## 4. The reaction

### 4.1 `resolveHitReaction`

It writes the whole reaction onto the slice: `wasHitThisTick`, the kind, and for a Knockback the
spec's speed and both directions (`hitDirectionXY` and, since og-ground-aligned-attacks task 9,
`hitDirectionWorld`), with a dwell of `max(lockoutDuration, knockbackSpeed / launchDecel)`;
for a Stun, speed 0, both directions 0 and the spec's lockout. Routing resolves the dwell because it is
the one place holding both the attack table and `launchDecel` (the rationale is the header comment
of `BrawlerHitRoutingTest.cpp`, movement-sim task 27). The `OG_CHECK` on `launchDecel > 0` is the
rule: a zero decel is an infinite slide with a zero-length lockout. Since og-brawler-feature-separation task A6 the
dwell and its `OG_CHECK` are `brawlerMovement::knockbackDwell` (`MovementQueries-rationale.md` §3):
`resolveHitReaction` calls it as its first statement for every reaction, so the check still runs for a Stun, and only a
Knockback writes the value.

Since A12b its inputs are an event's `spec`, `directionXY` and `directionWorld`, which a report computed; the dwell
and the slice write are unchanged. §4.2 to §4.4 (the swing's direction, the NaN note and the 3-D direction) moved with
A12b: the directions are the reports', and the NaN note is `normalisedXY`'s (`HitDirection-rationale.md` §3).

---

## 5. Walk order, and why it is cross-peer since task 25

`StorageView` walks unordered-map order, unspecified and machine-varying (the `SimulationSystemsExecutor`
library contract: a system whose per-character effects do not commute must impose its own order). The
pass walks `view.of<SimulatableBrawler>().sortedById()`, which walks the storage view's `sortedById`: ascending storage
key (since og-brawler-feature-separation task P4a; `view.sortedById<SimulatableBrawler>()` until then, and until task
A12b its own sort of `ordered` by the same key, the pristine's "D4"; guards G-02). Until A12b that walk was the order
the outcome depended on; since A12b the order of application is `orderForApplication`'s (§6), whose keys include the
attacker id, and the walk orders only the gather.

⚠ R0: the pristine says the sort makes the outcome "byte-identical across machines". That became true
only with og-netcode-v2-field-defects task 25 (2026-09-26), when the storage key became the
peer-stable `SimCharacterId`. Before it, the key was the component's per-process `GetUniqueID()`, so
two peers could sort the same two characters in opposite orders.

---

## 6. Observed: the last event applied wins (awaiting a user ruling)

**This section records behaviour. It is not a guard, and it forbids nothing.** The user has not ruled
on the rule itself; `brawler-movement-simulation` holds the open question. The og-brawler-feature-separation design
(its question Q22) ruled only its form: a named precedence on the reaction row, with two levels.

`resolveHitReaction` assigns the whole reaction, so when more than one event reaches the same target in
one pass, the slice holds the one applied last. Since og-brawler-feature-separation task A12b the order is
`brawlerAttack::orderForApplication`'s (`HitEvent-rationale.md` §3): ascending same-tick precedence, then attacker id,
then attack id, stable. So:
* an `Overriding` event replaces every `Normal` one on the same target;
* among events of one precedence, the higher attacker id's is applied last;
* one attacker's events of one precedence and one attack keep the order its report gave them.

The shipped rows make that the outcome the branches had (§3), and each attack report's rationale has its measured
cases. `SameTickPrecedenceTest.cpp` pins the rule across the attacks: a shot and a swing on one tick take the shot;
two swings take the higher attacker id; a shot on a target flinching at the start of the tick takes the on-flinch
row; either order of the detection systems gives the same reactions; every report is empty after the pass.

`wasHitThisTick` is set either way, so the target flinches once; only which reaction it gets is
decided by order. Until A12b the order was the branches': every swing hit (branch 2) before every shot (branch 3),
each in attacker id order.

---

## 7. The lifecycle hooks and the map

`m_byRootBodyId` maps a character's capsule `BodyId` value (`CharacterBindings::capsuleBodyId`) to
its storage id (since og-brawler-feature-separation task P4a; until then to the storage-stable pointer of its
`SimulatableBrawler`, stable because the storage holds each simulatable in a `unique_ptr`). The capsule id is what the
query adapter reports as `SpatialQueryHit::rootBodyId` for a hit on any of the character's shapes (hurtbox or
guard), so it is what each event's `targetRootBodyId` carries (a report copies it from its detector's output). The pass
reaches a target's slices through its own view, `view.of<SimulatableBrawler>().at(id)`, one handle per event, and keeps
no handle (a handle's copy assignment is deleted, `OGSimulation/SystemDependencies.h`). The map is
per-process and never on the wire: a `BodyId` is an engine handle, which is why it can be
system-owned (the OGSim system-API design's §3.9 and its parent initiative's D8: non-rollback-affecting,
per-machine). It moved here from `ASimulationManagerUImpl::m_byRootBodyId`. One detection system keeps a
map with the same key and a `SimCharacterId` value (its guards G-05).

* **`onCharacterRegistered`** fires after the character is inserted into storage (`tryRegister`, the session's since
  og-ue-simulationcomponentandmanagersplit task 28, `UESimulationSession-guards.md` G-25; the manager's G-69 before), so the
  view resolves it. Since og-brawler-feature-separation task P4a it reads the root body through its declared constant
  (`constant<simulatableBrawler::CharacterBindings>()`, which calls `SimulatableBrawler::getConstant`) and stores the id.
* **`onCharacterUnregistered`** fires before it is erased (`UESimulationSession-guards.md` G-26, the manager's G-73 before,
  which also skips a character that never reached storage). It erases every entry that holds the leaving id (since
  og-brawler-feature-separation task P4a; every entry that held its pointer until then), not by a
  recomputed key, so no stale entry survives however the key was derived. The two are equivalent: a registered id
  names one character. It reads no character, so its declaration is `SystemDependencies<>` (§7.1).
  `HitRouting.AnUnregisteredCharacterReceivesNoHit` pins it: a character unregistered through the hook and left in the
  storage receives no hit on its root body. ⚠ R0: the capsule id does
  not change over a registered lifetime, so a keyed erase would be equivalent today; the walk
  is the defensive choice, not a fix.

**The map and `HitTargets` (og-brawler-feature-separation task A12b, the design's n1; guards G-10).** The reports find
each target with `brawlerAttack::HitTargets`, built per pass from the sorted list: the same question, answered from
the live bindings, lowest id first. Routing keeps its map and its two hooks, so the character an event reaches here is,
line for line, the one the branches reached before A12b; merging the two is a later, separate change. The answers
differ only when two registered characters share a root body (`HitTargets-rationale.md` §3). No shipped scene can:
the roster stamps each character's bindings from its own movement capsule when it registers
(`BrawlerRoster::stampCharacterBindings`). A12b's probe looked every routed event up both ways in every brawler and
Std `[@og]` case: 1118 events, the same character every time, and no registration of the 2188 landed on a root body
another character held.

### 7.1 The declarations (og-brawler-feature-separation task P4a)

Each hook declares what it reads and writes (`OGSimulation/SystemDependencies.h`), and each declaration is minimal:
removing any one entry stops the build with og-simulation's named message (§2).

| hook | declaration | why exactly this |
|---|---|---|
| `preIntegrate` | `PreIntegrate`: `OwnedDerived` of `brawlerHitRouting::derivedState::InboundHit` and `brawlerHitRouting::derivedState::ReportedHits`, against `SimulatableBrawler`, and nothing else | the pass resets and writes every inbound slice, and reads and clears every reported-hits slice (§3). It resolves a target through its own map, so it reads no `CharacterBindings`. The static data it reads (the knockback dwell's `launchDecel`, §4.1) is handed whole to every hook and is not declared |
| `onCharacterRegistered` | `OnCharacterRegistered`: the constant `simulatableBrawler::CharacterBindings`, against `SimulatableBrawler` | it reads the character's capsule id and nothing else |
| `onCharacterUnregistered` | `OnCharacterUnregistered = SystemDependencies<>` | it erases by id and reads no character |

**On the brawler's timeline.** `SimulatableBrawler` has a `SubSimulations` alias (task P3), so every executor that lists
routing checks the brawler's timeline: routing's pre hook, then the sub-simulations. The pre hook owns the two slices
there. Since og-brawler-feature-separation task P4b the machine and movement declare the inbound slice in their
`ExternalDerived`, as a `const` reference, and read it from their `deps`; no sub-simulation declares the reported-hits
slice. So an executor over brawlers must list routing: without it the build stops with og-simulation's "UNOWNED
EXTERNAL REF", naming the inbound slice, and with routing `AuthorityOnly` it stops with "SYSTEM ROLE", since
sub-simulations read the slice on every role. Since og-brawler-feature-separation task P5 the detection systems are on
the timeline too: each one's pre hook appends to the reported-hits slices, a write into a slice this pass owns, so
og-simulation refuses an executor that lists routing before a detection system (EXECUTION ORDER VIOLATION) or a
detection system without routing (UNOWNED EXTERNAL REF), each naming the reported-hits slice (§2). Until P5 they were
in today's shape, off the timeline, and their `FiresBefore` and `Requires` ordered them before routing and required
it.

**The constant.** `SimulatableBrawler::getConstant<T>()` returns the character's `CharacterBindings`, its one
per-character constant, and refuses any other `T` with a named `static_assert`. `getCharacterBindings` and
`setCharacterBindings` stay for their other callers.

---

## 8. R0 — every false claim task 29 found in these two headers, and what is true

| # | where (pristine) | the claim | what is true |
|---|---|---|---|
| 1 | 13-14 | the off-wire discipline is at "current_state.md §D1" | an initiative workspace file outside this repository. Its substance is `SimulationDerivedComposite`'s requires-clause (§2) |
| 2 | 34-42 | "16 of the 45 files in this directory carry the pair (this file is one of the 29 that don't)" | a count that goes stale on the next file. On 2026-09-26: 21 of 46 headers. The only lasting fact is that this header has no pair |
| 3 | 44-46, 144-147 | the sort makes routing "byte-identical across machines" | only since task 25 made the key peer-stable (§5) |
| 4 | 109-110, 161-162 | the slice holds "the two one-shot bools" | three since task 9 (§3.1) |
| 11 | 224 | the self-hit filter must be pointer identity, "not rootBodyId" | the two are equivalent today (§3); since og-brawler-feature-separation task P4a it compares ids |
| 12 | 24-27 | the header "Depends on" four headers and three primitives | also `SystemRoleAffinity.h`, `HitReaction.h`, `OGAssert.h` and glm; the list is not needed (§1) |

Rows 5 to 10 describe the attacks' branches and moved with A12b to the attack report rationales, under the same
numbers. Row 12's pristine lines 24-27 are split in §A: line 25 names an attack's simulation header and moved with it.

The findings on the inbound-hit slice's own header are in `HitRoutingDerivedState-rationale.md` §4.

**Shape finding for the comment rule (guards G-01).** A realization whose first line is forced ONTO
the tagged statement by the compiler (the use of a tick does not compile until `/*step*/` is named)
but whose other lines are typed in the body. Clause C counts only contiguous lines. Scored `yes`, and
recorded here for the rule's next revision.

**Checked and true, among others:** the move history (the adapter's free function, `BrawlerHitRouter.h`
at T16, the system at the OGSim system-API initiative, og-brawler `361b274`); the registration timing
(§7); the storage's `unique_ptr`; the executor's projection; detection before routing; the Stun discarding the
direction. The items that describe an attack's branch moved with A12b to its report's rationale.

---

## §A The removed comments, VERBATIM

Each run is the shipped bytes of the header at md5 `db7ce95d…`, with the section its content now
lives in. ⚠ Several are false: read the section, not the archive (§8).

**Moved by og-brawler-feature-separation task A12b (2026-12-09).** The runs, or parts of runs, that name an attack
moved verbatim to the attack report rationales' §A, under their pristine line numbers: 25, 111-113, 114-120, 121-124,
171-193, 226-236, 246-251, 271-280, 285-286, 297-302 and 317-327. A run split by the move keeps its other lines here,
one block per part.

<!-- pristine lines 4-24 --> → §1 and §5 (corrected: §8 rows 1, 2, 3, 12). Part of the run 4-46; line 25 moved (above).
```
// brawlerHitRouting::System — the OGSim-system-api "system" form of the
// cross-character combat-event routing pass (formerly a free function in an
// engine-adapter-owned routing wrapper, since removed). A system is a
// cross-simulatable coordinator: it observes
// the whole SimulatableBrawler population once per tick — in preIntegrate of
// T+1, a pre-integrate reduction over the previous tick's end state (T's
// integrate and physics step have run, T+1's integrate has not) — and fans out
// combat signals (target-side HitFlinch, shooter-side GuardFlinch on a blocked
// projectile) via the brawlerInboundHit::DerivedState slice on each
// character's DerivedState composite (see current_state.md §D1 for the
// off-wire discipline). The slice is produced and consumed inside T+1, so a
// resim replay of T+1 recomputes it from the restored end-of-T state
// [og-netcode-v2-field-defects task 20; it was a post-integrate pass of T,
// consumed by T+1, which a replay starting at T+1 never re-ran].
//
// This class satisfies the engine-core `SimulationSystem<T, StaticDataT>`
// concept (Plugins/OGSimulation/.../SystemsExecutor.h) with
// StaticDataT = simulatableBrawler::StaticData. The SimulationSystemsExecutor
// peer fires its hooks; the manager wires the peer around integrateAll.
//
// Layer: OGBrawler core — engine-agnostic, game-specific. Depends on
```

<!-- pristine lines 26-46 --> → §1 and §5 (corrected: §8 rows 1, 2, 3, 12). Part of the run 4-46.
```
// engine-agnostic OGSim primitives (SimulatableList, StorageView,
// SimulationTimeStep). NO UE or Godot symbols.
//
// NAMESPACE NOTE: OGSim primitives (SimulatableList, StorageView) are named
// UNQUALIFIED here — the entire OGSim core lives in the GLOBAL namespace, and
// this initiative ratified that convention (lead D12, 2026-07-07). The design
// corpus's `ogsim::` qualification is schematic.
//
// PRAGMA NOTE (N-1, corrected by item 77 2026-08-17): the backlog previously
// claimed OGBrawler-core headers don't use the debugger-friendliness pragma;
// that was stale. They do — 16 of the 45 files in this directory carry the
// pair (this file is one of the 29 that don't), same as OGSim-core, and as of
// item 77 all three subtrees (og-simulation, og-brawler, the UE adapters)
// share ONE macro pair, OGSIM_OPTIMIZE_OFF/ON, defined in
// OGSimulation/CompilerControl.h — not a per-subtree convention anymore. This
// file specifically has no pair to convert; it simply doesn't wrap its
// routing pass in one.
//
// Deterministic order (D4): iterates attackers in ascending SimulatableBrawler
// id — sorts the storage-view snapshot internally so the routing outcome is
// byte-identical across machines (StorageView iteration order is unspecified).
```

<!-- pristine lines 54-54 --> → deleted: a trailing include label (§1)
```
#include "OGSimulation/SimulatableList.h"       // SimulatableList
```

<!-- pristine lines 55-55 --> → deleted: a trailing include label (§1)
```
#include "OGSimulation/StorageView.h"           // StorageView
```

<!-- pristine lines 56-56 --> → deleted: a trailing include label (§1)
```
#include "OGSimulation/SimulationTimeContext.h" // SimulationTimeStep
```

<!-- pristine lines 57-57 --> → deleted: a trailing include label (§1)
```
#include "OGSimulation/SystemRoleAffinity.h"    // SystemRoleAffinity
```

<!-- pristine lines 58-58 --> → deleted: a trailing include label (§1)
```
#include "OGBrawler/SimulatableBrawler.h"       // SimulatableBrawler, simulatableBrawler::StaticData
```

<!-- pristine lines 72-78 --> → guards G-01
```
    // [og-netcode-v2-field-defects task 17] No tick arithmetic lives in this system. Task 20
    // Rework (1) kept a per-step-kind tick offset here so branches 3 and 4 could match a
    // projectile slot's endTick against the tick the timeline integrated last; the user ruled
    // that a system must not need to know which tick ran last. Branches 3 and 4 now read the
    // projectile outcome brawlerHitDetection::System produced in this same pass, exactly as
    // branch 5 reads guardBlockedThisTick, so every step kind (Normal, Skip, Stall, HardResync,
    // a resim replay) routes what this pass detected and nothing else.
```

<!-- pristine lines 80-85 --> → §7
```
    // The hit-routing system. Owns the actor-level root-body-id -> registered
    // brawler map (moved here from the engine adapter): the per-character routing
    // table the preIntegrate pass keys inbound hits against. Populate/erase is
    // driven by the onCharacterRegistered / onCharacterUnregistered lifecycle
    // hooks; per-machine-local ids make the map correctly system-owned (§3.9,
    // parent-initiative D8 — non-rollback-affecting, per-machine).
```

<!-- pristine lines 89-91 --> → §1
```
        // The subset of the game's simulatables this system observes. The
        // executor projects the full storage down to exactly this list before
        // calling each hook. UNQUALIFIED SimulatableList — global namespace (D12).
```

<!-- pristine lines 96-98 --> → §1 and §2 (the concept holds it)
```
        // postIntegrate — no work. Routing is a PRE-integrate reduction over the
        // previous tick's end state (see preIntegrate). Present to satisfy the
        // four-hook SimulationSystem concept.
```

<!-- pristine lines 105-110 --> → §3 (corrected: §8 row 4). Part of the run 105-139; lines 111-124 moved (above).
```
        // preIntegrate — the per-tick routing pass (T16 logic, relocated; moved from
        // postIntegrate of T to preIntegrate of T+1 by og-netcode-v2-field-defects
        // task 20). It routes what brawlerHitDetection::System detected earlier in THIS
        // pass onto the slice that this step's integrate reads. Five branches:
        //   1. Reset every character's whole inboundHit slice — the two one-shot
        //      bools and the resolved reaction beside them are owned here.
```

<!-- pristine lines 125-139 --> → §3 (the self-hit filter, and the firing order of the old detection system). Part of the run 105-139.
```
        //
        // D5 self-hit filter (SimulatableBrawler* pointer identity — NOT
        // rootBodyId) applies on the target-routing branches (2, 3) only; branches 4
        // and 5 are inherently self-directed.
        //
        // [og-netcode-v2-field-defects task 9] Branch 2 reads hitsThisTick, which is
        // written by brawlerHitDetection::System (BrawlerHitDetectionSystem.h) in the SAME
        // pass, before this system — firing order is template order in
        // SimulationSystemsExecutor, and the manager's BrawlerSystemsExec lists detection
        // first. [task 20] Both run in preIntegrate(T+1) over the end state of T, so the
        // machine still reacts on T+1 — no added latency — and the signal never crosses a
        // tick boundary off the wire. [task 17] Branches 3 and 4 read the projectile
        // DerivedState's detectedThisTick, written by the same detector in the same pass at
        // the slot's closed-form position on THIS step's tick, so the reaction lands in this
        // step's integrate: the tick the shot reaches the target.
```

<!-- pristine lines 144-147 --> → guards G-02 and §5 (corrected: §8 row 3)
```
            // Deterministic walk order (D4): StorageView iteration order is
            // unspecified; sort by ascending id for cross-machine reproducibility.
            // This sort — not the hash-map iteration — is the authoritative per-
            // tick ordering the routing contract depends on.
```

<!-- pristine lines 157-163 --> → guards G-03 and §3.1 (corrected: §8 row 4)
```
            // 1. Reset every character's inbound-signal slice before repopulating
            //    this tick. The routing pass owns the reset/set lifecycle so each
            //    tick's signal is fresh (the machine sim never sees a stale flag).
            //    ⚠ [movement-sim task 27] WHOLE-SLICE, not field-by-field: the slice
            //    now carries the resolved reaction (kind, speed, direction, dwell)
            //    beside the two bools, and a reset that names fields is a reset that
            //    the next field added is silently missing from.
```

<!-- pristine lines 224-224 --> → §3, the self-hit filter (corrected: §8 row 11)
```
                    if (target == attackerPtr)   // D5 self-hit filter (pointer identity, not rootBodyId)
```

<!-- pristine lines 339-347 --> → §7
```
        // onCharacterRegistered — index the just-registered character for routing.
        // §3.11 timing: the character IS already in storage when this fires, so the
        // view resolves it. Key = the character's CAPSULE (root) body id — the
        // value the query adapter emits as SpatialQueryHit::rootBodyId for hits on
        // ANY of the character's shapes (hurtbox or guard), hence carried by radial
        // hitsThisTick[].hitRootBodyId / the projectile DerivedState's
        // detectedThisTick[].struckRootBodyId. Value = the
        // storage-stable pointer to the SimulatableBrawler (unique_ptr-backed, so
        // its address is stable for the registered lifetime).
```

<!-- pristine lines 357-361 --> → §7
```
        // onCharacterUnregistered — drop this character's routing entry BEFORE it
        // is erased from storage (§3.11 timing: the character is still in storage
        // here, so the view resolves it). Erase by stored-pointer identity (not by
        // recomputed key) so no stale entry can survive regardless of how the key
        // was derived.
```

<!-- pristine lines 434-439 --> → §7
```
        // Actor-level root-body-id -> registered brawler, for cross-character
        // routing. Key = the character capsule's BodyId.value
        // (CharacterBindings::capsuleBodyId); value = raw pointer into storage's
        // unique_ptr (stable across the character's registered lifetime). Moved
        // out of the engine adapter (ASimulationManagerUImpl::m_byRootBodyId) so
        // the routing system owns its own bookkeeping (§3.9 / D8).
```

<!-- pristine lines 440-440 --> → §7 (an inline `/* */` label, deleted; the code line is otherwise unchanged)
```
        std::unordered_map<uint32_t /* BodyId.value */, SimulatableBrawler*> m_byRootBodyId;
```
