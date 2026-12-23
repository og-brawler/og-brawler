#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerPresentation-rationale.md · docs/BrawlerPresentation-guards.md

#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
#include "OGBrawler/BrawlerMovementVisualization.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileVisualization.h"
#include "OGBrawler/BrawlerVisualizationInputSource.h"
#include "OGBrawler/Attacks/Radial/DAttackAimVisualization.h"
#include "OGBrawler/Attacks/Radial/DAttackBlockPredictionVisualization.h"
#include "OGBrawler/Guard/DAttackGuardSimulation.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
#include "OGBrawler/DAttackMachineSimulationRuntimeTweakables.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSimulation.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialVisualization.h"
#include "OGBrawler/Attacks/Radial/DAttackTargetVisualizationTwo.h"
#include "OGBrawler/Attacks/Radial/DAttackVisualizationUtils.h"
#include "OGBrawler/Presentation/AimArrowVisualization.h"
#include "OGBrawler/Presentation/BrawlerModel.h"
#include "OGBrawler/Presentation/BrawlerPresentationInput.h"
#include "OGBrawler/Presentation/NewestInputActions.h"
#include "OGBrawler/Presentation/PredictedAttack.h"
#include "OGBrawler/Presentation/VizPalette.h"
#include "OGBrawler/Presentation/PresentationOptions.h"
#include "OGBrawler/Presentation/VizContext.h"
#include "OGBrawler/Attacks/Projectile/ProjectilePresentation.h"
#include "OGBrawler/Attacks/Radial/RadialPresentation.h"
#include "OGBrawler/Attack/AttackId.h"
#include "OGBrawler/Attack/HitReaction.h"
#include "OGBrawler/BrawlerGroundFrame.h"
#include "OGBrawler/BrawlerRingoutSimulation.h"
#include "OGBrawler/SimCharacterId.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGSimulation/SimTrig.h"
#include "OGSimulation/SimulationFrame.h"

#include "glm/geometric.hpp"
#include "glm/gtc/quaternion.hpp"
#include "glm/mat3x3.hpp"
#include "glm/mat4x4.hpp"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerPresentation
{

inline constexpr float kMinFacingHorizontalLength = 1e-3f;
inline constexpr float kOppositeFacingCosineMargin = 1e-6f;

struct BrawlerVizStates
{
    dAttackRadialVisualization::State radial;
    brawlerProjectileVisualization::State projectile;
    std::optional<dAttackTargetVisualizationTwo::State> target;
    std::optional<dAttackAimVisualization::State> aim;
    std::optional<dAttackBlockPredictionVisualization::State> blockPrediction;
};

template <typename RegistrarT>
bool registerVizVolumes(BrawlerVizStates& states, const simulatableBrawler::StaticData& staticData, RegistrarT&& registrar)
{
    return brawlerRadial::registerVizVolumes(states.target, states.aim, states.blockPrediction, staticData.m_radial,
        std::forward<RegistrarT>(registrar));
}

struct VisualizedFrame
{
    const simulatableBrawler::AllState* state = nullptr;
    std::optional<simulatableBrawler::PlayerInput> vizPlayerInput;
    unsigned int predictionTick = 0u;
};

inline glm::vec3 horizontalFacingOf(const glm::vec3& direction)
{
    const glm::vec3 horizontal = simFrame::flatten(direction);
    const float horizontalLength = glm::length(horizontal);
    return horizontalLength > kMinFacingHorizontalLength ? horizontal / horizontalLength : simFrame::kForward;
}

inline glm::vec3 remoteFacingOf(FacingRule rule, const dAttackGuardSimulation::State& guard)
{
    switch (rule)
    {
    case FacingRule::GuardBody:
        return horizontalFacingOf(guard.bodyState.rotation * simFrame::kForward);
    case FacingRule::LegacyForward:
        break;
    }
    return simFrame::kForward;
}

inline glm::vec3 remoteAimOf(const std::optional<simulatableBrawler::PlayerInput>& relayedInput, FacingRule rule,
    const dAttackGuardSimulation::State& guard)
{
    return relayedInput.has_value() ? relayedInput->aimDirection : remoteFacingOf(rule, guard);
}

inline glm::quat facingRotationOf(const glm::vec3& horizontalFacing)
{
    constexpr glm::vec3 forward = simFrame::kForward;
    constexpr glm::vec3 turnAxis = simFrame::kTurnAxis;
    const float cosine = glm::dot(forward, horizontalFacing);
    if (cosine < -1.f + kOppositeFacingCosineMargin)
        return glm::quat(0.f, turnAxis.x, turnAxis.y, turnAxis.z);
    const glm::vec3 sine = glm::cross(forward, horizontalFacing);
    return glm::normalize(glm::quat(1.f + cosine, sine.x, sine.y, sine.z));
}

template <typename SessionT, typename LocalInputT, typename RendererT, typename LoggerT>
VisualizedFrame visualizeBrawler(SessionT& session, unsigned int ownKey, const LocalInputT* localInput,
    const simulatableBrawler::StaticData& staticData, BrawlerVizStates& vizStates, RendererT rendererFunctorImpl,
    LoggerT loggingFunctor, const PresentationOptions& options, float deltaTime)
{
    if (!session.hasGameThreadVizWorld())
        return {};

    const simulatableBrawler::AllState* const displayVizState = session.runtime().findDisplayVizState(ownKey);
    if (displayVizState == nullptr)
        return {};
    const auto& displayClock = session.runtime().getDisplaySnapshot()->clock;

    const glm::vec3 aimDirection = (localInput != nullptr) ? localInput->buildAimDirection() : simFrame::kForward;

    const simulatableBrawler::AllState& attackSimAllState = *displayVizState;
    const simulatableBrawler::State* attackSimState = &(attackSimAllState.getState());

    const dAttackMachineSimulation::MovementScheme movementScheme = dAttackMachineSimulation::g_movementScheme.load();

    // ⛔G-01  docs/BrawlerPresentation-guards.md
    const bool hasLiveLocalInput =
        localInput != nullptr && localInput->hasInputComponent();

    // ⛔G-02  docs/BrawlerPresentation-guards.md
    const std::optional<simulatableBrawler::PlayerInput> vizPlayerInput =
        simulatableBrawler::selectVisualizationInput(
            hasLiveLocalInput,
            [localInput]() { return localInput->buildLatestVisualizationInput(); },
            session.runtime().getLastRelayedInput(ownKey));

    const glm::vec3 tmpAimInput = hasLiveLocalInput
        ? aimDirection
        : remoteAimOf(vizPlayerInput, options.facing, (*attackSimState).get<dAttackGuardSimulation::State>());

    const VizContext<RendererT, LoggerT> context{movementScheme, options, loggingFunctor, vizPlayerInput, deltaTime,
        tmpAimInput, rendererFunctorImpl};

    brawlerRadial::visualizeSwing(context, (*attackSimState).get<dAttackRadialSimulation::State>(),
        (*attackSimState).get<dAttackRadialSimulation::InitialConditions>(),
        attackSimAllState.getDerivedState().get<dAttackRadialSimulation::DerivedState>(), staticData.m_radial,
        vizStates.radial);

    brawlerRadial::visualizeAim(context, (*attackSimState).get<dAttackRadialSimulation::State>(),
        (*attackSimState).get<dAttackRadialSimulation::InitialConditions>(),
        attackSimAllState.getDerivedState().get<dAttackRadialSimulation::DerivedState>(),
        (*attackSimState).get<dAttackGuardSimulation::State>(), staticData.m_radial, vizStates.aim);

    brawlerRadial::visualizeTargets(context, session.editVizQuery(), (*attackSimState).get<dAttackMachineSimulation::State>(),
        (*attackSimState).get<dAttackRadialSimulation::State>(), (*attackSimState).get<dAttackGuardSimulation::State>(),
        staticData.m_radial, vizStates.target);

    {
        if (vizPlayerInput.has_value())
        {
            brawlerRadial::visualizeBlockPrediction(context, session.getVizReader(), session.editVizQuery(),
                (*attackSimState).get<dAttackRadialSimulation::State>(), (*attackSimState).get<dAttackGuardSimulation::State>(),
                staticData.m_radial, vizStates.blockPrediction);
        }
    }

    brawlerProjectile::visualize(context, displayClock, (*attackSimState).get<brawlerProjectileSimulation::State>(),
        attackSimAllState.getDerivedState().get<brawlerProjectileSimulation::DerivedState>(), staticData.m_projectile,
        vizStates.projectile);

    if (vizPlayerInput.has_value())
    {
        aimArrowVisualization::visualize(rendererFunctorImpl, vizPlayerInput->aimDirection, vizPlayerInput->moveStick,
            vizPlayerInput->moveDirectionWorld,
            brawlerRadial::aimArrowFrame((*attackSimState).get<dAttackRadialSimulation::State>(),
                (*attackSimState).get<dAttackRadialSimulation::InitialConditions>(),
                (*attackSimState).get<dAttackGuardSimulation::State>(), staticData.m_radial));
    }

    // ⛔G-03  docs/BrawlerPresentation-guards.md
    if (options.movementVisualization)
    {
        brawlerMovementVisualization::Input<RendererT> movementVisualizationInput(
            rendererFunctorImpl);
        brawlerMovementVisualization::visualize(movementVisualizationInput,
            (*attackSimState).get<brawlerMovementSimulation::State>(),
            attackSimAllState.getDerivedState().get<brawlerMovementSimulation::DerivedState>(),
            staticData.m_movementStaticData);
    }

    return VisualizedFrame{displayVizState, vizPlayerInput, displayClock.predictionTick};
}

static_assert(static_cast<std::uint8_t>(PresentedMachineState::Attacking) == static_cast<std::uint8_t>(DAttackState::Attacking)
        && static_cast<std::uint8_t>(PresentedMachineState::Idle) == static_cast<std::uint8_t>(DAttackState::Idle)
        && static_cast<std::uint8_t>(PresentedMachineState::GuardFlinch) == static_cast<std::uint8_t>(DAttackState::GuardFlinch)
        && static_cast<std::uint8_t>(PresentedMachineState::HitFlinch) == static_cast<std::uint8_t>(DAttackState::HitFlinch)
        && kDAttackStateCount == 4u,
    "brawlerPresentation::PresentedMachineState mirrors DAttackState value for value, and the machine has exactly these "
    "four states: presentationInputOf copies the state by value, so a reordered or added machine state must be mirrored "
    "here. Was BrawlerPresentationInput-rationale.md section 2, the machine state.");

static_assert(static_cast<std::uint8_t>(PresentedHitReaction::Stun) == static_cast<std::uint8_t>(HitReactionKind::Stun)
        && static_cast<std::uint8_t>(PresentedHitReaction::Knockback) == static_cast<std::uint8_t>(HitReactionKind::Knockback),
    "brawlerPresentation::PresentedHitReaction mirrors HitReactionKind value for value: presentationInputOf copies the "
    "reaction by value. Was BrawlerPresentationInput-rationale.md section 2, the hit reaction.");

static_assert(kNoSwingSequence == InvalidAttackSequenceId && kThrowSequence == kHadoukenSequenceSentinel,
    "brawlerPresentation::kNoSwingSequence and kThrowSequence are the machine's two sequence sentinels, "
    "InvalidAttackSequenceId and kHadoukenSequenceSentinel: presentationInputOf copies the active sequence id as it is. "
    "Was BrawlerPresentationInput-rationale.md section 2, the swing sequence.");

static_assert(dAttackRadialSimulation::kMaxHitTargetsPerSwing <= 255u,
    "brawlerPresentation::PresentationInput::hitTargetCount is one byte: it counts the radial State's hit-target ledger, "
    "which must stay at most 255 entries long. Was BrawlerPresentationInput-rationale.md section 2, the hit-target count.");

inline constexpr std::uint32_t kPoseFlagLocal = kPresentationFlagLocal;
inline constexpr std::uint32_t kPoseFlagSupported = kPresentationFlagSupported;
inline constexpr std::uint32_t kPoseFlagFrozen = kPresentationFlagFrozen;
inline constexpr std::uint32_t kPoseFlagMask = kPoseFlagLocal | kPoseFlagSupported | kPoseFlagFrozen;

static_assert(kPoseFlagLocal == 1u << 0 && kPoseFlagSupported == 1u << 1 && kPoseFlagFrozen == 1u << 2
        && (kPoseFlagMask & kPresentationFlagRingedOut) == 0u,
    "brawlerPresentation::kPoseFlag*: the pose frame's flag bits keep their values (a host's pose record copies them), "
    "and the ring-out bit of PresentationInput::flags never reaches a pose frame. Was BrawlerPresentation-rationale.md "
    "section 7.");

struct BrawlerPoseFrame
{
    SimCharacterId simId = SimCharacterId::None;
    std::int32_t tintIndex = 0;
    std::uint32_t flags = 0u;
    glm::vec3 rootPosition{0.f};
    glm::quat facing{1.f, 0.f, 0.f, 0.f};
    glm::vec3 guardUp = simFrame::kUp;
    DAttackState machineState = DAttackState::Idle;
    unsigned int activeAttackSequence = InvalidAttackSequenceId;
};

inline glm::vec2 authoredPlanarOf(const glm::vec3& simVector)
{
    return glm::vec2(glm::dot(simVector, brawlerModel::kAuthoredXToModel), glm::dot(simVector, brawlerModel::kAuthoredYToModel));
}

inline std::int32_t ticksOf(float seconds, float stepSeconds)
{
    return stepSeconds > 0.f ? static_cast<std::int32_t>(std::lround(seconds / stepSeconds)) : 0;
}

inline std::optional<WalkProgress> walkProgressOf(const std::optional<brawlerMovementSimulation::WalkStart>& start,
    std::uint32_t displayTick)
{
    if (!start.has_value())
        return std::nullopt;
    return WalkProgress{displayTick > start->tick ? displayTick - start->tick + 1u : 1u, authoredPlanarOf(start->velocityWorld),
        authoredPlanarOf(horizontalFacingOf(start->aimDirection))};
}

constexpr bool isMoving(const glm::vec2& moveWorld)
{
    return moveWorld.x != 0.f || moveWorld.y != 0.f;
}

struct MoveChange
{
    std::uint32_t lastCaptureBefore = 0u;
    std::uint32_t firstCaptureAfter = 0u;
    glm::vec2 lastMoveWorld{0.f, 0.f};
};

template <typename CapturesT>
std::optional<MoveChange> newestMoveChangeOf(const CapturesT& captures, std::uint32_t newestCapture,
    const std::optional<glm::vec2>& liveMoveWorld = std::nullopt)
{
    std::optional<glm::vec2> newestMove = liveMoveWorld;
    std::uint32_t firstCaptureAfter = newestCapture + 1u;
    for (std::size_t back = 0u; back < CapturesT::kWindow && back <= newestCapture; ++back)
    {
        const std::uint32_t captureTick = newestCapture - static_cast<std::uint32_t>(back);
        const simulatableBrawler::PlayerInput* const captured = captures.at(captureTick);
        if (captured == nullptr)
            continue;
        const glm::vec2 move = authoredPlanarOf(captured->moveDirectionWorld);
        if (!newestMove.has_value())
            newestMove = move;
        if (isMoving(move) != isMoving(*newestMove))
            return MoveChange{captureTick, firstCaptureAfter, isMoving(move) ? move : *newestMove};
        firstCaptureAfter = captureTick;
    }
    return std::nullopt;
}

template <typename CapturesT>
std::optional<MoveEdge> liveMoveEdgeOf(const CapturesT& captures, const glm::vec2& liveMoveWorld, std::uint32_t displayTick)
{
    const std::optional<MoveChange> change = newestMoveChangeOf(captures, displayTick, liveMoveWorld);
    if (!change.has_value())
        return std::nullopt;
    const std::uint32_t displayTickItWasLiveOn = change->lastCaptureBefore;
    return MoveEdge{displayTickItWasLiveOn, change->lastMoveWorld};
}

constexpr std::uint32_t firstTickSteppedAfter(std::uint32_t arrivedAtSimTick)
{
    return arrivedAtSimTick + 1u;
}

template <typename ArrivalsT>
std::optional<std::uint32_t> relayedCaptureShownFromTickOf(std::uint32_t captureTick, const ArrivalsT& arrivals,
    std::optional<std::uint32_t> scheduledDelayTicks, std::uint32_t displayTick)
{
    const auto* const arrival = arrivals.findArrival(captureTick);
    if (arrival != nullptr && arrival->arrivedAtSimTick <= displayTick)
        return std::min(firstTickSteppedAfter(arrival->arrivedAtSimTick), displayTick);
    if (scheduledDelayTicks.has_value())
        return std::min(captureTick + *scheduledDelayTicks, displayTick);
    return std::nullopt;
}

template <typename CapturesT, typename ArrivalsT, typename ReadsT>
std::optional<MoveEdge> relayedMoveEdgeOf(const CapturesT& captures, const ArrivalsT& arrivals, const ReadsT& reads,
    std::uint32_t displayTick)
{
    const std::optional<std::uint32_t> newestCapture = captures.newestPresentTick();
    if (!newestCapture.has_value())
        return std::nullopt;
    const std::optional<MoveChange> change = newestMoveChangeOf(captures, *newestCapture);
    if (!change.has_value())
        return std::nullopt;

    const std::optional<std::uint32_t> scheduledDelayTicks = newestScheduledDelayTicksOf(reads);
    std::optional<std::uint32_t> atTick;
    for (std::uint32_t captureTick = change->firstCaptureAfter; captureTick <= *newestCapture; ++captureTick)
    {
        if (captures.at(captureTick) == nullptr)
            continue;
        const std::optional<std::uint32_t> shownFrom
            = relayedCaptureShownFromTickOf(captureTick, arrivals, scheduledDelayTicks, displayTick);
        if (shownFrom.has_value() && (!atTick.has_value() || *shownFrom < *atTick))
            atTick = shownFrom;
    }
    if (!atTick.has_value())
        return std::nullopt;
    return MoveEdge{*atTick, change->lastMoveWorld};
}

template <typename EntryT>
concept CarriesRelayedCaptures = requires(const EntryT& entry, std::uint32_t tick) {
    entry.relayedCaptures.at(tick);
    entry.relayedCaptures.newestPresentTick();
};

template <typename SnapshotT, typename EntryT, typename LocalInputT>
std::optional<MoveEdge> moveEdgeOf(const SnapshotT& snapshot, const EntryT& entry, const LocalInputT* localInput)
{
    const std::uint32_t displayTick = snapshot.clock.predictionTick;
    if (localInput == nullptr || !localInput->hasInputComponent())
    {
        if constexpr (CarriesRelayedCaptures<EntryT>)
            return relayedMoveEdgeOf(entry.relayedCaptures, entry.relayedInputArrivals, entry.relayedReadObservations, displayTick);
        else
            return std::nullopt;
    }
    if constexpr (requires(const LocalInputT& source) { source.buildLatestVisualizationInput(); })
        return liveMoveEdgeOf(entry.localCaptures,
            authoredPlanarOf(localInput->buildLatestVisualizationInput().moveDirectionWorld), displayTick);
    else
        return std::nullopt;
}

inline constexpr float kRootAboveLevelGround = 1.06f;

struct GroundFacts
{
    glm::vec3 normal = simFrame::kUp;
    std::optional<glm::vec3> probePoint;
    std::optional<brawlerGround::NormalChange> lastChange;
    std::optional<brawlerGround::NormalChange> changeBeforeLast;
};

inline std::optional<GroundChange> groundChangeOf(const std::optional<brawlerGround::NormalChange>& change, float presentedRootAboveSimulated)
{
    if (!change)
        return std::nullopt;
    return GroundChange{change->tick, change->normalBefore,
        change->rootHeightBefore ? *change->rootHeightBefore + presentedRootAboveSimulated : kRootAboveLevelGround,
        change->contactPointBefore};
}

inline GroundFacts groundFactsOf(const simulatableBrawler::DerivedState& derived)
{
    const glm::vec3& probePoint = derived.get<brawlerMovementSimulation::DerivedState>().lastProbePoint;
    const bool probeHit = glm::dot(probePoint, probePoint) > 0.f;
    const brawlerGround::GroundSample& sample = derived.get<brawlerGround::GroundSample>();
    return GroundFacts{sample.normal, probeHit ? std::optional<glm::vec3>(probePoint) : std::nullopt,
        sample.lastChange, sample.changeBeforeLast};
}

inline glm::quat swingFrameOf(const dAttackRadialSimulation::InitialConditions& initialConditions)
{
    return glm::quat_cast(glm::mat3(
        simTrig::rotate(glm::mat4(1.f), initialConditions.initialAimAngle, initialConditions.initialAimRotationAxis)));
}

inline PresentationInput presentationFactsOf(const simulatableBrawler::State& state, const PresentationClock& clock,
    SimCharacterId simId, const glm::vec3& presentedRoot, bool hasLiveLocalInput, const glm::vec3& aim,
    const GroundFacts& ground = {})
{
    const dAttackGuardSimulation::State& guard = state.get<dAttackGuardSimulation::State>();
    const brawlerMovementSimulation::State& movement = state.get<brawlerMovementSimulation::State>();
    const dAttackMachineSimulation::State& machine = state.get<dAttackMachineSimulation::State>();
    const dAttackRadialSimulation::State& radial = state.get<dAttackRadialSimulation::State>();
    const std::uint8_t supportBits = static_cast<std::uint8_t>(
        (movement.flags & brawlerMovementSimulation::kFlagSupportMask) >> brawlerMovementSimulation::kFlagSupportShift);

    PresentationInput input;
    input.simId = simId;
    input.clock = clock;
    input.flags = (hasLiveLocalInput ? kPresentationFlagLocal : 0u)
        | (supportBits != static_cast<std::uint8_t>(brawlerMovementSimulation::SupportState::Unsupported) ? kPresentationFlagSupported : 0u)
        | ((movement.flags & brawlerMovementSimulation::kFlagFrozen) != 0u ? kPresentationFlagFrozen : 0u)
        | (brawlerRingout::isDead(state.get<brawlerRingout::State>()) ? kPresentationFlagRingedOut : 0u);
    input.root = presentedRoot;
    input.facing = facingRotationOf(horizontalFacingOf(aim));
    input.guardUp = dAttackVisualizationUtils::guardBodyUp(guard);
    const glm::vec3 simFacing = horizontalFacingOf(guard.bodyState.rotation * simFrame::kForward);
    input.simFacingWorld = authoredPlanarOf(simFacing);
    input.simFacing = facingRotationOf(simFacing);
    input.planarVelocityWorld = authoredPlanarOf(movement.velocity) * static_cast<float>(brawlerModel::kAuthoredUnitsPerModelUnit);
    input.machineState = static_cast<PresentedMachineState>(static_cast<std::uint8_t>(machine.m_currentState));
    input.hitReaction = static_cast<PresentedHitReaction>(static_cast<std::uint8_t>(machine.m_hitReaction));
    for (const SimCharacterId target : radial.hitTargets)
        input.hitTargetCount = static_cast<std::uint8_t>(input.hitTargetCount + (target != SimCharacterId::None ? 1u : 0u));
    input.swingSequence = machine.m_activeAttackSequence;
    input.ticksInState = ticksOf(machine.m_timeInCurrentState, clock.stepSeconds);
    input.swingTicks = ticksOf(radial.attackTimer, clock.stepSeconds);
    input.respawnAtTick = state.get<brawlerRingout::State>().respawnAtTick;
    if (isSwing(input))
        input.swingFrame = swingFrameOf(state.get<dAttackRadialSimulation::InitialConditions>());
    input.groundNormal = ground.normal;
    const float presentedRootAboveSimulated = presentedRoot.y - movement.bodyState.position.y;
    input.groundChange = groundChangeOf(ground.lastChange, presentedRootAboveSimulated);
    input.groundChangeBefore = groundChangeOf(ground.changeBeforeLast, presentedRootAboveSimulated);
    input.groundPoint = ground.probePoint.value_or(presentedRoot - simFrame::kUp * kRootAboveLevelGround);
    return input;
}

template <typename LocalInputT>
PresentationInput presentationInputOf(const simulatableBrawler::State& state, const PresentationClock& clock,
    SimCharacterId simId, const glm::vec3& presentedRoot, const LocalInputT* localInput,
    FacingRule facingRule = kDefaultFacingRule,
    const std::optional<simulatableBrawler::PlayerInput>& relayedInput = std::nullopt,
    const std::optional<NewestInputActions>& newestInputActions = std::nullopt,
    const std::optional<brawlerMovementSimulation::WalkStart>& walkStart = std::nullopt,
    const std::optional<PredictedAttack>& predictedAttack = std::nullopt,
    const GroundFacts& ground = {},
    const std::optional<MoveEdge>& moveEdge = std::nullopt)
{
    const bool hasLiveLocalInput = localInput != nullptr && localInput->hasInputComponent();
    const glm::vec3 aim = hasLiveLocalInput
        ? localInput->buildAimDirection()
        : remoteAimOf(relayedInput, facingRule, state.get<dAttackGuardSimulation::State>());
    PresentationInput input = presentationFactsOf(state, clock, simId, presentedRoot, hasLiveLocalInput, aim, ground);
    if constexpr (requires(const LocalInputT& source) { source.buildLatestVisualizationInput(); })
    {
        if (hasLiveLocalInput)
            input.intent = InputIntent{authoredPlanarOf(aim), authoredPlanarOf(localInput->buildLatestVisualizationInput().moveDirectionWorld)};
    }
    if (!hasLiveLocalInput && relayedInput.has_value())
        input.intent = InputIntent{authoredPlanarOf(aim), authoredPlanarOf(relayedInput->moveDirectionWorld)};
    input.newestInputActions = newestInputActions;
    input.walk = walkProgressOf(walkStart, clock.displayTick);
    input.predictedAttack = predictedAttack;
    input.moveEdge = moveEdge;
    return input;
}

template <typename RuntimeT, typename LocalInputT>
std::optional<PresentationInput> presentationInputOf(const RuntimeT& runtime, SimCharacterId simId,
    const glm::vec3& presentedRoot, const LocalInputT* localInput, FacingRule facingRule = kDefaultFacingRule)
{
    if constexpr (requires { typename RuntimeT::DisplayEntry; })
        static_assert(CarriesRelayedCaptures<typename RuntimeT::DisplayEntry>,
            "brawlerPresentation::presentationInputOf: the runtime's DisplayEntry must carry relayedCaptures, the window of a "
            "remote character's relayed inputs (at, newestPresentTick), as og-sim-session's SimulationDisplayEntry does. "
            "Without it moveEdge would stay empty for every remote brawler, and only the local one would show its move's "
            "changes on time.");
    if (simId == SimCharacterId::None)
        return std::nullopt;
    const unsigned int key = toStorageKey(simId);
    const simulatableBrawler::AllState* const displayVizState = runtime.findDisplayVizState(key);
    const auto* const snapshot = runtime.getDisplaySnapshot();
    if (displayVizState == nullptr || snapshot == nullptr)
        return std::nullopt;
    const std::optional<simulatableBrawler::PlayerInput> relayedInput = runtime.getLastRelayedInput(key);
    const auto* const entry = runtime.findDisplayEntry(key);
    const std::optional<NewestInputActions> newestInputActions
        = entry != nullptr ? newestInputActionsOf(*snapshot, *entry, relayedInput, localInput) : std::nullopt;
    return presentationInputOf(displayVizState->getState(),
        PresentationClock{snapshot->clock.predictionTick, snapshot->clock.stepDeltaSeconds}, simId, presentedRoot, localInput,
        facingRule, relayedInput, newestInputActions,
        displayVizState->getDerivedState().template get<brawlerMovementSimulation::DerivedState>().walkStart,
        entry != nullptr ? predictedAttackOf(*snapshot, *entry, relayedInput, localInput, newestInputActions) : std::nullopt,
        groundFactsOf(displayVizState->getDerivedState()),
        entry != nullptr ? moveEdgeOf(*snapshot, *entry, localInput) : std::nullopt);
}

inline BrawlerPoseFrame poseFrameOf(const PresentationInput& input)
{
    BrawlerPoseFrame frame;
    frame.simId = input.simId;
    frame.tintIndex = vizPalette::tintIndexFor(input.simId);
    frame.flags = input.flags & kPoseFlagMask;
    frame.rootPosition = input.root;
    frame.facing = input.facing;
    frame.guardUp = input.guardUp;
    frame.machineState = static_cast<DAttackState>(input.machineState);
    frame.activeAttackSequence = input.swingSequence;
    return frame;
}

template <typename RuntimeT, typename LocalInputT>
std::optional<BrawlerPoseFrame> poseFrameOf(const RuntimeT& runtime, SimCharacterId simId, const glm::vec3& presentedRoot,
    const LocalInputT* localInput, FacingRule facingRule = kDefaultFacingRule)
{
    if (simId == SimCharacterId::None)
        return std::nullopt;
    const unsigned int key = toStorageKey(simId);
    const simulatableBrawler::AllState* const displayVizState = runtime.findDisplayVizState(key);
    if (displayVizState == nullptr)
        return std::nullopt;
    const simulatableBrawler::State& state = displayVizState->getState();
    const bool hasLiveLocalInput = localInput != nullptr && localInput->hasInputComponent();
    const glm::vec3 aim = hasLiveLocalInput
        ? localInput->buildAimDirection()
        : remoteAimOf(runtime.getLastRelayedInput(key), facingRule, state.get<dAttackGuardSimulation::State>());
    return poseFrameOf(presentationFactsOf(state, PresentationClock{}, simId, presentedRoot, hasLiveLocalInput, aim));
}

} // namespace brawlerPresentation

OGSIM_OPTIMIZE_ON
