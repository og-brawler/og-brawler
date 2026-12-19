<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `HitRoutingDerivedState.h` — guards

Every prohibition that governs a line of `HitRoutingDerivedState.h`. Each entry has an **opaque, stable id**; in the
header a single line `// ⛔G-nn` sits exactly where the wrong edit would be typed.

**If this file and `HitRoutingDerivedState.h` disagree, the header is authoritative and this file is stale.** Fix this
file; do not soften the header to match it.

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to
[§R, Retired ids](#r-retired-ids) and its number is spent forever.

⛔ **Nothing in this file is a rationale.** What the two slices are, and why they are shaped as they are, is in
`HitRoutingDerivedState-rationale.md`.

The header has **no live guard**. Every prohibition its two slices carry is held by the compiler: the inbound-hit
slice's (rationale §3), and `ReportedHits::events` staying a growable `std::vector` (the `static_assert` under
`ReportedHits`, rationale §6). The prohibitions on how routing uses the slices, the whole-slice reset and the clear,
are `BrawlerHitRoutingSystem-guards.md` G-03 and G-09; the order in which routing applies the events is
`HitEvent-guards.md` G-01.

**Provenance.** og-brawler-feature-separation task G2b (2026-12-18), with the header. The inbound-hit slice's header
had no guards file, and `HitEvent-guards.md`, whose scope named `ReportedHits` until G2b, had no entry for it.

---

## §R — Retired ids

⛔ **Spent forever.** No id has retired from this file yet.
