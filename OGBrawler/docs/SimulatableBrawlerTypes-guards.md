<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: correctionStateBuffer::kWireFormatVersion -- og-simulation's correction version constant: og-brawler-feature-separation W3 moved the version to the brawler's SimulationStateVersion and W4b deleted the constant; named in G-01's moved text, which is dated. It must NOT resolve -->
# `SimulatableBrawlerTypes.h` — guards

Every prohibition that governs a line of `SimulatableBrawlerTypes.h`. Each entry has an **opaque, stable id**; in the
header a single line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `SimulatableBrawlerTypes.h` disagree, the header is authoritative and this file is stale.** Fix this
file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** The narrative, the provenance and the facts that forbid no particular edit
are in `SimulatableBrawlerTypes-rationale.md`.

**Provenance.** og-brawler-feature-separation task G3 (2026-12-19), with the header's conversion. The census (§C) lists
every prohibition the pre-conversion header stated and where each went.

---

## G-01 — `State`'s list is the wire layout: never insert among its slices; bump the version for any change

**Tag site:** `SimulatableBrawlerTypes.h`, on `using State = SimulationStateComposite<`.

**The prohibition, moved from the header.** Ring-out task 2's two blocks, in their own words; the one change is the
bracketed R0 note on the constant they name.

⛔⛔ [ringout task 2] THE RING-OUT SLICES ARE APPENDED **LAST**, AND THAT IS A WIRE DECISION, NOT A TIDINESS ONE.
Serialization order is this declaration order, and it is INDEPENDENT of `ExecutionOrder` (where ring-out sits BEFORE
movement). Appending leaves every preceding field at the byte offset it already had — the condition movement-sim tasks
11, 27 and 50 each cited when they declined to bump `correctionStateBuffer::kWireFormatVersion` [R0, G3: og-simulation's
constant then; the version is the brawler's `SimulationStateVersion<simulatableBrawler::State>` since
og-brawler-feature-separation W3, and W4b deleted the constant]. Inserting the ring-out slices next to the movement ones
to "match the execution order" would shift the movement slices' offsets and turn an append into a format break for no
gain whatsoever, so the append is still the right shape.

⛔ [ringout task 2, rework] THE BUMP HAPPENED ANYWAY — 2 -> 3. Appending bought a stable layout; it did not buy
compatibility. Tasks 11/27/50 grew slices of sub-simulations BOTH builds compiled in, so a stale peer read every offset
it knew about and ignored the rest. Ring-out appends a sub-simulation an older archived build does not have at all, and
no byte on the wire says so: the reverse pairing (new client, old server) reads 335 bytes out of a 326-byte payload and
restores the dead bit and the respawn tick from buffer residue. Mixed archives are routine here (three
independently-cooked targets), so the version byte is what makes that a loud refusal. The full statement is copied to
§3 of `SimulatableBrawlerStateVersion-rationale.md` — read it before declining the bump at the next append.

**The edits it forbids.**

1. Inserting a slice among the existing ones, for instance the ring-out slices beside the movement ones to match the
   execution order, or any reorder of the list.
2. Changing the list in any way, an append of a whole sub-simulation's slices included, without bumping
   `SimulationStateVersion<simulatableBrawler::State>::value` (`SimulatableBrawlerStateVersion-rationale.md` §2 says
   when a change needs it).

**What breaks if the edit is made.** A peer of the other build reads the payload with its own layout. When the size is
unchanged (a reorder) no length check sees it, and every field after the first moved one decodes from another field's
bytes; when the size differs and the version byte is not bumped, the longer reader restores trailing fields from buffer
residue (ring-out's dead bit and respawn tick, in the case above). The version byte is what turns a mixed pair into a
loud refusal. og-brawler-tests' byte oracle (`CompositeByteOracleTest.cpp`) and the wire-size fences in
`SimulatableBrawlerTest.cpp` see some of these edits; neither sees a missing bump.

**Score (§9.1):** edit 1 is a substitution or addition on the tagged statement (the alias, up to its `;`) → `yes`;
edit 2 is an addition or substitution on the tagged statement, with the bump left untyped → `yes`. Both edits score the
same, so the entry scores `yes` and keeps its tag.

---

## C. Census — every prohibition the pre-conversion header stated

Closed, so nobody reads a missing id as a deletion. "Measured" means G3 compiled the forbidden edit on a shadow copy of
the header (`probe.py`, in the task's workspace folder, with the `OGBrawlerTests` flags).

| # | prohibition (pre-conversion text) | disposition | shape |
|---|---|---|---|
| 1 | the ring-out slices stay appended last; never insert them beside movement's (the wire-order block) | **G-01** | addition / substitution on the tagged statement |
| 2 | read the version doc "before declining the bump at the next append" | **G-01**, edit 2 | addition on the tagged statement |
| 3 | the movement include "is NOT a visibility convenience; do not drop it" | **measured, not a hazard**: the header compiles without it (`no_movement_include`). Rationale §2.3 | deletion |
| 4 | slices with no pinned size: "do not invent one" | a rule for the map's prose, not for code. Rationale §3.1 | — |
| 5 | `DerivedState`'s elements stay off the wire ("the alias above now enforces it", three times) | **compiler-held, measured**: `C7602` (`serializable_in_derived`). Rationale §5.1 | addition |
| 6 | the movement parameters' defaults are "THE AUTHORED LITERALS, NOT A SECOND SET OF NUMBERS" | **test-held**: `StaticDataFieldOracleTest.cpp` pins every default field. Rationale §7 | substitution |
| 7 | the hover gains are not forwarded parameters: "Read the `HoverFrequency` entry … before adding them" | a pointer to a reason, with no consequence a forwarded parameter would cause: the coupled `OG_CHECK` in the movement constructor still runs. Rationale §7 | addition |
| 8 | read `hoverPullDownAccel`'s and `hoverDampingRatio`'s comments before moving or changing the values | the movement docs hold both (∴D-04, ∴D-03); a pointer, not a prohibition. Rationale §8.3 | — |
| 9 | the capsule "MUST equal" the Unreal character's `InitCapsuleSize(42, 96)` | **run-time-held**: `BrawlerJoltBindingUImpl::checkCapsuleContract`; the Unreal side is `OGBrawlerUECharacter-guards.md` G-01. Rationale §8.5 | substitution |
| 10 | ring-out's constants are a member of their own, never appended to the positional movement call | a design fact: the movement constructor has no such parameters, so the edit is not typable as a slip. Rationale §9 | — |
| 11 | `StaticData` is never copied or moved | **compiler-held**: the four operations are deleted. Rationale §11 | — |
| 12 | `m_radial` and `m_projectile` are declared FIRST | **rationale text, no tag** (§9.3, `no (ordering)`): the wrong edit is a reorder of the member list. G3's `static_assert` form was dropped on review; rationale §12.1 says why, so no one retries it | reorder |
| 13 | the read-only views are not written through | **compiler-held**: seven `static_assert`s. Rationale §12.2 | — |
| 14 | `::PhysicsDeclaration` stays qualified ("ambiguous here") | **measured false**: all six compile unqualified (`unqualified_physdecl`). Rationale §13 | — |
| 15 | `SubSimulations` keeps every `Dependencies` and `IntegratesBefore` edge | **compiler-held, measured**: six order changes, each refused by one of og-simulation's two checks. Rationale §14 | reorder |
| 16 | `maxSnapSpeed 4` (m/s), ruling #13's dead-beat velocity clamp, "IS THE ARGUMENT THAT WAS REMOVED HERE" (an absence) | **compiler- and test-held**: `brawlerMovementSimulation::StaticData`'s constructor has no such parameter, so the argument cannot be passed back without adding one there, and the runtime tweakables' refused-name table refuses `MaxSnapSpeed` (`RuntimeTweakablesRefusedNamesTest.cpp`). Text: rationale §8.3 | addition |

**By shape:** 1 tagged (G-01). 4 compiler-held (2 measured by G3). 1 compiler- and test-held (an absence). 1
test-held. 1 run-time-held. 1 rationale text with no tag (an ordering). 1 measured not to be a hazard, 1
measured false. 4 pointers or facts with no forbidden edit.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
