<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `HitTargets.h` — rationale

Source: `OGBrawler/Attack/HitTargets.h`. This file has no guards document: nothing in the header carries a `⛔` tag.

**Provenance.** og-brawler-feature-separation task A12a (2026-12-09), the first half of task A12. The design is that
initiative's Revision 3, §5.6 ("Routing: one core system that names no weapon"), in its workspace outside this
repository.

## 1. What it is

`brawlerAttack::HitTargets` finds a character by its root body. A weapon's report function (task A12b) uses it to
reach the target of a hit: the radial reads the target's position, the projectile the target's machine state.

* **Built per pass** from the pass's sorted list of handles, `view.of<SimulatableBrawler>().sortedById()`
  (og-simulation's `SystemView`, ascending id; since og-brawler-feature-separation task P5,
  `view.sortedById<SimulatableBrawler>()` over the `StorageView` until then). It is a class template over the handle
  type, deduced from the list. It holds a reference to that list and nothing else: no map, no lifecycle hook.
* **`findByRootBody(root)`** walks the list and returns a pointer to the first handle whose
  `constant<simulatableBrawler::CharacterBindings>().capsuleBodyId` equals `root`, or null when none does (the
  character's `getCharacterBindings()` until P5). A handle's declaration must list that constant. The search is linear over the
  characters of the pass, one entry per registered character.
* **It hands out a `const` pointer into the caller's list.** A report function reads its target and writes none;
  the list's handles are writable, and the class narrows them. Until P5 it handed out `const SimulatableBrawler*`.

## 2. Held by the compiler

* A temporary list is refused: the constructor from an rvalue list is deleted, so
  `HitTargets(view.of<SimulatableBrawler>().sortedById())` does not compile and the reference cannot dangle. Name the
  list first: `auto sorted = view.of<SimulatableBrawler>().sortedById(); const brawlerAttack::HitTargets targets(sorted);`.
* It cannot be copied or assigned, so it cannot be copied into longer-lived storage; build a new one each pass.

`HitEventOrderTest.cpp` checks both properties with `static_assert`s, and the lookup and the null case at run time.

## 3. Beside the routing system's own map

The routing system keeps its own `m_byRootBodyId`, filled and drained by its two lifecycle hooks, and the radial
detection system keeps its target-id map. A12 leaves both. `HitTargets` answers routing's question (which character
owns this root body) per pass instead of from a map. The two agree whenever the registered characters have distinct
root bodies. When two share one, the map holds the one registered last and `HitTargets` the one with the lowest id.

**Since og-brawler-feature-separation task A12b (2026-12-09).** The two weapons' report functions resolve each target
with `HitTargets`; routing keeps its map (the design's n1, `BrawlerHitRoutingSystem-guards.md` G-10) and resolves
each event's target again through it, so the two answers meet on every event. A12b's probe looked every routed event
up both ways in every brawler and Std `[@og]` case: 1118 events, the same character every time, and no registration
of the 2188 landed on a root body another character held. The roster stamps each character's bindings from its own
movement capsule (`BrawlerRoster::stampCharacterBindings`), so a shipped scene has distinct root bodies.
