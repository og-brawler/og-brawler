<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `NewestInputActions.h` — rationale

Source: `OGBrawler/Presentation/NewestInputActions.h`. The file has no guards document: its one tie to the motion matcher
is a `static_assert`. Tests: og-brawler-tests' `Presentation/NewestInputActionsTest.cpp`.

## 1. What it is for

A character's simulation takes an input some ticks after the input exists: a relayed input after the delay the server
stamped on it, and the local player's after this client's own input delay. `NewestInputActions`
(`BrawlerPresentationInput-rationale.md` §2) tells a presentation what the newest input asks for and at which tick the
simulation will take it, so that an animation can start before the simulation does and know how long it has to wait.

`newestInputActionsOf(snapshot, entry, relayedInput, localInput)` fills it for one character from the display snapshot and
the character's entry in it. It is presentation only: nothing here is read by the simulation. The two rings it reads are
og-simulation's diagnostic reads (`SimulationInputResolution.h`), as they are for the input-history display.

The buttons do not come through the visualization input. `buildLatestVisualizationInput` pins every discrete field to
neutral (`BrawlerInputCollection-guards.md` G-02), and the overlays keep that input; the record reads the buttons beside it.

## 2. A character without live input

The actions are the newest relayed input's `attackLeft`, `attackRight` and `triggeredActionId`, copied as they are. With
nothing relayed there are none.

**The tick.** A relayed capture C, stamped with the delay dA, is served by the scheduled read on tick C + dA
(`decideScheduledRelayedRead` in `SimulationInputResolution.h`: tick N reads capture N − dA, where dA is the newest
relayed input's stamp). The snapshot carries neither number beside the input, so they come from the two rings:

* C is the highest capture tick in the arrival ring (`newestArrivedCaptureTickOf`), which is the newest relayed input's.
* dA is `simTick − probeTick` of the newest read that formed a probe (`newestScheduledDelayTicksOf`). A read that a
  resimulation served by the authority's reference forms no probe and carries no delay, so it is passed over.

`appliesAtTick` is empty while either is missing: before the character's first scheduled read after an input arrived.
The arrival ring notes nothing until the character has been read once, so a cold start is at most a few ticks without a
tick. When the server changes the delay, the sum uses the old delay until the next read.

A relayed input that arrives late has an `appliesAtTick` at or below the display tick: the simulation is already past it.

## 3. The local character

* The buttons are the input collection's live ones.
* `triggeredActionId` is what the motion matcher answers for the live sample as the next tick's capture: the same call as
  the simulation's (`buildPlayerInput` in `InputMapping/BrawlerInputCollection.h`), over the snapshot's copy of the
  character's captures. The matcher fires on a button's rising edge, so the id is set from the press until the step
  captures the press, and is `kNoTriggeredAction` again while the button is held. A presentation that needs it longer
  keeps it.
* `appliesAtTick` is `displayTick + 1 + clientEffectiveInputDelayTicks`. The live sample becomes the capture of the next
  tick (`nextCaptureTickOf`), and the client's delay line serves capture T − d on tick T.

**It is an estimate.** The next step may run on another tick than the display tick plus one when the prediction clock
skips, stalls or resynchronises, and the client's delay may change before the capture is served. Both move the tick by
the size of that correction. While steps of an earlier frame are still running, they capture older input, and the live
sample becomes the capture of a later tick (`BrawlerPresentationInput-rationale.md` §2).

The live sample is always the newest input, so its tick is always ahead of the display tick, and a tap that has been
released is gone from the record's actions before the simulation takes it. The record's `predictedAttack` still shows it:
it reads the captures that are waiting (`PredictedAttack-rationale.md` §3).

An input type without `getLeftAttack` and `getRightAttack` gives no actions, as one without
`buildLatestVisualizationInput` gives no intent.
