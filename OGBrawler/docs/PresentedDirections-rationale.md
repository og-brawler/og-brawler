<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `PresentedDirections.h` — rationale

Source: `OGBrawler/Presentation/PresentedDirections.h`. The file has no guards document: every rule below is tested in
og-brawler-tests' `Presentation/PresentedDirectionsTest.cpp`.

The presented facing and move direction can follow the latest input at once, instead of waiting for the simulation to
take it, while the character is in a state where the simulation obeys that input. In any other state the simulation's
own facing and velocity are shown.

---

## 1. `presentedDirectionsOf`

`presentedDirectionsOf(inputMayDrive, simFacingYawDeg, simPlanarVelocityWorld, intent, walkSpeedCmPerS)` returns
`PresentedDirections {facingYawDeg, moveBody, previewSequence, fromInput}`. It is pure and keeps no state. Which states
the input may drive is the caller's decision, passed as `inputMayDrive`; the walk speed is a parameter too.

**From the input**, when an intent is given and `inputMayDrive` is true:

| Field | Value |
|---|---|
| `facingYawDeg` | the yaw of `aimWorld` (`yawDegOf`), or `simFacingYawDeg` when the aim is (0, 0) (`hasAim`) |
| `moveBody` | `clampedMoveOf(intent)` × `walkSpeedCmPerS`, turned into the presented facing's body frame (`bodyOf`) |
| `previewSequence` | `swingSequenceFor(aim, moveWorld)`, with the aim the presented facing's direction when the aim is (0, 0) |
| `fromInput` | true |

**From the simulation** otherwise (no intent, or `inputMayDrive` false):

| Field | Value |
|---|---|
| `facingYawDeg` | `simFacingYawDeg` |
| `moveBody` | `simPlanarVelocityWorld` turned into the simulation facing's body frame |
| `previewSequence` | `swingSequenceFor(directionOfYaw(simFacingYawDeg), simPlanarVelocityWorld)`: the swing the simulation would pick on a press now. This is how a character without an intent (a remote one before its first relayed input) still shows its preview |
| `fromInput` | false |

* **With `inputMayDrive` false the intent changes nothing**: the result is bit-equal to the result without one
  (`PresentedDirectionsTest.cpp`).
* **The root position stays the simulation's.** The result has no position; the input changes only the facing, the
  move direction and the preview.
* **The preview uses the raw move.** `swingSequenceFor` gates only on its own standing-still length
  (`AttackChoice-rationale.md` §2), so a press with the stick inside any walk dead zone still swings to the side the
  stick points. `moveBody` is the clamped move whatever its length; a caller that wants a dead zone applies it.
* **An aim of (0, 0) and the preview.** Classifying against a zero direction is undefined (the classifier would
  normalise a zero vector). The aim then used is the presented facing's direction, which is the simulation's facing:
  the simulation's aim stays where it last pointed, and the facing follows the aim, so the swing a press would start is
  the one classified against the facing.

**The record overload.** `presentedDirectionsOf(input, inputMayDrive, walkSpeedCmPerS)` takes a `PresentationInput`
(`BrawlerPresentationInput-rationale.md`) and passes `yawDegOf(simFacingWorld)`, `planarVelocityWorld` and `intent`
to the function above.

## 2. The yaw convention

A positive yaw is a turn from forward (+Y) toward +X, in the authored ground plane (`InputIntent-rationale.md` §1).
Hence:

* `yawDegOf(d)` = `degrees(atan2(d.x, d.y))`: an aim along +Y is 0, along +X is +90, along −X is −90, along −Y
  is 180 (−180 for an x of −0). The range is [−180, 180].
* `directionOfYaw(yaw)` = `(sin yaw, cos yaw)`, its inverse.
* `bodyOf(world, yaw)` turns a world vector into the body frame (X the character's left, Y forward):
  `(x cos − y sin, x sin + y cos)`. The body's forward in the world is `(sin, cos)` and its left `(cos, −sin)`, and the
  two components are the dot products with them.
* `PresentedDirectionsTest.cpp` checks all three against an independent rotation: turning the body's forward (and the
  presented `moveBody`) by the yaw about −Z gives the aim (and the world move) back.

These three use the standard library's `atan2`, `sin` and `cos`, not `simTrig`: nothing here feeds the simulation or
must match it bit for bit. (`swingSequenceFor` must, and uses `simTrigPort::acos`, `SimTrigAcos-rationale.md`.)

## 3. What it does not do

* It does not start an attack from a press. The swing starts when the simulation says Attacking; the preview has
  already shown its side.
* It does not move the root. For as long as the input delay lasts, the simulation's position and the presented walk
  may disagree (a walk pose with no travel yet, or a stop pose while still sliding).
* Rollback: the intent is not simulation state, so a correction changes nothing in it.
