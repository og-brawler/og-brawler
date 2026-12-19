<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: brawlerPtr -- RETIRED by og-brawler-feature-separation task P4a: routing's SimulatableBrawler* over the storage view's characters; the pass walks handles since P4a. Named only in G-11's history and its A12b poison record. It must NOT resolve -->
# `BrawlerHitRoutingSystem.h` — guards

Every prohibition for the hit-routing system that the compiler does not already hold. Each entry
has an **opaque, stable id**. In the header, a single line `// ⛔G-nn` sits exactly where the wrong
edit would be typed.

**If this file and `BrawlerHitRoutingSystem.h` disagree, the header is authoritative and this file
is stale.** Fix this file. Do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time
check, moves to [§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** The law, the pass, the provenance and every
removed comment, verbatim, live in `BrawlerHitRoutingSystem-rationale.md`. "Branch N" in this file
is the numbering that document's §3 defines.

**Provenance.** Converted by og-netcode-v2-field-defects task 29 (2026-09-26) from the header as
committed at og-brawler `967a958` (442 lines, md5 `db7ce95d…`). Quoted fence text is the shipped
bytes of that header, cited as `<!-- pristine lines A-B -->`. The full comment archive is rationale
§A.

**Re-homed by og-brawler-feature-separation task A12b (2026-12-09):** five entries, G-04, G-05, G-06, G-07 and G-08,
each to the guards of the attack report header that has held its statement since task A11, with G-07 split there and
here ([§R](#r-retired-ids)); each entry there names its id here. A12b made routing apply the hit events the attacks
report, so this header names no attack. It added G-09 (the reports are cleared), G-10 (the map stays) and G-11 (the
guard-block flag is written here).

**Edited by og-brawler-feature-separation task P4a (2026-12-12):** routing takes og-simulation's declared shape, so the
tag sites of G-02, G-10 and G-11 quote new lines. No entry is added or retired.

**Not here, because the compiler holds them** (rationale §2): each hook with its declaration and what each declaration
lets it read and write (the four-hook `SimulationSystem` concept until task P4a; since task P7 that name is the declared
shape's concept), detection firing before routing, the inbound slice and the reported-hits slice staying off the wire,
and a member added to `brawlerHitRouting::derivedState::ReportedHits` without a clear (G-09's structured binding names
exactly two).

---

## G-01 — No tick arithmetic: the pass never reads its step

**Tag site:** `BrawlerHitRoutingSystem.h`, on `void preIntegrate(const SimulationTimeStep& /*step*/, …)`,
whose first parameter is unnamed.

**The fence, verbatim:**

<!-- pristine lines 72-78 -->
```
    // [og-netcode-v2-field-defects task 17] No tick arithmetic lives in this system. Task 20
    // Rework (1) kept a per-step-kind tick offset here so branches 3 and 4 could match a
    // projectile slot's endTick against the tick the timeline integrated last; the user ruled
    // that a system must not need to know which tick ran last. Branches 3 and 4 now read the
    // projectile outcome brawlerHitDetection::System produced in this same pass, exactly as
    // branch 5 reads guardBlockedThisTick, so every step kind (Normal, Skip, Stall, HardResync,
    // a resim replay) routes what this pass detected and nothing else.
```

**The prohibition.** ⛔ Do not name the `step` parameter to compute a tick: not the tick integrated
last, not a per-step-kind offset, not a slot's `endTick` compared against anything. User
ruling, og-netcode-v2-field-defects task 17 (2026-09-24): a system must not need to know which tick
ran last. Since og-brawler-feature-separation task A12b the pass applies the events and guard-block flags that the
detection systems reported in this same pass, whatever the step kind; until then it read the detectors' outputs
itself (branches 3 to 5). The detecting half of the same ruling is in the detection systems' own guards.

**What breaks if the edit is made.** The shape the ruling removed needed a different offset for
each step kind and had no answer at all for a HardResync, whose jump the step cannot see
(the rationale of the pass that detects shots, §3). Measured by poison (task 29, the real header swapped in, LLT rebuilt, `[@og]` run, restored): naming the parameter and computing `step.getTick() - 1u` in the body compiles and leaves all 616 cases green. Nothing but this tag stands at the edit.

**Score (§9.1):** substitution on the tagged token (`/*step*/` → `step`) → `yes`. The arithmetic
itself is typed in the body, but it cannot compile until the parameter is named on the tagged
statement (measured, rationale §2). ⚠ Clause C treats a realization's lines as typed at the tag
only when they are contiguous, and these are not. Scored `yes` on the substitution the compiler
forces; the shape is recorded as a finding in rationale §8.

---

## G-02 — Walk the characters sorted by id, never in `StorageView` order

**Tag site:** `BrawlerHitRoutingSystem.h`, on `auto ordered = characters.sortedById();` at the top of `preIntegrate`, where
`characters` is `view.of<SimulatableBrawler>()` (since og-brawler-feature-separation task P4a;
`const auto ordered = view.sortedById<SimulatableBrawler>();` until then, and the `std::sort` over `ordered` until task
A12b).

**The fence, verbatim:**

<!-- pristine lines 144-147 -->
```
            // Deterministic walk order (D4): StorageView iteration order is
            // unspecified; sort by ascending id for cross-machine reproducibility.
            // This sort — not the hash-map iteration — is the authoritative per-
            // tick ordering the routing contract depends on.
```

**The prohibition.** ⛔ Do not walk the characters unordered (`forEach`, or the storage view itself), and do not order
the walk by anything but the storage key. An unordered walk follows unordered-map order, which is unspecified and
machine-varying (the `SimulationSystemsExecutor` library contract); `sortedById()` gives the characters' handles in
ascending storage key (it walks `StorageView::sortedById`). The pass gathers every attacker's
events in this walk, and `brawlerAttack::orderForApplication` keeps the gathered order for events whose keys are equal
(`HitEvent-guards.md` G-01).

**What breaks if the edit is made.** ⚠ Since A12b, nothing today. Routing is not commutative (`resolveHitReaction`
assigns the whole reaction, so the event applied last wins, rationale §6), but the order of application is
`orderForApplication`'s, whose keys include the attacker id: events of two attackers are ordered by the key, and one
attacker's events are gathered together in its report's order whatever the walk. The walk decided the outcome until
A12b, when the pass applied each attacker's hits in walk order: two peers that walked the storage in different orders
resolved a different reaction for the same target on the same tick, a divergence no input explains. The guard stays
so that the gathered order, which the stable sort keeps for equal keys, is the same on every peer: an order key that
stops separating attackers would make it decide again. ⚠ The walk is cross-peer only because the key is: it is the
peer-stable `SimCharacterId` since og-netcode-v2-field-defects task 25 (rationale §5). Measured by poison (task 29,
the real header swapped in, LLT rebuilt, `[@og]` run, restored): deleting the sort compiles and leaves all 616 cases
green; no rig registers two characters in an order the map walks differently from the sorted one.

**Score (§9.1):** substitution of the tagged statement (a walk of `view`, or another order) → `yes`.

---

## G-03 — The reset assigns a value-initialised slice, never field by field

**Tag site:** `BrawlerHitRoutingSystem.h`, on `slice = brawlerHitRouting::derivedState::InboundHit{};`, branch 1.

**The fence, verbatim:**

<!-- pristine lines 157-163 -->
```
            // 1. Reset every character's inbound-signal slice before repopulating
            //    this tick. The routing pass owns the reset/set lifecycle so each
            //    tick's signal is fresh (the machine sim never sees a stale flag).
            //    ⚠ [movement-sim task 27] WHOLE-SLICE, not field-by-field: the slice
            //    now carries the resolved reaction (kind, speed, direction, dwell)
            //    beside the two bools, and a reset that names fields is a reset that
            //    the next field added is silently missing from.
```

**The prohibition.** ⛔ Do not replace the assignment with per-field resets, and do not delete it.
The slice holds three one-shot bools (two since og-attackstatetransition-cleanup task 4) and the resolved reaction beside them (kind, speed, dwell,
direction, and since og-ground-aligned-attacks task 9 the 3-D `hitDirectionWorld`; `HitRoutingDerivedState-rationale.md` §2).
The assignment resets `hitDirectionWorld` too, with no edit here: that is the point of the rule. Routing owns its whole lifecycle, and the
assignment is what makes a field added later reset with the rest.

**What breaks if the edit is made.** A field the reset does not name keeps the value an earlier
pass wrote. A stale bool re-fires its transition on every later tick (a stale
`wasGuardBlockedThisTick` recoils the attacker into `GuardFlinch` again whenever it attacks), and a
stale reaction field is read by the next hit that does not overwrite it. Measured by poison (task 29, the real header swapped in, LLT rebuilt, `[@og]` run, restored): resetting only `wasHitThisTick` and the shooter-side block flag (a field og-attackstatetransition-cleanup task 4 deleted) fails 4 cases: `HitDetection.GuardBlockRoutesThroughTheInboundSlice`, `HitDetection.Behaviour.ReplayAnchoredAtTheEndOfTheBlockTickRecoils`, `HitDetection.Behaviour.ReplayWithoutItsOwnPreIntegrateLosesTheRecoil` and `HitRouting.PerAttackReactionTableIsAuthoritative`.

**Score (§9.1):** substitution on the tagged statement → `yes`; deletion → `yes`.

---

## G-09 — Every reported-hits slice is cleared at the end of this pass

**Tag site:** `BrawlerHitRoutingSystem.h`, on `reportedEvents.clear();` in the last walk of `preIntegrate`, under the
structured binding `auto& [reportedEvents, reportedGuardBlocked]` of the attacker's
`brawlerHitRouting::derivedState::ReportedHits`.

Added by og-brawler-feature-separation task A12b (2026-12-09). It replaces no comment.

**The prohibition.** ⛔ Do not delete the clear or the flag's reset beside it, and do not move them out of this pass
or before the events are applied. Routing is the only reader of the `ReportedHits` slices and the only code that
clears them (each detection system's pre hook declares the slice as a write into this pass's, so no executor that
lists a detection system without routing builds, since og-brawler-feature-separation task P5; each detection
system's `Requires` entry said so until then), so a slice is empty outside the systems'
pre-integrate pass: the detection systems append in it, and this walk empties it. ⛔ Do not replace the two
statements with an assignment of `brawlerHitRouting::derivedState::ReportedHits{}`: `clear()` keeps the vector's
reservation (`HitRoutingDerivedState-rationale.md` §6), and a new value would allocate the reservation again for every
character on every pass.

**What breaks if the edit is made.** Deleted, the events stay in the slice: the next pass appends to them and
applies them again, so one hit is applied on every later tick until the next clear. Measured (A12b's arm 3, on the clear as first written,
`reported.events.clear(); reported.attackerGuardBlocked = false;` replaced by `(void)reported;`, `OGBrawlerTests`
rebuilt, restored byte-identical):
`DAttack.SameTickPrecedence.EveryReportIsEmptyAfterThePass` fails (`CHECK( outcome.reportsEmpty )`, and on the next
pass `CHECK_FALSE( outcome.targetNextPass.wasHitThisTick )`, `!true`), and 6 `HitRouting.*` cases fail, among them
`HitRouting.KnockbackTravelThroughRoutingIsTheClosedForm` and `HitRouting.StunHitFiresOnce`. A member added to the slice is not
this entry's: the structured binding names exactly two, so a third fails to compile at the tag (C3448, measured by
A12b with a scratch member).

**Score (§9.1):** deletion → `yes`; a cut to another place (clause E) → `yes`; substitution of the two tagged
statements → `yes`.

---

## G-10 — The pass resolves a target through its own map; `HitTargets` does not replace it here

**Tag site:** `BrawlerHitRoutingSystem.h`, on `std::unordered_map<uint32_t, unsigned int> m_byRootBodyId;` (the value is
the character's id since og-brawler-feature-separation task P4a, its `SimulatableBrawler*` until then).

Added by og-brawler-feature-separation task A12b (2026-12-09), the design's n1. It replaces no comment.

**The prohibition.** ⛔ Keep the map, its two lifecycle hooks and the lookup of each event's target through it. Do not
replace the lookup with `brawlerAttack::HitTargets`, and do not drop the map because the reports already found the
target. The reports resolve the target with `HitTargets` per pass, which answers the same question from the live
bindings, lowest id first; this map answers it from the registrations, last registered first. A12b keeps both so that
the target an event reaches here is, line for line, the one this pass reached before A12b (rationale §7). Merging the
two is a later, separate change, made with its own measurement.

**What breaks if the edit is made.** Nothing measured today: the two answers differ only when two registered
characters share a root body (`HitTargets-rationale.md` §3). A12b probed it (every routed event looked up both ways,
brawler and Std `[@og]`): 1118 events, the same character every time, and no registration onto a root body another
character held, in 2188 registrations. The edit would change which character a hit reaches on the first scene that
shares a root body, as a side effect of a refactor.

**Score (§9.1):** substitution of the tagged member (the map replaced) → `yes`; deletion → `yes`.

---

## G-11 — The guard-block flag is written here, after the reset, never by a report or a detector

**Tag site:** `BrawlerHitRoutingSystem.h`, on the write
`character.deps.ownedDerived.edit<brawlerHitRouting::derivedState::InboundHit>().wasGuardBlockedThisTick = true;`
in the walk after the events are applied (through the handle's declared slice since og-brawler-feature-separation task
P4a; through `brawlerPtr->editAllState().editDerivedState()` until then).

Added by og-brawler-feature-separation task A12b (2026-12-09). It is the second half of the retired G-07, whose fence
(pristine lines 325-327) and first half moved with branch 5's reading to an attack report's guards (§R).

**The prohibition.** ⛔ Do not delete this write, do not move it before the reset (G-03), and do not move it into a
report function or a detection system. Every report and detection runs earlier in the same pass, before the reset,
so a bit they set on the slice would be wiped before the machine read it. The flag reaches the machine only through
an attacker's `ReportedHits::attackerGuardBlocked` and this write. Keep it after the events are applied, as branch 5
was: `resolveHitReaction` does not write `wasGuardBlockedThisTick`, so its place among the events is not observable
today (rationale §3), and after them it stays so.

**What breaks if the edit is made.** No melee guard block ever recoils the attacker: the machine's `Attacking` case
never sees `wasGuardBlockedThisTick`. Measured by poison (A12b, the write replaced by `(void)brawlerPtr;`,
`OGBrawlerTests` rebuilt, `[@og]` run, restored byte-identical): 17 cases fail (37 assertions), among them
`HitDetection.GuardBlockRoutesThroughTheInboundSlice`, `HitDetection.StunExitTickOutcomeIsIndependentOfIntegrateOrder`
and `HitDedup.GuardBlockEndsTheSwingAndTheTargetIsNotHitLaterInIt`, both byte oracles, four call journals and five
goldens; the Std suite passes.

**Score (§9.1):** moving it into a report or a detector moves the tagged statement to a destination, a cut at the tag
(clause E) → `yes`; deletion → `yes`.

---

## §R — Retired ids

⛔ **Spent forever.** Five ids have retired from this file, all re-homed by og-brawler-feature-separation task A12b
(2026-12-09) with the statements they stand on. Each one's entry, verbatim after an R0 check and with its corrections
listed at its end, is in the guards of the attack report header named on its tag site in A11 and since; that entry
names this file's id. A grep for this file's name and the id finds it.

### G-04 — RETIRED (og-brawler-feature-separation task A12b, 2026-12-09): re-homed with branch 2's loop

**Was:** *Branch 2 routes the per-TICK signal, never the per-SWING ledger*, on the loop over the attacker's per-tick
hits.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A11 moved branch 2 into an
attack report header verbatim, with the tag; task A12b gave that header its own docs pair and moved this entry there,
verbatim after an R0 check, and the tag there now names that doc. ⛔ The number 4 is spent here.

### G-05 — RETIRED (og-brawler-feature-separation task A12b, 2026-12-09): re-homed with branch 2's direction

**Was:** *The knockback direction is the swing tangent WITH the away-from-attacker fallback*, on branch 2's
`resolveHitReaction(…)` call.

**Why it retired.** As G-04: A11 moved the statement, A12b the entry (the call is an event's construction there since
A12b). ⛔ The number 5 is spent here.

### G-06 — RETIRED (og-brawler-feature-separation task A12b, 2026-12-09): re-homed with branch 3's choice

**Was:** *"Already flinching" means `HitFlinch` only*, on `const bool targetFlinching = …;`, branch 3.

**Why it retired.** As G-04: A11 moved the statement, A12b the entry. ⛔ The number 6 is spent here.

### G-07 — RETIRED (og-brawler-feature-separation task A12b, 2026-12-09): split, branch 5's reading re-homed and its write kept as G-11

**Was:** *Branch 5 COPIES the guard block onto the slice; the detector never writes it*, on the write of
`wasGuardBlockedThisTick` inside branch 5.

**Why it retired.** A11 moved branch 5 into an attack report header with the tag. A12b split it: the report reads the
detector and sets its `ReportedHits::attackerGuardBlocked`, and this header writes the slice again. The fence and the
reading half moved to the report's guards; the write is G-11 here, a new id because it is a new statement with a new
site. ⛔ The number 7 is spent here.

### G-08 — RETIRED (og-brawler-feature-separation task A12b, 2026-12-09): re-homed with the 3-D direction

**Was:** *The 3-D direction falls back on the tangent's GROUND-PLANE length, never its 3-D length*, on the fallback
`return` of the melee 3-D direction helper (og-ground-aligned-attacks task 9).

**Why it retired.** As G-04: A11 moved the statement, A12b the entry. ⛔ The number 8 is spent here.
