#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/TickContext-rationale.md

#include <cstdint>
#include <type_traits>
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGBrawler/BrawlerCharacterBindings.h"
#include "OGBrawler/BrawlerGroundFrame.h"
#include "OGSimulation/SubSimulationList.h"

namespace brawlerCharacter
{

template <typename PhysT, typename QueryT, typename GameStaticDataT, typename PhysicsCompositeT>
struct TickContext
{
    using PhysicsAdapter = PhysT;
    using QueryAdapter   = QueryT;

    simulatableBrawler::State& state;
    const simulatableBrawler::PlayerInput& input;
    simulatableBrawler::DerivedState& derived;
    const GameStaticDataT& staticData;
    const PhysicsCompositeT& bodies;

    const float dt;
    const std::uint32_t tick;
    PhysT& physics;
    QueryT& query;
    const simulatableBrawler::CharacterBindings& characterBindings;
    const brawlerGround::GroundSample ground;
    const bool rooted;

    static_assert(std::is_const_v<decltype(dt)> && std::is_const_v<decltype(tick)>
        && std::is_const_v<decltype(ground)> && std::is_const_v<decltype(rooted)>,
        "brawlerCharacter::TickContext - dt, tick, ground and rooted are const members: SimulatableBrawler::integrate "
        "computes each once, before the six sub-simulations run, and no sub-simulation may write one for those after "
        "it. Was the const of the locals they replace (og-brawler-feature-separation task A22).");
    static_assert(std::is_const_v<std::remove_reference_t<decltype(input)>>
        && std::is_const_v<std::remove_reference_t<decltype(staticData)>>
        && std::is_const_v<std::remove_reference_t<decltype(bodies)>>
        && std::is_const_v<std::remove_reference_t<decltype(characterBindings)>>,
        "brawlerCharacter::TickContext - input, staticData, bodies and characterBindings are read-only references: "
        "SimulatableBrawler::integrate only ever read them, and the context hands a sub-simulation no write access it "
        "did not have (og-brawler-feature-separation task A22).");
};

} // namespace brawlerCharacter
