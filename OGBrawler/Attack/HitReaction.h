#pragma once
// SPDX-License-Identifier: BUSL-1.1

#include <cstdint>

#include "glm/vec3.hpp"

enum class HitReactionKind : uint8_t
{
	Stun = 0,
	Knockback = 1,
};

static_assert(sizeof(HitReactionKind) == 1u
	&& static_cast<uint8_t>(HitReactionKind::Stun) == 0u
	&& static_cast<uint8_t>(HitReactionKind::Knockback) == 1u,
	"HitReactionKind - this enumerator rides dAttackMachineSimulation::State::m_hitReaction ON THE "
	"WIRE as ONE BYTE. Stun MUST stay 0: injectCorrectionState DEFAULT-CONSTRUCTS the State before "
	"readInto, and every test peer builds one, so a zero byte has to mean the pre-task-27 HitFlinch "
	"behaviour (freeze in place) rather than a knockback with no speed and no direction. Widening "
	"the underlying type is a wire change and re-prices SimulatableBrawlerTest.cpp and "
	"RoundVsPacketBudgetTest.cpp; a THIRD kind (Launch, Crumple, Stagger) is neither - it is one "
	"more enumerator here and one more row in simulatableBrawler::StaticData::m_hitReactions.");

// [og-brawler-feature-separation A12a, Q22] Which reaction a target takes when more than one lands on
// it in one tick. StaticData only: never on the wire. brawlerAttack's order of application
// (HitEvent.h) sorts on the underlying value, lowest first, so the last one applied is taken.
enum class SameTickPrecedence : std::uint8_t
{
	Normal = 0,     // among Normal reactions on one target on one tick, the later attacker id's is taken
	Overriding = 1, // replaces every Normal reaction that lands on the same target on the same tick
};

struct HitReactionSpec
{
	HitReactionKind kind = HitReactionKind::Stun;
	float knockbackSpeed = 0.f;
	float lockoutDuration = 0.f;
	// [og-brawler-feature-separation A12a, OQ6] directionSource and authoredDirection, appended here
	// by og-ground-aligned-attacks task 9, moved to the radial's brawlerRadial::MeleeHitReactionSpec
	// (RadialStaticData.h), which holds this row; a projectile row cannot carry them.
	// [og-brawler-feature-separation A12a] APPENDED with its default, so every positional
	// { kind, speed, lockout } row keeps Normal. Not serialized.
	SameTickPrecedence sameTickPrecedence = SameTickPrecedence::Normal;
};
