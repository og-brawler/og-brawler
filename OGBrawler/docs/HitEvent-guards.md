<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `HitEvent.h` — guards

Every prohibition for `brawlerAttack::HitEvent` and the order of application. Each entry has an **opaque, stable
id**; in the header a single line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `HitEvent.h` disagree, the header is authoritative and this file is stale.** Fix this file; do not
soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** What the pieces are, and why the order has its keys, is in
`HitEvent-rationale.md`.

**Provenance.** og-brawler-feature-separation task A12a (2026-12-09). G-01 is new. Until task G2b (2026-12-18) this
file's scope also named `ReportedHits`, which never had an entry here; it is routing's since, and the compiler
holds its one prohibition (`HitRoutingDerivedState-guards.md`).

A **Score (§9.1)** line cites §9.1 of the comment rule (tools/lint, "What earns a `yes`"), not a section of this file.

---

## G-01 — The order of application is the same-tick precedence: its keys and its stability stay

**Tag site:** `HitEvent.h`, on the `std::stable_sort(...)` call in `orderForApplication`.

**The prohibition.** ⛔ Do not drop, reorder or reverse a key of the comparison (`sameTickPrecedence`'s underlying
value, then the attacker id, then `attackId`, each ascending), and do not replace `std::stable_sort` with `std::sort`.
This call decides which reaction a target takes when several land on it in one tick: the routing system applies the
events in this order and the last one applied wins. It is sensitive on purpose. It reproduces today's outcome
(`HitEvent-rationale.md` §3) without ruling on the rule, which `BrawlerHitRoutingSystem-rationale.md` §6 records as
observed and awaiting a user ruling. A change to the rule is a user decision, made on the reaction rows' precedence or
on this order, never as a side effect of tidying the comparison.

**What breaks if the edit is made.** Routing applies events through this function since task A12b: the precedence
key dropped makes a swing whose attacker id is higher than the shooter's replace a same-tick projectile's `Overriding`
reaction, so a target hit by both takes the swing's reaction instead of the projectile's; the attacker key reversed makes the lower
attacker id's swing win; `std::sort` lets one shooter's two slots on one target swap, so the target can take the
other slot's direction. Each changes a byte of the inbound-hit slice on a tick with two hits on one target, and through
it the goldens. Today `HitEventOrderTest.cpp` fails: the precedence key removed fails
`HitEventOrder.PrecedenceIsTheFirstKey` (seen, A12a). Seen by A12b on the shipped rows: the call removed from routing
(events applied as gathered) fails `DAttack.SameTickPrecedence.ASwingAndAShotOnOneTickTakeTheShot` and its
swapped-order pin, and so do the projectile's two rows at `Normal`.

**Score (§9.1):** substitution of the tagged token (`std::stable_sort`) and edits of the comparison, which is a lambda
inside the tagged statement (clause B) → `yes`.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
