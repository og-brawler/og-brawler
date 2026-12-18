#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PulseSimulation-rationale.md

#include <cstdint>
#include <tuple>
#include <vector>

#include "glm/mat4x4.hpp"
#include "glm/vec3.hpp"
#include "OGSimulation/PhysicsBodyState.h"
#include "OGSimulation/PhysicsDeclaration.h"
#include "OGSimulation/QueryGeometry.h"
#include "OGSimulation/SimulationComposite.h"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SimulationFieldDescriptors.h"
#include "OGSimulation/SubSimulationList.h"
#include "OGBrawler/CollisionCategoryConstants.h"
#include "OGBrawler/Attack/AttackId.h"
#include "OGBrawler/Attacks/Pulse/PulseStaticData.h"
#include "OGBrawler/BrawlerSyncedPlayerInput.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerPulse
{

inline constexpr std::uint8_t kInputFlagPulse = 1u << 1;

static_assert(kInputFlagPulse != brawlerMovementSimulation::kInputFlagHoldGuard,
    "brawlerPulse::kInputFlagPulse is SyncedPlayerInput::flags bit 1; bit 0 is hold-guard's, and one bit read as both "
    "would fire a pulse on every guard");

inline constexpr brawlerAttack::AttackIdRange kAttackIds{ kHadoukenSequenceSentinel - 1u, 1u };

class State
{
public:
    bool fired = false;
    std::uint32_t firedTick = 0u;
    glm::vec3 centre{ 0.f };
    std::uint32_t readyTick = 0u;
    PhysicsBodyState bodyState;
};

struct PhysicsDeclaration
{
    static const PhysicalObjectDescriptor& descriptor()
    {
        static const PhysicalObjectDescriptor body{
            BodyDescriptor{ .simulatePhysics = true, .enableGravity = false },
            { ShapeDescriptor{ SphereGeometry{ 0.25f }, CollisionCategories::single(collisionCategory::pulse) } } };
        return body;
    }
    static constexpr const char* name = "PulseEmitter";
    static constexpr RenderCorrectionMode renderCorrection = RenderCorrectionMode::SnapInRootFrame;

    template <typename GameStaticDataT>
    static const StaticDataSet& staticDataOf(const GameStaticDataT& gsd) { return gsd.m_pulse; }

    static std::vector<QueryVolumeDescriptor> queryVolumes(const StaticDataSet& sd)
    {
        return { QueryVolumeDescriptor{ SphereGeometry{ sd.radius }, CollisionCategories::single(collisionCategory::body),
            glm::mat4(1.f), collisionCategory::queryRouting } };
    }
    static glm::vec3 attachmentOffset(const StaticDataSet&) { return glm::vec3(0.f); }

    using StateType = brawlerPulse::State;
    static       PhysicsBodyState& bodyStateOf(      StateType& s) { return s.bodyState; }
    static const PhysicsBodyState& bodyStateOf(const StateType& s) { return s.bodyState; }

    PhysicsRuntimeBindings bindings;
};

class DerivedState
{
public:
    bool firedThisTick = false;
};

struct PlayerInputView
{
    bool held = false;

    static PlayerInputView from(const simulatableBrawler::SyncedPlayerInput& input)
    {
        return PlayerInputView{ (input.flags & kInputFlagPulse) != 0u };
    }
};

template <typename PhysicsBodyAdapterType>
class IntegrationUtils
{
public:
    IntegrationUtils(std::uint32_t currentTick, PhysicsBodyAdapterType& physicsBodyAdapter)
        : m_currentTick(currentTick)
        , m_physicsBodyAdapter(physicsBodyAdapter)
    {}

    std::uint32_t getCurrentTick() const { return m_currentTick; }
    PhysicsBodyAdapterType& getPhysicsAdapter() const { return m_physicsBodyAdapter; }

private:
    std::uint32_t m_currentTick;
    PhysicsBodyAdapterType& m_physicsBodyAdapter;
};

template <typename PhysicsBodyAdapterType>
using AllInput = SimulationAllInput<PlayerInputView, IntegrationUtils<PhysicsBodyAdapterType>>;

struct Dependencies
{
    using Owned           = OwnedDeps<brawlerPulse::State>;
    using External        = ExternalDeps<const brawlerMovementSimulation::State&>;
    using OwnedDerived    = OwnedDeps<brawlerPulse::DerivedState>;
    using ExternalDerived = ExternalDeps<>;
    using InputType       = brawlerPulse::PlayerInputView;
    Owned owned;
    External external;
    OwnedDerived ownedDerived;
    ExternalDerived externalDerived;
};

template <typename PhysicsBodyAdapterType>
void integrate(const AllInput<PhysicsBodyAdapterType>& input, const StaticDataSet& sd, Dependencies deps,
               const PhysicsRuntimeBindings& bindings)
{
    State& state = deps.owned.edit<State>();
    DerivedState& derived = deps.ownedDerived.edit<DerivedState>();
    const std::uint32_t tick = input.getIntegrationUtils().getCurrentTick();

    auto& physics = input.getIntegrationUtils().getPhysicsAdapter();
    const glm::vec3 bodyPosition = glm::vec3(physics.getBodyTransform(bindings.parentBodyId)[3]) + bindings.attachmentOffset;
    glm::mat4 bodyTransform(1.f);
    bodyTransform[3] = glm::vec4(bodyPosition, 1.f);
    physics.setBodyTransform(bindings.ownBodyId, bodyTransform);
    state.bodyState.position = bodyPosition;

    derived.firedThisTick = input.getPlayerInput().held && tick >= state.readyTick;
    if (!derived.firedThisTick)
        return;

    state.fired     = true;
    state.firedTick = tick;
    state.centre    = deps.external.get<brawlerMovementSimulation::State>().bodyState.position;
    state.readyTick = tick + sd.cooldownTicks;
}

struct SubSimulation
{
    using Dependencies        = brawlerPulse::Dependencies;
    using PhysicsDeclarations = PhysicsDeclarationList<brawlerPulse::PhysicsDeclaration>;

    template <typename GameStaticDataT>
    static const StaticDataSet& staticDataOf(const GameStaticDataT& gsd) { return gsd.m_pulse; }

    template <typename CtxT>
    static void integrate(CtxT& ctx)
    {
        const IntegrationUtils<typename CtxT::Game::PhysicsAdapter> utils(ctx.game.tick, ctx.game.physics);
        brawlerPulse::integrate(AllInput<typename CtxT::Game::PhysicsAdapter>(ctx.input, utils), ctx.staticData(), ctx.deps,
            ctx.bindings());
    }
};

} // namespace brawlerPulse

template <>
struct SerializableFields<brawlerPulse::State>
{
    static constexpr auto get()
    {
        using S = brawlerPulse::State;
        return std::make_tuple(
            SIM_MEMBER(S, fired),
            SIM_MEMBER(S, firedTick),
            SIM_MEMBER(S, centre),
            SIM_MEMBER(S, readyTick));
    }
};

static_assert(!Serializable<brawlerPulse::DerivedState>,
    "brawlerPulse::DerivedState is off the wire: firedThisTick is written by every integrate, replayed ones included, "
    "so a correction never needs to carry it");
static_assert(compositeSyncSize<brawlerPulse::State>() == 21u,
    "brawlerPulse::State::bodyState is off the wire, as the guard's: integrate snaps the body to the capsule every tick, "
    "so a correction never needs its pose, and a synced PhysicsBodyState (52 B) would not fit og-simulation's 384 B "
    "CorrectionStateBuffer beside the brawler's other slices");
static_assert(SimulationState<brawlerPulse::State>);
static_assert(ValidDependencies<brawlerPulse::Dependencies>);

namespace brawlerPulse
{
constexpr std::uint32_t wireSyncSize()
{
    return compositeSyncSize<State>();
}
} // namespace brawlerPulse

OGSIM_OPTIMIZE_ON
