#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PulseHitDetectionSystem-rationale.md

#include <cstdint>
#include <vector>

#include "glm/geometric.hpp"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SimulationFrame.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/SystemDependencies.h"
#include "OGSimulation/SystemRoleAffinity.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attack/AttackId.h"
#include "OGBrawler/Attack/HitDirection.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attacks/Projectile/ProjectileMachine.h"
#include "OGBrawler/Attacks/Pulse/PulseSimulation.h"
#include "OGBrawler/Attacks/Radial/RadialAttackIds.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerPulse
{

static_assert(brawlerAttack::disjoint(kAttackIds, brawlerRadial::kAttackIds)
        && brawlerAttack::disjoint(kAttackIds, brawlerProjectile::kAttackIds)
        && !kAttackIds.contains(InvalidAttackSequenceId),
    "brawlerPulse::kAttackIds shares an id with the radial's or the projectile's, or holds InvalidAttackSequenceId "
    "('no attack'; one past the projectile's range is that value)");

struct HitDetectionPreIntegrateDependencies
{
    using Owned           = OwnedDeps<>;
    using External        = ExternalDeps<const brawlerPulse::State&, const brawlerMovementSimulation::State&>;
    using OwnedDerived    = OwnedDeps<>;
    using ExternalDerived = ExternalDeps<brawlerAttack::ReportedHits&>;
    using Constants       = SimulatableConstants<simulatableBrawler::CharacterBindings>;
    Owned owned; External external; OwnedDerived ownedDerived; ExternalDerived externalDerived;
};
using HitDetectionPreIntegrate =
    SystemDependencies<SimulatableDependencies<SimulatableBrawler, HitDetectionPreIntegrateDependencies>>;

template <typename HandleT>
void reportHits(const HandleT& firer, const std::vector<HandleT>& characters, std::uint32_t tick,
                const StaticDataSet& staticData, brawlerAttack::ReportedHits& reported)
{
    const State& pulse = firer.deps.external.template get<State>();
    if (!pulse.fired || pulse.firedTick + 1u != tick)
        return;
    for (const HandleT& target : characters)
    {
        if (target.id == firer.id)
            continue;
        const glm::vec3 offset =
            target.deps.external.template get<brawlerMovementSimulation::State>().bodyState.position - pulse.centre;
        const glm::vec2 horizontal = simFrame::planar(offset);
        if (glm::dot(horizontal, horizontal) > staticData.radius * staticData.radius)
            continue;
        const glm::vec2 directionXY = brawlerAttack::normalisedXY(offset, glm::vec2(1.f, 0.f));
        reported.events.push_back(brawlerAttack::HitEvent{
            target.template constant<simulatableBrawler::CharacterBindings>().capsuleBodyId,
            staticData.reaction,
            directionXY,
            simFrame::compose(directionXY, 0.f),
            kAttackIds.first });
    }
}

class HitDetectionSystem
{
public:
    static constexpr SystemRoleAffinity kRoleAffinity = SystemRoleAffinity::AllRoles;

    using PreIntegrate = HitDetectionPreIntegrate;

    void preIntegrate(const SimulationTimeStep& step,
                      SystemView<PreIntegrate> view,
                      const simulatableBrawler::StaticData& staticData)
    {
        auto ordered = view.of<SimulatableBrawler>().sortedById();
        for (auto& firer : ordered)
            reportHits(firer, ordered, step.getTick(), staticData.m_pulse,
                firer.deps.externalDerived.edit<brawlerAttack::ReportedHits>());
    }
};

} // namespace brawlerPulse

OGSIM_OPTIMIZE_ON
