#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PredictedAttack-rationale.md

#include "OGBrawler/Attack/DAttackMachineTypes.h"
#include "OGBrawler/Attacks/Projectile/ProjectileMachine.h"
#include "OGBrawler/Attacks/Radial/DAttackDirectionClassifier.h"
#include "OGBrawler/Attacks/Radial/RadialMachine.h"
#include "OGBrawler/Presentation/BrawlerPresentationInput.h"
#include "OGBrawler/Presentation/NewestInputActions.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"

#include <cstdint>
#include <optional>

namespace brawlerPresentation
{

inline constexpr std::uint32_t kMaxRelayLeadTicks = 2u;

inline std::uint32_t attackStartedFromIdleBy(const simulatableBrawler::PlayerInput& input)
{
    const dAttackMachineSimulation::PlayerInputView view = dAttackMachineSimulation::PlayerInputView::from(input);
    if (brawlerProjectile::wantsStart(view))
        return kThrowSequence;
    if (brawlerRadial::wantsStart(view))
        return dAttackDirection::classify(view.aimDirection, view.moveDirectionWorld, view.moveDirection);
    return kNoSwingSequence;
}

inline std::optional<PredictedAttack> attackPredictedFrom(const simulatableBrawler::PlayerInput& input, std::uint32_t appliesAtTick)
{
    const std::uint32_t sequence = attackStartedFromIdleBy(input);
    if (sequence == kNoSwingSequence)
        return std::nullopt;
    return PredictedAttack{sequence, appliesAtTick};
}

template <typename CapturesT>
std::optional<PredictedAttack> localPredictedAttackOf(const CapturesT& captures, const simulatableBrawler::PlayerInput& liveSample,
    std::uint32_t displayTick, std::int32_t effectiveInputDelayTicks)
{
    const std::uint32_t delayTicks = effectiveInputDelayTicks > 0 ? static_cast<std::uint32_t>(effectiveInputDelayTicks) : 0u;
    const std::uint32_t nextCapture = nextCaptureTickOf(displayTick);
    for (std::uint32_t capture = nextCapture > delayTicks ? nextCapture - delayTicks : 0u; capture < nextCapture; ++capture)
    {
        const simulatableBrawler::PlayerInput* const captured = captures.at(capture);
        if (captured == nullptr)
            continue;
        if (const std::optional<PredictedAttack> attack = attackPredictedFrom(*captured, capture + delayTicks))
            return attack;
    }
    return attackPredictedFrom(liveSample, nextCapture + delayTicks);
}

inline std::optional<PredictedAttack> relayedPredictedAttackOf(const simulatableBrawler::PlayerInput& relayedInput,
    std::optional<std::uint32_t> appliesAtTick, std::optional<std::uint32_t> scheduledDelayTicks, std::uint32_t displayTick)
{
    if (!appliesAtTick.has_value() || !scheduledDelayTicks.has_value() || *appliesAtTick <= displayTick
        || *appliesAtTick - displayTick > *scheduledDelayTicks + kMaxRelayLeadTicks)
        return std::nullopt;
    return attackPredictedFrom(relayedInput, *appliesAtTick);
}

template <typename SnapshotT, typename EntryT, typename LocalInputT>
std::optional<PredictedAttack> predictedAttackOf(const SnapshotT& snapshot, const EntryT& entry,
    const std::optional<simulatableBrawler::PlayerInput>& relayedInput, const LocalInputT* localInput,
    const std::optional<NewestInputActions>& newestInputActions)
{
    if (!newestInputActions.has_value())
        return std::nullopt;
    if (localInput == nullptr || !localInput->hasInputComponent())
    {
        if (!relayedInput.has_value())
            return std::nullopt;
        return relayedPredictedAttackOf(*relayedInput, newestInputActions->appliesAtTick,
            newestScheduledDelayTicksOf(entry.relayedReadObservations), snapshot.clock.predictionTick);
    }
    if constexpr (requires(const LocalInputT& source) { source.buildLatestVisualizationInput(); })
    {
        simulatableBrawler::PlayerInput liveSample = localInput->buildLatestVisualizationInput();
        liveSample.attackLeft = newestInputActions->attackLeft;
        liveSample.attackRight = newestInputActions->attackRight;
        liveSample.triggeredActionId = newestInputActions->triggeredActionId;
        return localPredictedAttackOf(entry.localCaptures, liveSample, snapshot.clock.predictionTick,
            snapshot.tier.clientEffectiveInputDelayTicks);
    }
    return std::nullopt;
}

} // namespace brawlerPresentation
