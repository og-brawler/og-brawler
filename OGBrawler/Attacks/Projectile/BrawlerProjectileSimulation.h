#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerProjectileSimulation-rationale.md · docs/BrawlerProjectileSimulation-guards.md

#include <array>
#include <vector>
#include <limits>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "glm/mat4x4.hpp"
#include "glm/geometric.hpp"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SubSimulationList.h"
#include "OGSimulation/SimulationFieldDescriptors.h"
#include "OGSimulation/PhysicsBodyState.h"
#include "OGSimulation/PhysicsBodyAdapter.h"
#include "OGSimulation/PhysicsDeclaration.h"
#include "OGSimulation/QueryGeometry.h"
#include "OGSimulation/BodyId.h"
#include "OGSimulation/SimulationFrame.h"
#include "OGSimulation/SurfaceFrame.h"
#include "OGBrawler/CollisionCategoryConstants.h"
#include "OGBrawler/BrawlerSyncedPlayerInput.h"
#include "OGBrawler/Attack/BrawlerBodyParking.h"
#include "OGBrawler/Guard/HoldGuard.h"
#include "OGBrawler/OGBrawlerLog.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerProjectileSimulation
{

static constexpr uint32_t kMaxProjectilePoolSize = 3;

static constexpr float kParkHeight = brawlerBodyParking::kParkHeight;

class StaticData
{
public:
    StaticData(float projectileSpeed,
               float maxLifetime,
               float colliderRadius,
               float spawnForwardOffset,
               float spawnHeightOffset,
               uint32_t indicatorPersistTicks = 20)
        : projectileSpeed(projectileSpeed)
        , maxLifetime(maxLifetime)
        , colliderRadius(colliderRadius)
        , spawnForwardOffset(spawnForwardOffset)
        , spawnHeightOffset(spawnHeightOffset)
        , indicatorPersistTicks(indicatorPersistTicks)
    {}

    StaticData(const StaticData&) = default;

    float projectileSpeed;
    float maxLifetime;
    float colliderRadius;
    float spawnForwardOffset;
    float spawnHeightOffset;

    uint32_t indicatorPersistTicks;

    uint32_t projectilePoolSize = 3;
};

struct PhysicsSetup
{
    static inline const PhysicalObjectDescriptor body{
        BodyDescriptor{
            .simulatePhysics = true,
            .enableGravity = false
        },
        {
            ShapeDescriptor{
                SphereGeometry{0.3f},
                CollisionCategories::single(collisionCategory::projectile)
            }
        }
    };

    static std::vector<QueryVolumeDescriptor> queryVolumes(const StaticData& staticData)
    {
        return {
            QueryVolumeDescriptor{
                SphereGeometry{staticData.colliderRadius},
                collisionCategory::bodyGuardProjectile,
                glm::mat4(1.f),
                collisionCategory::queryRouting
            }
        };
    }
};

using RuntimeBindings = PhysicsRuntimeBindings;

struct ProjectileSlot
{
    uint32_t  spawnTick      = 0;
    glm::vec3 spawnPos       {};
    glm::vec3 spawnDir       {};
    uint32_t  endTick        = 0;
    uint8_t   endReason      = 0;

    PhysicsBodyState bodyState;

    bool isAlive(uint32_t currentTick) const
    {
        return spawnTick != 0 && (endTick == 0 || currentTick < endTick);
    }

    bool isFree(uint32_t currentTick) const
    {
        return spawnTick == 0 || (endTick != 0 && currentTick >= endTick);
    }

    bool operator==(const ProjectileSlot& o) const
    {
        // ⛔G-01  docs/BrawlerProjectileSimulation-guards.md
        return spawnTick == o.spawnTick
            && endTick == o.endTick
            && endReason == o.endReason
            && isSimilarToField(spawnPos, o.spawnPos)
            && isSimilarToField(spawnDir, o.spawnDir);
    }
};

class State
{
public:
    State() : slots(kMaxProjectilePoolSize) {}

    std::vector<ProjectileSlot> slots;

    bool isSimilarTo(const State& other) const
    {
        if (slots.size() != other.slots.size()) return false;
        for (std::size_t i = 0; i < slots.size(); ++i)
            if (!(slots[i] == other.slots[i])) return false;
        return true;
    }
};

class InitialConditions
{
public:
    uint32_t spawnRequestPending = 0;
    glm::vec3 spawnPos{};
    glm::vec3 spawnDir{};
};

struct ProjectileIndicator
{
    glm::vec3 position{};
    BodyId    rootBodyId;
    uint32_t  tickStamp   = 0;
};

enum class SlotOutcome : uint8_t
{
    None                  = 0,
    Hit                   = 2,
    CancelledByProjectile = 3,
    BlockedByGuard        = 4,
};
static_assert(static_cast<uint8_t>(SlotOutcome::Hit) == 2
           && static_cast<uint8_t>(SlotOutcome::CancelledByProjectile) == 3
           && static_cast<uint8_t>(SlotOutcome::BlockedByGuard) == 4,
    "brawlerProjectileSimulation::SlotOutcome - integrate writes the outcome into ProjectileSlot::endReason "
    "as is, and endReason's codes are 2 hit, 3 cancelledByProjectile, 4 blockedByGuard (1 is lifetime "
    "expiry, which integrate decides itself). Was the per-slot branch inside integrate that wrote the codes.");

struct SlotDetection
{
    SlotOutcome outcome = SlotOutcome::None;
    BodyId      struckRootBodyId;
    glm::vec3   objectPosition{};
    glm::vec3   targetRootPosition{};
    glm::vec3   guardUp{simFrame::kUp};
};

class DerivedState
{
public:
    std::vector<ProjectileIndicator> hits;
    std::vector<ProjectileIndicator> blocks;
    std::array<SlotDetection, kMaxProjectilePoolSize> detectedThisTick{};
};

struct PlayerInputView
{
    static PlayerInputView from(const simulatableBrawler::SyncedPlayerInput&)
    {
        return {};
    }
};

template <typename PhysicsBodyAdapterType>
class IntegrationUtils
{
public:
    IntegrationUtils(float deltaTime,
                     uint32_t currentTick,
                     PhysicsBodyAdapterType& physicsBodyAdapter)
        : m_deltaTime(deltaTime)
        , m_currentTick(currentTick)
        , m_physicsBodyAdapter(physicsBodyAdapter)
    {}

    float getDeltaTime() const { return m_deltaTime; }
    uint32_t getCurrentTick() const { return m_currentTick; }
    PhysicsBodyAdapterType& getPhysicsAdapter() const { return m_physicsBodyAdapter; }

private:
    float m_deltaTime;
    uint32_t m_currentTick;
    PhysicsBodyAdapterType& m_physicsBodyAdapter;
};

template <typename PhysicsBodyAdapterType>
using AllInput = SimulationAllInput<PlayerInputView, IntegrationUtils<PhysicsBodyAdapterType>>;

inline float elapsedSecondsAt(const ProjectileSlot& slot, float dt, uint32_t tick)
{
    const uint32_t elapsedTicks = tick - slot.spawnTick;
    return static_cast<float>(elapsedTicks) * dt;
}

inline glm::vec3 closedFormPosition(const ProjectileSlot& slot, const StaticData& sd, float elapsedSeconds)
{
    const glm::vec3 velocity = slot.spawnDir * sd.projectileSpeed;
    return slot.spawnPos + velocity * elapsedSeconds;
}

template <int Slot>
struct PhysicsDeclaration
{
    static const PhysicalObjectDescriptor& descriptor() { return PhysicsSetup::body; }

    static constexpr const char* name = []() constexpr -> const char* {
        if constexpr (Slot == 0) return "Projectile0";
        else if constexpr (Slot == 1) return "Projectile1";
        else return "Projectile2";
    }();

    template <typename GameStaticDataType>
    static const StaticData& staticDataOf(const GameStaticDataType& gsd) { return gsd.m_projectileStaticData; }

    static std::vector<QueryVolumeDescriptor> queryVolumes(const StaticData& sd)
    {
        return PhysicsSetup::queryVolumes(sd);
    }

    static glm::vec3 attachmentOffset(const StaticData&) { return glm::vec3(0.f); }

    using StateType = brawlerProjectileSimulation::State;
    static       PhysicsBodyState& bodyStateOf(      StateType& s) { return s.slots[Slot].bodyState; }
    static const PhysicsBodyState& bodyStateOf(const StateType& s) { return s.slots[Slot].bodyState; }

    RuntimeBindings bindings;
};

struct Dependencies
{
    using Owned = OwnedDeps<
        brawlerProjectileSimulation::InitialConditions,
        brawlerProjectileSimulation::State>;
    using External = ExternalDeps<>;
    using OwnedDerived = OwnedDeps<brawlerProjectileSimulation::DerivedState>;
    using ExternalDerived = ExternalDeps<>;
    using InputType = brawlerProjectileSimulation::PlayerInputView;
    Owned owned;
    External external;
    OwnedDerived ownedDerived;
    ExternalDerived externalDerived;
};

namespace
{

template <typename PhysicsBodyAdapterType>
void parkBody(PhysicsBodyAdapterType& physics, BodyId bodyId)
{
    glm::mat4 parkTransform(1.f);
    parkTransform[3] = glm::vec4(simFrame::withHeight(glm::vec3(0.f), kParkHeight), 1.f);
    physics.setBodyTransform(bodyId, parkTransform);
    physics.setBodyLinearVelocity(bodyId, glm::vec3(0.f));
}

} // anonymous namespace

template <typename PhysicsBodyAdapterType>
void integrate(float dt,
               const AllInput<PhysicsBodyAdapterType>& input,
               const StaticData& sd,
               Dependencies deps,
               const std::array<RuntimeBindings, kMaxProjectilePoolSize>& bindings)
{
    DerivedState& derived = deps.ownedDerived.edit<DerivedState>();
    InitialConditions& ic = deps.owned.edit<InitialConditions>();
    State& state = deps.owned.edit<State>();
    auto& physics = input.getIntegrationUtils().getPhysicsAdapter();
    const uint32_t currentTick = input.getIntegrationUtils().getCurrentTick();

    {
        const int64_t persistTicks = static_cast<int64_t>(sd.indicatorPersistTicks);
        const int64_t nowTick      = static_cast<int64_t>(currentTick);
        // ⛔G-02  docs/BrawlerProjectileSimulation-guards.md
        auto isExpired = [nowTick, persistTicks](const ProjectileIndicator& e) {
            return nowTick - static_cast<int64_t>(e.tickStamp) >= persistTicks;
        };
        derived.hits.erase(std::remove_if(derived.hits.begin(), derived.hits.end(), isExpired),
                           derived.hits.end());
        derived.blocks.erase(std::remove_if(derived.blocks.begin(), derived.blocks.end(), isExpired),
                             derived.blocks.end());
    }

    uint32_t activeCount = sd.projectilePoolSize;
    if (activeCount > kMaxProjectilePoolSize)
        activeCount = kMaxProjectilePoolSize;

    auto snapBody = [&](const RuntimeBindings& b, const glm::vec3& pos, const glm::vec3& vel)
    {
        glm::mat4 t(1.f);
        t[3] = glm::vec4(pos, 1.f);
        physics.setBodyTransform(b.ownBodyId, t);
        physics.setBodyLinearVelocity(b.ownBodyId, vel);
    };

    for (uint32_t i = 0; i < activeCount; ++i)
    {
        ProjectileSlot& slot = state.slots[i];
        if (!slot.isAlive(currentTick))
            continue;

        const float    elapsedSeconds = elapsedSecondsAt(slot, dt, currentTick);
        const glm::vec3 velocity   = slot.spawnDir * sd.projectileSpeed;
        const glm::vec3 derivedPos = closedFormPosition(slot, sd, elapsedSeconds);

        snapBody(bindings[i], derivedPos, velocity);
        slot.bodyState.position = derivedPos;

        if (elapsedSeconds >= sd.maxLifetime)
        {
            OGBLOG_G("[Projectile.lifetime] slot %u expired (elapsed=%.3f)", i, elapsedSeconds);
            slot.endTick   = currentTick;
            slot.endReason = 1;
            parkBody(physics, bindings[i].ownBodyId);
            continue;
        }

        const SlotDetection& detected = derived.detectedThisTick[i];
        if (detected.outcome == SlotOutcome::None)
            continue;

        if (detected.outcome == SlotOutcome::CancelledByProjectile)
        {
            slot.endTick   = currentTick;
            slot.endReason = static_cast<uint8_t>(detected.outcome);
            OGBLOG_G("[Projectile.cancel] slot %u cancelled by opposing projectile", i);
            parkBody(physics, bindings[i].ownBodyId);
            continue;
        }

        {
            const bool blocked = detected.outcome == SlotOutcome::BlockedByGuard;
            const glm::vec3 charPos = detected.targetRootPosition;

            slot.endTick        = currentTick;
            slot.endReason      = static_cast<uint8_t>(detected.outcome);
            if (blocked)
            {
                glm::vec3 blockPos = detected.objectPosition;
                bool foundIntersection = false;
                const glm::vec2 rayO  = simFrame::planar(surfaceFrame::tiltFromSurface(detected.guardUp, slot.spawnPos));
                const glm::vec2 rayD  = simFrame::planar(surfaceFrame::tiltFromSurface(detected.guardUp, slot.spawnDir));
                const glm::vec2 circC = simFrame::planar(surfaceFrame::tiltFromSurface(detected.guardUp, charPos));
                const glm::vec2 fromC = rayO - circC;
                const float aQ = glm::dot(rayD, rayD);
                const float bQ = 2.f * glm::dot(fromC, rayD);
                const float cQ = glm::dot(fromC, fromC) - brawlerGuard::ringRadiusOf() * brawlerGuard::ringRadiusOf();
                const float disc = bQ * bQ - 4.f * aQ * cQ;
                if (aQ > 1e-8f && disc >= 0.f)
                {
                    const float sq = std::sqrt(disc);
                    float t = (-bQ - sq) / (2.f * aQ);
                    if (t < 0.f)
                        t = (-bQ + sq) / (2.f * aQ);
                    if (t >= 0.f)
                    {
                        blockPos = slot.spawnPos + t * slot.spawnDir;
                        foundIntersection = true;
                    }
                }
                if (!foundIntersection)
                    OGBLOG_G("[Projectile.block] ray missed inner circle, fallback to hit position");

                derived.blocks.push_back({ blockPos, detected.struckRootBodyId, currentTick });
                OGBLOG_G("[Projectile.block] slot %u blocked by rootBodyId=%u", i, detected.struckRootBodyId.value);
            }
            else
            {
                derived.hits.push_back({ detected.objectPosition, detected.struckRootBodyId, currentTick });
                OGBLOG_G("[Projectile.hit] slot %u hit rootBodyId=%u", i, detected.struckRootBodyId.value);
            }
            parkBody(physics, bindings[i].ownBodyId);
        }
    }

    if (ic.spawnRequestPending != 0)
    {
        bool spawned = false;
        for (uint32_t i = 0; i < activeCount; ++i)
        {
            ProjectileSlot& slot = state.slots[i];
            if (!slot.isFree(currentTick))
                continue;

            slot.spawnTick      = currentTick;
            slot.spawnPos       = ic.spawnPos;
            slot.spawnDir       = ic.spawnDir;
            slot.endTick        = 0;
            slot.endReason      = 0;

            const glm::vec3 velocity = ic.spawnDir * sd.projectileSpeed;
            snapBody(bindings[i], ic.spawnPos, velocity);
            slot.bodyState.position = ic.spawnPos;

            spawned = true;
            break;
        }
        if (!spawned)
        {
            OGBLOG_G("[Projectile.poolFull] dropped spawn request");
        }
        ic.spawnRequestPending = 0;
    }
}

struct SubSimulation
{
    using Dependencies        = brawlerProjectileSimulation::Dependencies;
    using PhysicsDeclarations = PhysicsDeclarationList<PhysicsDeclaration<0>, PhysicsDeclaration<1>, PhysicsDeclaration<2>>;

    template <typename CtxT>
    static void integrate(CtxT& ctx)
    {
        const IntegrationUtils<typename CtxT::Game::PhysicsAdapter> utils(ctx.game.dt, ctx.game.tick, ctx.game.physics);
        const std::array<RuntimeBindings, kMaxProjectilePoolSize> projectileBindings = {
            ctx.template bindings<PhysicsDeclaration<0>>(),
            ctx.template bindings<PhysicsDeclaration<1>>(),
            ctx.template bindings<PhysicsDeclaration<2>>()
        };
        brawlerProjectileSimulation::integrate(ctx.game.dt, AllInput<typename CtxT::Game::PhysicsAdapter>(ctx.input, utils),
            ctx.staticData(), ctx.deps, projectileBindings);
    }
};

} // namespace brawlerProjectileSimulation

template <>
struct SerializableFields<brawlerProjectileSimulation::ProjectileSlot>
{
    static constexpr auto get()
    {
        using S = brawlerProjectileSimulation::ProjectileSlot;
        return std::make_tuple(
            SIM_MEMBER(S, spawnTick),
            SIM_MEMBER(S, spawnPos),
            SIM_MEMBER(S, spawnDir),
            SIM_MEMBER(S, endTick),
            SIM_MEMBER(S, endReason));
    }
};

template <>
struct SerializableFields<brawlerProjectileSimulation::State>
{
    static constexpr auto get()
    {
        using S = brawlerProjectileSimulation::State;
        return std::make_tuple(
            SIM_VECTOR(S, slots, brawlerProjectileSimulation::kMaxProjectilePoolSize));
    }
};

template <>
struct SerializableFields<brawlerProjectileSimulation::InitialConditions>
{
    static constexpr auto get()
    {
        using IC = brawlerProjectileSimulation::InitialConditions;
        return std::make_tuple(
            SIM_MEMBER(IC, spawnRequestPending),
            SIM_MEMBER(IC, spawnPos),
            SIM_MEMBER(IC, spawnDir));
    }
};

static_assert(SimulationState<brawlerProjectileSimulation::State>);
static_assert(SimulationInitialConditions<brawlerProjectileSimulation::InitialConditions>);

namespace brawlerProjectileSimulation
{
constexpr std::uint32_t wireSyncSize()
{
    return compositeSyncSize<InitialConditions, State>();
}
} // namespace brawlerProjectileSimulation

OGSIM_OPTIMIZE_ON
