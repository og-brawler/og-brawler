#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PulseSimulation-rationale.md

#include <cstdint>
#include <tuple>

#include "glm/vec3.hpp"
#include "OGSimulation/SimulationComposite.h"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SimulationFieldDescriptors.h"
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

class IntegrationUtils
{
public:
    explicit IntegrationUtils(std::uint32_t currentTick)
        : m_currentTick(currentTick)
    {}

    std::uint32_t getCurrentTick() const { return m_currentTick; }

private:
    std::uint32_t m_currentTick;
};

using AllInput = SimulationAllInput<PlayerInputView, IntegrationUtils>;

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

inline void integrate(const AllInput& input, const StaticDataSet& sd, Dependencies deps)
{
    State& state = deps.owned.edit<State>();
    DerivedState& derived = deps.ownedDerived.edit<DerivedState>();
    const std::uint32_t tick = input.getIntegrationUtils().getCurrentTick();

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
    using Dependencies = brawlerPulse::Dependencies;

    template <typename GameStaticDataT>
    static const StaticDataSet& staticDataOf(const GameStaticDataT& gsd) { return gsd.m_pulse; }

    template <typename CtxT>
    static void integrate(CtxT& ctx)
    {
        const IntegrationUtils utils(ctx.game.tick);
        brawlerPulse::integrate(AllInput(ctx.input, utils), ctx.staticData(), ctx.deps);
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
