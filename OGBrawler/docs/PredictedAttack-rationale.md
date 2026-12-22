<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `PredictedAttack.h` — rationale

Source: `OGBrawler/Presentation/PredictedAttack.h`. The file has no guards document. Tests: og-brawler-tests'
`Presentation/PredictedAttackTest.cpp`.

## 1. What it is for

An attack press reaches the simulation some ticks after the player makes it (`NewestInputActions-rationale.md` §1).
`predictedAttackOf` says which attack that press starts and on which tick, so a presentation can show the attack's first
frame at once and hand over to the simulation when the attack begins. The answer is the record's `predictedAttack`
(`BrawlerPresentationInput-rationale.md` §2): `{swingSequence, startsAtTick}`, or empty when no press is waiting.

It is presentation only. The simulation never reads it.

## 2. Which attack: the simulation's own rule

`attackStartedFromIdleBy(input)` asks the machine's Idle state the same questions in the same order as
`dAttackMachineSimulation` does: `brawlerProjectile::wantsStart`, then `brawlerRadial::wantsStart`, then
`dAttackDirection::classify` for the swing's sequence. It calls those functions; it holds no copy of the rule. The test
steps the real machine from Idle over 800 inputs and compares the sequence it starts with the answer.

* The throw answers `kThrowSequence`. No attack answers `kNoSwingSequence`.
* **Follow-ups are never predicted.** Sequences 2 and 3 start from the Attacking state (a chain), where the simulation is
  already playing an attack, so a presentation follows the simulation there.
* **A prediction can be wrong.** The character can be hit, fall or be stunned before the tick, and the simulation then
  starts nothing or something else. The record always carries the simulation's own state beside the prediction; a
  presentation drops the prediction as soon as the simulation shows another action, and at `startsAtTick` at the latest.

## 3. The local character

`localPredictedAttackOf` looks at the captures the simulation has not taken yet, oldest first, then at the live sample.
The client serves capture C on tick C + d (d is `clientEffectiveInputDelayTicks`), so on display tick T the waiting
captures are T + 1 − d to T, and the live sample becomes capture T + 1, or a later one while steps of an earlier frame are
still running (`BrawlerPresentationInput-rationale.md` §2).

* **A short tap stays visible.** A tap that is released before the simulation takes it is gone from the live sample, but
  its capture is in the ring until its tick is simulated. The same goes for `triggeredActionId`, which the motion matcher
  sets only on the press: the captured input keeps it.
* **The earliest press wins**, because the simulation meets it first.
* **The tick is an estimate** for the live sample (`NewestInputActions-rationale.md` §3). It is worked out again on every
  frame, so a clock that skips or resynchronises corrects it on the next one.
* A tap that starts and ends between two captures is never captured, and the simulation never sees it. The prediction
  lasts only while the live sample holds it.

## 4. A character without live input

`relayedPredictedAttackOf` uses the newest relayed input and its `appliesAtTick`. There is no prediction when:

* the tick is not known yet (before the first scheduled read);
* the display tick has reached it: the simulation has taken the input, and either started the attack or refused it;
* the tick is further ahead than the delay in force plus `kMaxRelayLeadTicks` (2). A relayed input arrives at most its
  own delay before its tick. A sender whose clock steps back leaves an old, higher capture tick as the newest one in the
  arrival ring, for as long as the ring keeps it, and every input it relays then seems to apply far in the future. The
  bound turns that into no prediction. The two extra ticks cover this client's display clock running a little behind.

Only the newest relayed input can be read, so a tap that the next relayed input replaces is gone from the answer. A
presentation that wants to keep it holds the prediction itself until `startsAtTick`.
