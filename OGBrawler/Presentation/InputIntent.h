#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/InputIntent-rationale.md

#include <glm/geometric.hpp>
#include <glm/vec2.hpp>

namespace brawlerPresentation
{

struct InputIntent
{
    glm::vec2 aimWorld{0.f, 0.f};
    glm::vec2 moveWorld{0.f, 0.f};
};

constexpr bool hasAim(const InputIntent& intent)
{
    return intent.aimWorld.x != 0.f || intent.aimWorld.y != 0.f;
}

inline glm::vec2 clampedMoveOf(const InputIntent& intent)
{
    const float length = glm::length(intent.moveWorld);
    return length > 1.f ? intent.moveWorld / length : intent.moveWorld;
}

static_assert(!hasAim(InputIntent{}) && hasAim(InputIntent{{0.f, 1.f}, {0.f, 0.f}})
        && hasAim(InputIntent{{-1e-30f, 0.f}, {0.f, 0.f}}) && !hasAim(InputIntent{{-0.f, 0.f}, {1.f, 0.f}}),
    "brawlerPresentation::hasAim: an aim of exactly (0, 0), either zero's sign, means no aim; any other aim is a direction "
    "whose length is ignored. Was the rule of InputIntent-rationale.md section 1.");

} // namespace brawlerPresentation
