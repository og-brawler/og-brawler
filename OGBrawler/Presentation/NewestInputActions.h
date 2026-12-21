#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/NewestInputActions-rationale.md

#include "OGBrawler/BrawlerInputPackaging.h"
#include "OGBrawler/BrawlerMotionMatching.h"
#include "OGBrawler/DAttackMachineSimulationRuntimeTweakables.h"
#include "OGBrawler/InputSequence/GameMotions.h"
#include "OGBrawler/InputSequence/InputSequence.h"
#include "OGBrawler/Presentation/BrawlerPresentationInput.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace brawlerPresentation
{

static_assert(kNoTriggeredAction == inputSequence::kNoMatch,
    "brawlerPresentation::kNoTriggeredAction is the motion matcher's inputSequence::kNoMatch: the record copies an input's "
    "triggeredActionId as it is. See BrawlerPresentationInput-rationale.md section 2, the newest input's actions.");

template <typename ArrivalsT>
std::optional<std::uint32_t> newestArrivedCaptureTickOf(const ArrivalsT& arrivals)
{
    std::optional<std::uint32_t> newest;
    for (std::size_t index = 0u; index < arrivals.size(); ++index)
    {
        const auto* const arrival = arrivals.at(index);
        if (arrival != nullptr && (!newest.has_value() || arrival->captureTick > *newest))
            newest = arrival->captureTick;
    }
    return newest;
}

template <typename ReadsT>
std::optional<std::uint32_t> newestScheduledDelayTicksOf(const ReadsT& reads)
{
    std::optional<std::uint32_t> newestTick;
    std::optional<std::uint32_t> delayTicks;
    for (std::size_t index = 0u; index < reads.size(); ++index)
    {
        const auto* const read = reads.at(index);
        if (read == nullptr || !read->probeTickFormed || (newestTick.has_value() && read->simTick <= *newestTick))
            continue;
        newestTick = read->simTick;
        delayTicks = read->simTick - read->probeTick;
    }
    return delayTicks;
}

template <typename ArrivalsT, typename ReadsT>
std::optional<std::uint32_t> relayedInputAppliesAtTickOf(const ArrivalsT& arrivals, const ReadsT& reads)
{
    const std::optional<std::uint32_t> captureTick = newestArrivedCaptureTickOf(arrivals);
    const std::optional<std::uint32_t> delayTicks = newestScheduledDelayTicksOf(reads);
    if (!captureTick.has_value() || !delayTicks.has_value())
        return std::nullopt;
    return *captureTick + *delayTicks;
}

constexpr std::uint32_t nextCaptureTickOf(std::uint32_t displayTick)
{
    return displayTick + 1u;
}

constexpr std::uint32_t liveInputAppliesAtTickOf(std::uint32_t displayTick, std::int32_t effectiveInputDelayTicks)
{
    return nextCaptureTickOf(displayTick)
        + (effectiveInputDelayTicks > 0 ? static_cast<std::uint32_t>(effectiveInputDelayTicks) : 0u);
}

inline NewestInputActions relayedInputActionsOf(const simulatableBrawler::PlayerInput& relayedInput,
    std::optional<std::uint32_t> appliesAtTick)
{
    return NewestInputActions{relayedInput.attackLeft, relayedInput.attackRight, relayedInput.triggeredActionId, appliesAtTick};
}

template <typename CapturesT>
NewestInputActions liveInputActionsOf(const simulatableBrawler::PlayerInput& liveVisualizationInput, bool attackLeft,
    bool attackRight, const CapturesT& captures, std::uint32_t displayTick, std::int32_t effectiveInputDelayTicks)
{
    const simulatableBrawler::ContinuousInputFields fields{
        .aimDirection = liveVisualizationInput.aimDirection,
        .moveStick = liveVisualizationInput.moveStick,
        .moveDirectionWorld = liveVisualizationInput.moveDirectionWorld,
    };
    return NewestInputActions{attackLeft, attackRight,
        simulatableBrawler::resolveTriggeredActionId(captures, nextCaptureTickOf(displayTick), fields, attackLeft, attackRight,
            dAttackMachineSimulation::g_moveStickDeadzone.load(), brawlerAttack::gameMotions()),
        liveInputAppliesAtTickOf(displayTick, effectiveInputDelayTicks)};
}

template <typename SnapshotT, typename EntryT, typename LocalInputT>
std::optional<NewestInputActions> newestInputActionsOf(const SnapshotT& snapshot, const EntryT& entry,
    const std::optional<simulatableBrawler::PlayerInput>& relayedInput, const LocalInputT* localInput)
{
    if (localInput == nullptr || !localInput->hasInputComponent())
    {
        if (!relayedInput.has_value())
            return std::nullopt;
        return relayedInputActionsOf(*relayedInput,
            relayedInputAppliesAtTickOf(entry.relayedInputArrivals, entry.relayedReadObservations));
    }
    if constexpr (requires(const LocalInputT& source) {
                      source.buildLatestVisualizationInput();
                      source.getLeftAttack();
                      source.getRightAttack();
                  })
    {
        return liveInputActionsOf(localInput->buildLatestVisualizationInput(), localInput->getLeftAttack(),
            localInput->getRightAttack(), entry.localCaptures, snapshot.clock.predictionTick,
            snapshot.tier.clientEffectiveInputDelayTicks);
    }
    return std::nullopt;
}

} // namespace brawlerPresentation
