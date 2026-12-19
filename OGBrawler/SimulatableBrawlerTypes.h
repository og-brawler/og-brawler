#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/SimulatableBrawlerTypes-rationale.md · docs/SimulatableBrawlerTypes-guards.md

#include "OGSimulation/OGTypes.h"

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
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h"
#include "OGBrawler/Attacks/Projectile/ProjectileStaticData.h"
#include "OGBrawler/Attack/HitRoutingDerivedState.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
#include "OGBrawler/BrawlerRingoutSimulation.h"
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
// ⛔G-01  docs/SimulatableBrawlerTypes-guards.md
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
    brawlerRingout::InitialConditions,
    brawlerRingout::State
>;

} // namespace simulatableBrawler

template <>
struct SimulationStateVersion<simulatableBrawler::State>
{
    static constexpr std::uint8_t value = 15;
};

namespace simulatableBrawler
{

using DerivedState = SimulationDerivedComposite<
    dAttackRadialSimulation::DerivedState,
    dAttackGuardSimulation::DerivedState,
    brawlerProjectileSimulation::DerivedState,
    brawlerMovementSimulation::DerivedState,
    brawlerHitRouting::derivedState::InboundHit,
    brawlerRingout::DerivedState,
    brawlerHitRouting::derivedState::ReportedHits,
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

inline PlayerInput getZeroPlayerInput() { return PlayerInput::zero(); }

class StaticData
{
public:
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
        , m_ringoutStaticData()
    {
    }

    StaticData(const StaticData&) = delete;
    StaticData(StaticData&&) = delete;
    StaticData& operator=(const StaticData&) = delete;
    StaticData& operator=(StaticData&&) = delete;

    brawlerRadial::StaticDataSet m_radial;
    brawlerProjectile::StaticDataSet m_projectile;
    const DAttackCircle& m_attackCircle;
    const std::vector<DAttackRadialSequence>& m_attackSequences;
    const std::vector<brawlerRadial::MeleeHitReactionSpec>& m_hitReactions;
    const HitReactionSpec& m_projectileHitReaction;
    const HitReactionSpec& m_projectileHitOnFlinchReaction;
    const dAttackRadialSimulation::StaticData& m_attackSimulationStaticData;
    dAttackGuardSimulation::StaticData m_guardSimulationStaticData;
    const brawlerProjectileSimulation::StaticData& m_projectileStaticData;
    brawlerMovementSimulation::StaticData m_movementStaticData;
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

using PhysicsBodies = SimulationPhysicsComposite<
    dAttackRadialSimulation::PhysicsDeclaration,
    dAttackGuardSimulation::PhysicsDeclaration,
    brawlerProjectileSimulation::PhysicsDeclaration<0>,
    brawlerProjectileSimulation::PhysicsDeclaration<1>,
    brawlerProjectileSimulation::PhysicsDeclaration<2>,
    brawlerMovementSimulation::PhysicsDeclaration>;

static_assert(::PhysicsDeclaration<dAttackRadialSimulation::PhysicsDeclaration,       simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<dAttackGuardSimulation::PhysicsDeclaration,        simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerProjectileSimulation::PhysicsDeclaration<0>, simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerProjectileSimulation::PhysicsDeclaration<1>, simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerProjectileSimulation::PhysicsDeclaration<2>, simulatableBrawler::StaticData>);
static_assert(::PhysicsDeclaration<brawlerMovementSimulation::PhysicsDeclaration,     simulatableBrawler::StaticData>);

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
