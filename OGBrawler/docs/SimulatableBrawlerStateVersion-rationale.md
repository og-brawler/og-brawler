<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: PLAYTEST_PORTABLE_README.md -- repository-root file (exists), outside every scan root; named inside §3's verbatim copy -->
# The brawler's state version — rationale

Source: `OGBrawler/SimulatableBrawlerTypes.h`, the specialisation of og-simulation's `SimulationStateVersion` for
`simulatableBrawler::State`, written right after the state composite's definition. Its pin is
`DAttack.SimulatableBrawler.StateVersion` in og-brawler-tests' `SimulatableBrawlerTest.cpp`.

**If this file and `SimulatableBrawlerTypes.h` disagree, the header is authoritative and this file is stale.**

**Provenance.** og-brawler-feature-separation task W3 (2026-12-09). Until W3 the version byte of a brawler correction
was og-simulation's own constant in `CorrectionStateBufferCodec.h`, and the history of its numbers 1-15 lived in that
header's comments. W3 moved the declaration to the brawler and copied that history here (§3).

---

## 1. What the brawler declares

- **The brawler declares 16** (15 until og-brawler-feature-separation task X1 appended Pulse, §2). It continues og-simulation's numbering, whose 1-15 are the brawler's history (§3), so
  the next bump is **17**. When task W3 moved the declaration here, it declared 15, the value the brawler's
  corrections already carried, so W3's declaration changed no byte on the wire.
- **Where.** At global namespace scope, right after `using State = SimulationStateComposite<...>;`, closing and
  reopening the `simulatableBrawler` namespace around it. This is og-simulation's rule
  (`SimulationStateVersion-rationale.md` §3): before any use of the state's shape, because a `ShapeFor` met before
  it finds a state that declares nothing and stops the build with its assertion. Every file that can name the brawler's
  state includes this header, so every one of them sees the declaration.
- **What reads it.** `simEnvelope::ShapeFor` gives the brawler's envelope shape a `kStateVersion` equal to it; og-sim-net's
  server writes that byte into every correction, and its client compares a received correction's byte with it (since
  og-brawler-feature-separation task W2).
- **The login token.** Since og-brawler-feature-separation task W4b the Unreal game's login token names this version
  as its last field, `g16` (the token is `r3.b3.e2.ro1.ck2.pl1.g16`; the game reads the field from this declaration,
  never from a literal), so a bump also changes the token's text and two builds with different versions refuse each
  other at the login. Between W3 and W4b the token still read og-simulation's constant (its first field, `c15`), and a
  bump would have changed only the corrections' version byte.

## 2. When to bump it

og-simulation's `SimulationStateVersion-rationale.md` §2 gives the general rule: bump when the state's layout changes,
or when its rules change so that two builds predict differently. In the brawler's history (§3) that has meant:

- **The layout moved.** A field left the middle of the composite and every later offset moved: 3 -> 4 (the radial's
  `hasHitGuard`), 4 -> 5 (the projectile slot's `hitRootBodyId`), 5 -> 6 (the radial's dead `activeRootBodyId`, out of
  the composite's first slice).
- **A whole sub-simulation entered or left the composite.** 2 -> 3, ring-out appended; 15 -> 16, Pulse appended (og-brawler-feature-separation task X1). An append keeps every earlier
  offset, but an older build does not have the sub-simulation at all, and no byte says so (§3, the second block).
- **The same layout, read as other values.** 6 -> 7 (lengths in metres), 7 -> 8 (the right-handed Y-up frame),
  8 -> 9 (the native planar chart): every byte stayed where it was, and a peer of the older version reads it as a
  different number.
- **A rule change makes two peers predict differently from the same input.** 9 -> 10 to 14 -> 15 were all this kind:
  ground-aligned attacks, the exact velocity decomposition, the flat swing frame through the general expression, the
  capsule hit test, the projectile guard rule and the movement's support law v2.

**Growing an existing slice by an append is the one layout change the history declined to bump for**: movement-sim
tasks 11, 27, 50 and 84 appended a field to a slice of a sub-simulation both builds compile in. An append keeps the
offset of every field before it. It does not keep the later slices' offsets when the slice is not the last one: 27 and
84 grew the machine slice, which sits before every later slice. A peer whose state has
another size is refused for its length (og-simulation's `SimulationStateVersion-rationale.md` §2), not misread. Ring-out's
2 -> 3 is why the precedent stops at a slice: an appended sub-simulation is bumped.

One rule change was also left unbumped, as an accepted cost: raising ring-out's spawn table to 8 slots changed what the
slot values 4-7 mean without moving a byte (`BrawlerRingoutSimulation-rationale.md`, "Not on the wire"), so a mixed
pair with five or more characters disagrees about where the 5th+ respawns.

1 -> 2 was not the brawler's: og-simulation's correction payload grew its second header field.

## 3. The history, copied verbatim

Both blocks are copied byte for byte from og-simulation's `CorrectionStateBufferCodec.h`; nothing in them is edited.
og-simulation's originals are deleted by og-brawler-feature-separation task W4b.

### `CorrectionStateBufferCodec.h` lines 81-97 at og-simulation `732de0b`: the wire fence block

```cpp
// ---------------------------------------------------------------------------
// THE WIRE FENCE. kWireFormatVersion is the SINGLE version fence of the input-
// relay increment, bumped 1 -> 2 by T4 because this payload grew the second
// field, and 2 -> 3 by ring-out task 2 because the STATE COMPOSITE gained a
// whole sub-simulation (the full reasoning is at the constant itself, below —
// it is a different KIND of change from T4's and the difference is the point),
// and 3 -> 4 by og-netcode-v2-field-defects task 9 because a field left the
// middle of the state composite and every later offset moved (and again 4 -> 5
// by task 17 and 5 -> 6 by task 27, the same plain case).
// The version BYTE itself is written by og-sim-net's sim envelope beside the
// payload (`corrVersion`; it is transport framing, not payload), and the refusal
// path lives in og-sim-net's client (`SimNetClient::onCorrection`), which compares the
// received byte against this constant symbolically — so a mismatched build still
// fails loudly with no edit at the fence site. The relay ring's own version byte
// (relayedInputRing::kWireFormatVersion) is a NEW property's first format and is
// deliberately NOT part of this fence.
// ---------------------------------------------------------------------------
```

### `CorrectionStateBufferCodec.h` lines 131-220 at og-simulation `732de0b`: the comment above `kWireFormatVersion = 15`

```cpp
	// Wire-format version of the CORRECTION STATE payload. 1 = Stage-1 format
	// (tick + composite); 2 = the input-relay format (tick + appliedCaptureTick +
	// composite); 3 = the input-relay format with a state composite that carries a
	// ring-out sub-simulation; 4 = the same, with a field REMOVED from the middle of
	// the composite (og-netcode-v2-field-defects task 9: the brawler's radial
	// `hasHitGuard`, 1 B, second slice), so every later offset moved; 5 = the same
	// again for og-netcode-v2-field-defects task 17 (the brawler projectile slot's
	// `hitRootBodyId`, 4 B, removed from each of the 3 pool slots, composite
	// 338 -> 326 B); 6 = the same again for og-netcode-v2-field-defects task 27 (the
	// radial's two slices: the dead InitialConditions `activeRootBodyId`, 4 B, removed
	// from the composite's FIRST slice, and a 3 B per-swing hit ledger added to the
	// radial State, the second; composite 326 -> 325 B), so every later offset moved;
	// 7 = the same layout in metres (og-sim-metres-yup flip U: every length on the
	// wire is 1/100 of what a 6 peer reads); 8 = the same again in the right-handed
	// Y-up frame (og-sim-metres-yup flip X: every vector's components are permuted
	// and a pseudovector's negated); 9 = the same layout in the native planar chart
	// (og-sim-metres-yup task 26: planar vectors are (forward, left) and angles turn
	// counter-clockwise about +Y, so the brawler movement's `committedStepDir` is
	// mirrored, (x, y) -> (x, -y), against what an 8 peer reads); 10 = the same layout with
	// ground-aligned attacks (og-ground-aligned-attacks task 10: on sloped ground the brawler's
	// radial and projectile initial conditions follow its ground normal, so a 9 peer predicts
	// different ones for the same input); 11 = the same layout with the exact velocity
	// decomposition (og-ground-aligned-attacks task 30: on ground whose tangent frame is not
	// horizontal across the slope, the brawler movement splits its velocity with an exact
	// dual-basis solve, so a 10 peer predicts a different velocity for the same input); 12 = the
	// same layout with the flat swing frame through the general expression (og-ground-aligned-attacks
	// task 14b: on flat ground the radial initial conditions take the quaternion round trip the
	// slope path takes, so an 11 peer's angle and axis differ by rounding, and on an exact +/-forward
	// aim by the axis's sign); 13 = the same layout with the capsule hit test (og-ground-aligned-attacks
	// task 20: a melee swing hits when its attack band overlaps the target's movement capsule, not only
	// when the capsule centre is inside the band, so a 12 peer and a 13 peer disagree on which swings hit);
	// 14 = the same layout with the projectile guard rule (og-ground-aligned-attacks task 20b: the struck
	// character's guard entry decides a shot even when its body entry is listed first, and every guard
	// measures the shot in its own plane, so a 13 peer and a 14 peer disagree on which shots are blocked);
	// 15 = the same layout with the brawler movement's support law v2 as the default (og-ground-aligned-attacks
	// task 36: the movement takes its ground from the exact face, an edge contact and a centre probe, changes
	// support only on events, writes a knockback once and redirects a velocity into a face along it, so a 14
	// peer and a 15 peer predict different movement for the same input wherever a body stands on a slope, a rim
	// or a crease, or is knocked back).
	// See THE WIRE FENCE above.
	//
	// ⛔ [task 9] 3 -> 4 IS THE PLAIN CASE this fence exists for, not the ring-out
	// one: the LAYOUT moved. A peer on 3 reading a 4 payload decodes every field
	// after the removed byte one byte out of place; no size check can see it.
	// [task 17] 4 -> 5 is the same plain case: the removed field is the last of
	// each slot, but the slots are an array in the middle of the composite, so
	// slots 1 and 2 and every later slice moved. [task 27] 5 -> 6 is the plain case
	// once more: the removed field is inside the composite's first slice.
	//
	// ⛔⛔ [ringout task 2, 2026-09-13] 2 -> 3, AND THE REASON IS NOT THE ONE THIS
	// FENCE USUALLY FIRES FOR. What moved: `simulatableBrawler::State` grew
	// 326 -> 335 B when `brawlerRingout::InitialConditions` (4 B) and
	// `brawlerRingout::State` (5 B) were APPENDED to the composite. An append
	// leaves every preceding field at the byte offset it already had, and that is
	// exactly why movement-sim tasks 11, 27 and 50 each declined this bump when
	// they grew a slice. Ring-out is a DIFFERENT CLASS OF CHANGE and the
	// precedent does not carry:
	//
	//   * Those tasks added FIELDS to sub-simulations BOTH builds compiled in.
	//     Every offset a stale peer knew about stayed put, and the only cost was
	//     bytes it ignored.
	//   * This task appends a WHOLE SUB-SIMULATION that an older build does not
	//     have at all. The payload layout cannot express that difference: the
	//     bytes are self-consistent in both directions and say nothing about
	//     which build has the sub-simulation.
	//
	// ⛔ The direction that matters is NEW client / OLD server. The new client's
	// `readCompositeFromSyncedBuffer` walks 335 bytes out of a payload the old
	// server wrote 326 bytes into; the trailing 9 come from whatever the
	// fixed-capacity kBufferBytes array last held at those offsets. Ring-out
	// state — the dead bit and the absolute respawn tick — is then restored from
	// garbage on EVERY correction, silently. The version byte is the only thing
	// that turns that into the loud, expected build-mismatch refusal instead.
	//
	// ⚠ "That pair is not reachable, one machine builds both halves" is a claim
	// about how this project is BUILT AND SHIPPED, and it is false here:
	// `Source/*.Target.cs` declares three separate targets (Server, Client,
	// Editor), and `PLAYTEST_PORTABLE_README.md` documents three archives cooked
	// INDEPENDENTLY and handed to a host PC with nothing enforcing one revision —
	// its own "Things that will not work" list names build-mixing as a known
	// hazard. `Saved/StagedBuilds/Windows{Server,Client}/` currently holds a
	// stale pair from 2026-07-20. Mixed builds are ordinary practice here, which
	// is why the arrival callback's refusal path already tells the user to "get
	// matching builds from Saved/Archive/".
	//
	// The forward direction (OLD client / NEW server) was benign and stays
	// benign: the append meant every field the old build knew about decoded
	// correctly and 9 trailing bytes were simply never read. It is now fenced too
	// — a loud refusal, not a silent capability gap where a stale client watches
	// characters teleport with no local explanation for the respawn.
```

⚠ **[og-brawler-feature-separation W3, 2026-12-09]** Since W2, og-sim-net writes and compares the version the state
declares (the shape's `kStateVersion`), not og-simulation's constant. So the fence block's "compares the received byte
against this constant" describes the code at the copy. og-simulation's original is deleted by W4b.
