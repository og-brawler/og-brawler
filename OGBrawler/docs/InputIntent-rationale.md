<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `InputIntent.h` — rationale

Source: `OGBrawler/Presentation/InputIntent.h`. The file has no guards document: its one rule (what "no aim" is) is a
`static_assert`.

The presentation can show the intended move and attack directions from the latest input at once, instead of waiting
for the simulation to take that input (the server's input delay, several ticks later). `InputIntent` carries that
input to the presentation.

## 1. The struct

`InputIntent` is `{aimWorld, moveWorld}`, two vectors in the authored ground plane: X is the character's left at yaw 0
(`simFrame::kLeft`), Y is forward at yaw 0 (`simFrame::kForward`), as in `BrawlerPresentationInput-rationale.md` §2. A
yaw of +90 turns forward to +X, so an aim along +X is a facing of +90 (`PresentedDirections-rationale.md` §2).

* `aimWorld` is a direction; its length is ignored. **(0, 0) means no aim** (`hasAim`): the presented facing then
  stays the simulation's. Only exactly (0, 0), with either sign of zero, is no aim; any other value is a direction.
  A `static_assert` pins both sides.
* `moveWorld` is the stick or the keys, with a length in [0, 1]. A longer vector is not refused: `clampedMoveOf`
  scales it to length 1, and the presented move uses the clamped vector.
* `presentationInputOf` fills it from the newest input this client has for the character, mapped onto the ground plane
  (`BrawlerPresentation-rationale.md` §7). For the local character that is the live input: the aim from
  `buildAimDirection()` and the move from the visualization input's `moveDirectionWorld`. For any other character it is the
  newest relayed input's `aimDirection` and `moveDirectionWorld`.

## 2. What it is not

* It never reaches the simulation. It is presentation only: the simulation takes the same input later, through its
  own path, and a rollback correction does not touch it (it is not simulation state).
* It is not stored. Nothing keeps the previous intent; the record carries the latest one each frame, so a presentation
  built on it stays a function of (display state, latest intent, display tick).
* It does not say who the character is. A remote character has one from its first relayed input on, so a local character
  is told by `kPresentationFlagLocal`, not by an intent. A character nothing has been relayed for has none, and its
  directions come from the simulation (`PresentedDirections-rationale.md` §1).
