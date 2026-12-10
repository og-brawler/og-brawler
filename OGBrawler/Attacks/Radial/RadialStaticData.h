#pragma once
// SPDX-License-Identifier: BUSL-1.1

#include <cstdint>
#include <type_traits>
#include <vector>
#include "glm/vec3.hpp"
#include "OGSimulation/OGTypes.h"
#include "OGSimulation/SimulationFrame.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSequence.h"
#include "OGBrawler/Attacks/Radial/DAttackCircle.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSimulation.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "OGSimulation/OGAssert.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerRadial
{

// [og-ground-aligned-attacks task 9, OQ15] Where a melee row's 3-D knockback direction comes from.
// StaticData only: never on the wire, so the underlying type is free to change.
// [og-brawler-feature-separation A12a, OQ6] Moved here from the core HitReaction.h.
enum class HitDirectionSource : uint8_t
{
    SwingTangent = 0,         // the hit's swing tangent (the default, and every shipped row)
    AuthoredInSwingFrame = 1, // MeleeHitReactionSpec::authoredDirection, rotated by the attacker's radial IC
};

// [og-brawler-feature-separation A12a, OQ6] A melee row: the core reaction, and where the hit's
// knockback direction comes from. The two direction members were the core HitReactionSpec's
// until A12a; only melee rows read them.
struct MeleeHitReactionSpec
{
    HitReactionSpec reaction;
    // [og-ground-aligned-attacks task 9, OQ15] APPENDED with defaults, so every row that authors
    // only { kind, speed, lockout } (authoredReactions below, the tests) keeps the swing tangent.
    // authoredDirection is in SWING-FRAME coordinates: simFrame::kForward is the attacker's aim and
    // simFrame::kUp its ground normal (the frame the radial IC rotates into). It is read only when
    // directionSource is AuthoredInSwingFrame, and must then be non-zero (routing normalises it).
    // Neither member is serialized.
    HitDirectionSource directionSource = HitDirectionSource::SwingTangent;
    glm::vec3 authoredDirection{0.f};
};

inline DAttackCircle authoredCircle()
{
    return DAttackCircle(6.f, 0.9f, 3.f, 0.7f, true, 1.f);
}

inline std::vector<DAttackRadialSequence> authoredSequences()
{
    return std::vector<DAttackRadialSequence>(
            {
                { // from idle to leftAttack
                    {
                        { 0.f, 4.f * PI / 8.f, DAttackRadialSequenceState::WindUp },
                        { 0.3f, 2.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.4f, 1.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.5f, -1.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.6f, -3.f * PI / 8.f, DAttackRadialSequenceState::WindDown }
                    }
                    , 0.1f, simFrame::kTurnAxis
                },
                { // from idle to rightAttack
                    {
                        { 0.f, -4.f * PI / 8.f, DAttackRadialSequenceState::WindUp },
                        { 0.3f, -2.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.4f, -1.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.5f, 1.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.6f, 3.f * PI / 8.f, DAttackRadialSequenceState::WindDown }
                    }
                    , 0.1f, simFrame::kTurnAxis
                },
                { // from leftAttack to leftAttack
                    {
                        { 0.f,   (-16.f * PI / 8.f) + (12.f * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.1f,  (-16.f * PI / 8.f) + (10.f * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.15f, (-16.f * PI / 8.f) + (8.f  * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.2f,  (-16.f * PI / 8.f) + (6.f  * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.25f, (-16.f * PI / 8.f) + (4.f  * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.3f,  (-16.f * PI / 8.f) + (2.f  * PI / 8.f), DAttackRadialSequenceState::Damaging },
                        { 0.4f,  (-16.f * PI / 8.f) - (1.f  * PI / 8.f), DAttackRadialSequenceState::WindDown }
                    }
                    , 0.1f, simFrame::kTurnAxis
                },
                { // from rightAttack to rightAttack
                    {
                        { 0.f,   (16.f * PI / 8.f) - (12.f * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.1f,  (16.f * PI / 8.f) - (10.f * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.15f, (16.f * PI / 8.f) - (8.f  * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.2f,  (16.f * PI / 8.f) - (6.f  * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.25f, (16.f * PI / 8.f) - (4.f  * PI / 8.f), DAttackRadialSequenceState::WindUp },
                        { 0.3f,  (16.f * PI / 8.f) - (2.f  * PI / 8.f), DAttackRadialSequenceState::Damaging },
                        { 0.4f,  (2.f * PI) + (1.f * PI / 8.f),           DAttackRadialSequenceState::WindDown }
                    }
                    , 0.1f, simFrame::kTurnAxis
                },
                { // from idle to rightAttack (vertical)
                    {
                        { 0.0f,   8.f * PI / 8.f, DAttackRadialSequenceState::WindUp },
                        { 0.3f,   2.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.4f,  -1.f * PI / 8.f, DAttackRadialSequenceState::Damaging },
                        { 0.42f, -1.5f * PI / 8.f, DAttackRadialSequenceState::WindDown }
                    }
                    , 0.1f, simFrame::kVerticalTurnAxis
                }
            }
        );
}

inline std::vector<MeleeHitReactionSpec> authoredReactions()
{
    return std::vector<MeleeHitReactionSpec>(
            {
                /*0 right           */ { { HitReactionKind::Knockback, 20.f, 0.f  } },
                /*1 left            */ { { HitReactionKind::Knockback, 20.f, 0.f  } },
                /*2 left -> left    */ { { HitReactionKind::Knockback, 20.f, 0.f  } },
                /*3 right -> right  */ { { HitReactionKind::Knockback, 20.f, 0.f  } },
                /*4 forward/overhead*/ { { HitReactionKind::Stun,         0.f,  0.72f } }
            }
        );
}

// [og-brawler-feature-separation A8] THE RADIAL ATTACK'S STATIC DATA, AS ONE SET: the circle, the
// sequences and the reactions, built by the factories above, and the radial simulation's static
// data, whose two references are bound to THIS set's own sequences and circle.
// `simulatableBrawler::StaticData` holds one as `m_radial`; its members of the same names are
// references into it. The members keep the names they had there, so the reaction-count check
// below reads as it did in that constructor.
class StaticDataSet
{
public:
    StaticDataSet()
        : m_attackCircle(authoredCircle())
        , m_attackSequences(authoredSequences())
        , m_hitReactions(authoredReactions())
        , m_attackSimulationStaticData(m_attackSequences, m_attackCircle)
    {
        OG_CHECK(m_hitReactions.size() == m_attackSequences.size(),
            "simulatableBrawler::StaticData - m_hitReactions is INDEXED BY ATTACK SEQUENCE ID and "
            "must carry exactly one row per entry of m_attackSequences. A hit raised under a sequence "
            "with no row fails the report's own index check in brawlerRadial::reportHits (from "
            "brawlerRadial::HitDetectionSystem::preIntegrate), and with checks off it is dropped; a row with no "
            "sequence is a reaction nothing can ever deliver. The two lists are authored ADJACENT, "
            "in brawlerRadial::authoredSequences and authoredReactions (RadialStaticData.h), for "
            "this reason - add the swing and its reaction in the same edit.");
    }

    StaticDataSet(const StaticDataSet&) = delete;
    StaticDataSet(StaticDataSet&&) = delete;
    StaticDataSet& operator=(const StaticDataSet&) = delete;
    StaticDataSet& operator=(StaticDataSet&&) = delete;

    DAttackCircle m_attackCircle;
    std::vector<DAttackRadialSequence> m_attackSequences;
    std::vector<MeleeHitReactionSpec> m_hitReactions;
    dAttackRadialSimulation::StaticData m_attackSimulationStaticData;
};

static_assert(!std::is_copy_constructible_v<StaticDataSet> && !std::is_move_constructible_v<StaticDataSet>
    && !std::is_copy_assignable_v<StaticDataSet> && !std::is_move_assignable_v<StaticDataSet>,
    "brawlerRadial::StaticDataSet - m_attackSimulationStaticData holds references into this set's own "
    "m_attackSequences and m_attackCircle, and simulatableBrawler::StaticData's reference members are "
    "bound into this set. A copy or a move binds them to the SOURCE set, which dangle once it is "
    "destroyed: keep all four special members deleted.");

} // namespace brawlerRadial

OGSIM_OPTIMIZE_ON
