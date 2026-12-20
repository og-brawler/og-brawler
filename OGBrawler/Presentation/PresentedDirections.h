#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PresentedDirections-rationale.md

#include <cmath>
#include <cstdint>
#include <optional>

#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec2.hpp>

#include "OGBrawler/Presentation/AttackChoice.h"
#include "OGBrawler/Presentation/BrawlerPresentationInput.h"
#include "OGBrawler/Presentation/InputIntent.h"

namespace brawlerPresentation
{

struct PresentedDirections
{
    float facingYawDeg = 0.f;
    glm::vec2 moveBody{0.f, 0.f};
    std::uint8_t previewSequence = kForwardSwingSequence;
    bool fromInput = false;
};

inline float yawDegOf(const glm::vec2& directionWorld)
{
    return glm::degrees(std::atan2(directionWorld.x, directionWorld.y));
}

inline glm::vec2 directionOfYaw(float yawDeg)
{
    const float yawRad = glm::radians(yawDeg);
    return glm::vec2(std::sin(yawRad), std::cos(yawRad));
}

inline glm::vec2 bodyOf(const glm::vec2& world, float facingYawDeg)
{
    const float yawRad = glm::radians(facingYawDeg);
    const float s = std::sin(yawRad);
    const float c = std::cos(yawRad);
    return glm::vec2(world.x * c - world.y * s, world.x * s + world.y * c);
}

inline PresentedDirections presentedDirectionsOf(bool inputMayDrive, float simFacingYawDeg,
    const glm::vec2& simPlanarVelocityWorld, const std::optional<InputIntent>& intent, float walkSpeedCmPerS)
{
    if (intent && inputMayDrive)
    {
        const bool aimed = hasAim(*intent);
        const float facingYawDeg = aimed ? yawDegOf(intent->aimWorld) : simFacingYawDeg;
        const glm::vec2 aim = aimed ? intent->aimWorld : directionOfYaw(simFacingYawDeg);
        return PresentedDirections{facingYawDeg, bodyOf(clampedMoveOf(*intent) * walkSpeedCmPerS, facingYawDeg),
            swingSequenceFor(aim, intent->moveWorld), true};
    }
    return PresentedDirections{simFacingYawDeg, bodyOf(simPlanarVelocityWorld, simFacingYawDeg),
        swingSequenceFor(directionOfYaw(simFacingYawDeg), simPlanarVelocityWorld), false};
}

inline PresentedDirections presentedDirectionsOf(const PresentationInput& input, bool inputMayDrive, float walkSpeedCmPerS)
{
    return presentedDirectionsOf(inputMayDrive, yawDegOf(input.simFacingWorld), input.planarVelocityWorld, input.intent,
        walkSpeedCmPerS);
}

} // namespace brawlerPresentation
