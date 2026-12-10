#pragma once
// SPDX-License-Identifier: BUSL-1.1

#include "OGSimulation/OGExport.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSimulation.h"
#include "OGBrawler/Guard/DAttackGuardSimulation.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
#include "OGBrawler/Movement/MovementQueries.h"
#include "OGBrawler/Guard/GuardSeam.h"
#include "OGBrawler/DAttackMachineSimulationRuntimeTweakables.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGBrawler/Character/TickContext.h"
#include "OGSimulation/PhysicsBodyAdapter.h"
#include "OGSimulation/SpatialQueryAdapter.h"
#include "OGBrawler.h"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/quaternion.hpp"

class SimulatableBrawler
{
public:
    using StateType = simulatableBrawler::State;
    using InputType = simulatableBrawler::PlayerInput;

    OGBRAWLER_API SimulatableBrawler(const simulatableBrawler::StaticData& staticData);

    const simulatableBrawler::AllState& getAllState() const { return m_allState; }
    simulatableBrawler::AllState& editAllState() { return m_allState; }

    void updateVizState() { m_vizState = m_allState; }
    const simulatableBrawler::AllState& getVizState() const { return m_vizState; }
    simulatableBrawler::AllState& editVizState() { return m_vizState; }

    // Per-character bindings (T33). Populated ONCE at registration time
    // (OGBrawlerSimulationManager::tryRegister) from the authoritative parentBodyId.
    // Consumed by the machine sub-sim's integrate3 (the Hadouken trigger reads the
    // capsule transform on-demand from it). [movement-sim task 62] Defined in
    // BrawlerCharacterBindings.h, the leaf header — it is NOT in BrawlerMovementSimulation.h
    // any more. [movement-sim task 64] And the namespace is `simulatableBrawler`, not
    // `brawlerMovementSimulation`: the old name recorded a file the struct passed through, and
    // movement is the one sub-sim that never uses the type. The leaf header says why.
    void setCharacterBindings(const simulatableBrawler::CharacterBindings& cb) { m_characterBindings = cb; }
    const simulatableBrawler::CharacterBindings& getCharacterBindings() const { return m_characterBindings; }

    template <PhysicsBodyAdapter PhysAdapterT, SpatialQueryAdapter QueryAdapterT>
    void integrate(
        const SimulationTimeStep& step,
        const simulatableBrawler::PlayerInput& input,
        PhysAdapterT& physAdapter,
        QueryAdapterT& queryAdapter,
        const simulatableBrawler::StaticData& staticData);

    template <PhysicsBodyAdapter PhysAdapterT>
    void firstResimStep(PhysAdapterT& adapter, int32_t physicsStep);

    auto& editPhysicsComposite() { return m_physics; }
    const auto& getPhysicsComposite() const { return m_physics; }

private:
    simulatableBrawler::AllState m_allState;
    simulatableBrawler::AllState m_vizState;
    simulatableBrawler::CharacterBindings m_characterBindings;
    SimulationPhysicsComposite<
        dAttackRadialSimulation::PhysicsDeclaration,
        dAttackGuardSimulation::PhysicsDeclaration,
        brawlerProjectileSimulation::PhysicsDeclaration<0>,
        brawlerProjectileSimulation::PhysicsDeclaration<1>,
        brawlerProjectileSimulation::PhysicsDeclaration<2>,
        brawlerMovementSimulation::PhysicsDeclaration> m_physics;
};

// One assertion per declaration in m_physics above. The concept is parameterised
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

template <PhysicsBodyAdapter PhysAdapterT, SpatialQueryAdapter QueryAdapterT>
void SimulatableBrawler::integrate(
    const SimulationTimeStep& step,
    const simulatableBrawler::PlayerInput& input,
    PhysAdapterT& physAdapter,
    QueryAdapterT& queryAdapter,
    const simulatableBrawler::StaticData& staticData)
{
    auto& state        = m_allState.editState();
    auto& derivedState = m_allState.editDerivedState();
    const auto& movementBindings = m_physics.get<brawlerMovementSimulation::PhysicsDeclaration>().bindings;

    // [og-ground-aligned-attacks task 4] THE PER-TICK GROUND SAMPLE, taken before the machine from the
    // wire-restored movement State, and handed to the machine and the guard. Off walkable
    // ground it is kUp (og-ground-aligned-attacks task 14 retired the compile-time knob).
    const brawlerGround::GroundSample ground = brawlerMovement::attackGroundOf(
        state.get<brawlerMovementSimulation::State>(), staticData.m_movementStaticData, movementBindings, queryAdapter);
    const bool rooted = brawlerGuard::rootsCharacter(input);

    // [og-brawler-feature-separation A22] The tick context, built once: og-simulation's
    // integrateSubSimulation builds each sub-simulation's dependencies, input view, static data
    // and bindings from it, and each SubSimulation::integrate(ctx) in its own header builds its
    // utils and makes its one call. dt, tick, ground and rooted are const members.
    brawlerCharacter::TickContext<PhysAdapterT, QueryAdapterT, simulatableBrawler::StaticData, decltype(m_physics)> tickContext{
        .state             = state,
        .input             = input,
        .derived           = derivedState,
        .staticData        = staticData,
        .bodies            = m_physics,
        .dt                = step.getDeltaSeconds(),
        .tick              = step.getTick(),
        .physics           = physAdapter,
        .query             = queryAdapter,
        .characterBindings = m_characterBindings,
        .ground            = ground,
        .rooted            = rooted };

    integrateSubSimulation<dAttackMachineSimulation::SubSimulation>(tickContext);
    integrateSubSimulation<dAttackGuardSimulation::SubSimulation>(tickContext);
    integrateSubSimulation<brawlerProjectileSimulation::SubSimulation>(tickContext);
    integrateSubSimulation<dAttackRadialSimulation::SubSimulation>(tickContext);

    // ⛔⛔ [ringout task 2, 2026-09-13] THE RING-OUT SUB-SIM, AND IT RUNS **IMMEDIATELY BEFORE
    // MOVEMENT** BECAUSE `simulatableBrawler::ExecutionOrder` SAYS SO. THE TWO MUST AGREE.
    // This block's position and ring-out's slot in that tuple are ONE decision written in two
    // places, and moving either alone is the bug: the tuple is what `findFirstViolation`
    // checks at compile time, and THIS ORDER is what actually runs. Reordering the tuple
    // fails the build; reordering only this block compiles silently.
    //
    // WHY BEFORE MOVEMENT, derived and machine-checked by task 1, not re-derived here.
    // `brawlerRingout::Dependencies` declares two edges to the same neighbour — a const READ
    // of `brawlerMovementSimulation::State` (soft) and a non-const WRITE of its
    // `InitialConditions` (hard). `validateOneExternalRef` drops the soft edge when a hard
    // edge exists between the same pair, so ringout -> movement is the only order the
    // validator accepts. Concretely: on the respawn tick T ring-out clears the dead bit and
    // writes the movement teleport seed, and the movement block below consumes that seed
    // LATER IN THE SAME TICK. Reversed, the seed waits until T+1, ring-out reads a
    // still-below-plane position with the dead bit already clear, and the character RE-DIES
    // FOREVER. `Ringout.ExecutionOrder.RingoutIntegratesBeforeMovement` pins both arms.
    integrateSubSimulation<brawlerRingout::SubSimulation>(tickContext);

    // [movement-sim task 11] THE MOVEMENT SUB-SIM. Runs LAST, matching ExecutionOrder — and
    // its position is no longer free: it takes `ExternalDeps<const dAttackMachineSimulation::
    // State&>` to read the flinch (and, from tasks 27/31, the committed Dashing/Launched
    // states), so the machine sub-sim MUST integrate first. That edge is declared, so
    // `findFirstViolation` above enforces it rather than this comment.
    integrateSubSimulation<brawlerMovementSimulation::SubSimulation>(tickContext);
}

template <PhysicsBodyAdapter PhysAdapterT>
void SimulatableBrawler::firstResimStep(PhysAdapterT& adapter, int32_t physicsStep)
{
    // Resim body correction is applied by the host, not here. The Jolt configuration's
    // step driver pushes the restored body states through
    // SimulationIntegrationExecutor::pushCorrectedBodyStatesAll before the first replayed
    // step (the former Chaos configuration, removed by og-session-runtime tasks 3-6,
    // wrote them onto the particles in its first-resim-step hook). Direct adapter writes
    // here would bypass that push.
    (void)adapter;
    (void)physicsStep;

    // ⭐ [movement-sim task 50] THIS IS A NO-OP AGAIN, which is what architecture §3.5 always
    // claimed it was. Task 11 cleared the movement sub-sim's off-wire command marker here,
    // because step 6' depended on scratch a correction could not restore. Ruling #27 (A) put
    // `State::positionCmd` ON THE WIRE and made `kFlagHasCommand` step 6's gate, so the data
    // the replay needs now arrives with the correction and there is nothing left to
    // invalidate.
    //
    // ⛔ THE CLEAR WAS NEVER THE FIX, on either path, and re-adding one would REGRESS both:
    //   * an ADOPTED correction had already zeroed the scratch by whole-struct assignment
    //     (`SimulationReconciliation.h`, `editState() = cache.getState(idx)`, over a state
    //     `injectCorrectionState` DEFAULT-CONSTRUCTED before `readInto`), so the clear was
    //     redundant there;
    //   * an AGREEING anchor keeps the client's own prediction —
    //     `tryInsertingCorrectState` only overwrites the slot `if (!predictionWasCorrect)` —
    //     so the restored data was VALID and the clear DISCARDED a good push-out for a tick.
    // Both rows are pinned in `SimulatableBrawlerTest.cpp`
    // (`ReplayAfterAdoptionReproducesContactClamp`, `AgreeingAnchorKeepsPushOut`).
}
