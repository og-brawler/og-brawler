<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: BrawlerHitDetectionSystem.h -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's header, deleted when the two detection systems were listed; named in provenance and history. It must NOT resolve -->
<!-- lint-external-ref: BrawlerHitDetectionSystem-guards.md -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system's guards doc, deleted with it after every entry was re-homed; named where an entry says where it came from. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::System -- RETIRED by og-brawler-feature-separation task A10b: the old hit detection system, split into brawlerRadial::HitDetectionSystem and brawlerProjectile::HitDetectionSystem; named in history. It must NOT resolve -->
# `RadialHitDetectionSystem.h` — guards

Every prohibition for `brawlerRadial::HitDetectionSystem`, the og-simulation system that runs the melee detection
pass over every registered brawler. Each entry has an **opaque, stable id**; in the header a single line `// ⛔G-nn`
sits exactly where the wrong edit would be typed.

**If this file and `RadialHitDetectionSystem.h` disagree, the header is authoritative and this file is stale.** Fix
this file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** What the system is, and how it differs from the system it was copied
from, is in `RadialHitDetectionSystem-rationale.md`. The detector it calls has its own pair,
`RadialHitDetection-guards.md` and `RadialHitDetection-rationale.md`.

**Provenance.** og-brawler-feature-separation task A10a (2026-12-09) wrote this header as a copy of the melee half of
`brawlerHitDetection::System` (`BrawlerHitDetectionSystem.h`). Each copied guarded line carried its old entry here
under a new id, verbatim after an R0 check (the note at the end of each entry), and the old entry stayed with the
old line until task A10b (2026-12-09) listed this system, deleted the old one with its docs and retired every old
id: G-01 was `BrawlerHitDetectionSystem-guards.md` G-09, G-02 was G-10, G-03 was G-11, G-04 was G-12, G-05 was G-18. G-06 and G-07 are new: the order and the requirement this system
declares to og-simulation. An entry's bare id names an entry of this file; an id after a file name is that file's.

A **Score (§9.1)** line, and §9.1 elsewhere in an entry, cite §9.1 of the comment rule (tools/lint, "What earns a `yes`"), not a section of this file.

---

## G-01 — `kRoleAffinity` stays `AllRoles`

**Tag site:** `RadialHitDetectionSystem.h`, on `static constexpr SystemRoleAffinity kRoleAffinity`.

**The prohibition.** ⛔ Never `AuthorityOnly`. Clients PREDICT: the machine's recoil into
`GuardFlinch` and a target's `HitFlinch` are predicted from this detector's output on every role,
and a resim replay re-detects through it.

**What breaks if the edit is made.** Clients detect nothing: `SimulationSystemsExecutor` skips an
`AuthorityOnly` system on every non-authority role, silently. Every predicted swing whiffs until a
correction arrives, and a client's replay re-detects nothing either.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-09, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. Its other home is `ProjectileHitDetectionSystem-guards.md` G-01, the projectile system's copy of the same line. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The system is `AllRoles`, and `SimulationSystemsExecutor` still skips an `AuthorityOnly` system on every non-authority role. Corrections: the tag site names this header.

---

## G-02 — Constructed from the SAME adapters the integration layer uses

**Tag site:** `RadialHitDetectionSystem.h`, on the `HitDetectionSystem` constructor.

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

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-10, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. Its other home is `ProjectileHitDetectionSystem-guards.md` G-02, the projectile system's copy of the same line. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The constructor stores the two pointers as the old one does. A10a's scratch executor builds this system with og-simulation's `systemsFromServices` from the same two adapters the old system's piecewise argument gets; `HitDetectionSystems.TheNewSystemsHoldTheAdaptersTheExecutorWasGiven` pins this one; since A10b the brawler's own executor is built the same way (`BrawlerSessionGame::emplaceSystems`), and `HitDetection.ExecutorFiresDetectionWithTheAdaptersItWasConstructedWith` pins this system (its `Detection`). Corrections: the tag site names this header and its `HitDetectionSystem` constructor.

---

## G-03 — Walk the attackers sorted by id, never in `StorageView` order

**Tag site:** `RadialHitDetectionSystem.h`, on `const auto ordered = view.sortedById<SimulatableBrawler>();`.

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

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-11, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. Its other home is `ProjectileHitDetectionSystem-guards.md` G-03, the projectile system's copy of the same line. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The view's order is still unspecified. This system has no projectile pass: the 2026-09-24 paragraph's "this walk" is now `brawlerProjectile::HitDetectionSystem`'s (`ProjectileHitDetectionSystem-guards.md` G-03); the melee walk alone is still commutative on the 2026-09-23 reading. Corrections: the tag site names this header and its walk, which takes og-simulation's `StorageView::sortedById` (ascending id, the order the old `std::sort` produced) instead of building and sorting `ordered` itself.

---

## G-04 — Nothing in the walk logs without printing `id=` itself

**Tag site:** `RadialHitDetectionSystem.h`, on `const auto resolveTargetId`, the first statement of the walk over `ordered`.

**The prohibition.** The `id=` / `tick=` prefix on `OGBLOG_G` lines comes from
`simulationLog::IntegrateScope`, which `SimulationIntegrationExecutor::integrateAll` sets around
each character's `integrate` and around nothing else. This walk runs in `firePreIntegrate` (since
task 20; `firePostIntegrate` before it), outside that scope. ⛔ A log line added here must print the character id (and the tick, from
`step`) itself, as the routing system's lines are expected to.

**What breaks if the edit is made.** The line is emitted with no id prefix, and the per-character
greps every PIE capture in this initiative relies on silently lose it.

**Verified 2026-09-23.** The old `collisionCheck` had zero log sites, so the move lost nothing. The
detector has none either, and task 17's projectile pass (`BrawlerProjectileHitDetection.h`) added
none: its `[Projectile.*]` lines stay in the projectile sub-simulation's `integrate`, which prints
them when it ends the slot, inside the scope. ⚠ A line added here should print `step.getTick()` and
say which half it belongs to: the melee pass reads the end state the previous `integrate` left, and
the projectile pass tests each shot at its closed-form position on `step.getTick()` itself.

⚠ **Retired from this entry, 2026-09-24 (task 17; task 20 review N1).** Task 20 Rework (1) put a
per-step-kind table here: how far back routing branches 3 and 4 had to look for a projectile slot's
`endTick` (a per-step-kind offset function in `BrawlerHitRoutingSystem.h`: Normal, Stall and a replay 1, a graduated Skip
2, and a HardResync it could not see). The table was never this guard's subject; the task-20
review found it under the wrong heading. Task 17 removed the lookup itself at the user's ruling
("a system must not need to know which tick ran last"): branches 3 and 4 read the projectile
outcome this detector produces in the same pass, so the table has no subject left and was deleted,
not moved. Its pins were retired or re-homed with it (the routing table case retired, the Skip
cases re-homed onto the detector, a HardResync case added); see `BrawlerHitRoutingTest.cpp` and
`BrawlerProjectileHitDetection-rationale.md` §3. This entry keeps only its own rule, above.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-12, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The tag sits on the `resolveTargetId` lambda, the walk's first statement, here as in the old header; the old entry's "on the `for` loop" was a site description already off by one statement (A10a's R0 finding (a)); A10b retired it with the old entry, and this entry's tag site, the `resolveTargetId` lambda, is the one to read. Neither header, the detector nor the projectile pass has a log site. This system's walk is the melee half only. Corrections: the tag site names this header and the line the tag is on (R0 below).

---

## G-05 — The target-id map is keyed by the capsule `BodyId`, and its value is the STORAGE KEY

**Tag site:** `RadialHitDetectionSystem.h`, on `m_targetIdByRootBodyId[rootBodyId] = static_cast<SimCharacterId>(id);`
in `onCharacterRegistered`.

**The prohibition.** The value is the character's storage key, which is its peer-stable
`SimCharacterId` since task 25. ⛔ Do not store a registration counter, a storage index, a pointer,
or any other number that depends on the order this process registered characters in. Two peers
register in different orders (task 26's two-rig pin reverses it), so such a value would differ
between them and reach the wire through the ledger. The key is the capsule `BodyId`, which is what
the query adapter reports as `rootBodyId` for every shape of the character. Routing's
`m_byRootBodyId` uses the same key.

**What breaks if the edit is made.** `HitDedup.SyncedBytesMatchAcrossPeersWhoseEngineHandlesDiffer`
would go RED, because its peer B registers the target first (derived, not run). The `OG_CHECK` above the tag enforces only
that the key fits in the 1-byte id.

**Score (§9.1):** substitution on the tagged token → `yes`.

**Copied (og-brawler-feature-separation task A10a, 2026-12-09); the old entry retired (og-brawler-feature-separation task A10b, 2026-12-09).** This entry was `BrawlerHitDetectionSystem-guards.md` G-18, which stayed with the old system's line until og-brawler-feature-separation task A10b deleted that line, its header and its docs, and retired the old id. This entry is its home now. A10a copied the line into this header and the entry here verbatim, with only its id and the corrections below changed, after an R0 check of every sentence against the tree. The `OG_CHECK` above the tag is the old one with its message naming this class, and the key and value are as written. Corrections: the tag site names this header.

---

## G-06 — Routing fires AFTER this system, and the order stays declared

**Tag site:** `RadialHitDetectionSystem.h`, on `using FiresBefore = SystemList<brawlerHitRouting::System>;`.

**The prohibition.** ⛔ Do not delete this declaration, do not drop `brawlerHitRouting::System` from it, and do not
move routing to a `FiresAfter`. Routing's `preIntegrate` reads what this system's pass wrote in the SAME pass:
since og-brawler-feature-separation task A12b the pass ends with `brawlerRadial::reportHits`, which reports each attacker's
`hitsThisTick` and `guardBlockedThisTick` (routing's branches 2 and 5 read them until A12b) into the attacker's
`brawlerAttack::ReportedHits`, and routing applies and clears those reports. Both systems fire in
`preIntegrate`, and `SimulationSystemsExecutor` fires its list left to right. This declaration is what makes
og-simulation refuse a list that names routing first: the executor asserts every declared order, `SYSTEM ORDER:`
(og-brawler-feature-separation task S3).

**What breaks if the edit is made.** A list that fires routing first then compiles. Since A12b routing then applies and clears
every report before this pass writes it, so each report waits a whole step, through the `integrate` it was meant
for, and is applied on the next pass: every melee hit and guard block lands one step late, and a report outlives
its pass (`BrawlerHitRoutingSystem-guards.md` G-09) [derived; not run]. Until A12b routing read each attacker's
slices before this pass wrote them, and the radial's `integrate` clears both at its top
(`DAttackRadialSimulation-guards.md` G-04, G-05), so for every character the step integrated they read empty: NO
melee hit and NO guard block is ever routed. That is the failure the old system's order `static_assert` in
`BrawlerComposition.h` named until og-brawler-feature-separation task A10b deleted it (og-netcode-v2-field-defects tasks 9 and 20) [derived; not run].

**No order against the other attack's detection system, and that is measured (A10b).** This system declares no order against `brawlerProjectile::HitDetectionSystem`, and the brawler's list fires the radial's system first only because it is written in that order. With the two swapped in a scratch `BrawlerComposition::Systems` (og-brawler-feature-separation task A10b, 2026-12-09), the flat and slope goldens, A0's four scenarios (core, radial, projectile, interaction), all 34 golden-trace cases, the Jolt fingerprint and the drift rig's hashes for both anchors were unchanged, so nothing either pass reads is written by the other. Only the call journal differed: the two passes' query calls, interleaved in the other order within a pass, with every call and its result the same. That is the order the journal records, not an outcome. A difference in that set would be an undeclared dependency between the two attacks and would need a ruling and a declared edge, never one declared by a feature on the other. Repeated by og-brawler-feature-separation task A12b (2026-12-09), with each system ending its pass in its report: the same set equal, and the call journal's entries the same multiset on every tick of all six journalled scenes, in another order on 5 flat, 4 slope and 43 interaction ticks.

---

## G-07 — Routing is required, and fires wherever this system fires

**Tag site:** `RadialHitDetectionSystem.h`, on `using Requires = SystemList<brawlerHitRouting::System>;`.

**The prohibition.** ⛔ Do not delete this declaration or drop routing from it. This system writes only each
attacker's own `dAttackRadialSimulation::DerivedState` and, since og-brawler-feature-separation task A12b, its
`brawlerAttack::ReportedHits`; routing is what turns those reports into the inbound-hit slices a target and the
attacker read on their next `integrate`. Routing is also the only reader of `ReportedHits` and the only code that
clears it (A12b, the design's row 48; `BrawlerHitRoutingSystem-guards.md` G-09): without it the reports only grow. The declaration makes og-simulation refuse a list
without routing (`SYSTEM REQUIRED:`), and refuse one where routing does not fire on every role this system fires on
(og-simulation checks the role, og-brawler-feature-separation task S3). This system is `AllRoles` (G-01) and so is
routing (`brawlerHitRouting::System::kRoleAffinity`). ⛔ Do not narrow routing's roles below this system's.

**What breaks if the edit is made.** A list that leaves routing out compiles and runs: every pass detects and
nothing is routed, so no swing ever hits or is blocked on that list's peers, and since A12b every attacker's
reports grow by each pass's hits and are never cleared [derived; not run]. Routing narrowed
to `AuthorityOnly` drops every predicted hit on clients: G-01's failure, one system later [derived; not run].

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
