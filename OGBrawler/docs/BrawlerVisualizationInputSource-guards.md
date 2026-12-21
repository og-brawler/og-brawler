<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerVisualizationInputSource.h` — guards

Every prohibition in `OGBrawler/BrawlerVisualizationInputSource.h`. Each entry has an **opaque, stable id**; in the header
a single line `// ⛔G-nn  docs/BrawlerVisualizationInputSource-guards.md` sits directly above the statement where the
forbidden edit would be typed.

**If this file and the header disagree, the header is authoritative and this file is stale.**

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time check, moves to §R and its number
is spent forever.

⛔ **Nothing in this file is a rationale.** The narrative lives in `BrawlerVisualizationInputSource-rationale.md`.

---

## G-01 — live input is the only condition of the local branch

**Site:** `if (hasLiveLocalInput)` in `selectVisualizationInput`.

**As shipped:**
> there is deliberately NO tier consult here. Muting the echo on a degraded connection tier [...] must not leak into this
> rule

**The prohibition.** Do not add a condition to this `if`: no connection-tier test, no network-role test.

**Consequence.** A local character whose test fails falls through to the relayed input, which a client never has for its own
character, so its input-carrying visualizations disappear instead of following the live input.

---

## G-02 — the relayed input is returned as it is, including empty

**Site:** `return relayedInput;` in `selectVisualizationInput`.

**As shipped:**
> Returned verbatim on the remote path, INCLUDING nullopt (an absent or cold SOURCE means the viz is skipped this frame

**The prohibition.** Do not replace an empty relayed input with a neutral or remembered one (`value_or`, the game's zero
input).

**Consequence.** Empty means that nothing was ever relayed, and the caller then skips the input-carrying visualizations
and falls back to the facing rule. A substitute would draw an aim circle at the neutral pose, and would turn the
character to the neutral input's aim.

---

## §R — Retired ids

None yet.
