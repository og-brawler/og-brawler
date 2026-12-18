#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/RadialHitReport-rationale.md · docs/RadialHitReport-guards.md

#include "OGSimulation/OGAssert.h"
#include "OGSimulation/SimulationFrame.h"
#include "OGSimulation/SimTrig.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSimulation.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attack/HitRoutingDerivedState.h"
#include "OGBrawler/Attack/HitTargets.h"
#include "OGBrawler/Attack/AttackId.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "OGBrawler/Attacks/Radial/RadialStaticData.h"
#include "OGBrawler/Attack/HitDirection.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "glm/vec4.hpp"
#include "glm/mat4x4.hpp"
#include "glm/geometric.hpp"
#include "glm/gtc/matrix_transform.hpp"

namespace brawlerRadial
{

using brawlerAttack::normalisedXY;

template <typename HandleT>
glm::mat4 attackerAimRotation(const HandleT& attacker)
{
    const dAttackRadialSimulation::InitialConditions& ic =
        attacker.deps.external.template get<dAttackRadialSimulation::InitialConditions>();
    constexpr glm::vec3 aimFallbackAxis = simFrame::withHeight(glm::vec3(0.f), -1.f);
    static_assert(simFrameDetail::sameBits(aimFallbackAxis, glm::vec3(0.f, -1.f, 0.f)),
        "aimFallbackAxis must stay (0,-1,0) with +0 zeros: the same constant as the machine's near-pole turn axis (not the stored axis, which is toAngleAxis's), used here only when the stored initialAimRotationAxis is zero. "
        "Not simFrame::kTurnAxis or kUp: they are +Y since og-sim-metres-yup task 26, and rotate(a, +Y) is rotate(-a, -Y), a mirrored fallback aim. "
        "Not -simFrame::kUp or kUp * -1.f: their -0 zeros differ from the machine's axis. "
        "Was the chart-P simFrame::kTurnAxis.");
    const glm::vec3 axis =
        (glm::dot(ic.initialAimRotationAxis, ic.initialAimRotationAxis) > 0.f)
            ? ic.initialAimRotationAxis
            : aimFallbackAxis;
    return simTrig::rotate(glm::mat4(1.f), ic.initialAimAngle, axis);
}

template <typename HandleT>
glm::vec2 attackerAimXY(const HandleT& attacker)
{
    constexpr glm::vec4 forward4(simFrame::kForward, 0.f);
    const glm::vec3 aim = glm::vec3(attackerAimRotation(attacker) * forward4);
    return normalisedXY(aim, glm::vec2(1.f, 0.f));
}

template <typename HandleT>
glm::vec2 directionAwayFromAttacker(const HandleT& attacker,
                                    const HandleT& target)
{
    const glm::vec3 attackerPosition =
        attacker.deps.external.template get<brawlerMovementSimulation::State>().bodyState.position;
    const glm::vec3 targetPosition =
        target.deps.external.template get<brawlerMovementSimulation::State>().bodyState.position;
    return normalisedXY(targetPosition - attackerPosition, attackerAimXY(attacker));
}

template <typename HandleT>
glm::vec3 meleeDirectionWorld(const MeleeHitReactionSpec& spec,
                              const glm::vec3& swingTangent,
                              const HandleT& attacker,
                              const HandleT& target)
{
    const bool authored = spec.directionSource == HitDirectionSource::AuthoredInSwingFrame;
    const bool authoredUsable =
        glm::dot(spec.authoredDirection, spec.authoredDirection) > 0.f;
    OG_CHECK(!authored || authoredUsable,
        "brawlerRadial::meleeDirectionWorld - a row whose directionSource is "
        "AuthoredInSwingFrame must author a NON-ZERO authoredDirection. This function normalises "
        "it, so a zero vector is a NaN knockback direction; the row falls back to the "
        "swing tangent instead.");
    if (authored && authoredUsable)
        return glm::normalize(glm::mat3(attackerAimRotation(attacker)) * spec.authoredDirection);
    const glm::vec2 xy = simFrame::planar(swingTangent);
    // ⛔G-01  docs/RadialHitReport-guards.md
    return glm::dot(xy, xy) > 0.f
        ? glm::normalize(swingTangent)
        : simFrame::compose(directionAwayFromAttacker(attacker, target), 0.f);
}

template <typename HandleT>
void reportHits(const HandleT& attacker,
                const brawlerAttack::HitTargets<HandleT>& targets,
                const simulatableBrawler::StaticData& staticData,
                brawlerHitRouting::derivedState::ReportedHits& reported)
{
    const auto& radialDerived =
        attacker.deps.externalDerived.template get<dAttackRadialSimulation::DerivedState>();
    if (radialDerived.getGuardBlockedThisTick())
    {
        // ⛔G-04  docs/RadialHitReport-guards.md
        reported.attackerGuardBlocked = true;
    }
    if (radialDerived.getHitsThisTick().empty())
        return;

    const unsigned int sequenceId =
        attacker.deps.external.template get<dAttackRadialSimulation::State>().currenSequenceId;
    OG_CHECK(isRealAttackSequence(sequenceId)
          && sequenceId < staticData.m_hitReactions.size(),
        "brawlerRadial::reportHits - a radial DAMAGING hit was "
        "registered while the attacker's wire currenSequenceId is not a row of "
        "m_hitReactions. The reaction table is indexed by sequence id and the "
        "constructor asserts it covers m_attackSequences, so this is either a hit "
        "raised under brawlerRadial::kOtherAttackStarted (the radial sim early-returns on it and "
        "must raise none) or a table that stopped matching the sequence list.");
    if (!isRealAttackSequence(sequenceId)
        || sequenceId >= staticData.m_hitReactions.size())
        return;
    const MeleeHitReactionSpec& spec = staticData.m_hitReactions[sequenceId];

    // ⛔G-02  docs/RadialHitReport-guards.md
    for (const auto& hit : radialDerived.getHitsThisTick())
    {
        const HandleT* target = targets.findByRootBody(hit.hitRootBodyId);
        if (target == nullptr || target->id == attacker.id)
            continue;
        // ⛔G-03  docs/RadialHitReport-guards.md
        reported.events.push_back(brawlerAttack::HitEvent{
            hit.hitRootBodyId,
            spec.reaction,
            normalisedXY(hit.swingTangent,
                         directionAwayFromAttacker(attacker, *target)),
            meleeDirectionWorld(spec, hit.swingTangent, attacker, *target),
            sequenceId });
    }
}

} // namespace brawlerRadial
