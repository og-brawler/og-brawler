#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PulseHitDetectionSystem-rationale.md

#include <algorithm>
#include <cstdint>
#include <vector>

#include "glm/mat4x4.hpp"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SimulationFrame.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/SpatialQueryResult.h"
#include "OGSimulation/SubSimulationList.h"
#include "OGSimulation/SystemDependencies.h"
#include "OGSimulation/SystemRoleAffinity.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attack/AttackId.h"
#include "OGBrawler/Attack/HitDirection.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attacks/Projectile/ProjectileMachine.h"
#include "OGBrawler/Attacks/Pulse/PulseSimulation.h"
#include "OGBrawler/Attacks/Radial/RadialAttackIds.h"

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
    using Owned               = OwnedDeps<>;
    using External            = ExternalDeps<const brawlerPulse::State&>;
    using OwnedDerived        = OwnedDeps<>;
    using ExternalDerived     = ExternalDeps<brawlerAttack::ReportedHits&>;
    using PhysicsDeclarations = PhysicsDeclarationList<brawlerPulse::PhysicsDeclaration>;
    using Constants           = SimulatableConstants<simulatableBrawler::CharacterBindings>;
    Owned owned; External external; OwnedDerived ownedDerived; ExternalDerived externalDerived;
};
using HitDetectionPreIntegrate =
    SystemDependencies<SimulatableDependencies<SimulatableBrawler, HitDetectionPreIntegrateDependencies>>;

template <typename HandleT, typename SpatialQueryAdapterType>
void reportHits(const HandleT& firer, std::uint32_t tick, const StaticDataSet& staticData,
                SpatialQueryAdapterType& queryAdapter, brawlerAttack::ReportedHits& reported)
{
    const State& pulse = firer.deps.external.template get<State>();
    if (!pulse.fired || pulse.firedTick + 1u != tick)
        return;

    const PhysicsRuntimeBindings& bindings = firer.template bindings<PhysicsDeclaration>();
    glm::mat4 atCentre(1.f);
    atCentre[3] = glm::vec4(pulse.centre, 1.f);
    for (const QueryVolumeId volumeId : bindings.queryVolumeIds)
        queryAdapter.setVolumeParentTransform(volumeId, atCentre);
    std::vector<SpatialQueryHit> hits = queryAdapter.overlap(bindings.queryVolumeIds).hits;
    std::stable_sort(hits.begin(), hits.end(),
        [](const SpatialQueryHit& a, const SpatialQueryHit& b) { return a.rootBodyId < b.rootBodyId; });

    const BodyId firerRootBodyId = firer.template constant<simulatableBrawler::CharacterBindings>().capsuleBodyId;
    for (std::size_t i = 0; i < hits.size(); ++i)
    {
        if (hits[i].rootBodyId == firerRootBodyId || (i > 0 && hits[i].rootBodyId == hits[i - 1].rootBodyId))
            continue;
        const glm::vec2 directionXY =
            brawlerAttack::normalisedXY(hits[i].objectPosition - pulse.centre, glm::vec2(1.f, 0.f));
        reported.events.push_back(brawlerAttack::HitEvent{
            hits[i].rootBodyId,
            staticData.reaction,
            directionXY,
            simFrame::compose(directionXY, 0.f),
            kAttackIds.first });
    }
}

template <typename PhysicsReaderType, typename SpatialQueryAdapterType>
class HitDetectionSystem
{
public:
    static constexpr SystemRoleAffinity kRoleAffinity = SystemRoleAffinity::AllRoles;

    using PreIntegrate = HitDetectionPreIntegrate;

    HitDetectionSystem(const PhysicsReaderType& /*physics*/, SpatialQueryAdapterType& queryAdapter)
        : m_queryAdapter(&queryAdapter)
    {}

    void preIntegrate(const SimulationTimeStep& step,
                      SystemView<PreIntegrate> view,
                      const simulatableBrawler::StaticData& staticData)
    {
        auto ordered = view.of<SimulatableBrawler>().sortedById();
        for (auto& firer : ordered)
            reportHits(firer, step.getTick(), staticData.m_pulse, *m_queryAdapter,
                firer.deps.externalDerived.edit<brawlerAttack::ReportedHits>());
    }

private:
    SpatialQueryAdapterType* m_queryAdapter;
};

} // namespace brawlerPulse

OGSIM_OPTIMIZE_ON
