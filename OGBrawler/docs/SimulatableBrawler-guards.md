<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `SimulatableBrawler.h` — guards

Every prohibition that governs a line of `SimulatableBrawler.h`. Each entry has an **opaque, stable id**; in the header
a single line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `SimulatableBrawler.h` disagree, the header is authoritative and this file is stale.** Fix this file;
do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** The narrative and the provenance are in `SimulatableBrawler-rationale.md`.

**Provenance.** og-brawler-feature-separation task G3 (2026-12-19), with the header's conversion.

---

## G-01 — `firstResimStep` writes nothing: no clear of movement scratch, no adapter write

**Tag site:** `SimulatableBrawler.h`, `SimulatableBrawler::firstResimStep`, after `(void)physicsStep;`. It is an
**absence tag**: the line under it is blank, and that is where the forbidden write would go.

**The prohibition, moved from the header.** Two blocks of the body, verbatim, with the pre-conversion line numbers.
"here" is this member's body.

<!-- header lines 135-144 -->
```cpp
// ⛔ THE CLEAR WAS NEVER THE FIX, on either path, and re-adding one would REGRESS both:
//   * an ADOPTED correction had already zeroed the scratch by whole-struct assignment
//     (`SimulationReconciliation.h`, `editState() = cache.getState(idx)`, over a state
//     `injectCorrectionState` DEFAULT-CONSTRUCTED before `readInto`), so the clear was
//     redundant there;
//   * an AGREEING anchor keeps the client's own prediction —
//     `tryInsertingCorrectState` only overwrites the slot `if (!predictionWasCorrect)` —
//     so the restored data was VALID and the clear DISCARDED a good push-out for a tick.
// Both rows are pinned in `SimulatableBrawlerTest.cpp`
// (`ReplayAfterAdoptionReproducesContactClamp`, `AgreeingAnchorKeepsPushOut`).
```

The two cases are og-brawler-tests' `DAttack.SimulatableBrawler.ReplayAfterAdoptionReproducesContactClamp` and
`DAttack.SimulatableBrawler.AgreeingAnchorKeepsPushOut`.

<!-- header lines 119-124 -->
```cpp
// Resim body correction is applied by the host, not here. The Jolt configuration's
// step driver pushes the restored body states through
// SimulationIntegrationExecutor::pushCorrectedBodyStatesAll before the first replayed
// step (the former Chaos configuration, removed by og-session-runtime tasks 3-6,
// wrote them onto the particles in its first-resim-step hook). Direct adapter writes
// here would bypass that push.
```

⚠ **R0 (G3).** The last sentence is false as written: a write here would not bypass the push, it would precede it.
og-simulation's `SimulationManager::prepareResimulation` calls `firstResimStepAll` (which calls this member) and then
`pushCorrectedBodyStatesAll`, which writes the restored body states over it. The corrected account of who applies the
correction is `SimulatableBrawler-rationale.md` §4.1.

**The edit it forbids.** Adding a write to this body: the retired clear of the movement sub-simulation's scratch, or any
write through the adapter.

**What breaks if the edit is made.** A re-added clear discards a valid push-out on every agreeing anchor, for a tick,
and the agreeing-anchor case fails; on an adopted correction it does nothing, the scratch being zero already. An adapter
write is overwritten by the body push that follows, or, for a body the push does not restore, moves it outside the
restored state.

**Score (§9.1):** addition at an absence tag → `yes` (clause D: one edit, re-adding the retired thing, whatever its
parts).

---

## C. Census — every prohibition the pre-conversion header stated

| # | prohibition (pre-conversion text) | disposition | shape |
|---|---|---|---|
| 1 | "re-adding one would REGRESS both" (the clear in `firstResimStep`) | **G-01** | addition at an absence tag |
| 2 | "Direct adapter writes here would bypass that push" (R0: false as worded; the write would be overwritten) | **G-01** (the same body, the same edit: a write added to it) | addition at an absence tag |
| 3 | `CharacterBindings` "is NOT in `BrawlerMovementSimulation.h` any more" | a fact; the leaf's own docs hold its include rule (`BrawlerCharacterBindings-guards.md`). Rationale §2 | — |
| 4 | `getConstant<T>()` serves only `CharacterBindings` | **compiler-held**: its `static_assert` | — |

**By shape:** 1 tagged (G-01, two parts of one absence entry). 1 compiler-held. 1 fact with no forbidden edit.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
