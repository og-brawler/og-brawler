<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: OGBrawlerSimulationManager::tryRegister -- the registration path's home before og-ue-simulationcomponentandmanagersplit moved it to og-sim-session; named in the R0 table only. It must NOT resolve -->
# `SimulatableBrawler.h` — rationale

Source: `OGBrawler/SimulatableBrawler.h`. The class `SimulatableBrawler`, one character of the brawler: its two
`AllState`s (the simulation's and the visualization's copy), its `CharacterBindings`, its physics bodies
(`simulatableBrawler::PhysicsBodies`) and the two adapter-dependent members og-simulation's integration executor calls,
`integrate` and `firstResimStep`. Its types are `SimulatableBrawlerTypes.h`'s (`SimulatableBrawlerTypes-rationale.md`).
The **prohibitions** are in `SimulatableBrawler-guards.md` (one live guard, G-01, in `firstResimStep`); nothing here is
a fence.

**If this file and `SimulatableBrawler.h` disagree, the header is authoritative and this file is stale.** Fix this
file.

**Provenance.** Converted by og-brawler-feature-separation task G3 (2026-12-19). The pre-conversion header is
og-brawler `f701b02`: 145 lines, 41 of them comment lines, md5 `492d450c…`. Every one of its comments is here, in
`SimulatableBrawler-guards.md`, or held by the compiler. The text below is the comments' own words, with a false
sentence corrected (each is listed in §R0 with its evidence), position words replaced by names, and lines rewrapped.
Bracketed task tags keep their dates. G3 added no code to this header.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. What the class is

`StateType`, `InputType` and `SubSimulations` are the names og-simulation reads from a simulatable. `getConstant<T>()`
serves the one per-character constant, `CharacterBindings`, to systems that declare it in their `Constants` (its
`static_assert` message says so). `editPhysicsComposite()` and `getPhysicsComposite()` reach `m_physics`, whose type is
`simulatableBrawler::PhysicsBodies` (`SimulatableBrawlerTypes-rationale.md` §13).

## 2. The character bindings

Per-character bindings (OGBrawlerHadouken T33). Populated ONCE at registration time: in the Unreal game by
`BrawlerRosterUImpl::onBodiesCreated` (`BrawlerRosterUImpl.cpp`), which the session's `tryRegister` reaches through
`BrawlerSessionGameUImpl::afterBodiesCreated`; in the Std game by `BrawlerRoster::stampCharacterBindings`
(`BrawlerRoster.h`). The value is the movement declaration's own body id, which both writers check equals its
`parentBodyId`, the character's root capsule (`BrawlerCharacterBindings-rationale.md` §5).

Read by the machine sub-simulation: `integrateSubSimulations` hands the tick context's `characterBindings` to the
machine's call, and `integrate3` passes it to the projectile attack's start and attack hooks, where the
Hadouken launch reads the capsule's transform on demand through it (`brawlerMovement::rootTransformOf`,
`MovementRootQuery.h`). The systems that need a character's capsule read it as a constant through `getConstant`:
routing, both detection systems and the hit-target lookup (`HitTargets.h`).

[movement-sim task 62] Defined in `BrawlerCharacterBindings.h`, the leaf header — it is NOT in
`BrawlerMovementSimulation.h` any more. [movement-sim task 64] And the namespace is `simulatableBrawler`, not
`brawlerMovementSimulation`: the old name recorded a file the struct passed through, and the machine is the one
sub-simulation of seven that uses the type. `BrawlerCharacterBindings-rationale.md` §4 says why the namespace is the
composite's.

## 3. `integrate`

### 3.1 The ground sample is not taken here

[og-ground-aligned-attacks task 4, og-brawler-feature-separation P3] THE PER-TICK GROUND SAMPLE is no longer taken in
`integrate`: `brawlerGround::SubSimulation`, the first entry of `SubSimulations`, takes it before the machine from the
same wire-restored movement `State` and writes it into `DerivedState`, where the machine and the guard read it.
`rooted` stays a pre-step: a function of the input (`brawlerGuard::rootsCharacter`), not a slice.

### 3.2 The tick context

[og-brawler-feature-separation A22, A23] The tick context, built once: og-simulation's `integrateSubSimulations` runs
`SubSimulations` (the member alias of `simulatableBrawler::SubSimulations`) in list order and, for each, builds its
dependencies, input view, static data and bindings from it; each `SubSimulation::integrate(ctx)` builds its utils and
makes its one call. `dt`, `tick` and `rooted` are `const` members (the context's own `static_assert` holds it). The
context itself is `TickContext-rationale.md`.

## 4. `firstResimStep`

### 4.1 Resim body correction is og-simulation's

Resim body correction is applied by og-simulation, not here. `SimulationManager::prepareResimulation` calls
`firstResimStepAll`, which calls this member, and then `pushCorrectedBodyStatesAll`, which pushes the restored body
states through the physics adapter (`SimulationIntegrationExecutor::pushCorrectedBodyStatesAll`); both run before the
first replayed step. The former Chaos configuration, removed by og-session-runtime tasks 3-6, wrote them onto the
particles in its first-resim-step hook. A direct adapter write here would land before that push, which then writes the
restored body states over it. The prohibition is guard G-01.

### 4.2 Why it is a no-op

⭐ [movement-sim task 50] THIS IS A NO-OP AGAIN, which is what architecture §3.5 always claimed it was. Task 11 cleared
the movement sub-sim's off-wire command marker here, because step 6' depended on scratch a correction could not
restore. Ruling #27 (A) put `State::positionCmd` ON THE WIRE and made `kFlagHasCommand` step 6's gate, so the data the
replay needs now arrives with the correction and there is nothing left to invalidate.

Why re-adding the clear would regress both paths is the prohibition's consequence: it is G-01's entry, in the
comment's own words, with the block on the body push.

---

## R0. What the pre-conversion comments said that was not true

Checked by G3 on 2026-12-19 against og-brawler `f701b02` and its parents' trees.

| § | the comment said | verdict | what is true, and the evidence |
|---|---|---|---|
| 2 | "Populated ONCE at registration time (`OGBrawlerSimulationManager::tryRegister`)" | false | `BrawlerRosterUImpl::onBodiesCreated`, from the session's `tryRegister` via `BrawlerSessionGameUImpl::afterBodiesCreated` (`BrawlerSessionGameUImpl.cpp`); the Std game's `BrawlerRoster::stampCharacterBindings` |
| 2 | "from the authoritative parentBodyId" | imprecise | stamped from the movement declaration's `ownBodyId`, checked equal to its `parentBodyId` (`BrawlerRoster.h`) |
| 2 | "Consumed by the machine sub-sim's integrate3" | incomplete | also read as a constant by routing, both detection systems and `HitTargets.h` |
| 2 | "movement is the one sub-sim that never uses the type" | false | six of the seven never use it; the machine is the one that does. Routed by movement-sim task 78 (`BrawlerCharacterBindings-rationale.md` §4 and §7, "four of five" then) |
| 2 | "The leaf header says why" | stale | the leaf header was converted by task 78; `BrawlerCharacterBindings-rationale.md` §4 |
| 4.1 | "Resim body correction is applied by the host" | imprecise | by og-simulation's `SimulationManager::prepareResimulation` |
| 4.1 | "The Jolt configuration's step driver pushes the restored body states … before the first replayed step" | imprecise | `prepareResimulation` calls `firstResimStepAll` and then `pushCorrectedBodyStatesAll` (`SimulationManager.h`) |
| 4.1 | "Direct adapter writes here would bypass that push" | false | they would run before the push, which overwrites them (same evidence) |

True as written, checked: `dt`, `tick` and `rooted` are `const` (`TickContext.h`'s `static_assert`);
`State::positionCmd` and `kFlagHasCommand` gate step 6 (`BrawlerMovementSimulation.h`); the adopted-correction path
assigns `editState() = cache.getState(idx)` (`SimulationReconciliation.h`) over a state `injectCorrectionState`
default-constructs before `readInto`; `tryInsertingCorrectState` overwrites the slot only `if (!predictionWasCorrect)`
(`CorrectionCache.h`); both named cases exist in og-brawler-tests' `SimulatableBrawlerTest.cpp`.
