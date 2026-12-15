<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `PulseStaticData.h` — rationale

`brawlerPulse::StaticDataSet`: Pulse's tuning. This file has no guards document: nothing in the header needs a `⛔` tag.

**Provenance.** og-brawler-feature-separation task X1 (2026-12-15). Pulse is a temporary test feature
(`PulseSimulation-rationale.md`); task X2 removes it.

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. The values

| Member | Value | Read by |
|---|---|---|
| `radius` | 3 m, measured in the horizontal plane | `brawlerPulse::HitDetectionSystem` |
| `cooldownTicks` | 60 ticks (1 s at 60 Hz) | `brawlerPulse::integrate` |
| `reaction` | knockback, 6 m/s, 0.4 s lockout, normal precedence | routing, through each reported event |

Routing turns the reaction into the target's inbound hit; its dwell is the larger of the lockout and the knockback's
travel time (`brawlerMovement::knockbackDwell`).

## 2. Where it lives

The set is a member of `simulatableBrawler::StaticData`, `m_pulse`, beside the radial's and the projectile's sets, and
default-constructed like theirs. The sub-simulation reaches it through `SubSimulation::staticDataOf`; the detection
system reads `staticData.m_pulse`. The members have default initializers, so the set needs no constructor.
