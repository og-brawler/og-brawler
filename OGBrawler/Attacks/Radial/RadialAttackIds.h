#pragma once
// SPDX-License-Identifier: BUSL-1.1

#include <limits>
#include "OGBrawler/Attack/AttackId.h"

namespace brawlerRadial
{

inline constexpr brawlerAttack::AttackIdRange kAttackIds{ 0u, 5u };

// ⛔G-07  docs/RadialMachine-guards.md
inline constexpr unsigned int kOtherAttackStarted = std::numeric_limits<unsigned int>::max() - 1u;

static_assert(!kAttackIds.contains(kOtherAttackStarted) && kOtherAttackStarted != InvalidAttackSequenceId,
	"brawlerRadial::kOtherAttackStarted is a sentinel, outside the radial's own ids and not 'no attack': the radial "
	"simulation early-returns on it and every sequence-table lookup is gated off it");

} // namespace brawlerRadial
