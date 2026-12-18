<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `PulseSimulation.h` — rationale

`brawlerPulse`: Pulse's sub-simulation, its input bit and its attack id. This file has no guards document: nothing in
the header needs a `⛔` tag.

**Provenance.** og-brawler-feature-separation task X1 (2026-12-15). Pulse is a **temporary test feature**: task X2
removes it. It exists to show that a feature can be added end to end with the least code in existing patterns: its own
sub-simulation, input bit, state, detection system and a declared read of movement's `State`, with its hits applied by
the existing routing. Task X1b (2026-12-18) gave it a physics body on the capsule and a real overlap query
(section 6).

⚠ **This file is not the source of truth for any VALUE.** Where it quotes a number, the code and the tests win.

---

## 1. What Pulse does

A character holding the Pulse input (F, or the gamepad's left face button) fires when it is ready. A fire records the
character's position as the pulse's centre and starts a cooldown. On the next tick,
`brawlerPulse::HitDetectionSystem` reports a hit on every other character whose `body` shape a sphere of that radius
around the centre overlaps, and
routing applies Pulse's reaction to each (`PulseHitDetectionSystem-rationale.md`). Holding the input fires again each
time the cooldown ends.

## 2. The state

`brawlerPulse::State` is synced and appended last in `simulatableBrawler::State`, after ring-out's:

| Field | Bytes | Meaning |
|---|---|---|
| `fired` | 1 | `firedTick` and `centre` hold a fire (false until the first one) |
| `firedTick` | 4 | the tick of the last fire |
| `centre` | 12 | the character's movement position at that fire |
| `readyTick` | 4 | the first tick it may fire again; 0 at start, so it is ready |
| `bodyState` | 0 (off the wire) | the emitter body's pose (section 6) |

The serializer packs the fields without padding, so any order gives the same 21 B; the fields are in the order above.
`bodyState` is not in `SerializableFields<State>`, so it adds nothing to the 21 B; a `static_assert` on
`compositeSyncSize` holds the 21 B and says why (section 6).
`PulseWireSize.ThePulseSlicesAndWireSyncSize` pins the 21 B, and `brawlerPulse::wireSyncSize` is what the composite's
size pins add. The composite grows from 325 B to 346 B, and the brawler's state version goes from 15 to 16, because a
whole sub-simulation entered the composite (`SimulatableBrawlerStateVersion-rationale.md`).

`brawlerPulse::DerivedState` holds `firedThisTick`. It is off the wire: `integrate` writes it on every tick (true on a
fire, false otherwise), replayed ticks included. No product code reads it (there is no Pulse draw, by the user's
ruling); the tests do.

## 3. The input

`brawlerPulse::kInputFlagPulse` is bit 1 of `SyncedPlayerInput::flags`; bit 0 is hold-guard's. The view
(`brawlerPulse::PlayerInputView`) reads that bit only. The packer in `BrawlerInputPackaging.h` sets it from
`InputFlagFields::pulse`, naming the constant; that header already includes `SimulatableBrawlerTypes.h`, which includes
this one, so no new include from a core header to a feature header was added. The flags byte already exists, so the
input's wire size does not change.

## 4. The dependencies and the order

The sub-simulation owns its `State` and `DerivedState` and declares one external, movement's `State`, read const: the
centre is `bodyState.position` from it, the field the radial reads for positions. Its entry is last in
`simulatableBrawler::SubSimulations`, after movement's, so the centre is this tick's position. og-simulation's list check
accepts that place.

`IntegrationUtils` carries the tick and, since X1b, the physics adapter (for the snap, section 6), a class template
over the adapter type as the guard's is. The cooldown is an absolute tick (`readyTick`), compared with
`tick >= readyTick`, so a replayed tick gives the same answer.

## 5. The attack id

The brief asked for one id past the end of the projectile's range. The projectile's range is one id,
`kHadoukenSequenceSentinel`, the largest value but one; the id past it is `InvalidAttackSequenceId`, which means no
attack. Pulse takes the id just below the projectile's instead, `kHadoukenSequenceSentinel - 1`. The id only orders
same-target events in routing (`orderForApplication`); no table is indexed by it. `PulseHitDetectionSystem.h` asserts
that the range is disjoint from the radial's and the projectile's and does not hold `InvalidAttackSequenceId`: that
header sees both ranges, and this one would have to include `ProjectileMachine.h` for the projectile's.

## 6. The body (task X1b)

`brawlerPulse::PhysicsDeclaration` declares one body, `PulseEmitter`: a 0.25 m sphere whose one shape is in
`collisionCategory::pulse` and blocks nothing, on a simulated body with gravity off, snapped in the root frame
for rendering. Its one query volume is a sphere of `StaticDataSet::radius` that searches the `body` category with the
`queryRouting` trace category, the radial's. The attachment offset is zero, so the emitter sits at the capsule's
centre. The declaration is last in `SimulatableBrawler`'s physics list, after movement's, and the sub-simulation names it
in its `PhysicsDeclarations`; body creation, capture and the Jolt slot template take it from there, so each slot has one
body more (seven).

**The snap.** `integrate` first sets the emitter's transform to the capsule's translation plus the attachment offset,
with no rotation, and writes that position to `State::bodyState`, as the guard snaps its body. It runs on every tick,
before the fire check, so the pose never depends on input. The sub-simulation runs after movement's, so the capsule it
reads is this tick's.

**Off the wire.** `bodyState` is in `State` (the physics declaration's `bodyStateOf` needs it there) but not in
`SerializableFields<State>`, as the guard's and the projectile's are not: the snap rewrites it on every integrate, a
replayed one included, so a correction never needs to carry it. The pose read between a correction and the next
integrate is one tick stale, as the guard's is. It also could not be synced: og-simulation's `CorrectionStateBuffer`
holds 384 B, the correction is 8 B of header plus the composite, the composite with Pulse's 21 B is 346 B (354 B
encoded), and a synced `PhysicsBodyState` adds 52 B. The `static_assert` on `compositeSyncSize<State>() == 21` keeps
it off the wire.

**The category.** `collisionCategory::pulse` is bit 6 (`CollisionCategoryConstants-rationale.md`). Jolt builds a moving
body's layer from its shape's own category and blocking bits, so no engine table lists it: with no blocking bits, and
no query searching `pulse`, the emitter collides with nothing and no query finds it.
