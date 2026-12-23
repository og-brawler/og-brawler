<!-- SPDX-License-Identifier: BUSL-1.1 -->
# BrawlerPresentation — rationale

Source: `OGBrawler/Presentation/BrawlerPresentation.h`. Guards: `BrawlerPresentation-guards.md` (G-01 … G-03). Tests:
og-brawler-tests' `PresentationDrawListTest.cpp` (the pass, against a copy of the pass's sequence and through the draw
list; with `RadialDrawPinsTest.cpp` and `ProjectileDrawPinsTest.cpp`, each group's calls, §3),
`PresentationConceptTest.cpp` (the concept the pass reads the session through, the facing rule, a remote's relayed aim,
`poseFrameOf`) and `RadialPresentationRegistrationTest.cpp` (`registerVizVolumes`),
`InteractionPresentationRegistrationTest.cpp` (the pose's active attack sequence),
`Presentation/PresentationInputTest.cpp` (`presentationInputOf` and the pose frame on real runs, §7) and
`Presentation/MoveEdgeTest.cpp` (`moveEdgeOf` and its parts, §7).

## 1. What it is for

The brawler's per-frame visualization pass, engine-free, so that every host draws the same calls from one function
(og-brawler-bevy task 35, 2026-12-01; research R2 §4 and §8.2 P3). Until task 35 the pass was the body of Unreal's
`UOGBrawlerSimulatableComponent::TickComponent` (`OGBrawlerSimulatableComponent.cpp`, lines 289-424 at commit
e125dc6). It moved with its order, its gates and its early returns; the Unreal lookups became parameters:

| Unreal, before | `visualizeBrawler`'s parameter |
|---|---|
| `vizManager->session()` (the session `AOGBrawlerSimulationManager::instanceFor` found) | `session` (`SessionT&`, §2) |
| `toStorageKey(simCharacterId())` | `ownKey` |
| `m_ownerInputCollection` | `localInput` (`const LocalInputT*`, may be null) |
| `*m_staticData` | `staticData` |
| the five visualization states the component owned | `vizStates` (`BrawlerVizStates`) |
| `DAttackRendererFunctorUImpl rendererFunctorImpl(GetWorld())` | `rendererFunctorImpl` (any functor with the seven-op seam) |
| `LoggingFunctorUImpl loggingFunctor(...loggingEnabled)` | `loggingFunctor` |
| the cvars `OGBrawler.Viz.Movement` and `DAttackTargetVisualization.legacyEnemyRangeArcsEnabled` | `options` (`PresentationOptions`) |
| `DeltaTime` | `deltaTime` |

`dAttackMachineSimulation::g_movementScheme` is read inside the pass, as before, once per pass into the viz context
(§3): it is og-brawler's own global, not an Unreal lookup, and every host shares it.

Unreal keeps the manager lookup above the pass and the input-history poll below it. The poll feeds the screen-space
input-history display, an Unreal HUD that R2 §6.4 leaves in Unreal until a screen-space draw list exists (its P5). The
poll needs three things the pass computed, so the pass returns them as `VisualizedFrame`: the display state it drew
(`state`, null when it drew nothing), the visualization input it selected (`vizPlayerInput`) and the snapshot's tick
(`predictionTick`). A null `state` is the pass's early return, and Unreal returns there too, as before.

`registerVizVolumes` builds the visualization states that need a query volume, over a volume a host's registrar
registers (called by Unreal's `initializeWithManager`; inlined there before A18). It is idempotent: once the
states hold the volume's id, a further call registers nothing, and a failed registration leaves them empty for the
host's retry.

**Measured share** (`impl/tasks/35/moved_check.py`, in the initiative workspace): of the 117 code lines of the pre-move
block, 110 are in `visualizeBrawler` verbatim after whitespace and the table's spellings are normalised (94.0 %). Three
of the other seven did not leave Unreal: the `ownKey` line and the two functor constructions are still in `TickComponent`,
as the call's arguments. Of the 114 lines that left, 110 moved verbatim (96.5 %). The four that changed: the block's
opening brace (the function body now), the two unread locals `moveStick` and `moveDirectionWorld` (deleted; the dead
reads had no side effect, §3), and the `tmpAimInput` line, which now asks the source rule (§6).

## 2. The session concept, and why it is a template

og-brawler is tier 2 of the module tiers (`tools/lint/module_tiers.psd1`); og-sim-session, where the session's runtime and
display snapshot live, is tier 3, and the tier lint forbids the include. So the pass names no session type: it reads the
session through template parameters, and the dependent names compile without the include. What the pass calls:

* `session.hasGameThreadVizWorld()` — the first gate. False on a peer with no game-thread viz world (in Unreal: an
  authority, which steps on the runner since og-session-runtime task 14). Moved from `TickComponent`, where it was the
  gate og-input-latency task P5-20 added.
* `session.runtime().findDisplayVizState(ownKey)` — the character's display state (`const simulatableBrawler::AllState*`,
  null when the character has no entry); the second gate.
* `session.runtime().getDisplaySnapshot()->clock` — `predictionTick` and `stepDeltaSeconds`, for the projectile pass.
  The pass reads only those two members, so a host's clock type needs only those (`DisplayClockReading` is
  og-sim-session's, and the pass spells it `auto`).
* `session.runtime().getLastRelayedInput(ownKey)` — the remote source (§4, §6).
* `session.editVizQuery()` and `session.getVizReader()` — the viz world's query adapter and body reader, for the target
  and block-prediction passes.

The pass calls each door where Unreal's `TickComponent` called it, and as often: `editVizQuery` once for the target pass
and once more for the block-prediction pass, `getVizReader` once for the block-prediction pass, and those two only when
there is a visualization input. This is not style. Og-simulation-jolt's `JoltTickWorldHost::editVizQuery` and
`getVizReader` count their calls into the shadow-world diagnostics window when diagnostics are compiled in, so resolving a
door once and passing the reference down would change Unreal's diagnostics. `PresentationConceptTest.cpp` pins the call
counts with a counting fake session.

`LocalInputT` needs `hasInputComponent()`, `buildAimDirection()` and `buildLatestVisualizationInput()`, all `const`;
Unreal passes its `UOGBrawlerInputCollectionComponent`. The renderer is any functor with the seven-op seam
(`DAttackRendererFunctorUImpl`'s ops); a functor needs only the ops the visualizations call, and the pass holds it by
value, as every visualization does. The logger needs `logVec3` and `logInt`.

## 3. The pass, in order

1. The viz-world gate, then the display-state gate; either returns `VisualizedFrame{}` with nothing drawn and no other
   door asked (pinned).
2. `buildAimDirection()` when there is an input collection. It is called even when its value is not used (a remote
   character's collection), because Unreal did, and Unreal's development builds check the aim's length in it.
3. The movement scheme, `dAttackMachineSimulation::g_movementScheme`, read once. Before og-brawler-feature-separation task
   A27 the radial pass read it here, before the visualization input, and Unreal's live input build reads the same global
   (`loadRoutingSettings` in `InputMapping/BrawlerInputCollection.h`), so the read stays before the input.
4. The visualization input (§4).
5. `tmpAimInput`: the live aim for a character with live input, else the aim of the visualization input, which is then the
   newest relayed one, else the facing rule's (§6).
6. The viz context, `VizContext` (`VizContext-rationale.md`): the scheme, the options, the logger, the visualization
   input, the frame's length, `tmpAimInput` and the renderer, all read-only.
7. **The radial's group** (`brawlerRadial`, `Attacks/Radial/RadialPresentation.h`):
   1. the swing, `visualize2` in an aim-relative movement scheme and `visualize` otherwise;
   2. the aim circle, when there is a visualization input;
   3. the targets, with `options.legacyEnemyRangeArcs`;
   4. the block prediction, when there is a visualization input.
8. **The projectile's group** (`brawlerProjectile::visualize`, `Attacks/Projectile/ProjectilePresentation.h`), on the
   snapshot's tick and step length.
9. **The core's group:**
   1. the aim arrow, when there is a visualization input (`aimArrowVisualization::visualize`, below);
   2. the movement debug pass, when `options.movementVisualization` (guard G-03).

The two unread locals Unreal computed after the aim, the move stick and the world move direction (with `simFrame::kRight`
as the fallback), were dead: nothing read them, and their getters only compute. They were deleted rather than moved.

**Why the draws are grouped.** The user's ruling R1 in og-brawler-feature-separation (the design's Revision 3, §5.7, in
that initiative's workspace outside this repository): each feature's draws are drawn together, one run of the list per
feature, so that each run can be pinned on its own. Task A27 made the change, the one deliberate change of draw order in
that initiative's first stage. Before it the order was the swing, the aim, the projectile, the movement, the targets and
the block prediction. Within each group the calls, their order and their arguments are the ones from before, and the list
holds the same calls.

**The aim's split** (the design's OQ5). Two of the aim indicator's draws show only the input, the aim line and the
move-direction line, so they are the core's (`OGBrawler/Presentation/AimArrowVisualization.h`); the indicator's arcs, its
marker and its weapon are the radial's. The arrow is drawn in the radial's indicator frame with the radial's radii. The
core gets those from `brawlerRadial::aimArrowFrame`, which computes them as `dAttackAimVisualization::visualize` does; the
core reads no radial state itself. `dAttackAimVisualization::visualizeCircle` draws the radial's part, and
`dAttackAimVisualization::visualize` still draws the whole indicator for the tests that call it directly.

**The doors.** Block prediction's `if (vizPlayerInput.has_value())` stays in the core, around the radial's call, so the
session's two doors are asked on the same frames and as often as before (§2). The pass calls them in the arguments of
the feature call that uses them.

**What a feature's function gets.** The context, by `const&`; its own static data (`brawlerRadial::StaticDataSet` or
`brawlerProjectile::StaticDataSet`); the state slices its draws read, each `const`, which the core takes with `get<>` at
the call; the session's doors it uses; and its own visualization state, the only thing it writes. None gets the session,
the whole `BrawlerVizStates`, `simulatableBrawler::StaticData` or `AllState`, and neither feature names the other.

og-brawler-tests pins the order. `PresentationDrawListTest.cpp`'s `VisualizeBrawlerMakesThePreMoveCallSequence` runs a
copy of the pass's sequence, in the grouped order, and the pass over the same 117 scenarios, and requires bit-identical
call streams. Against the list recorded from the code before A27, `RadialDrawPinsTest.cpp`,
`ProjectileDrawPinsTest.cpp` and `PresentationDrawListTest.cpp`'s `TheCoreGroupIsA18sCoreCalls` require each group's
calls bit for bit, and `TheGroupedListDrawsEveryA18CallOnce` requires the same calls overall.

## 4. The render-side input echo

*Moved from Unreal's `OGBrawlerSimulatableComponent-rationale.md` §10, and re-checked.*

**One input source, resolved once per frame.** `vizPlayerInput` is computed once and shared by the aim circle, the
block-prediction pass and the aim arrow, and for a character without live input by the swing and target passes' aim too
(§6), so they can never draw two different samples of the same frame.

**`hasInputComponent()` is the local-versus-remote discriminator** (guard G-01). In Unreal it is true for a locally
controlled character: the bindings it reports are installed by `setupBindings`, which is reached only from
`AOGBrawlerUECharacter::SetupPlayerInputComponent`, which the engine calls only for a locally controlled pawn.

- **Local character:** `buildLatestVisualizationInput()`, sampled live at the frame's rate.
- **Remote character:** the display snapshot's last-known relayed input (guard G-02), the same character's input as the
  authority relayed it and the source the simulation's own prediction of that character resolves from. It is deliberately
  not the per-tick scheduled read: the visualization wants "what is this player doing", not "which input does tick N run
  on", and the scheduled read lags by the schedule.
- Nothing relayed yet answers `std::nullopt`, and the aim circle, the block-prediction pass and the aim arrow are skipped
  for that frame.

`simulatableBrawler::selectVisualizationInput` (`BrawlerVisualizationInputSource.h`) states the rule and samples the live
input only on the local path, lazily. The live sample carries continuous fields only: Unreal builds it with
`simulatableBrawler::makeVisualizationPlayerInput`, which pins both attack buttons off, the input sequence to no match and
the flags to zero, so an attack cannot render-echo. The echo is cosmetic: it reaches the visualizations only. No
connection-tier consult is wired here.

**The authority case.** On an authority the relayed input answers nothing (the relay store exists but is never written
there), so a character with live input on an authority depends on the local path. Since og-session-runtime task 14 no
Unreal authority draws, so in Unreal this case does not arise today; G-01 keeps the rule for a host where it does.

## 5. The display snapshot

The pass draws the display snapshot's copy of the character's state: in Unreal, the end of the last step batch, with the
rendered poses overlaid on every non-root body (`UESimulationSession-rationale.md` §17, OGSimulationUnreal's docs). The
State and DerivedState halves come from the same copy, so the movement pass's probe reading and body pose describe one
tick; the root (movement) body is not overlaid, so the movement pass's outline is the simulation's own belief of that
tick (Unreal's `OGBrawlerSimulatableComponent-rationale.md` §23). The projectile pass takes the snapshot's `predictionTick` and `stepDeltaSeconds`, the clock the session filled from
the simulation's own steps, so its residual-lifetime arithmetic lines up with the simulation's pruning.

## 6. Which input a brawler is presented from, and the facing rule

**Every brawler is presented from the newest input this client has for it.** For a brawler with live input that is the live
sample. For any other brawler it is the newest relayed input (`BrawlerVisualizationInputSource-rationale.md` §1), so it
turns when its player turns, a few ticks before its simulation takes the same input. `remoteAimOf` is the one place that
answers the aim of a brawler without live input: the relayed `aimDirection`, or the facing rule's answer while nothing has
been relayed. `visualizeBrawler` (`tmpAimInput`), `presentationInputOf` and `poseFrameOf` all ask it, so the overlays, the
record's facing and the pose frame's agree. Until 2026-12-21 the relayed aim reached the aim circle, the arrow and the
block prediction only, and a remote brawler's body faced `simFrame::kForward` whatever its player did.

The simulation is not involved: the brawler's position, its state and its guard body stay the simulation's.

**The facing rule** (research R2, question Q-R1) decides the aim while nothing has been relayed: a brawler that just
joined, or a peer that is never relayed anything. `FacingRule` has two values:

* `FacingRule::LegacyForward`, the default (`kDefaultFacingRule`): `remoteFacingOf` answers `simFrame::kForward`, as
  Unreal always drew a remote brawler. Unreal passes the default.
* `FacingRule::GuardBody`: the guard body's forward, flattened to the ground plane (`horizontalFacingOf`; `kForward` when
  the flattened length is below `kMinFacingHorizontalLength`, Unreal's humanoid threshold). The guard is posed from the
  character's aim every tick, so this is the remote's last simulated aim.

A relayed aim is used as it came. The game's neutral input aims straight up, so a brawler whose player has sent no aim yet
faces `simFrame::kForward` (`horizontalFacingOf`'s fallback) and has an intent without an aim (`InputIntent-rationale.md`).

The target pass uses the aim to filter which defenders' arcs it draws, so the aim is visible there with the legacy arcs on
(pinned). The swing pass gets the same aim in the same context, but neither `dAttackRadialVisualization::visualize` nor
`visualize2` reads it today: a swing is drawn from the simulation's own directions.

Unreal's debug humanoid turns a brawler without live input to the record's `facing`; a brawler with live input keeps
`OGBrawlerDebugPresenterComponent.cpp`'s own code, from the live aim.

## 7. `presentationInputOf`, `poseFrameOf` and `BrawlerPoseFrame`

**`presentationInputOf`** fills a `PresentationInput`, the record of one character's simulation facts for a
presentation (`BrawlerPresentationInput-rationale.md`). It has two overloads:

* `presentationInputOf(state, clock, simId, presentedRoot, localInput, facingRule, relayedInput, newestInputActions,
  walkStart, predictedAttack, ground, moveEdge)` reads one character's `simulatableBrawler::State` and a `PresentationClock`.
  The last six arguments are optional and empty by default: the newest relayed input, which only a character without live
  input uses; the newest input's actions, the predicted attack and the move edge, which go into the record as they are; the
  movement derived state's walk start, which becomes the record's `walk` (`walkProgressOf`); and the ground, `GroundFacts`;
* `presentationInputOf(runtime, simId, presentedRoot, localInput, facingRule)` reads the runtime's
  `findDisplayVizState` and `getDisplaySnapshot` (the clock is the snapshot's `clock.predictionTick` and
  `clock.stepDeltaSeconds`), its `getLastRelayedInput` for the relayed input, and its `findDisplayEntry` with the
  snapshot for the actions (`newestInputActionsOf`, `NewestInputActions-rationale.md`), the predicted attack
  (`predictedAttackOf`, `PredictedAttack-rationale.md`) and the move edge (`moveEdgeOf`, below). The walk
  start is the display state's movement `DerivedState::walkStart`, and the ground is `groundFactsOf` of the display state's
  derived half. It answers `std::nullopt` for `SimCharacterId::None`, a character without a display state, or a missing display snapshot.

**The ground and the swing frame.** `groundFactsOf` takes the ground sample's normal and the movement's `lastProbePoint`
from one derived state; a zero point is the simulation's "the probe found nothing", as `brawlerMovementVisualization`
reads it. The display copy holds the State and the DerivedState of the same tick for every character (§5), measured on a
session with a server and two clients on a 20° slope: on each client, the local and the remote character had the slope's
normal and a point on the slope on every displayed tick. Without a point, `presentationFactsOf` puts one
`kRootAboveLevelGround` below the root: 1.06 m, the movement's ride height plus the capsule's half height, a copy that
`GroundFactsTest.cpp` compares with the static data. The sample's last two changes go into the record as `GroundChange`s
(`groundChangeOf`), with the height before moved by the difference between the presented and the simulated root, and the same
1.06 m where the sample has no height. The point before is a place in the world like `groundPoint`, so the presented root
does not move it, and it stays empty where the sample has none. `swingFrameOf` builds the rotation with `simTrig::rotate`, the
expression the radial simulation uses, so the drawn plane is the simulated one.

**The move edge.** `moveEdgeOf(snapshot, entry, localInput)` answers the record's `moveEdge`
(`BrawlerPresentationInput-rationale.md` §2). `newestMoveChangeOf` walks a window of captures from the newest to the oldest
and stops at the first pair of neighbours of which one moves and one does not. A tick without a capture is stepped over.
Each owner then turns that pair into a display tick:
* **With live input** (`liveMoveEdgeOf`), the window is the entry's `localCaptures` with the live move in front of it. The live
  input on display tick T is captured by the next step, on T + 1 (`nextCaptureTickOf`), or on T + 2 when the prediction clock
  skips, as long as no step of an earlier frame is still running. While one is, the running steps capture older input, and
  the live input is captured later (`BrawlerPresentationInput-rationale.md` §2 lists what that does to `atTick`). Otherwise a
  capture was live on the display tick of the capture before it, and that older neighbour's tick is `atTick`. It is not the
  newer capture's tick minus one: after a skip that tick was never displayed. While the live move itself is the change, its
  older neighbour is the capture of the current display tick, so `atTick` is the current tick.
* **Without live input** (`relayedMoveEdgeOf`), the window is the entry's `relayedCaptures`, and `atTick` comes from
  `relayedInputArrivals`. The arrival ring stamps a capture with the newest tick this client had served a relayed read for,
  when the capture first came in. That is on the display tick's own clock (both are ticks this client stepped), but one
  behind: the session drains the network before each step, so a capture stamped S is first displayed after the step to
  S + 1 (`firstTickSteppedAfter`). A stalled tick steps S again, so the answer is held at or below the display tick.
* **The earliest arrival since the change counts**, not only that of the capture that made it. Relayed captures can arrive out
  of order. When a newer capture with the new move comes first, the record already shows the move then, and the older
  capture's later arrival must not restart it.
* **A capture without a usable arrival** is dated by the tick the simulation takes it, its capture tick plus the newest
  scheduled delay: the rule of `relayedInputAppliesAtTickOf`, for that capture, held at or below the display tick. A capture
  has no arrival when it came in before the character's first read. Its stamp is not usable when it lies above the display
  tick: the prediction clock has been set back since. If the clock was set back by fewer ticks than the window holds, such a
  stamp becomes usable again when the clock passes it, and moves `atTick` to it. With no delay known either, there is no edge.

An entry type without `relayedCaptures` gives a character without live input no edge. A runtime that names its `DisplayEntry`,
as og-sim-session's does, must have it (a `static_assert` in `presentationInputOf`), so only a test's own runtime can leave
it out.

Both build the facts with `presentationFactsOf` and then add the intent, `aimWorld` and `moveWorld` mapped onto the
authored ground plane by `authoredPlanarOf`:

* with live local input (`hasInputComponent()` true) whose type also has `buildLatestVisualizationInput()`: the aim is
  `buildAimDirection()` (read once; the facing uses the same value) and the move the visualization input's
  `moveDirectionWorld`. An input type with only the aim gives no intent;
* without live input: the relayed input's `aimDirection` and `moveDirectionWorld`, or no intent while nothing has been
  relayed.

`kPresentationFlagLocal` says that the character has live input here, not that it has an intent. `ticksOf` turns the
simulation's seconds into whole ticks.

**`poseFrameOf`**, one per brawler per frame, is the debug view of the same facts for a host that draws the body itself:
the sim id, the tint index (`vizPalette::tintIndexFor`), flags (`kPoseFlagLocal`, `kPoseFlagSupported`,
`kPoseFlagFrozen`, from the movement state's flags as Unreal's `vizGround` reads them), the root position the host's
presenter placed, the facing, the guard body's up, the machine state and the machine's active attack sequence.
`poseFrameOf(const PresentationInput&)` copies them from the record; the flags are masked to `kPoseFlagMask`, so the
record's ring-out bit never reaches a frame, and the `kPoseFlag*` values are the record's `kPresentationFlag*` values
(asserted). The runtime overload reads only `findDisplayVizState`, `getLastRelayedInput` (without live input) and the
local input's `hasInputComponent` and `buildAimDirection`, never the display snapshot or the visualization input, so a
runtime and an input type with only those members still compile; it builds the facts with an empty clock and returns
their frame. Without a display state, or for `SimCharacterId::None`, it answers `std::nullopt`.

The facing is the rotation about `simFrame::kTurnAxis` that takes `simFrame::kForward` to the horizontal facing. It is
built from a dot and a cross product (the half-angle quaternion, normalised), not from an angle: og-brawler is a sim-trig
root (`tools/lint/sim_trig_lint.ps1`), and the quaternion needs no trigonometry. A facing within
`kOppositeFacingCosineMargin` of straight back is a half turn about the turn axis. The model's own −90° yaw is baked into
`brawlerModel::buildBrawlerModel` (task 34), so a host applies this rotation to the model as it is.

The fields a host's animation reads (the tick counts, the swing sequence, the hit-target count, the velocity, the
intent) are in the record, not in the frame.

## 8. The optimize pair

The header opens `OGSIM_OPTIMIZE_OFF` after its includes and closes `OGSIM_OPTIMIZE_ON` at the end, like the visualization
headers it calls. Unreal's pass compiled unoptimised (the component's file is off to its end, rationale §2 there), and the
pair keeps the moved code the same. The glue does no arithmetic of its own on the drawn values; the arithmetic is in the
visualizations, whose own pairs did not change.
