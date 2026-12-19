#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/SimulatableBrawler-rationale.md · docs/SimulatableBrawler-guards.md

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
    simulatableBrawler::PhysicsBodies m_physics;
};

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

    const bool rooted = brawlerGuard::rootsCharacter(input);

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
    (void)adapter;
    (void)physicsStep;
    // ⛔G-01  docs/SimulatableBrawler-guards.md

}
