<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `AttackChoice.h` — rationale

Source: `OGBrawler/Presentation/AttackChoice.h`. The file has no guards document: the sign, the strict forward cone and
the order of the regions are `static_assert`s, and the port's equality with the simulation's classifier is
og-brawler-tests' `AttackChoice.EqualsTheSimulationsClassifier` (`Presentation/AttackChoiceTest.cpp`).

A presentation can pre-show the swing a press would start now. To do that it needs the simulation's own choice of
swing, in a header that does not include the simulation.

---

## 1. What it is

`swingSequenceFor(aimWorld, moveWorld)` returns 0 (the right swing), 1 (the left swing) or 4 (the overhead, which the
simulation calls the forward swing). It is a port of `dAttackDirection::classify`
(`OGBrawler/Attacks/Radial/DAttackDirectionClassifier.h`), the one definition the attack machine (`RadialMachine.h:72`
and `:145`) and its indicator call. The presentation headers include only the standard library, glm and each other
(`SimTrigAcos-rationale.md` §1), so the rule is copied, not included; the test compares the copy with the classifier
on a grid.

## 2. The rule, line by line against the classifier

The classifier works in the simulation's 3D frame (+Y up, −Z forward, +X right, `SimulationFrame.h:101-105`). The port
works in the authored ground plane (X the character's left at yaw 0, Y forward), which og-brawler maps to the
simulation as X → `simFrame::kLeft` and Y → `simFrame::kForward` (`Presentation/BrawlerModel.h:22-23`): a plane
vector (x, y) is the simulation vector (−x, 0, −y).

| Step | Classifier (`DAttackDirectionClassifier.h`) | Port |
|---|---|---|
| standing still | `:80`, `glm::length(moveDirection) < brawlerAttack::kMoveMagnitudeEpsilon` (0.00001, `Attack/MoveMagnitude.h:8`) gives 4 | `glm::length(moveWorld) < kStandingStillMoveLength` (0.00001) gives 4 |
| normalise | `:83-85`: the move normalised, flattened and normalised again; the aim flattened and normalised | the move normalised twice, the aim once (flattening is a no-op on a ground-plane vector) |
| the angle | `:91-92`, `simTrig::acos(clamp(dot, −1, 1))`, unsigned, [0, π] | `simTrigPort::acos` of the same clamped dot (`SimTrigAcos-rationale.md`) |
| forward cone | `:56`, `:95`: `angle < π/6` gives 4 | `kForwardConeHalfAngleRad` = `glm::pi<float>() / 6.f`, strict |
| backpedal cone | `:59`, `:105`: `angle > π − π/18` gives 4, BEFORE the sign | `kBackpedalConeHalfAngleRad` = `glm::pi<float>() / 18.f`, before the sign |
| the sign | `:109`, `sign(simFrame::turnComponent(cross(aimXY, moveXY))) * angle` | `signOf(turnOf(aimXY, moveXY)) * angle` |
| the side | `:115`, `signedAngle < −π/6` gives 1 (left), else 0 (right) | the same, strict |
| the ids | `:65-67`: forward 4, left 1, right 0 | `kForwardSwingSequence`, `kLeftSwingSequence`, `kRightSwingSequence` |

**The sign.** `simFrame::turnComponent` picks the +Y component unnegated (`kTurnAxis` = +Y, `SimulationFrame.h:105`,
`:209`). The Y component of `cross(a, m)` is `a.z·m.x − a.x·m.z`; with a = (−ax, 0, −ay) and m = (−mx, 0, −my) it is
`ay·mx − ax·my`, which is `turnOf`. The negations cancel in each product, so the value is bit-equal to the classifier's.
A move to the aim's RIGHT has a negative turn and gives the LEFT swing, 1, as the classifier's comment at `:60-63` says.
A `static_assert` pins this with an aim along +Y and a move along −X (the character's right) and +X.

**The order of the regions** (`:99-106`): within 10 degrees of dead-behind the cross product is near zero and its sign
is floating-point noise, so the backpedal region is tested on the unsigned angle before the sign is read. A
`static_assert` pins that both signs give 4 inside the backpedal cone. A second one pins the forward cone's strict
`<` and the classifier's boundary (an angle of exactly 30 degrees with a negative turn is the RIGHT swing, `:111-115`).

**The standing-still length** is the classifier's own gate on the stick, not the movement's walk dead zone. The port
carries the classifier's three thresholds and three ids as its own constants; the test asserts each equal to the
classifier's (`STATIC_REQUIRE`), so a drift fails it.

**Why the move is normalised twice and why the simulation's acos.** Both keep the port bit-equal to the classifier, so
the choice matches at the exact edges. With `std::acos` the port differed from the classifier on 1520 of 51 768 grid
samples, all at an angle of exactly 30 or 170 degrees, where one ulp of the angle decides the region.

## 3. Inputs it does not define

* An aim of (0, 0) has no direction; the classifier would normalise a zero vector. `presentedDirectionsOf` never passes
  one: with no aim it passes the facing's direction (`PresentedDirections-rationale.md` §1).
* The aim's length is ignored, and so is the move's above the standing-still length (`AttackChoiceTest.cpp`).
