<!-- SPDX-License-Identifier: MIT -->
# `SimTrigAcos.h` — rationale

Source: `OGBrawler/Presentation/SimTrigAcos.h`. The file has no guards document: its one property, equality with
og-simulation's function, is a test (§2).

The code is a copy of og-simulation's `OGSimulation/SimTrig.h` (`simTrig::detail::signOf`, `xorSign`, `simTrig::asin`
and `simTrig::acos`, `SimTrig.h:30-40` and `:113-133`), itself a port of Jolt Physics' trigonometry; the file keeps
`SimTrig.h`'s own licence and copyright lines (MIT, 2021 Jorrit Rouwe).

---

## 1. Why the copy exists

`swingSequenceFor` (`AttackChoice-rationale.md`) must choose the swing the simulation would choose at every angle,
including the exact 30- and 170-degree edges, where one ulp of the angle decides the region. The simulation's
classifier takes its angle from `simTrig::acos`, a polynomial, not from the standard library's `acos`: with `std::acos`
the port disagreed with the classifier on 1520 of 51 768 grid samples, every one at an edge. The presentation headers
`InputIntent.h`, `AttackChoice.h`, `SimTrigAcos.h`, `PresentedDirections.h` and `BrawlerPresentationInput.h` include
only the standard library, glm and each other (and `SimCharacterId.h`), so that a presentation library that does not
compile the simulation can include them; `SimTrig.h` is og-simulation's, so the two functions are copied instead, into
`brawlerPresentation::simTrigPort`, used only by `AttackChoice.h`.

## 2. What pins it

og-brawler-tests' `AttackChoice.EqualsTheSimulationsClassifier` (`Presentation/AttackChoiceTest.cpp`) compares
`simTrigPort::acos` with `simTrig::acos` bit for bit on 20 001 evenly spaced values in [−1, 1] and on the 4 000 floats
around each of seven anchors (±1, ±0.5, 0 and the cosines of the two cone edges), and `kHalfPi` with
`simTrig::kHalfPi`. The same case then compares the whole classifier on a grid.
