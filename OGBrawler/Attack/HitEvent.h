#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/HitEvent-rationale.md · docs/HitEvent-guards.md

#include <algorithm>
#include <cstddef>
#include <type_traits>
#include <vector>

#include "OGSimulation/BodyId.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"

namespace brawlerAttack
{

struct HitEvent
{
    BodyId targetRootBodyId{};
    HitReactionSpec spec{};
    glm::vec2 directionXY{0.f};
    glm::vec3 directionWorld{0.f};
    unsigned int attackId = 0u;
};

inline constexpr std::size_t kReportedHitsReservation = 8u;

struct ReportedHits
{
    ReportedHits() { events.reserve(kReportedHitsReservation); }

    std::vector<HitEvent> events;
    bool attackerGuardBlocked = false;
};

static_assert(std::is_same_v<decltype(ReportedHits::events), std::vector<HitEvent>>,
    "brawlerAttack::ReportedHits::events stays a growable std::vector: kReportedHitsReservation is a "
    "reservation that may grow, not a cap, and one attacker can report more events than it in one tick. "
    "Was A12's reservation rule.");

struct AttackerHitEvent
{
    unsigned int attackerId = 0u;
    HitEvent event{};
};

inline void orderForApplication(std::vector<AttackerHitEvent>& events)
{
    // ⛔G-01  docs/HitEvent-guards.md
    std::stable_sort(events.begin(), events.end(),
        [](const AttackerHitEvent& a, const AttackerHitEvent& b)
        {
            const auto precedenceA = static_cast<std::underlying_type_t<SameTickPrecedence>>(a.event.spec.sameTickPrecedence);
            const auto precedenceB = static_cast<std::underlying_type_t<SameTickPrecedence>>(b.event.spec.sameTickPrecedence);
            if (precedenceA != precedenceB)
                return precedenceA < precedenceB;
            if (a.attackerId != b.attackerId)
                return a.attackerId < b.attackerId;
            return a.event.attackId < b.event.attackId;
        });
}

} // namespace brawlerAttack
