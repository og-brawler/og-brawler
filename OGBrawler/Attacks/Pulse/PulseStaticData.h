#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PulseStaticData-rationale.md

#include <cstdint>

#include "OGBrawler/Attack/HitReaction.h"

namespace brawlerPulse
{

struct StaticDataSet
{
    float radius = 3.f;
    std::uint32_t cooldownTicks = 60u;
    HitReactionSpec reaction{ HitReactionKind::Knockback, 6.f, 0.4f, SameTickPrecedence::Normal };
};

} // namespace brawlerPulse
