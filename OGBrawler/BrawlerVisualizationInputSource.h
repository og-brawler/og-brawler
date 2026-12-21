#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerVisualizationInputSource-rationale.md · docs/BrawlerVisualizationInputSource-guards.md

#include <optional>
#include <utility>

#include "OGBrawler/SimulatableBrawlerTypes.h"

namespace simulatableBrawler
{

template <typename LiveSampler>
std::optional<PlayerInput> selectVisualizationInput(bool hasLiveLocalInput,
                                                    LiveSampler&& sampleLive,
                                                    const std::optional<PlayerInput>& relayedInput)
{
    // ⛔G-01  docs/BrawlerVisualizationInputSource-guards.md
    if (hasLiveLocalInput)
        return std::optional<PlayerInput>(std::forward<LiveSampler>(sampleLive)());

    // ⛔G-02  docs/BrawlerVisualizationInputSource-guards.md
    return relayedInput;
}

} // namespace simulatableBrawler
