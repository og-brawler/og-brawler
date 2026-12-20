#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/AttackChoice-rationale.md

#include <cmath>
#include <cstdint>

#include <glm/common.hpp>
#include <glm/ext/scalar_constants.hpp>
#include <glm/geometric.hpp>
#include <glm/vec2.hpp>

#include "OGBrawler/Presentation/SimTrigAcos.h"

namespace brawlerPresentation
{

inline constexpr float kStandingStillMoveLength = 0.00001f;
inline constexpr float kForwardConeHalfAngleRad = glm::pi<float>() / 6.f;
inline constexpr float kBackpedalConeHalfAngleRad = glm::pi<float>() / 18.f;

inline constexpr std::uint8_t kRightSwingSequence = 0;
inline constexpr std::uint8_t kLeftSwingSequence = 1;
inline constexpr std::uint8_t kForwardSwingSequence = 4;

constexpr float turnOf(const glm::vec2& aim, const glm::vec2& move)
{
    return aim.y * move.x - aim.x * move.y;
}

constexpr float signOf(float value)
{
    return value > 0.f ? 1.f : (value < 0.f ? -1.f : 0.f);
}

constexpr std::uint8_t swingSequenceOfAngle(float unsignedAngleRad, float turn)
{
    if (unsignedAngleRad < kForwardConeHalfAngleRad)
        return kForwardSwingSequence;
    if (unsignedAngleRad > glm::pi<float>() - kBackpedalConeHalfAngleRad)
        return kForwardSwingSequence;
    const float signedAngle = signOf(turn) * unsignedAngleRad;
    return signedAngle < -kForwardConeHalfAngleRad ? kLeftSwingSequence : kRightSwingSequence;
}

inline std::uint8_t swingSequenceFor(const glm::vec2& aimWorld, const glm::vec2& moveWorld)
{
    if (glm::length(moveWorld) < kStandingStillMoveLength)
        return kForwardSwingSequence;
    const glm::vec2 moveN = glm::normalize(moveWorld);
    const glm::vec2 moveXY = glm::normalize(moveN);
    const glm::vec2 aimXY = glm::normalize(aimWorld);
    const float dotXY = glm::clamp(glm::dot(aimXY, moveXY), -1.f, 1.f);
    return swingSequenceOfAngle(simTrigPort::acos(dotXY), turnOf(aimXY, moveXY));
}

static_assert(turnOf(glm::vec2(0.f, 1.f), glm::vec2(-1.f, 0.f)) < 0.f
        && turnOf(glm::vec2(0.f, 1.f), glm::vec2(1.f, 0.f)) > 0.f
        && swingSequenceOfAngle(glm::pi<float>() / 2.f, turnOf(glm::vec2(0.f, 1.f), glm::vec2(-1.f, 0.f))) == kLeftSwingSequence
        && swingSequenceOfAngle(glm::pi<float>() / 2.f, turnOf(glm::vec2(0.f, 1.f), glm::vec2(1.f, 0.f))) == kRightSwingSequence,
    "brawlerPresentation::turnOf: in the authored ground plane (X = the left at yaw 0, Y = forward), a move to the aim's RIGHT "
    "(aim +Y, move -X) has a negative turn and gives the LEFT swing, sequence 1; a move to the aim's left gives the "
    "right swing, 0. It is simFrame::turnComponent(cross(aim, move)) of og-brawler's "
    "DAttackDirectionClassifier.h:109 after the authored-to-sim map (X to simFrame::kLeft, Y to kForward). Was "
    "AttackChoice-rationale.md section 2, the sign.");

static_assert(swingSequenceOfAngle(kForwardConeHalfAngleRad * 0.999f, -1.f) == kForwardSwingSequence
        && swingSequenceOfAngle(kForwardConeHalfAngleRad, -1.f) == kRightSwingSequence
        && swingSequenceOfAngle(kForwardConeHalfAngleRad * 1.001f, -1.f) == kLeftSwingSequence
        && swingSequenceOfAngle(kForwardConeHalfAngleRad, 1.f) == kRightSwingSequence,
    "brawlerPresentation::swingSequenceOfAngle: the forward cone is strict (an unsigned angle under 30 degrees is the "
    "forward swing), and a signed angle of exactly -30 degrees lands on the RIGHT swing (strict '<'), as og-brawler's "
    "DAttackDirectionClassifier.h:95 and :115. Was AttackChoice-rationale.md section 2, the forward cone.");

static_assert(swingSequenceOfAngle(glm::pi<float>() - kBackpedalConeHalfAngleRad * 0.999f, -1.f) == kForwardSwingSequence
        && swingSequenceOfAngle(glm::pi<float>() - kBackpedalConeHalfAngleRad * 0.999f, 1.f) == kForwardSwingSequence
        && swingSequenceOfAngle(glm::pi<float>(), 0.f) == kForwardSwingSequence
        && swingSequenceOfAngle(glm::pi<float>() - kBackpedalConeHalfAngleRad * 1.001f, -1.f) == kLeftSwingSequence
        && swingSequenceOfAngle(glm::pi<float>() - kBackpedalConeHalfAngleRad * 1.001f, 1.f) == kRightSwingSequence,
    "brawlerPresentation::swingSequenceOfAngle: within 10 degrees of dead-behind is the forward swing whatever the turn's "
    "sign, because that region is tested on the UNSIGNED angle before the sign is read (og-brawler's "
    "DAttackDirectionClassifier.h:99-106: dead-behind is a sign singularity). Was AttackChoice-rationale.md section 2, "
    "the order of the regions.");

} // namespace brawlerPresentation
