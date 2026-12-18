#pragma once
// SPDX-License-Identifier: BUSL-1.1

#include "OGSimulation/OGTypes.h"
// Canonical home for the brawler composite simulation: type aggregates
// (State, DerivedState, AllState, PlayerInput, StaticData, PhysicsBodies) plus the
// list of its sub-simulations, SubSimulations, in the order they run.
//
// SimulatableBrawler::integrate runs that list through og-simulation's validating loop.

#include <type_traits>
#include <utility>
#include <vector>
#include "glm/vec3.hpp"
#include "OGSimulation/SimulationFrame.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSequence.h"
#include "OGBrawler/Attacks/Radial/DAttackCircle.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSimulation.h"
#include "OGBrawler/Attacks/Radial/RadialStaticData.h"
#include "OGBrawler/Guard/DAttackGuardSimulation.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
// Phase 2 / Task 15 (2026-06-24): projectile sub-sim RE-WIRED into the brawler
// composite. The transport changes it was blocked on (og-netcode-v1-impl Stage 1/2,
// 60 Hz + split watermark-trimmed buffers) landed 2026-06-22, and the T13 closed-form
// projectile State redesign shrank the per-character wire footprint (115 B vs 196 B).
// FSimulationStateSyncBuffer::kBufferBytes (deleted by og-input-latency task P5-9; og-sim's
// CorrectionStateBuffer::kBufferBytes now) was bumped to 384 (T14) to fit the re-wired composite (~304 B).
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h"
#include "OGBrawler/Attacks/Projectile/ProjectileStaticData.h"
// [hit-resolution T2] Inbound-hit signal carried on the composite DerivedState. Off-wire
// (no SerializableFields specialization), so including it here adds no bytes to the State
// composite — see current_state.md §D1.
#include "OGBrawler/Attack/BrawlerInboundHit.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attack/HitReaction.h"
// [Task 35, re-pointed at movement-sim task 62] THE MOVEMENT SUB-SIM HEADER. Task 35 added this
// include for `CharacterBindings`; since movement-sim task 11 it has been LOAD-BEARING for a
// different reason — the composite owns `m_movementStaticData` and the movement
// State/InitialConditions slices below. It is NOT a visibility convenience; do not drop it.
// ⚠ [movement-sim task 62] Two things task 35's wording said about this include are no longer
// true. It is not a "minimal header" (that described the skeleton; it is 1600+ lines now), and
// it is no longer where `CharacterBindings` is DEFINED — that type moved to the leaf
// `OGBrawler/BrawlerCharacterBindings.h` so the machine sub-sim could have it without an include
// cycle. Downstream consumers of SimulatableBrawlerTypes.h still see
// `simulatableBrawler::CharacterBindings` transitively, because the movement header includes
// that leaf — which is what the UNFILED, PARKED T34 migration (a bindings field on every
// sub-sim's RuntimeBindings) would want; see the FUTURE note in the leaf header for where that
// task actually lives.
// ⚠ [movement-sim task 64] The namespace read `brawlerMovementSimulation` until task 64 put it
// back to `simulatableBrawler`. Neither the include nor the transitive visibility changed.
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
// [ringout task 2, 2026-09-13] THE RING-OUT SUB-SIM. Load-bearing for the same reason the
// movement include is: the composite owns the ring-out State/InitialConditions/DerivedState
// slices below and its `Dependencies` entry in `ExecutionOrder`. Ring-out itself includes the
// movement header (it reads that State and writes that InitialConditions), so this include
// adds no new external dependency to this file beyond the one already above it.
#include "OGBrawler/BrawlerRingoutSimulation.h"
// [og-brawler-feature-separation P3] THE GROUND SAMPLE'S SUB-SIM: it owns the GroundSample slice of
// DerivedState below and is the first entry of SubSimulations.
#include "OGBrawler/Movement/GroundSampleSubSimulation.h"
#include "OGBrawler/BrawlerSyncedPlayerInput.h"
#include "OGSimulation/SubSimulationList.h"
#include "OGSimulation/SimulationStateVersion.h"
#include "OGSimulation/SimulationComposite.h"
#include "OGSimulation/PhysicsDeclaration.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace simulatableBrawler
{
// Serialization wire order. Sizes are the ones the fences PIN (the core's in `SimulatableBrawlerTest.cpp`,
// `DAttack.SimulatableBrawler.WireFootprint`; each attack's in its own test folder); the composite
// total is 325 B. Slices with no figure are not individually pinned — do not invent one.
//   radialIC -> radialState -> guardState (0 B) -> guardIC (0 B)
//   -> machineState -> projectileIC -> projectileState
//   -> movementIC (16 B) -> movementState (61 B)
//   -> ringoutIC (4 B) -> ringoutState (5 B)
// ⚠ [movement-sim task 17] `movementIC` read "(0 bytes)" until here. Stale since task 11 put
// the teleport seed on the wire — the SAME defect as the former input-order comment below,
// found by this task's widened sweep rather than by the routed list, which named only that one.
// (projectile slices appended last per Task 15; machine writes projectileIC, projectile
//  consumes it — see ExecutionOrder below.)
//
// ⚠ [ringout task 2, 2026-09-13] THE "321 B" FOUR LINES ABOVE IS STALE AND WAS ALREADY STALE
// BEFORE THIS TASK. The fence measures **335 B** now. 321 -> 326 was `[movement-sim task 27]`
// appending `m_hitReaction` + `m_flinchDuration` to the machine slice (uncommitted in this
// tree when ring-out arrived, which is why the number above never moved with it);
// 326 -> 335 is this task's two ring-out slices. The fence in `SimulatableBrawlerTest.cpp` is
// the authority for the total — this comment is a map of the ORDER, and that is what it
// should be read for.
// ⚠ [og-brawler-feature-separation W3, 2026-12-09] The total above now reads the fence's figure,
// 325 B (the correction payload is 333 B with its 8 B header); 321, 326 and 335 in this note are
// the figures of their dates.
//
// ⛔⛔ [ringout task 2] THE RING-OUT SLICES ARE APPENDED **LAST**, AND THAT IS A WIRE DECISION,
// NOT A TIDINESS ONE. Serialization order is this declaration order, and it is INDEPENDENT of
// `ExecutionOrder` below (where ring-out sits BEFORE movement). Appending leaves every
// preceding field at the byte offset it already had — the condition movement-sim tasks 11, 27
// and 50 each cited when they declined to bump `correctionStateBuffer::kWireFormatVersion`.
// Inserting the ring-out slices next to the movement ones to "match the execution order" would
// shift the movement slices' offsets and turn an append into a format break for no gain
// whatsoever, so the append is still the right shape.
//
// ⛔ [ringout task 2, rework] THE BUMP HAPPENED ANYWAY — 2 -> 3. Appending bought a stable
// layout; it did not buy compatibility. Tasks 11/27/50 grew slices of sub-simulations BOTH
// builds compiled in, so a stale peer read every offset it knew about and ignored the rest.
// Ring-out appends a sub-simulation an older archived build does not have at all, and no byte
// on the wire says so: the reverse pairing (new client, old server) reads 335 bytes out of a
// 326-byte payload and restores the dead bit and the respawn tick from buffer residue. Mixed
// archives are routine here (three independently-cooked targets), so the version byte is what
// makes that a loud refusal. The full statement is copied to §3 of
// `docs/SimulatableBrawlerStateVersion-rationale.md` — read it before declining the bump at the
// next append.
using State = SimulationStateComposite<
    dAttackRadialSimulation::InitialConditions,
    dAttackRadialSimulation::State,
    dAttackGuardSimulation::State,
    dAttackGuardSimulation::InitialConditions,
    dAttackMachineSimulation::State,
    brawlerProjectileSimulation::InitialConditions,
    brawlerProjectileSimulation::State,
    brawlerMovementSimulation::InitialConditions,
    brawlerMovementSimulation::State,
    // [ringout task 2, 2026-09-13] +9 B, composite 326 -> 335. Both slices ride the wire so a
    // death and its respawn REPLAY IDENTICALLY under resim: `spawnSlot` (4 B) is the
    // authority's assignment, restored by a correction rather than recomputed per peer;
    // `flags` + `respawnAtTick` (5 B) are the dead bit and the absolute respawn tick, which a
    // correction must restore or a client resumes a countdown it no longer knows the end of.
    // `brawlerRingout::DerivedState` (`diedThisTick`) is deliberately NOT here — an edge that
    // arrives on a correction is an edge that can be scored twice.
    brawlerRingout::InitialConditions,
    brawlerRingout::State
>;

} // namespace simulatableBrawler

// docs/SimulatableBrawlerStateVersion-rationale.md
template <>
struct SimulationStateVersion<simulatableBrawler::State>
{
    static constexpr std::uint8_t value = 15;
};

namespace simulatableBrawler
{

// OFF-WIRE per-tick scratch, accessed by TYPE: derivedState.get<T>() / .edit<T>(), exactly
// as State is.
using DerivedState = SimulationDerivedComposite<
    dAttackRadialSimulation::DerivedState,
    dAttackGuardSimulation::DerivedState,
    brawlerProjectileSimulation::DerivedState,
    // [movement-sim T1] Empty at the skeleton. Movement's Dependencies lists this slot in
    // OwnedDerived, as the guard, the projectile, the radial and ring-out list theirs.
    brawlerMovementSimulation::DerivedState,
    // [hit-resolution T2] Per-tick inbound-hit signal, and the one element below that is
    // NOT a sub-simulation's own scratch. Reset + populated by brawlerHitRouting::System::
    // preIntegrate; read in the SAME tick by the machine sim's integrate3 (and the movement
    // sub-sim) to drive the HitFlinch transition [og-netcode-v2-field-defects task 20].
    // [og-brawler-feature-separation P4b] Routing's pre hook owns it, in its PreIntegrate's OwnedDerived (P4a);
    // the machine and movement read it through their ExternalDerived, as const, so an executor over
    // brawlers must list routing. Until P4b both took it as a plain by-ref parameter (see D7, and follow-on F3).
    // [og-brawler-feature-separation A12b] No longer the ONE such element: the reported-hits slice
    // at the end of this list is the second.
    // Off-wire (see D1) — no SerializableFields entry, and the alias above now enforces it.
    brawlerInboundHit::DerivedState,
    // [ringout task 2, 2026-09-13] `diedThisTick` — the single-tick death EDGE the
    // authority-side score system consumes (task 4). Off-wire by construction: ring-out's
    // `integrate` clears it unconditionally at the top of every step, including every
    // REPLAYED step of a resim, so it can neither arrive on a correction nor survive a tick
    // it was not recomputed on. That is what makes it safe to score from.
    brawlerRingout::DerivedState,
    // [og-brawler-feature-separation A12b] Per-tick reported hits: the attacker's hit events of
    // this tick and its guard-blocked flag. The second element that is NOT a sub-simulation's own
    // scratch. Each attack's detection system appends its events in preIntegrate; in the SAME pass
    // brawlerHitRouting::System::preIntegrate applies them and clears every slice, so it is empty
    // outside that pass. No integrate reads it. Routing's pre hook owns it, in the OwnedDerived of
    // brawlerHitRouting::System::PreIntegrateDependencies [og-brawler-feature-separation P4a, worded by P7; until P4a
    // in no Dependencies]. Off-wire (see D1), held by the alias above.
    brawlerAttack::ReportedHits,
    // [og-brawler-feature-separation P3] The per-tick ground sample, APPENDED. Owned by the ground
    // sub-simulation (brawlerGround::SubSimulation, the first entry of SubSimulations below), which
    // writes it from the start-of-tick movement State; the machine and the guard read it through
    // their ExternalDerived. Until P3 it was computed in SimulatableBrawler::integrate and held in
    // the tick context. Off-wire (see D1), held by the alias above.
    brawlerGround::GroundSample
>;

class AllState
{
public:
    AllState() = default;

    const State& getState() const { return m_state; }
    State& editState() { return m_state; }

    const DerivedState& getDerivedState() const { return m_derivedState; }
    DerivedState& editDerivedState() { return m_derivedState; }

private:
    State m_state;
    DerivedState m_derivedState;
};

using PlayerInput = SyncedPlayerInput;

// THE NEUTRAL INPUT.
inline PlayerInput getZeroPlayerInput() { return PlayerInput::zero(); }

class StaticData
{
public:
    // ⭐⭐ THE FIVE MOVEMENT PARAMETERS ARE PARAMETERS, AND THEY ARE DEFAULTED —
    // [movement-sim task 16, 2026-09-08]. The movement sub-sim's other constants are authored
    // below; the ring-out's at their declarations in `brawlerRingout::StaticData`; the radial
    // and projectile attacks' in `RadialStaticData.h` and `ProjectileStaticData.h`, owned here by
    // `m_radial` and `m_projectile` [og-brawler-feature-separation A7, A8].
    //
    // ⛔ THE DEFAULTS ARE THE AUTHORED LITERALS, NOT A SECOND SET OF NUMBERS. Each one is the
    // exact value this constructor passed before task 16, so a default-constructed
    // `StaticData` — which is what every LLT rig and every test peer builds — is BYTE-FOR-BYTE
    // the object it was, and the whole test tree stays a measurement of the shipped constants
    // rather than of a parameter list. The ONE caller that passes anything is
    // `AOGBrawlerSimulationManager::m_staticData`, fed by `readMovementStaticDataCVars()`.
    //
    // ⚠ WHY THESE FIVE AND NOT THE OTHERS. Four are the cvars ruling #3 made a ONE-TIME read
    // (`OGBrawler.MovementModel`, `.MoveSpeed`, `.StepPeriodTicks`, `.StepSpeed`); the fifth is
    // gravity, which is not a taste knob but a value that MUST AGREE WITH THE ENGINE'S — see
    // the `checkf` in `AOGBrawlerSimulationManager::BeginPlay`. The hover gains are deliberately
    // NOT here: their valid region is two-dimensional and is checked, coupled, in
    // `brawlerMovementSimulation::StaticData`'s constructor. Read the `HoverFrequency` entry in
    // `DAttackMachineSimulationRuntimeTweakables.cpp`'s refused-name table before adding them.
    explicit StaticData(
        brawlerMovementSimulation::MovementModel movementModel
            = brawlerMovementSimulation::MovementModel::ContinuousAccelBrake,
        float    movementMaxWalkSpeed    = 1.f,
        uint32_t movementStepPeriodTicks = 20u,
        float    movementStepSpeed       = 1.f,
        float    movementGravity         = -9.8f)
        : m_radial()
        , m_projectile()
        , m_attackCircle(m_radial.m_attackCircle)
        , m_attackSequences(m_radial.m_attackSequences)
        , m_hitReactions(m_radial.m_hitReactions)
        , m_projectileHitReaction(m_projectile.m_projectileHitReaction)
        , m_projectileHitOnFlinchReaction(m_projectile.m_projectileHitOnFlinchReaction)
        , m_attackSimulationStaticData(m_radial.m_attackSimulationStaticData)
        , m_projectileStaticData(m_projectile.m_projectileStaticData)
        // [movement-sim task 11] THE MOVEMENT SUB-SIM'S AUTHORED CONSTANTS, and the ONLY
        // place any of them is spelled. In particular this is the ONE walk-speed literal in
        // the tree (R-P1): 1 m/s, now the DEFAULT of `movementMaxWalkSpeed` above.
        // ⭐ [movement-sim task 16, 2026-09-08] FIVE OF THEM ARE NOW FORWARDED PARAMETERS —
        // model, walk speed, step period, step speed, gravity. The sim-side walk-speed global
        // and its named-pipe `MoveSpeed` case are DELETED; `OGBrawler.MoveSpeed` survives as a
        // console variable that is read ONCE, at this object's construction (ruling #3), and
        // the named-pipe spelling is now refused loudly rather than ignored.
        //
        // Argument order is architecture §3.2's, grouped by concern (lengths in metres):
        //   model
        //   ContinuousAccelBrake  maxWalkSpeed 1, acceleration 20.48, braking 20
        //   Cadence               stepPeriodTicks 20 (= 1/3 s at 60 Hz), stepSpeed 1
        //   attachment            maxSlopeAngleDeg 45 (cosMaxSlope is derived in the ctor)
        //   gravity law           gravity -9.8 m/s^2 AUTHORED (the body's own enableGravity
        //                         is FALSE — ruling #16 a), terminalFallSpeed 20 m/s
        //   hover geometry        rideHeight 0.1, snapDistance 0.4
        //     ⭐ RULING #13, closed 2026-09-06 ON MEASUREMENT (task 9 q3: a 0.4 m drop at the
        //     exact edge of probe range — clearance hit 0.5 == rideHeight + snapDistance —
        //     was still detected and caught in 6 ticks). These SUPERSEDE the revision-6 text's
        //     20 / 150 (centimetres), and BOTH STAND under ruling #28.
        //   hover servo           hoverFrequency 46 rad/s, hoverDampingRatio 0.62,
        //                         hoverMaxAccel 300 m/s^2,
        //                         hoverPullDownAccel 0 m/s^2
        //     ⭐⭐ RULING #29, 2026-09-07 (movement-sim task 57). The servo is ONE-SIDED: at or
        //     below ride height it is task 56's full spring-damper; ABOVE ride height it is a
        //     bounded spring pull and nothing else, capped at hoverPullDownAccel. At the shipped
        //     0 that means gravity and nothing else -- SUPPORTED MEANS HELD UP, NEVER PULLED
        //     DOWN, which is what the user asked for after walking off a ledge under task 56.
        //     ⚠ 0 IS PROVISIONAL, LIKE omega AND zeta: it is a FEEL knob, and the user decides in
        //     PIE whether a step-down at gravity speed (0.4 m in ~17 ticks) is right or whether
        //     it wants the 9.8 that makes it ~12. Read hoverPullDownAccel's comment in
        //     BrawlerMovementSimulation.h before moving it.
        //     ⚠ terminalFallSpeed 20 IS ALSO STILL OPEN under #29: with the launch gone, a fall
        //     now needs ~1.75 s to reach it instead of ~0.5 s, and the user is considering
        //     30-40 m/s (games commonly cap there). Not this task's to change.
        //     ⭐⭐ RULING #28, 2026-09-07 (movement-sim task 56). ONE vertical law: gravity on
        //     every tick, a spring-damper servo added while `Supported`. `k = omega^2` and
        //     `c = 2*zeta*omega` are DERIVED in the movement StaticData's constructor.
        //     ⛔ `maxSnapSpeed 4` (m/s) — ruling #13's dead-beat VELOCITY clamp — IS THE ARGUMENT
        //     THAT WAS REMOVED HERE. Its measured value was 4 (task 54 read the clamp at
        //     399.94 cm/s); the rev-6 text's 1.5 was superseded by #13 and is not a second
        //     number. There is no dead-beat assignment left for a velocity clamp to bound.
        //     ⚠ omega AND zeta ARE PROVISIONAL FEEL DEFAULTS, NOT MEASURED ONES. The LAW is
        //     ruled; the numbers are the user's to set in PIE, and step 0's
        //     `[Warning][Movement.hover]` line prints them with the discrete critical zeta
        //     beside them so a tuning session can see which side of the ringing threshold it
        //     is on. zeta 0.62 is the DISCRETE critical damping ratio at omega 46
        //     (`1 - omega*dt/2` = 0.6167), chosen by the user 2026-09-07 after the shipped
        //     zeta 1 was MEASURED to ring; read `hoverDampingRatio`'s comment in
        //     BrawlerMovementSimulation.h before changing either value.
        //   knockback             launchDecel 40 — the LAW, and the only knockback constant
        //                         left here. ⚠ [movement-sim task 27] `knockbackSpeed` MOVED OUT
        //                         of this call into `m_hitReactions` above: it is per attack now.
        //                         Travel distance is the closed form spec.knockbackSpeed²/(2·a),
        //                         which at the authored 20 is 20²/80 = 5 m.
        //   dash                  dashSpeed 8, dashTicks 12 (0.2 s), dashCancelTick 8
        //   capsule               0.42 / 0.96 — MUST equal OGBrawlerUECharacter.cpp's
        //                         InitCapsuleSize(42, 96) in UE centimetres; the adopt-root factory checkf's agreement
        //                         rather than resizing the authored capsule.
        , m_movementStaticData(/*model=*/               movementModel,
                               /*maxWalkSpeed=*/        movementMaxWalkSpeed,
                               /*acceleration=*/        20.48f,
                               /*brakingDeceleration=*/ 20.f,
                               /*stepPeriodTicks=*/     movementStepPeriodTicks,
                               /*stepSpeed=*/           movementStepSpeed,
                               /*maxSlopeAngleDeg=*/    45.f,
                               /*gravity=*/             movementGravity,
                               /*terminalFallSpeed=*/   20.f,
                               /*rideHeight=*/          0.1f,
                               /*snapDistance=*/        0.4f,
                               /*hoverFrequency=*/      46.f,
                               /*hoverDampingRatio=*/   0.62f,
                               /*hoverMaxAccel=*/       300.f,
                               /*hoverPullDownAccel=*/  0.f,
                               /*launchDecel=*/         40.f,
                               /*dashSpeed=*/           8.f,
                               /*dashTicks=*/           12u,
                               /*dashCancelTick=*/      8u,
                               /*capsuleRadius=*/       0.42f,
                               /*capsuleHalfHeight=*/   0.96f)
        // ⛔⛔ [ringout task 2, 2026-09-13] A MEMBER OF ITS OWN, DELIBERATELY — the ring-out
        // constants are NOT appended to the 22-argument `m_movementStaticData(...)` call
        // above, and that is the whole point of this member's shape. That list is POSITIONAL:
        // every further argument added to it is one more place a future tuning edit can
        // silently shift a neighbour, and a mis-slotted float there is a physics change that
        // compiles clean. Ring-out's three constants (`killPlaneHeight`, `respawnDelayTicks`,
        // `spawnPoints`) are each DEFAULTED at their own declaration in
        // `brawlerRingout::StaticData`, so a default-constructed member IS the shipped object
        // and each literal stays spelled in exactly one place — the same rule the five
        // forwarded movement parameters above follow. Nothing forwards into it yet; task 3
        // seeds `InitialConditions::spawnSlot`, which is per-character state, not authoring.
        , m_ringoutStaticData()
    {
        // [og-brawler-feature-separation A8] The reaction-count OG_CHECK that stood here is in
        // `brawlerRadial::StaticDataSet`'s constructor, which `m_radial` runs first.
    }

    // Non-copyable / non-movable, compiler-enforced. The reference members below are
    // bound into this object's own m_radial and m_projectile, and m_radial's sub-StaticData
    // (m_attackSimulationStaticData) holds references into m_radial's own sibling members
    // (m_attackSequences / m_attackCircle) [og-brawler-feature-separation A8];
    // any copy or move would rebind those references to the source instance and
    // dangle once it is destroyed. This is the type-level guarantee behind the
    // "constructed in place once, never moved" ownership invariant documented at
    // AOGBrawlerSimulationManager::m_staticData (the canonical instance's home).
    StaticData(const StaticData&) = delete;
    StaticData(StaticData&&) = delete;
    StaticData& operator=(const StaticData&) = delete;
    StaticData& operator=(StaticData&&) = delete;

    // [og-brawler-feature-separation A8] Each attack's static data, as one set. Declared FIRST:
    // members are constructed in declaration order, and the reference members below bind into
    // these two.
    brawlerRadial::StaticDataSet m_radial;
    brawlerProjectile::StaticDataSet m_projectile;
    // [og-brawler-feature-separation A8, A8b] Today's names, kept as read-only views into
    // m_radial and m_projectile so every reader still compiles; writes go through the sets.
    const DAttackCircle& m_attackCircle;
    const std::vector<DAttackRadialSequence>& m_attackSequences;
    const std::vector<brawlerRadial::MeleeHitReactionSpec>& m_hitReactions;
    const HitReactionSpec& m_projectileHitReaction;
    // [movement-sim task 88] The projectile's reaction when the target is already in HitFlinch.
    const HitReactionSpec& m_projectileHitOnFlinchReaction;
    const dAttackRadialSimulation::StaticData& m_attackSimulationStaticData;
    dAttackGuardSimulation::StaticData m_guardSimulationStaticData;
    const brawlerProjectileSimulation::StaticData& m_projectileStaticData;
    brawlerMovementSimulation::StaticData m_movementStaticData;
    // [ringout task 2, 2026-09-13] See the constructor note above for why this is a member
    // rather than five more positional arguments into `m_movementStaticData`.
    brawlerRingout::StaticData m_ringoutStaticData;
};

static_assert(std::is_const_v<std::remove_reference_t<decltype((std::declval<StaticData&>().m_attackCircle))>>,
    "StaticData::m_attackCircle is a read-only view: write through m_radial [og-brawler-feature-separation A8b]");
static_assert(std::is_const_v<std::remove_reference_t<decltype((std::declval<StaticData&>().m_attackSequences))>>,
    "StaticData::m_attackSequences is a read-only view: write through m_radial [og-brawler-feature-separation A8b]");
static_assert(std::is_const_v<std::remove_reference_t<decltype((std::declval<StaticData&>().m_hitReactions))>>,
    "StaticData::m_hitReactions is a read-only view: write through m_radial [og-brawler-feature-separation A8b]");
static_assert(std::is_const_v<std::remove_reference_t<decltype((std::declval<StaticData&>().m_projectileHitReaction))>>,
    "StaticData::m_projectileHitReaction is a read-only view: write through m_projectile [og-brawler-feature-separation A8b]");
static_assert(std::is_const_v<std::remove_reference_t<decltype((std::declval<StaticData&>().m_projectileHitOnFlinchReaction))>>,
    "StaticData::m_projectileHitOnFlinchReaction is a read-only view: write through m_projectile [og-brawler-feature-separation A8b]");
static_assert(std::is_const_v<std::remove_reference_t<decltype((std::declval<StaticData&>().m_attackSimulationStaticData))>>,
    "StaticData::m_attackSimulationStaticData is a read-only view: write through m_radial [og-brawler-feature-separation A8b]");
static_assert(std::is_const_v<std::remove_reference_t<decltype((std::declval<StaticData&>().m_projectileStaticData))>>,
    "StaticData::m_projectileStaticData is a read-only view: write through m_projectile [og-brawler-feature-separation A8b]");

// [og-brawler-feature-separation G2a] THE BRAWLER'S PHYSICS BODIES: one declaration per body of a
// character, and the type of SimulatableBrawler::m_physics. The list order is each slot's body order
// (the Jolt host numbers a slot's bodies in it), so it sets every body's id. It is not State's order
// and not SubSimulations' order.
using PhysicsBodies = SimulationPhysicsComposite<
    dAttackRadialSimulation::PhysicsDeclaration,
    dAttackGuardSimulation::PhysicsDeclaration,
    brawlerProjectileSimulation::PhysicsDeclaration<0>,
    brawlerProjectileSimulation::PhysicsDeclaration<1>,
    brawlerProjectileSimulation::PhysicsDeclaration<2>,
    brawlerMovementSimulation::PhysicsDeclaration>;

// One assertion per declaration in PhysicsBodies above. The concept is parameterised
// on the GAME's aggregate StaticData, so this header — the one place that knows
// both — is where it can be checked at all. A declaration that drops a member, or
// whose bindings are not the shared PhysicsRuntimeBindings, fails HERE instead of
// hundreds of lines deep inside a generic fold. The projectile's three pool slots
// are asserted individually: PhysicsDeclaration<Slot> is a class template, so each
// instantiation is a separate type and only the ones named are checked.
//
// ⚠ QUALIFIED ::PhysicsDeclaration — the sub-simulation namespaces each define a
// STRUCT of that name, so the unqualified spelling is ambiguous here.
static_assert(::PhysicsDeclaration<dAttackRadialSimulation::PhysicsDeclaration,       simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<dAttackGuardSimulation::PhysicsDeclaration,        simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerProjectileSimulation::PhysicsDeclaration<0>, simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerProjectileSimulation::PhysicsDeclaration<1>, simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerProjectileSimulation::PhysicsDeclaration<2>, simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerMovementSimulation::PhysicsDeclaration,     simulatableBrawler::StaticData>);

// [og-brawler-feature-separation A23] THE BRAWLER'S SUB-SIMULATIONS, IN THE ORDER THEY RUN. This one
// list is both the declared order and the run order: SimulatableBrawler::integrate hands it to
// og-simulation's integrateSubSimulations (OGSimulation/SubSimulationList.h), which runs the entries
// in list order and refuses to compile a list that breaks an edge:
//   * a Dependencies edge ("EXECUTION ORDER VIOLATION"): the machine before the radial and the
//     projectile (it writes their initial conditions), before the guard and before movement (both
//     read its State); ring-out before movement (it writes movement's teleport seed, which movement
//     consumes in the same tick: BrawlerRingoutSimulation-rationale.md §7);
//     [og-brawler-feature-separation P3] the ground sample before the machine and the guard (it owns
//     the GroundSample slice of DerivedState, which both read);
//   * an IntegratesBefore edge ("SUB-SIMULATION ORDER"): the machine, the guard and the radial read
//     the capsule's transform through the physics adapter, and movement moves the capsule on a
//     teleport (spawn or respawn), so each declares IntegratesBefore = movement in its own
//     SubSimulation.
//     [og-brawler-feature-separation P3] The ground sample reads movement's State before movement
//     integrates (the start-of-tick value the sample was always taken from), and declares
//     IntegratesBefore = movement too: og-simulation accepts that read only from a reader that lists
//     the State's owner in IntegratesBefore, and refuses the list without it ("EXECUTION ORDER
//     VIOLATION" naming movement's State).
// Nothing sorts the list: two entries with no edge between them run in the order written.
//
// NO ORDER IS DECLARED BETWEEN THE PROJECTILE AND THE RADIAL: neither names the other's slices or
// reads the other's bodies, and their order changes no result. Measured by task A23 on a scratch
// swap of the two entries: it builds; the flat and slope goldens, the four reference scenes, all 34
// [GoldenTrace] cases and the Jolt fingerprint are unchanged. Only the call journal differs: every
// tick holds the same calls, and on 254 of 3590 journalled ticks their order (first at flat tick 462:
// the projectile's body write against the radial's capsule read).
//
// ⚠ This is not the serialization order: State above serializes in its own declaration order, with
// the ring-out slices appended last. The two orders are independent.
using SubSimulations = SubSimulationList<
    brawlerGround::SubSimulation,
    dAttackMachineSimulation::SubSimulation,
    dAttackGuardSimulation::SubSimulation,
    brawlerProjectileSimulation::SubSimulation,

    dAttackRadialSimulation::SubSimulation,
    brawlerRingout::SubSimulation,
    brawlerMovementSimulation::SubSimulation>;
using ExecutionOrder = SubSimulationDependencies_t<SubSimulations>;

template <typename Tuple> struct EveryInputTypeIsAView_;
template <typename... Deps>
struct EveryInputTypeIsAView_<std::tuple<Deps...>>
    : std::bool_constant<(BrawlerInputView<typename Deps::InputType> && ...)> {};
static_assert(EveryInputTypeIsAView_<ExecutionOrder>::value,
    "Every sub-simulation in ExecutionOrder must declare Dependencies::InputType as its own PlayerInputView "
    "(simulatableBrawler::BrawlerInputView): the view must provide static PlayerInputView from(const "
    "simulatableBrawler::SyncedPlayerInput&) in that sub-simulation's own header, must NOT be Serializable "
    "(only SyncedPlayerInput goes on the wire), and must be trivially copyable.");

} // namespace simulatableBrawler

OGSIM_OPTIMIZE_ON
