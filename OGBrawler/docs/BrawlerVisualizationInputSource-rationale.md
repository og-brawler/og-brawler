<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerVisualizationInputSource.h` — rationale

Source: `OGBrawler/BrawlerVisualizationInputSource.h`. Guards: `BrawlerVisualizationInputSource-guards.md` (G-01, G-02).
Tests: og-brawler-tests' `Visualization/RenderRateInputEchoTest.cpp` (the rule) and `SimulationInputResolutionTest.cpp`
(the rule over the relay store).

## 1. The rule

`selectVisualizationInput(hasLiveLocalInput, sampleLive, relayedInput)` says which input a character is presented from on
one render frame:

* **A character with live input: the live sample**, `buildLatestVisualizationInput()`, read at the frame's rate. The
  presentation follows the player's hand at display rate instead of stepping with the simulation's tick.
* **Any other character: the newest relayed input**, the one the server published for that player
  (`SimulationInputResolution::getLastRelayedInput`, read through the display snapshot). It changes once per tick at most.
  This client has no live input for another player, and echoing its own onto someone else's character would be wrong.
* **Nothing relayed yet: nothing.** The caller skips what needs an input.

The rule holds for everything a character's input drives in the presentation, not only the overlays: `visualizeBrawler`
takes its visualization input from here, and `presentationInputOf` and `poseFrameOf` take a remote character's facing and
intent from the same relayed input (`BrawlerPresentation-rationale.md` §6). So a remote character turns as its player
turns, before the simulation has taken the input.

`hasLiveLocalInput` asks "is there live input to read", not "what is the network role": the two differ for a character
with live input on an authority, where nothing is relayed (`BrawlerPresentation-rationale.md` §4).

`sampleLive` is a callable so that a remote character makes no live read at all; it is called once, on the local path
only. `RenderRateInputEchoTest.cpp` counts the calls.

## 2. Why it is a function of its own

It needs no engine and no session, so og-brawler-tests checks it directly, and every consumer shares the one definition.

## 3. The input is cosmetic

What the rule selects goes to the presentation only: the visualization functions, which take every simulation-side
parameter by const reference and change only their own visualization state (`VISUALIZATION_DISCIPLINE.md`), and the
presentation's record. It never reaches the simulation, the input bundle or a correction cache. The live sample is not
aligned to a tick, and no authority ever saw it.

## 4. The remote source's history

The remote source was once the correction cache's newest input, sent by the server with its corrections. That channel is
gone, and the relay store is the only source of a remote character's input on a client. The relayed input is also the
newer of the two: a correction carried an input the server had applied, while a relayed one is an input the server is
applying or is about to apply. Both answered nothing until the first input came, so the rule did not change.
