<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerPresentationInput.h` — rationale

Source: `OGBrawler/Presentation/BrawlerPresentationInput.h`. The file has no guards document: its one rule (what a swing
is) is a `static_assert`, and the record's ties to the simulation's enums and sentinels are `static_assert`s in
`BrawlerPresentation.h`, the header that fills it. Tests: og-brawler-tests' `Presentation/PresentationInputTest.cpp`,
for the swing frame and the ground `Presentation/GroundFactsTest.cpp`, and for the move edge `Presentation/MoveEdgeTest.cpp`.

## 1. What it is

`PresentationInput` is what a presentation needs to know about one character on one displayed frame: simulation facts
and the newest input. It holds no animation, no clip and no skeleton; a presentation layer turns these facts into a pose.

`presentationInputOf` (`BrawlerPresentation.h`, `BrawlerPresentation-rationale.md` §7) fills it from the character's
display state, the display clock and the newest input this client has for the character: the live input for a local one,
the newest relayed input for any other. The record lives in its own header so
that it includes only the standard library, glm, `OGBrawler/SimCharacterId.h` and `InputIntent.h`: a presentation
library that does not compile the simulation can include it and read the record.

## 2. The fields

| Field | Value | Read from |
|---|---|---|
| `simId` | the character | the caller |
| `clock` | `{displayTick, stepSeconds}`, a `PresentationClock` | the display snapshot's `clock.predictionTick` and `clock.stepDeltaSeconds` |
| `flags` | `kPresentationFlagLocal`, `…Supported`, `…Frozen`, `…RingedOut` (1, 2, 4, 8) | live local input; the movement state's support bits (not `SupportState::Unsupported`) and its frozen flag; `brawlerRingout::isDead` |
| `root` | the root position the host's presenter placed | the caller |
| `facing` | the presented facing, a rotation about `simFrame::kTurnAxis` | the live aim, else the newest relayed input's aim, else the facing rule (the same rule and code as the pose frame) |
| `guardUp` | the up of the simulation's guard body, the weapon body it blocks with: the ground's normal while the character stands. It is a tilt and not a direction: the guard body's heading is `simFacingWorld`, and the aim is `facing`. An animation tilts the carried weapon by it | `dAttackVisualizationUtils::guardBodyUp` |
| `simFacingWorld` | the simulation's own facing, a unit vector in the authored ground plane | the guard body's forward, flattened (`horizontalFacingOf`) |
| `planarVelocityWorld` | the ground velocity in cm/s, in the authored ground plane | the movement state's `velocity` |
| `machineState` | Attacking, Idle, GuardFlinch or HitFlinch | the attack machine's `m_currentState` |
| `hitReaction` | Stun or Knockback; meaningful only while `machineState` is HitFlinch | the attack machine's `m_hitReaction`, which the machine sets only when a hit lands, so in any other state the field still holds the last hit's reaction (or the default, Stun) |
| `hitTargetCount` | how many characters the current swing has hit, 0 to 3 | the radial state's `hitTargets` ledger, entries other than `SimCharacterId::None` |
| `swingSequence` | the active attack sequence: a swing id, `kThrowSequence` or `kNoSwingSequence` | the attack machine's `m_activeAttackSequence` |
| `ticksInState` | whole ticks since the machine entered its state | the machine's `m_timeInCurrentState` (§3) |
| `swingTicks` | whole ticks the current swing has run | the radial state's `attackTimer` (§3) |
| `respawnAtTick` | the tick a ringed-out character respawns | the ring-out state's `respawnAtTick` |
| `intent` | the newest input's aim and move, `InputIntent` | the live input, or for a character without one the newest relayed input (`InputIntent-rationale.md`); empty while nothing has been relayed |
| `simFacing` | the simulation's own facing, a rotation about `simFrame::kTurnAxis` like `facing` | the guard body's forward, flattened (`simFacingWorld`'s direction as a rotation) |
| `swingFrame` | the frame the current swing turns in, a rotation in the simulation's frame; the identity while `isSwing` is false | the radial's `InitialConditions`: `initialAimAngle` about `initialAimRotationAxis` |
| `groundNormal` | the up of the ground the character stands on, a unit vector; `simFrame::kUp` off walkable ground | the display state's ground sample, `brawlerGround::GroundSample::normal` (`BrawlerGroundFrame-rationale.md` §2) |
| `groundPoint` | a point on that ground, in the same frame as `root` | the movement derived state's `lastProbePoint`; without one, the point 1.06 m below `root` |
| `groundChange` | the last tick on which `groundNormal` changed, with the normal, the root's height and the ground point before it, `GroundChange`; empty while it has not changed since the character was created | the ground sample's `lastChange` (`GroundSampleSubSimulation-rationale.md` §4) |
| `groundChangeBefore` | the change before that one | the ground sample's `changeBeforeLast` |
| `walk` | the simulated walk the character is in, `WalkProgress`; empty while it is not walking | the movement derived state's `walkStart` (`BrawlerMovementSimulation-rationale.md` §12) |
| `predictedAttack` | the attack a waiting press starts and the tick it starts on, `PredictedAttack`; empty when no press waits | the waiting captures and the live input, or the newest relayed input (`PredictedAttack-rationale.md`) |
| `newestInputActions` | the newest input's attack buttons, its triggered action and the tick the simulation will take it, `NewestInputActions` | the live buttons, or for a character without live input the newest relayed input (`NewestInputActions-rationale.md`); empty while nothing has been relayed |
| `moveEdge` | when the newest input's move last started or stopped, and the newest move that was not zero, `MoveEdge`; empty when the inputs this client still has show no start or stop | the live input and the character's captures, or for a character without live input its relayed captures and the ticks they arrived on (`BrawlerPresentation-rationale.md` §7) |

**The machine state** mirrors `DAttackState` value for value; `BrawlerPresentation.h` asserts each value and that the
machine has exactly four states, because `presentationInputOf` copies the state by value.

**The hit reaction** mirrors `HitReactionKind` value for value, asserted the same way.

**The swing sequence** is copied as it is. `kNoSwingSequence` and `kThrowSequence` equal the machine's sentinels
`InvalidAttackSequenceId` and `kHadoukenSequenceSentinel` (asserted). `isSwing` is true only in the Attacking state with
a sequence that is neither sentinel: the throw is not a swing, and a sequence id read in another state is not one either.
A `static_assert` pins those cases.

**The newest input's actions.** `NewestInputActions` is `{attackLeft, attackRight, triggeredActionId, appliesAtTick}`.
`triggeredActionId` is the input's own, and `kNoTriggeredAction` is the motion matcher's `inputSequence::kNoMatch`
(asserted in `NewestInputActions.h`). `appliesAtTick` is on the same clock as `clock.displayTick`: while it is above the
display tick, the simulation has not taken the input yet. It is empty when the tick is not known. The buttons are held
states, not presses: a presentation that starts something on a press compares with the frame before. The record keeps no
previous input.

**The walk.** `WalkProgress` is `{ticks, startMoveWorld, startAimWorld}`. `ticks` is 1 on the first displayed tick of the
walk and counts up by one per tick, so a walk animation that starts on its own first frame reads its phase from it. It is
never taken from the display tick. The walk starts on the tick after the capsule first moved and ends on the tick the
simulation's ground velocity is 0. A character that pushes against a wall does not walk: it keeps a small commanded
velocity, but the capsule does not follow it. `startMoveWorld` (cm/s) and `startAimWorld` are the velocity and the aim
at the start, in the authored ground plane; they stay as they were when the player turns during the walk.

**The move edge.** `MoveEdge` is `{atTick, lastMoveWorld}`. An edge is a change of `intent->moveWorld` from exactly zero to
anything else, or back. A change from one direction to another is not an edge.
* **`atTick` is the display tick on which the record first carried the changed move**, on the clock of
  `clock.displayTick` and never above it. So `clock.displayTick − moveEdge->atTick` is how long the player has been
  moving, or has been still.
* **`lastMoveWorld` is the newest move that was not zero**, in the frame and scale of `intent->moveWorld`. While the player
  moves it is the current move, and it follows every change of direction. After a release it is the direction the player
  last pressed.
* **A stick inside its dead zone is exactly zero.** `dInput::stickRouting::moveDirectionWorld` answers (0, 0, 0) below the
  dead zone and a unit direction above it, for keys and sticks alike. The relay carries the vector as raw floats, so a zero
  stays a zero for every peer.
* **It means the same for every brawler**; only the source of the inputs differs. The history is 64 ticks long, so an edge
  is gone about a second after it happened, unless another replaces it. A press and release between two captures leaves no
  edge once the key is up: no capture holds it.
* **`atTick` can differ from the tick the change was first drawn on:**
  * *A host that takes the input and steps before it draws the same frame*, as the Bevy host does, draws a local change only
    after that frame's steps. The record names the display tick before them, so `atTick` is early by the number of ticks the
    frame stepped. The Unreal host draws before it steps, so there a local change is first drawn on `atTick` itself.
  * *A frame's steps are still running when the frame ends.* The Unreal host waits only for a frame with a single step. The
    next frame then draws a local change on the old display tick, but the running steps captured the input from before it.
    Once they are displayed, `atTick` is the tick of the last of those captures. That is late by up to the number of steps in
    the frame: 2 ticks at 30 frames per second and 3 at 20.
  * *A relayed change arrives before one of the earlier steps of a frame with several.* `atTick` names that step's tick, but
    the frame draws only the last one. So it is early by up to one tick less than the frame stepped: 1 tick with two steps
    and 2 with three. A press and its release that both arrive within one frame's steps are an edge that no frame showed.
  * *The prediction clock skips a tick just as a relayed change arrives.* The skipped tick is named, although it was never
    displayed: early.
  * *A relayed change arrives on a stalled tick.* It is dated by that tick while the tick lasts, and by the next one
    afterwards: late.

**Two facings.** `facing` follows the newest input and `simFacing` is where the simulated character faces. They differ by
the input delay. The record has both so that a presentation can turn at once while the character is free, and follow the
simulation in an attack or a reaction.

**The swing frame** is the rotation the radial simulation turns the swing in: it takes `simFrame::kUp` to the swing plane's
normal and `simFrame::kForward` to the swing's aim in that plane. On level ground it is only a turn about `simFrame::kUp`,
and the identity for a swing aimed at `simFrame::kForward`. It is set when the swing starts and stays the same to its end,
however the player turns and whatever ground the character moves onto. Outside a swing the initial conditions are not a
swing's (before the first swing they have no axis at all), so the record has the identity there.

**The ground** is one plane: `groundNormal` through `groundPoint`. The simulation takes both again on every tick.
* **The point is on the ground, not below the character's centre.** It is where the movement's probe, a capsule swept straight
  down, touched. On a slope of angle θ that is 0.41 m × sin θ uphill of the centre. The probe runs before the character moves,
  so while it moves the point is also one tick of movement old. On a planar slope any point of the plane gives the same
  plane, so neither matters to a reader that asks for the ground's height somewhere.
* **`root` is higher above a slope than above level ground**, because the round end of the capsule rests on it. Straight down,
  the ground is 1.06 m + 0.41 m × (1 / cos θ − 1) below `root`: measured, 106.0 cm on level ground, 106.6 cm at 10°,
  108.6 cm at 20° and 112.3 cm at 30°. On some ticks of those runs the character was up to 0.27 cm lower on a slope.
* **`root` is the caller's.** A host that smooths the root it draws does not move the ground point with it: the plane is where
  the ground is.
* **Off the ground.** When the probe finds nothing, the point is below `root` by the level-ground distance and the normal is up.
  On a face too steep to walk on, the point is on the face and the normal is up.
  `kPresentationFlagSupported` says whether the character stands on anything.
* **The normal and the point jump at an edge.** Where two faces meet, both change on one tick: at the foot of a 30° ramp the
  point moves about 19 cm onto the new face, and the ground straight below `root` moves by about 5 cm. `groundChange` has what
  a presentation needs to ease over that: `clock.displayTick − groundChange->atTick` is how many ticks the new ground has been
  shown, `normalBefore` is the old plane's normal, and `rootHeightBefore` is how far `root` was above the old plane, straight
  down, on the tick before. That height is measured from the root the record carries: when the host's root is above the
  simulated one, the height is larger by the same amount. Without a height in the sample it is the level-ground distance.
  `pointBefore` is a point of the old plane in the world, so a foot can be put on the face it is really over; it is empty after
  a fall or a teleport, when there is no edge between the two grounds. The two changes are the same for a character with live
  input and for one without: both come from the character's own simulated state.

**The hit-target count** is one byte: the ledger holds `dAttackRadialSimulation::kMaxHitTargetsPerSwing` (3) entries,
asserted to stay at most 255. The simulation clears the ledger when the swing ends (`dAttackRadialSimulation::deactivate`).

**The ground plane** is the authored plane of `Presentation/BrawlerModel.h`: X is `simFrame::kLeft` and Y is
`simFrame::kForward` (`brawlerModel::kAuthoredXToModel`, `kAuthoredYToModel`), so a simulation vector (x, y, z) is the
plane vector (−x, −z). `authoredPlanarOf` makes that map with two dot products. Velocities are scaled by
`brawlerModel::kAuthoredUnitsPerModelUnit` (100, `simFrame::kUeCentimetresPerUnit`) into cm/s. `root`, `facing` and
`guardUp` stay in the simulation's frame, as in `BrawlerPoseFrame`, and so do `swingFrame`, `groundNormal` and `groundPoint`.

## 3. The two tick counts

Both are `std::lround(seconds / stepSeconds)`, and 0 when `stepSeconds` is not positive (the pose frame builds the facts
with an empty clock and does not read them). Measured on the radial golden scene (`PresentationInputTest.cpp`):

* On the tick a swing starts, `ticksInState` is 0 and `swingTicks` is 1: the machine enters Attacking and resets its
  state time, and the radial simulation advances its timer in the same tick. So the swing started on tick
  `displayTick + 1 − swingTicks`.
* On a swing's last tick the machine is still Attacking but `swingTicks` is 0: the radial simulation has ended the swing
  and reset its timer. The next tick is Idle, or a chain follow-up starting with `swingTicks` 1.
* A **dual tap** (both attack buttons while the swing timer is under 0.1 s, `brawlerRadial::whileAttacking` in
  `RadialMachine.h`) restarts the swing as sequence 4. In the golden scene the tap comes on the tick after the opening
  starts: `swingTicks` stays 1 on that tick while `ticksInState` goes on to 1. The machine's own clock does not show the restart; only the
  swing timer does. A presentation that counts the swing from `ticksInState` loses it.
* A **chain follow-up** keeps the Attacking state and its `ticksInState`, and starts its own `swingTicks` at 1 after the
  opening's last tick.

## 4. What it leaves out, and why

* **Ticks since a hit landed.** The simulation stores no landing tick, only the swing's hit-target ledger; the record
  carries the ledger's count, so a presentation sees that the current swing has hit, not when.
* **Ticks since a hit was taken.** The machine enters HitFlinch with its state time reset (`DAttackMachineSimulation.h`,
  the HitFlinch transition), so it is `ticksInState` while `machineState` is HitFlinch.
* **The hit direction.** The simulation holds it only in the hit-routing derived state (`InboundHit::hitDirectionWorld`),
  valid on the tick of the hit and not part of the state a correction carries. For a knockback the velocity carries the
  direction.
* **The preview swing** (the swing a press would start now) is derived, not a fact: `presentedDirectionsOf` computes it
  from the record (`PresentedDirections-rationale.md`).
* **The tint** is a presentation choice; the pose frame has it.
* **No simulation state was added** for the record: every field is read from state the simulation already keeps, or from
  derived state (`walk` and `groundPoint` from the movement's, `groundNormal` and the two ground changes from the ground
  sample), which is never sent, never compared and never read by the simulation's state.

## 5. Rollback

Every field is a function of the display state, the display clock and the newest input (with the input delays that say
when it applies); `presentationInputOf` remembers nothing between calls. After a correction and its resimulation the
display state of a tick is the state the uncorrected run had, so the fields read from it are too. `facing`, `intent`,
`newestInputActions`, `predictedAttack` and `moveEdge` follow the inputs, which a correction does not touch. `walk` comes from
derived state, which a correction does not restore: the resimulated ticks work the start out again, and a start later
than the tick being simulated is replaced (`walkStartAfter`), so a walk never counts from a tick that has not happened. A
wrongly predicted stop is the known limit: the walk then counts from the first resimulated tick
(`BrawlerMovementSimulation-rationale.md` §12). `groundChange` and `groundChangeBefore` come from derived state in the same way,
and have the same kind of limit: `GroundSampleSubSimulation-rationale.md` §4 lists the cases.

What the tests check on every resimulated tick:
* **The fields read from the state:** `PresentationInputTest.cpp`'s rollback case, field by field.
* **`walk`:** `WalkStartTest.cpp`'s rollback case, on a scene where the character really walks.
* **`groundNormal` and `groundPoint`:** no rollback case. They come from derived state too, but every tick measures them again
  from the body's position and the level, so a resimulated tick keeps nothing of what they were.
* **`groundChange` and `groundChangeBefore`:** `GroundChangeTest.cpp`'s three rollback cases, one for each row of that list.
* **`moveEdge`:** `MoveEdgeTest.cpp` takes the inputs of the last eleven ticks again, as a resimulation does, and compares the
  field on the same display tick.
* **`facing`, `intent`, `newestInputActions` and `predictedAttack`:** no rollback case. The first one passes no input and no
  predicted attack, so these fields are empty or fixed on both sides of its comparison.
