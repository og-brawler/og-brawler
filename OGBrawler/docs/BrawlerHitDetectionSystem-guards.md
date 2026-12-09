<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerHitDetectionSystem.h` — guards

Every prohibition for the hit detector: the melee pass in this header, and the call into the
projectile pass (task 17), whose own prohibitions are in `BrawlerProjectileHitDetection-guards.md`.
Each entry has an **opaque, stable id**; in the header a single line `// ⛔G-nn` sits exactly
where the wrong edit would be typed.

**If this file and `BrawlerHitDetectionSystem.h` disagree, the header is authoritative and this
file is stale.** Fix this file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time
check, moves to [§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** Why detection is a system, and the provenance of the
code, live in `BrawlerHitDetectionSystem-rationale.md`.

**Re-homed by og-brawler-feature-separation task A10a (2026-12-09):** G-01 to G-06, G-08, G-13, G-15, G-16, G-17, G-19 and G-20, whose statements
og-brawler-feature-separation task A9 moved into `RadialHitDetection.h`, to `RadialHitDetection-guards.md` (G-01 to
G-13; [§R](#r-retired-ids) gives each new id). What this file still guards is the system's own lines in
`BrawlerHitDetectionSystem.h`: G-09, G-10, G-11, G-12, G-14 and G-18. A10a copied those lines and entries into
`RadialHitDetectionSystem-guards.md` and `ProjectileHitDetectionSystem-guards.md`; the entries stay here, with the
old system, until task A10b deletes it.

**Provenance.** The header was written NEW by og-netcode-v2-field-defects task 9 (2026-09-23),
under the comment convention. Its detection body is the old `collisionCheck` of
`DAttackRadialSimulation.h`, moved. That function's comments were in the old prose convention;
the ones that were fences are carried below VERBATIM from og-brawler `b572456` (the commit the
move was made against), marked `<!-- DAttackRadialSimulation.h lines A-B at b572456 -->`. Their
line references to "below" and "above" describe that file, not this one.

---

## G-09 — `kRoleAffinity` stays `AllRoles`

**Tag site:** `BrawlerHitDetectionSystem.h`, on `static constexpr SystemRoleAffinity kRoleAffinity`.

**The prohibition.** ⛔ Never `AuthorityOnly`. Clients PREDICT: the machine's recoil into
`GuardFlinch` and a target's `HitFlinch` are predicted from this detector's output on every role,
and a resim replay re-detects through it.

**What breaks if the edit is made.** Clients detect nothing: `SimulationSystemsExecutor` skips an
`AuthorityOnly` system on every non-authority role, silently. Every predicted swing whiffs until a
correction arrives, and a client's replay re-detects nothing either.

---

## G-10 — Constructed from the SAME adapters the integration layer uses

**Tag site:** `BrawlerHitDetectionSystem.h`, on the `System` constructor.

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

---

## G-11 — Walk the attackers sorted by id, never in `StorageView` order

**Tag site:** `BrawlerHitDetectionSystem.h`, on the `std::sort` over `ordered`.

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

---

## G-12 — Nothing in the walk logs without printing `id=` itself

**Tag site:** `BrawlerHitDetectionSystem.h`, on the `for` loop over `ordered`.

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

---

## G-14 — The projectile pass is handed the step's OWN tick

**Tag site:** `BrawlerHitDetectionSystem.h`, on the `detectProjectileHits(step.getDeltaSeconds(), step.getTick(), ...)`
call at the end of `preIntegrate`.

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

---

## G-18 — The target-id map is keyed by the capsule `BodyId`, and its value is the STORAGE KEY

**Tag site:** `BrawlerHitDetectionSystem.h`, on `m_targetIdByRootBodyId[rootBodyId] = static_cast<SimCharacterId>(id);`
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

---

## §R — Retired ids

### G-01 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-01

**Was:** *The swing gate is the sequence PAIR that `integrate` left, and it returns BEFORE anything asserts*, on the four-condition sequence-pair `return` that opens the slice-level `detectRadialHits`, and the `OG_CHECK` beneath it.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-01, and the tag there now names that doc.
⛔ The number 1 is spent here.

---

### G-02 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-02

**Was:** *The projection onto the swing plane uses the SIGNED axial distance*, on `const float z = glm::dot(d, axis);` in `capsuleOverlapsAttackBand`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-02, and the tag there now names that doc.
⛔ The number 2 is spent here.

---

### G-03 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-03

**Was:** *`glm::abs`, never unqualified `abs`, and the magnitude feeds the half-thickness gate only*, on `const float dZ = glm::max(glm::abs(z) - halfThickness, 0.f);` in `capsuleOverlapsAttackBand`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-03, and the tag there now names that doc.
⛔ The number 3 is spent here.

---

### G-04 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-04

**Was:** *The swing timer is the PRE-advance timer: `attackTimer - deltaSeconds`*, on `const float swingTimer = state.attackTimer - deltaSeconds;`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-04, and the tag there now names that doc.
⛔ The number 4 is spent here.

---

### G-05 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-05

**Was:** *Sign the tangent with the AUTHORED angular velocity, never the captured one*, on `const float authoredAngularVelocity = activeAttackSequence.getAngularVelocity(swingTimer);`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-05, and the tag there now names that doc.
⛔ The number 5 is spent here.

---

### G-06 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-06

**Was:** *A hit on the rotation axis gets the ZERO tangent, never `normalize()`'s NaN*, on the zero-tangent early return inside `swingTangentAt`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-06, and the tag there now names that doc.
⛔ The number 6 is spent here.

---

### G-07 — RETIRED by og-netcode-v2-field-defects task 27 (2026-09-26)

**Was:** "Every accepted hit is recorded TWICE: the per-swing ledger AND the per-tick signal", on the
`registerAttackHit` lambda. The lambda pushed to the radial's derived per-swing ledger and to
`hitsThisTick`.

**Why retired.** Its subject is gone. The derived ledger was deleted, and the per-swing record is the
synced `State::hitTargets`, written by the radial's `integrate`. The lambda now records once. Its
remaining prohibitions moved to new ids with a different subject: **G-17** (the lambda writes the
per-tick signal only; "do not route from the ledger" moved on to `BrawlerHitRoutingSystem-guards.md`
G-04 in task 29), **G-15** (the cap), **G-16** (the dedup key),
and the radial's **G-07** (the ledger's writer). The shipped fence text and the rest of the entry are
kept in `BrawlerHitDetectionSystem-rationale.md` §9. ⛔ The number 7 is spent.

---

### G-08 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-07

**Was:** *The `break` after a guard block is preserved AS-IS*, on the `break;` that follows the guard-block push.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-07, and the tag there now names that doc.
⛔ The number 8 is spent here.

---

### G-13 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-08

**Was:** *The detector clears its own per-tick outputs FIRST, before any return*, on the three clears that open the slice-level `detectRadialHits`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-08, and the tag there now names that doc.
⛔ The number 13 is spent here.

---

### G-15 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-09

**Was:** *The cap reads the SYNCED ledger, and the pass stops at three*, on `if (recordedTargets >= kMaxHitTargetsPerSwing) return;`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-09, and the tag there now names that doc.
⛔ The number 15 is spent here.

---

### G-16 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-10

**Was:** *Dedup is by the peer-stable `SimCharacterId`, and an unresolved root is not a character*, on `if (targetId == SimCharacterId::None || isRecorded(targetId)) continue;` in the report loop.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-10, and the tag there now names that doc.
⛔ The number 16 is spent here.

---

### G-17 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-11

**Was:** *`registerAttackHit` writes the per-tick signal ONLY*, on the `registerAttackHit` lambda.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-11, and the tag there now names that doc.
⛔ The number 17 is spent here.

---

### G-19 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-12

**Was:** *The centre's on-plane direction is projected with the SIGNED axial distance too*, on the centre's signed axial dot in `detectRadialHits`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-12, and the tag there now names that doc.
⛔ The number 19 is spent here.

---

### G-20 — RETIRED (og-brawler-feature-separation task A10a, 2026-12-09): moved to `RadialHitDetection-guards.md` G-13

**Was:** *A centre with no on-plane direction is NOT a hit*, on the zero gate before `glm::normalize` in `detectRadialHits`.

**Why it retired.** Its statement left this header. og-brawler-feature-separation task A9 moved it into
`RadialHitDetection.h` verbatim, with the tag; task A10a gave that header its own docs pair and moved this entry,
verbatim after an R0 check, to `RadialHitDetection-guards.md` G-13, and the tag there now names that doc.
⛔ The number 20 is spent here.
