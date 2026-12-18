#pragma once
// SPDX-License-Identifier: BUSL-1.1

#include "OGSimulation/OGExport.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSimulation.h"
#include "OGBrawler/Guard/DAttackGuardSimulation.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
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
    using SubSimulations = simulatableBrawler::SubSimulations;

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

    template <typename T>
    const T& getConstant() const
    {
        static_assert(std::is_same_v<T, simulatableBrawler::CharacterBindings>,
            "SimulatableBrawler::getConstant<T>(): the brawler's one per-character constant is "
            "simulatableBrawler::CharacterBindings.");
        return m_characterBindings;
    }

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
        brawlerMovementSimulation::PhysicsDeclaration,
        brawlerPulse::PhysicsDeclaration> m_physics;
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
static_assert(::PhysicsDeclaration<brawlerPulse::PhysicsDeclaration,                  simulatableBrawler::StaticData>);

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

    // [og-ground-aligned-attacks task 4, og-brawler-feature-separation P3] THE PER-TICK GROUND SAMPLE is
    // no longer taken here: brawlerGround::SubSimulation, the first entry of SubSimulations, takes it
    // before the machine from the same wire-restored movement State and writes it into DerivedState,
    // where the machine and the guard read it. rooted stays a pre-step: a function of the input, not a slice.
    const bool rooted = brawlerGuard::rootsCharacter(input);

    // [og-brawler-feature-separation A22, A23] The tick context, built once: og-simulation's
    // integrateSubSimulations runs SubSimulations (the member alias of simulatableBrawler::SubSimulations)
    // in list order and, for each, builds its dependencies, input view, static data and bindings from it;
    // each SubSimulation::integrate(ctx) builds its utils and makes its one call. dt, tick and rooted are
    // const members.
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
        .rooted            = rooted };

    integrateSubSimulations(SubSimulations{}, tickContext);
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
