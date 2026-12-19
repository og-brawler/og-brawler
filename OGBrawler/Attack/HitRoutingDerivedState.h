#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/HitRoutingDerivedState-rationale.md · docs/HitRoutingDerivedState-guards.md

#include <cstddef>
#include <type_traits>
#include <vector>

#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"

namespace brawlerHitRouting::derivedState
{

inline constexpr std::size_t kReportedHitsReservation = 8u;

struct ReportedHits
{
    ReportedHits() { events.reserve(kReportedHitsReservation); }

    std::vector<brawlerAttack::HitEvent> events;
    bool attackerGuardBlocked = false;
};

static_assert(std::is_same_v<decltype(ReportedHits::events), std::vector<brawlerAttack::HitEvent>>,
    "brawlerHitRouting::derivedState::ReportedHits::events stays a growable std::vector: kReportedHitsReservation is "
    "a reservation that may grow, not a cap, and one attacker can report more events than it in one tick. "
    "Was A12's reservation rule.");

class InboundHit
{
public:
    bool wasHitThisTick          = false;
    bool wasGuardBlockedThisTick = false;

    HitReactionKind reactionKind   = HitReactionKind::Stun;
    float           knockbackSpeed = 0.f;
    float           flinchDuration = 0.f;
    glm::vec2       hitDirectionXY{0.f};
    glm::vec3       hitDirectionWorld{0.f};
};

} // namespace brawlerHitRouting::derivedState
