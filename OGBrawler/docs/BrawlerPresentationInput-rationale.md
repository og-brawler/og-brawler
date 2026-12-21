<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerPresentationInput.h` — rationale

Source: `OGBrawler/Presentation/BrawlerPresentationInput.h`. The file has no guards document: its one rule (what a swing
is) is a `static_assert`, and the record's ties to the simulation's enums and sentinels are `static_assert`s in
`BrawlerPresentation.h`, the header that fills it. Tests: og-brawler-tests' `Presentation/PresentationInputTest.cpp`.

## 1. What it is

`PresentationInput` is what a presentation needs to know about one character on one displayed frame: simulation facts
only. It holds no animation, no clip and no skeleton; a presentation layer turns these facts into a pose.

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
| `guardUp` | the guard body's up | `dAttackVisualizationUtils::guardBodyUp` |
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
| `newestInputActions` | the newest input's attack buttons, its triggered action and the tick the simulation will take it, `NewestInputActions` | the live buttons, or for a character without live input the newest relayed input (`NewestInputActions-rationale.md`); empty while nothing has been relayed |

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

**The hit-target count** is one byte: the ledger holds `dAttackRadialSimulation::kMaxHitTargetsPerSwing` (3) entries,
asserted to stay at most 255. The simulation clears the ledger when the swing ends (`dAttackRadialSimulation::deactivate`).

**The ground plane** is the authored plane of `Presentation/BrawlerModel.h`: X is `simFrame::kLeft` and Y is
`simFrame::kForward` (`brawlerModel::kAuthoredXToModel`, `kAuthoredYToModel`), so a simulation vector (x, y, z) is the
plane vector (−x, −z). `authoredPlanarOf` makes that map with two dot products. Velocities are scaled by
`brawlerModel::kAuthoredUnitsPerModelUnit` (100, `simFrame::kUeCentimetresPerUnit`) into cm/s. `root`, `facing` and
`guardUp` stay in the simulation's frame, as in `BrawlerPoseFrame`.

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
* **No simulation state was added** for the record: every field is read from state the simulation already keeps.

## 5. Rollback

Every field is a function of the display state, the display clock and the newest input (with the input delays that say
when it applies); `presentationInputOf` remembers nothing between calls. After a correction and its resimulation the
display state of a tick is the state the uncorrected run had, so the fields read from it are too. `facing`, `intent` and
`newestInputActions` follow the newest input, which a correction does not touch. `PresentationInputTest.cpp`'s rollback
case checks this field by field on every resimulated tick.
