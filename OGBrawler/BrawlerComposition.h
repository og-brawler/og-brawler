#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerComposition-rationale.md · docs/BrawlerComposition-guards.md

#include "OGSimulation/BodySlotOccupancy.h"
#include "OGSimulation/RenderSnapshot.h"
#include "OGSimulation/SimulatableList.h"
#include "OGSimulation/SimulationComposite.h"
#include "OGSimulation/SimulationObjectStorage.h"
#include "OGSimulation/SimulationReconciliation.h"
#include "OGSimulation/SimulationInputResolution.h"
#include "OGSimulation/SimulationNetSync.h"
#include "OGSimulation/SimulationIntegrationExecutor.h"
#include "OGSimulation/SystemsExecutor.h"
#include "OGSimulation/SimulationManager.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attacks/Radial/RadialHitDetectionSystem.h"
#include "OGBrawler/Attacks/Projectile/ProjectileHitDetectionSystem.h"
#include "OGBrawler/Attacks/Pulse/PulseHitDetectionSystem.h"
#include "OGBrawler/Attack/BrawlerHitRoutingSystem.h"
#include "OGBrawler/BrawlerRingoutRespawnSystem.h"
#include "OGBrawler/BrawlerRingoutScoreSystem.h"

#include <cstddef>
#include <type_traits>
#include <utility>

namespace brawlerComposition
{
template <typename PhysicsCompositeT>
struct DeclarationCountOf;

template <typename... DeclarationTs>
struct DeclarationCountOf<SimulationComposite<DeclarationTs...>>
	: std::integral_constant<std::size_t, sizeof...(DeclarationTs)>
{
};

template <typename... SimulatableTs>
struct BodiesPerSlotOf
{
	static_assert(sizeof...(SimulatableTs) == 1,
		"BrawlerComposition::RenderSnapshot sizes each slot by the one simulatable's physics composite; a pack of more "
		"than one simulatable needs its own body count (was the literal 6, og-brawler-feature-separation A23)");
};

template <typename SimulatableT>
struct BodiesPerSlotOf<SimulatableT>
	: DeclarationCountOf<std::remove_cvref_t<decltype(std::declval<const SimulatableT&>().getPhysicsComposite())>>
{
};
} // namespace brawlerComposition

template <typename EngineTraitsT>
struct BrawlerComposition
{
	// ⛔G-01  docs/BrawlerComposition-guards.md
	using Simulatables    = SimulatableList<SimulatableBrawler>;
	using Storage         = apply_t<SimulationObjectStorage,     Simulatables>;
	using NetSync         = apply_t<SimulationNetSync,           Simulatables>;
	using InputResolution = apply_t<SimulationInputResolution,   Simulatables>;
	using Reconciliation  = apply_t<SimulationReconciliation,    Simulatables>;
	using RenderSnapshot  = RenderSnapshotT<kMaxSimulatableSlots * apply_t<brawlerComposition::BodiesPerSlotOf, Simulatables>::value>;

	template <typename... SimulatableTs>
	using IntegrationExecFor = SimulationIntegrationExecutor<
		simulatableBrawler::StaticData, typename EngineTraitsT::BodyAdapter, typename EngineTraitsT::QueryAdapter,
		SimulatableTs...>;
	using IntegrationExec = apply_t<IntegrationExecFor, Simulatables>;

	using Systems = SystemList<
		brawlerRadial::HitDetectionSystem<typename EngineTraitsT::BodyAdapter, typename EngineTraitsT::QueryAdapter>,

		brawlerProjectile::HitDetectionSystem<typename EngineTraitsT::BodyAdapter, typename EngineTraitsT::QueryAdapter>,

		brawlerPulse::HitDetectionSystem<typename EngineTraitsT::BodyAdapter, typename EngineTraitsT::QueryAdapter>,

		brawlerHitRouting::System,
		brawlerRingout::ScoreSystem,
		brawlerRingout::RespawnSlotSystem>;

	template <typename... SystemTs>
	using SystemsExecFor = SimulationSystemsExecutor<Simulatables, simulatableBrawler::StaticData, SystemTs...>;
	using SystemsExec = apply_t<SystemsExecFor, Systems>;

	using Manager = SimulationManager<
		IntegrationExec, NetSync, InputResolution, Reconciliation,
		SystemsExec, Storage, simulatableBrawler::StaticData>;
};
