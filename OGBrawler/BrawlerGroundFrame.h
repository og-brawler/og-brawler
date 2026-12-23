#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerGroundFrame-rationale.md · docs/BrawlerGroundFrame-guards.md

#include <cstdint>
#include <optional>

#include "glm/vec3.hpp"

#include "OGSimulation/SimulationFrame.h"
#include "OGSimulation/SurfaceFrame.h"

namespace brawlerGround
{
    struct NormalChange
    {
        std::uint32_t tick = 0u;
        glm::vec3 normalBefore = simFrame::kUp;
        std::optional<float> rootHeightBefore{};
        std::optional<glm::vec3> contactPointBefore{};
    };

    struct GroundSample
    {
        glm::vec3 normal = simFrame::kUp;
        std::optional<glm::vec3> contactPoint{};
        std::optional<NormalChange> lastChange{};
        std::optional<NormalChange> changeBeforeLast{};
    };

    static_assert(simFrameDetail::sameBits(GroundSample{}.normal, simFrame::kUp),
        "brawlerGround::GroundSample - a default sample's normal must have simFrame::kUp's bits "
        "(+0 zeros): it is the sample every consumer receives off walkable ground, and the up a "
        "consumer's flat path was written against.");
} // namespace brawlerGround
