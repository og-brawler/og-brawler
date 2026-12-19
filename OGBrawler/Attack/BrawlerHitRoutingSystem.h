#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerHitRoutingSystem-rationale.md · docs/BrawlerHitRoutingSystem-guards.md

#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/SystemDependencies.h"
#include "OGSimulation/SystemRoleAffinity.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attack/HitRoutingDerivedState.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "OGBrawler/Movement/MovementQueries.h"
#include "OGSimulation/OGAssert.h"
#include "OGSimulation/SimulationFrame.h"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "glm/vec4.hpp"
#include "glm/mat4x4.hpp"
#include "glm/geometric.hpp"
#include "glm/common.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "OGSimulation/SimTrig.h"

namespace brawlerHitRouting
{
    class System
    {
    public:
        static constexpr SystemRoleAffinity kRoleAffinity = SystemRoleAffinity::AllRoles;

        struct PreIntegrateDependencies
        {
            using Owned           = OwnedDeps<>;
            using External        = ExternalDeps<>;
            using OwnedDerived    = OwnedDeps<brawlerHitRouting::derivedState::InboundHit, brawlerHitRouting::derivedState::ReportedHits>;
            using ExternalDerived = ExternalDeps<>;
            Owned owned; External external; OwnedDerived ownedDerived; ExternalDerived externalDerived;
        };
        using PreIntegrate = SystemDependencies<SimulatableDependencies<SimulatableBrawler, PreIntegrateDependencies>>;

        struct OnCharacterRegisteredDependencies
        {
            using Owned           = OwnedDeps<>;
            using External        = ExternalDeps<>;
            using OwnedDerived    = OwnedDeps<>;
            using ExternalDerived = ExternalDeps<>;
            using Constants       = SimulatableConstants<simulatableBrawler::CharacterBindings>;
            Owned owned; External external; OwnedDerived ownedDerived; ExternalDerived externalDerived;
        };
        using OnCharacterRegistered =
            SystemDependencies<SimulatableDependencies<SimulatableBrawler, OnCharacterRegisteredDependencies>>;

        using OnCharacterUnregistered = SystemDependencies<>;

        // ⛔G-01  docs/BrawlerHitRoutingSystem-guards.md
        void preIntegrate(const SimulationTimeStep& /*step*/,
                          SystemView<PreIntegrate> view,
                          const simulatableBrawler::StaticData& staticData)
        {
            auto characters = view.of<SimulatableBrawler>();
            // ⛔G-02  docs/BrawlerHitRoutingSystem-guards.md
            auto ordered = characters.sortedById();

            for (auto& character : ordered)
            {
                auto& slice = character.deps.ownedDerived.edit<brawlerHitRouting::derivedState::InboundHit>();
                // ⛔G-03  docs/BrawlerHitRoutingSystem-guards.md
                slice = brawlerHitRouting::derivedState::InboundHit{};
            }

            std::vector<brawlerAttack::AttackerHitEvent> events;
            for (const auto& character : ordered)
            {
                for (const brawlerAttack::HitEvent& event :
                     character.deps.ownedDerived.get<brawlerHitRouting::derivedState::ReportedHits>().events)
                    events.push_back(brawlerAttack::AttackerHitEvent{ character.id, event });
            }
            brawlerAttack::orderForApplication(events);

            for (const auto& [attackerId, event] : events)
            {
                const auto found = this->m_byRootBodyId.find(event.targetRootBodyId.value);
                if (found == this->m_byRootBodyId.end())
                    continue;
                const unsigned int targetId = found->second;
                if (targetId == attackerId)
                    continue;
                auto target = characters.at(targetId);
                resolveHitReaction(staticData, event.spec, event.directionXY, event.directionWorld,
                    target.deps.ownedDerived.edit<brawlerHitRouting::derivedState::InboundHit>());
            }

            for (auto& character : ordered)
            {
                if (character.deps.ownedDerived.get<brawlerHitRouting::derivedState::ReportedHits>().attackerGuardBlocked)
                {
                    // ⛔G-11  docs/BrawlerHitRoutingSystem-guards.md
                    character.deps.ownedDerived.edit<brawlerHitRouting::derivedState::InboundHit>().wasGuardBlockedThisTick = true;
                }
            }

            for (auto& character : ordered)
            {
                auto& [reportedEvents, reportedGuardBlocked] =
                    character.deps.ownedDerived.edit<brawlerHitRouting::derivedState::ReportedHits>();
                // ⛔G-09  docs/BrawlerHitRoutingSystem-guards.md
                reportedEvents.clear();
                reportedGuardBlocked = false;
            }
        }

        void onCharacterRegistered(unsigned int id,
                                   SystemView<OnCharacterRegistered> view,
                                   const simulatableBrawler::StaticData& /*staticData*/)
        {
            const auto character = view.of<SimulatableBrawler>().at(id);
            const uint32_t rootBodyId = character.constant<simulatableBrawler::CharacterBindings>().capsuleBodyId.value;
            this->m_byRootBodyId[rootBodyId] = character.id;
        }

        void onCharacterUnregistered(unsigned int id,
                                     SystemView<OnCharacterUnregistered> /*view*/,
                                     const simulatableBrawler::StaticData& /*staticData*/)
        {
            for (auto mapIt = this->m_byRootBodyId.begin(); mapIt != this->m_byRootBodyId.end(); )
            {
                if (mapIt->second == id)
                    mapIt = this->m_byRootBodyId.erase(mapIt);
                else
                    ++mapIt;
            }
        }

    private:
        static void resolveHitReaction(const simulatableBrawler::StaticData& staticData,
                                       const HitReactionSpec& spec,
                                       const glm::vec2& directionXY,
                                       const glm::vec3& directionWorld,
                                       brawlerHitRouting::derivedState::InboundHit& slice)
        {
            const float dwell = brawlerMovement::knockbackDwell(
                staticData.m_movementStaticData, spec.knockbackSpeed, spec.lockoutDuration);

            const bool knockback = spec.kind == HitReactionKind::Knockback;
            slice.wasHitThisTick = true;
            slice.reactionKind   = spec.kind;
            slice.knockbackSpeed = knockback ? spec.knockbackSpeed : 0.f;
            slice.hitDirectionXY = knockback ? directionXY : glm::vec2(0.f);
            slice.hitDirectionWorld = knockback ? directionWorld : glm::vec3(0.f);
            slice.flinchDuration = knockback ? dwell : spec.lockoutDuration;
        }

        // ⛔G-10  docs/BrawlerHitRoutingSystem-guards.md
        std::unordered_map<uint32_t, unsigned int> m_byRootBodyId;
    };
} // namespace brawlerHitRouting
