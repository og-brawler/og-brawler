#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerRingoutRespawnSystem-rationale.md

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "glm/geometric.hpp"
#include "glm/vec3.hpp"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/SimulationSerialization.h"
#include "OGSimulation/SystemDependencies.h"
#include "OGSimulation/SystemsExecutor.h"
#include "OGSimulation/SystemRoleAffinity.h"
#include "OGSimulation/OGAssert.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
#include "OGBrawler/BrawlerRingoutSimulation.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawlerLog.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerRingout
{

struct RespawnPreIntegrateDependencies
{
    using Owned           = OwnedDeps<>;
    using External        = ExternalDeps<brawlerRingout::InitialConditions&,
                                         const brawlerRingout::State&,
                                         const brawlerMovementSimulation::InitialConditions&,
                                         const brawlerMovementSimulation::State&>;
    using OwnedDerived    = OwnedDeps<>;
    using ExternalDerived = ExternalDeps<>;
    Owned owned; External external; OwnedDerived ownedDerived; ExternalDerived externalDerived;
};
using RespawnPreIntegrate =
    SystemDependencies<SimulatableDependencies<SimulatableBrawler, RespawnPreIntegrateDependencies>>;

struct RespawnPostIntegrateDependencies
{
    using Owned           = OwnedDeps<>;
    using External        = ExternalDeps<brawlerRingout::InitialConditions&,
                                         const brawlerRingout::State&,
                                         const brawlerMovementSimulation::InitialConditions&,
                                         const brawlerMovementSimulation::State&>;
    using OwnedDerived    = OwnedDeps<>;
    using ExternalDerived = ExternalDeps<const brawlerRingout::DerivedState&>;
    Owned owned; External external; OwnedDerived ownedDerived; ExternalDerived externalDerived;
};
using RespawnPostIntegrate =
    SystemDependencies<SimulatableDependencies<SimulatableBrawler, RespawnPostIntegrateDependencies>>;

class RespawnSlotSystem
{
public:
    static constexpr SystemRoleAffinity kRoleAffinity = SystemRoleAffinity::AuthorityOnly;

    using PreIntegrate          = RespawnPreIntegrate;
    using PostIntegrate         = RespawnPostIntegrate;
    using OnCharacterRegistered = SystemDependencies<>;

    void preIntegrate(const SimulationTimeStep& step,
                      SystemView<PreIntegrate> view,
                      const simulatableBrawler::StaticData& staticData)
    {
        const uint32_t tick = step.getTick();
        chooseFor(view, staticData.m_ringoutStaticData, tick, "respawn",
            [tick](const auto& brawler) { return respawnIsDue(brawler.deps.external.template get<State>(), tick); });
    }

    void postIntegrate(const SimulationTimeStep& step,
                       SystemView<PostIntegrate> view,
                       const simulatableBrawler::StaticData& staticData)
    {
        chooseFor(view, staticData.m_ringoutStaticData, step.getTick(), "death",
            [](const auto& brawler) { return brawler.deps.externalDerived.template get<DerivedState>().diedThisTick; });
    }

    void onCharacterRegistered(unsigned int /*id*/,
                               SystemView<OnCharacterRegistered> /*view*/,
                               const simulatableBrawler::StaticData& staticData)
    {
        OG_CHECK(kSpawnPointOccupiedRadius > 2.f * staticData.m_movementStaticData.capsuleRadius,
            "brawlerRingout::kSpawnPointOccupiedRadius must exceed two capsule radii: below that, two "
            "capsules standing side by side at one spawn point read as 'free' and a respawn lands in "
            "the other body. Raise the radius with the capsule.");
    }

private:
    template <typename ViewT>
    static auto rowsInIdOrder(ViewT& view)
    {
        return view.template of<SimulatableBrawler>().sortedById();
    }

    template <typename HandleT>
    static std::vector<glm::vec3> occupantsOtherThan(const std::vector<HandleT>& rows, unsigned int id,
                                                     const StaticData& sd)
    {
        std::vector<glm::vec3> occupants;
        for (const HandleT& row : rows)
        {
            if (row.id == id)
                continue;

            const auto& external = row.deps.external;
            if (isDead(external.template get<State>()))
            {
                const uint32_t reserved = external.template get<InitialConditions>().spawnSlot;
                if (reserved < kMaxSpawnPoints)
                    occupants.push_back(sd.spawnPoints[reserved]);
                continue;
            }

            const auto& movementIc = external.template get<brawlerMovementSimulation::InitialConditions>();
            occupants.push_back(movementIc.teleportPending != 0u
                ? movementIc.teleportPos
                : external.template get<brawlerMovementSimulation::State>().bodyState.position);
        }
        return occupants;
    }

    static float nearestOccupantDistance(const glm::vec3& point, const std::vector<glm::vec3>& occupants)
    {
        float nearest = -1.f;
        for (const glm::vec3& occupant : occupants)
        {
            const float distance = std::sqrt(glm::dot(occupant - point, occupant - point));
            if (nearest < 0.f || distance < nearest)
                nearest = distance;
        }
        return nearest;
    }

    template <typename ViewT, typename Selects>
    static void chooseFor(ViewT& view, const StaticData& sd, uint32_t tick,
                          const char* when, Selects selects)
    {
        auto rows = rowsInIdOrder(view);
        OG_CHECK(std::is_sorted(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.id < b.id; }),
            "brawlerRingout::RespawnSlotSystem - the rows are not in id order, so rowsInIdOrder no longer "
            "takes the view's sortedById(). Two characters choosing in the same tick compete for the same "
            "free slot, and a walk in storage order visits an unordered map: without the id order the "
            "winner is the walk order's, not the id's. This check is that id-order rule, the one"
            " ScoreSystem's postIntegrate keeps with its own sort.");

        for (auto& row : rows)
        {
            if (!selects(row))
                continue;

            const std::vector<glm::vec3> occupants = occupantsOtherThan(rows, row.id, sd);
            InitialConditions& ic = row.deps.external.template edit<InitialConditions>();
            const uint32_t before = ic.spawnSlot;
            const uint32_t chosen = chooseRespawnSlot(before, sd.spawnPoints, occupants);
            ic.spawnSlot = chosen;

            if (chosen >= kMaxSpawnPoints)
                continue;

            const bool occupied = spawnPointIsOccupied(sd.spawnPoints[chosen], occupants);
            OGBLOG_G("%s[Ringout.respawnSlot] tick=%u id=%u at=%s slot=%u->%u nearestOccupant=%.3f "
                     "radius=%.3f occupied=%u",
                occupied ? "[Warning]" : "", tick, row.id, when, before, chosen,
                nearestOccupantDistance(sd.spawnPoints[chosen], occupants), kSpawnPointOccupiedRadius,
                occupied ? 1u : 0u);
        }
    }
};

} // namespace brawlerRingout

static_assert(DeclaredSimulationSystem<brawlerRingout::RespawnSlotSystem, simulatableBrawler::StaticData>,
    "brawlerRingout::RespawnSlotSystem must satisfy the DeclaredSimulationSystem concept, og-simulation's "
    "declared system shape: no list of required simulatables, a static constant SystemRoleAffinity "
    "kRoleAffinity, and each hook it defines declared under its capitalised name (PreIntegrate, "
    "PostIntegrate, OnCharacterRegistered) and taking (step|id, SystemView<Decl>, staticData). Asserted "
    "at the definition because the game's executor alias is in a UE module file the low-level-test "
    "target cannot compile.");

static_assert(brawlerRingout::RespawnSlotSystem::kRoleAffinity == SystemRoleAffinity::AuthorityOnly,
    "brawlerRingout::RespawnSlotSystem must stay AuthorityOnly. It writes the wire-carried "
    "InitialConditions::spawnSlot from the OTHER characters' positions; on a client those are "
    "predictions, and on a replayed tick they are a rewind's. AllRoles makes every peer choose its "
    "own slot and the authority's correction fight it. This assertion is that rule; there is no "
    "guard entry for it.");

static_assert(!Serializable<brawlerRingout::RespawnSlotSystem>,
    "brawlerRingout::RespawnSlotSystem holds no state and must stay off the wire: the slot it chooses "
    "rides InitialConditions::spawnSlot, which is already serialized.");

OGSIM_OPTIMIZE_ON
