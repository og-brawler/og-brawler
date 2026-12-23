#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerPresentationInput-rationale.md

#include <cstdint>
#include <optional>

#include <glm/ext/quaternion_float.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include "OGBrawler/Presentation/InputIntent.h"
#include "OGBrawler/SimCharacterId.h"

namespace brawlerPresentation
{

enum class PresentedMachineState : std::uint8_t
{
    Attacking,
    Idle,
    GuardFlinch,
    HitFlinch,
};

enum class PresentedHitReaction : std::uint8_t
{
    Stun,
    Knockback,
};

inline constexpr std::uint32_t kNoSwingSequence = 0xFFFFFFFFu;
inline constexpr std::uint32_t kThrowSequence = 0xFFFFFFFEu;
inline constexpr std::uint32_t kNoTriggeredAction = 0u;

inline constexpr std::uint32_t kPresentationFlagLocal = 1u << 0;
inline constexpr std::uint32_t kPresentationFlagSupported = 1u << 1;
inline constexpr std::uint32_t kPresentationFlagFrozen = 1u << 2;
inline constexpr std::uint32_t kPresentationFlagRingedOut = 1u << 3;

struct PresentationClock
{
    std::uint32_t displayTick = 0u;
    float stepSeconds = 0.f;
};

struct NewestInputActions
{
    bool attackLeft = false;
    bool attackRight = false;
    std::uint32_t triggeredActionId = kNoTriggeredAction;
    std::optional<std::uint32_t> appliesAtTick;
};

struct PredictedAttack
{
    std::uint32_t swingSequence = kNoSwingSequence;
    std::uint32_t startsAtTick = 0u;

    constexpr bool operator==(const PredictedAttack&) const = default;
};

struct WalkProgress
{
    std::uint32_t ticks = 1u;
    glm::vec2 startMoveWorld{0.f, 0.f};
    glm::vec2 startAimWorld{0.f, 1.f};
};

struct MoveEdge
{
    std::uint32_t atTick = 0u;
    glm::vec2 lastMoveWorld{0.f, 0.f};

    bool operator==(const MoveEdge&) const = default;
};

struct GroundChange
{
    std::uint32_t atTick = 0u;
    glm::vec3 normalBefore{0.f, 1.f, 0.f};
    float rootHeightBefore = 0.f;
    std::optional<glm::vec3> pointBefore{};

    bool operator==(const GroundChange&) const = default;
};

struct PresentationInput
{
    SimCharacterId simId = SimCharacterId::None;
    PresentationClock clock;
    std::uint32_t flags = 0u;
    glm::vec3 root{0.f, 0.f, 0.f};
    glm::quat facing{1.f, 0.f, 0.f, 0.f};
    glm::vec3 guardUp{0.f, 1.f, 0.f};
    glm::vec2 simFacingWorld{0.f, 1.f};
    glm::vec2 planarVelocityWorld{0.f, 0.f};
    PresentedMachineState machineState = PresentedMachineState::Idle;
    PresentedHitReaction hitReaction = PresentedHitReaction::Stun;
    std::uint8_t hitTargetCount = 0u;
    std::uint32_t swingSequence = kNoSwingSequence;
    std::int32_t ticksInState = 0;
    std::int32_t swingTicks = 0;
    std::uint32_t respawnAtTick = 0u;
    std::optional<InputIntent> intent;
    std::optional<NewestInputActions> newestInputActions;
    glm::quat simFacing{1.f, 0.f, 0.f, 0.f};
    std::optional<WalkProgress> walk;
    std::optional<PredictedAttack> predictedAttack;
    glm::quat swingFrame{1.f, 0.f, 0.f, 0.f};
    glm::vec3 groundNormal{0.f, 1.f, 0.f};
    glm::vec3 groundPoint{0.f, 0.f, 0.f};
    std::optional<MoveEdge> moveEdge;
    std::optional<GroundChange> groundChange;
    std::optional<GroundChange> groundChangeBefore;
};

constexpr bool hasFlag(const PresentationInput& input, std::uint32_t flag)
{
    return (input.flags & flag) != 0u;
}

constexpr bool isSwing(const PresentationInput& input)
{
    return input.machineState == PresentedMachineState::Attacking && input.swingSequence != kNoSwingSequence
        && input.swingSequence != kThrowSequence;
}

static_assert(!isSwing(PresentationInput{}) && !isSwing(PresentationInput{.machineState = PresentedMachineState::Attacking})
        && !isSwing(PresentationInput{.machineState = PresentedMachineState::Attacking, .swingSequence = kThrowSequence})
        && isSwing(PresentationInput{.machineState = PresentedMachineState::Attacking, .swingSequence = 4u})
        && !isSwing(PresentationInput{.machineState = PresentedMachineState::Idle, .swingSequence = 4u}),
    "brawlerPresentation::isSwing: a swing is the Attacking state with a real sequence id; no sequence and the throw's "
    "sentinel are not swings, and a sequence left in another state is not one either. Was the rule of "
    "BrawlerPresentationInput-rationale.md section 2.");

} // namespace brawlerPresentation
