<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: BrawlerHitDetectionSystem.h -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's header, deleted when the two detection systems were listed; named in provenance and history. It must NOT resolve -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-guards.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's guards doc, deleted with it after every entry was re-homed; named where an entry says where it came from. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::System -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system, split into brawlerRadial::HitDetectionSystem and brawlerProjectile::HitDetectionSystem; named in history. It must NOT resolve -->
# `ProjectileHitDetectionSystem.h` — guards

Every prohibition for `brawlerProjectile::HitDetectionSystem`, the og-simulation system that runs the projectile
detection pass over every registered brawler's shots. Each entry has an **opaque, stable id**; in the header a single
line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `ProjectileHitDetectionSystem.h` disagree, the header is authoritative and this file is stale.**
Fix this file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** What the system is, and how it differs from the system it was copied
from, is in `ProjectileHitDetectionSystem-rationale.md`. The pass it calls has its own pair,
`BrawlerProjectileHitDetection-guards.md` and `BrawlerProjectileHitDetection-rationale.md`.

**Provenance.** og-brawler-feature-separation task A10a (2026-12-09) wrote this header as a copy of the projectile half
of `brawlerHitDetection::System` (`BrawlerHitDetectionSystem.h`). Each copied guarded line carried its old entry
here under a new id, verbatim after an R0 check (the note at the end of each entry), and the old entry stayed with
the old line until task A10b (2026-12-09) listed this system, deleted the old one with its docs and retired every
old id: G-01 was `BrawlerHitDetectionSystem-guards.md` G-09, G-02 was G-10, G-03 was G-11, G-04 was G-14. G-05 and G-06 are new: the order and the requirement this system declares to
og-simulation. An entry's bare id names an entry of this file; an id after a file name is that file's.

---

## G-01 — `kRoleAffinity` stays `AllRoles`

**Tag site:** `ProjectileHitDetectionSystem.h`, on `static constexpr SystemRoleAffinity kRoleAffinity`.

**The prohibition.** ⛔ Never `AuthorityOnly`. Clients PREDICT: the machine's recoil into
`GuardFlinch` and a target's `HitFlinch` are predicted from this detector's output on every role,
and a resim replay re-detects through it.

**What breaks if the edit is made.** Clients detect nothing: `SimulationSystemsExecutor` skips an
`AuthorityOnly` system on every non-authority role, silently. Every predicted swing whiffs until a
correction arrives, and a client's replay re-detects nothing either.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-09, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. Its other home is `RadialHitDetectionSystem-guards.md` G-01, the melee system's copy of the same line. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The system is `AllRoles`, and `SimulationSystemsExecutor` still skips an `AuthorityOnly` system on every non-authority role. Corrections: the tag site names this header.

---

## G-02 — Constructed from the SAME adapters the integration layer uses

**Tag site:** `ProjectileHitDetectionSystem.h`, on the `HitDetectionSystem` constructor.

**The prohibition.** The system stores pointers to the body adapter and the query adapter it is
constructed with, and both must be the objects the per-character integrate uses: the body adapter
that holds the guard transform the target's integrate wrote, and the query adapter whose shapes the
guard sub-simulation toggled. ⛔ Never a game-thread reader. The UE composition root's version of this
guard is `UESimulationSession-guards.md` G-01 (OGSimulationUnreal's; `OGBrawlerSimulationManager-guards.md` G-75 until
og-ue-simulationcomponentandmanagersplit task 24a), which names the concrete wrong adapter.

**What breaks if the edit is made.** The detector reads a DIFFERENT view of the target's guard
than the one the target's integrate wrote, which is task 9's read (b) reintroduced.
`HitDetection.ExecutorFiresDetectionWithTheAdaptersItWasConstructedWith` pins the identity on the
LLT side.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-10, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. Its other home is `RadialHitDetectionSystem-guards.md` G-02, the melee system's copy of the same line. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The constructor stores the two pointers as the old one does. A10a's scratch executor builds this system with og-simulation's `systemsFromServices` from the same two adapters the old system's piecewise argument gets; `HitDetectionSystems.TheNewSystemsHoldTheAdaptersTheExecutorWasGiven` pins this one; since A10b the brawler's own executor is built the same way (`BrawlerSessionGame::emplaceSystems`). Corrections: the tag site names this header and its `HitDetectionSystem` constructor.

---

## G-03 — Walk the attackers sorted by id, never in `StorageView` order

**Tag site:** `ProjectileHitDetectionSystem.h`, on `const auto ordered = view.sortedById<SimulatableBrawler>();`.

**The prohibition.** ⛔ Do not iterate the view directly. Its order is unordered-map order,
unspecified and machine-varying (the `SimulationSystemsExecutor` library contract).

**Read 2026-09-23, and why the sort is still required.** Today each attacker writes only its OWN
radial `DerivedState` and the parent transforms of its OWN query volumes. It reads other
characters' guard transforms and shape toggles, which nothing in this walk writes. Its overlap
asks for `bodyAndGuard` hits, and query volumes carry `queryRouting`, so one attacker's volume
placement should not change another's report. On that reading the walk is commutative and the
sort changes no outcome YET. The adapter's filtering is not re-measured here. It
is here because the first cross-attacker effect makes it load-bearing without anyone noticing:
Backlog task 17 moves projectile detection into this walk, including the
projectile-versus-projectile cancel, in which two characters' slots decide each other's fate.

**Re-read 2026-09-24, task 17 landed.** The projectile pass walks the shooters in this sorted
order, but it was built so the order cannot matter: it queries every slot in flight first,
writing nothing another query reads, then cancels a pair if EITHER query saw the other (a union),
then classifies (`BrawlerProjectileHitDetection-rationale.md` ∴D-02). So the sort still decides
no outcome. It stays, because the next cross-attacker effect may not be built that way.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-11, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. Its other home is `RadialHitDetectionSystem-guards.md` G-03, the melee system's copy of the same line. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The view's order is still unspecified, and the projectile pass is still built so that the order cannot matter (`BrawlerProjectileHitDetection-rationale.md` ∴D-02). This system has no melee pass; that is `brawlerRadial::HitDetectionSystem` (`RadialHitDetectionSystem-guards.md` G-03). Corrections: the tag site names this header and its walk, which takes og-simulation's `StorageView::sortedById` (ascending id, the order the old `std::sort` produced) instead of building and sorting `ordered` itself.

---

## G-04 — The projectile pass is handed the step's OWN tick

**Tag site:** `ProjectileHitDetectionSystem.h`, on the `detectProjectileHits(step.getDeltaSeconds(), step.getTick(), ...)`
call after the shooter walk in `preIntegrate`, before the report loop (since og-brawler-feature-separation task A12b).

**The prohibition.** ⛔ Do not pass anything but `step.getTick()`: not `step.getTick() - 1`, not a
tick adjusted by the step kind, not a "last integrated" tick kept anywhere. The pass tests each
shot at its closed-form position on that tick, which is the position this step's `integrate` snaps
it to and ends it at. User ruling 2026-09-24 (task 17): a system must not need to know which tick
ran last, and the reaction lands in this step (`BrawlerProjectileHitDetection-rationale.md` §3).

**What breaks if the edit is made.** With `step.getTick() - 1` the pass tests where the shot was
one tick ago while `integrate` ends it where it is now; on a graduated Skip it tests a tick
`integrate` never visits. Measured by poison (task 17): only
`HitDetection.Projectile.CancelEndsBothShotsOnTheSameTickInBothOrders` fails (12 assertions). ⚠ The
other projectile cases schedule their contact rather than place it, so they cannot see the
position move; this is a weak pin.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-14, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The call still ends `preIntegrate` and passes `step.getTick()`; `detectProjectileHits` is `brawlerProjectile::detectProjectileHits` since A10a (`BrawlerProjectileHitDetection-rationale.md` §7). The poison record is the old system's. A10b deleted A10a's equivalence cases with the old system; `HitDetection.Projectile.CancelEndsBothShotsOnTheSameTickInBothOrders` runs the cancel scene through this system (its `Detection`) and still passes. Corrections: the tag site names this header.

---

## G-05 — Routing fires AFTER this system, and the order stays declared

**Tag site:** `ProjectileHitDetectionSystem.h`, on `using FiresBefore = SystemList<brawlerHitRouting::System>;`.

**The prohibition.** ⛔ Do not delete this declaration, do not drop `brawlerHitRouting::System` from it, and do not
move routing to a `FiresAfter`. Routing's `preIntegrate` reads what this system's pass wrote in the SAME pass:
since og-brawler-feature-separation task A12b the pass ends with `brawlerProjectile::reportHits`, which reports each
shooter's `brawlerProjectileSimulation::DerivedState::detectedThisTick` (routing's branch 3 read it until A12b)
into the shooter's `brawlerAttack::ReportedHits`, and routing applies and clears those reports. Both systems fire in `preIntegrate`, and
`SimulationSystemsExecutor` fires its list left to right. This declaration is what makes og-simulation refuse a list
that names routing first: the executor asserts every declared order, `SYSTEM ORDER:` (og-brawler-feature-separation
task S3).

**What breaks if the edit is made.** A list that fires routing first then compiles. Since A12b routing then applies and clears
every report before this pass writes it, so it applies the PREVIOUS pass's reports, and a report outlives its pass
(`BrawlerHitRoutingSystem-guards.md` G-09); until A12b nothing but this pass reset `detectedThisTick`
(`BrawlerProjectileHitDetection-guards.md` G-01), and routing read the previous pass's outcomes. Either way: every projectile reaction is routed one step after the step whose `integrate` ended the shot, which is
the "reaction lands in this step" ruling G-04 keeps, broken from the other side [derived; not run]. The refusal itself was seen: og-brawler-feature-separation task A10b's arm 1, routing listed between the two detection systems in a scratch `BrawlerComposition::Systems`, stops the build at og-simulation's `SYSTEM ORDER:` assert.

**No order against the other attack's detection system, and that is measured (A10b).** This system declares no order against `brawlerRadial::HitDetectionSystem`, and the brawler's list fires the radial's system first only because it is written in that order. With the two swapped in a scratch `BrawlerComposition::Systems` (og-brawler-feature-separation task A10b, 2026-12-09), the flat and slope goldens, A0's four scenarios (core, radial, projectile, interaction), all 34 golden-trace cases, the Jolt fingerprint and the drift rig's hashes for both anchors were unchanged, so nothing either pass reads is written by the other. Only the call journal differed: the two passes' query calls, interleaved in the other order within a pass, with every call and its result the same. That is the order the journal records, not an outcome. A difference in that set would be an undeclared dependency between the two attacks and would need a ruling and a declared edge, never one declared by a feature on the other. Repeated by og-brawler-feature-separation task A12b (2026-12-09), with each system ending its pass in its report: the same set equal, and the call journal's entries the same multiset on every tick of all six journalled scenes, in another order on 5 flat, 4 slope and 43 interaction ticks.

---

## G-06 — Routing is required, and fires wherever this system fires

**Tag site:** `ProjectileHitDetectionSystem.h`, on `using Requires = SystemList<brawlerHitRouting::System>;`.

**The prohibition.** ⛔ Do not delete this declaration or drop routing from it. This system writes only each
shooter's own `detectedThisTick` and, since og-brawler-feature-separation task A12b, its
`brawlerAttack::ReportedHits`; the shooter's `integrate` ends the shot from the first, but only routing turns a
struck character into a reaction on that character's inbound-hit slice. Routing is also the only reader of
`ReportedHits` and the only code that clears it (A12b, the design's row 48; `BrawlerHitRoutingSystem-guards.md`
G-09): without it the reports only grow. The declaration makes og-simulation refuse
a list without routing (`SYSTEM REQUIRED:`; seen in og-brawler-feature-separation task A10b's arm 2), and refuse one where routing does not fire on every role this system
fires on (og-simulation checks the role, og-brawler-feature-separation task S3). This system is `AllRoles` (G-01)
and so is routing (`brawlerHitRouting::System::kRoleAffinity`). ⛔ Do not narrow routing's roles below this
system's.

**What breaks if the edit is made.** A list that leaves routing out compiles and runs: shots end on contact,
nobody reacts to them, and since A12b every shooter's reports grow by each pass's hits and are never cleared
[derived; not run]. Routing narrowed to `AuthorityOnly` drops every predicted projectile
reaction on clients: G-01's failure, one system later [derived; not run].

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
