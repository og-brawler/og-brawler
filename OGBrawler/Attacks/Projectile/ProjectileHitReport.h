#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/ProjectileHitReport-rationale.md · docs/ProjectileHitReport-guards.md

#include <cstddef>

#include "OGSimulation/SimulationFrame.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attack/HitRoutingDerivedState.h"
#include "OGBrawler/Attack/HitTargets.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "OGBrawler/Attack/HitDirection.h"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "glm/geometric.hpp"

namespace brawlerProjectile
{

using brawlerAttack::normalisedXY;

inline glm::vec3 projectileDirectionWorld(const glm::vec3& spawnDir)
{
    return glm::dot(spawnDir, spawnDir) > 0.f
        ? glm::normalize(spawnDir)
        : simFrame::compose(glm::vec2(1.f, 0.f), 0.f);
}

template <typename HandleT>
void reportHits(const HandleT& attacker,
                const brawlerAttack::HitTargets<HandleT>& targets,
                const simulatableBrawler::StaticData& staticData,
                brawlerHitRouting::derivedState::ReportedHits& reported)
{
    const auto& projState =
        attacker.deps.external.template get<brawlerProjectileSimulation::State>();
    const auto& projDetected =
        attacker.deps.externalDerived.template get<brawlerProjectileSimulation::DerivedState>().detectedThisTick;
    for (std::size_t slotIndex = 0; slotIndex < projDetected.size(); ++slotIndex)
    {
        const auto& detected = projDetected[slotIndex];
        if (detected.outcome != brawlerProjectileSimulation::SlotOutcome::Hit)
            continue;
        const auto& slot = projState.slots[slotIndex];
        const HandleT* target = targets.findByRootBody(detected.struckRootBodyId);
        if (target == nullptr || target->id == attacker.id)
            continue;
        // ⛔G-01  docs/ProjectileHitReport-guards.md
        const bool targetFlinching =
            target->deps.external.template get<dAttackMachineSimulation::State>().m_currentState
            == DAttackState::HitFlinch;
        reported.events.push_back(brawlerAttack::HitEvent{
            detected.struckRootBodyId,
            targetFlinching ? staticData.m_projectileHitOnFlinchReaction
                            : staticData.m_projectileHitReaction,
            normalisedXY(slot.spawnDir, glm::vec2(1.f, 0.f)),
            projectileDirectionWorld(slot.spawnDir),
            kAttackIds.first });
    }
}

} // namespace brawlerProjectile
