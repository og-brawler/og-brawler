#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/ProjectileHitDetectionSystem-rationale.md · docs/ProjectileHitDetectionSystem-guards.md

#include <utility>
#include <vector>

#include "OGSimulation/SimulatableList.h"
#include "OGSimulation/StorageView.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/SystemRoleAffinity.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileHitDetection.h"
#include "OGBrawler/Attacks/Projectile/ProjectileHitReport.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attack/HitTargets.h"
#include "OGBrawler/Attack/BrawlerHitRoutingSystem.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerProjectile
{

// ∴D-01  docs/ProjectileHitDetectionSystem-rationale.md
template <typename PhysicsReaderType, typename SpatialQueryAdapterType>
class HitDetectionSystem
{
public:
	using RequiredSimulatables = SimulatableList<SimulatableBrawler>;
	// ⛔G-05  docs/ProjectileHitDetectionSystem-guards.md
	using FiresBefore = SystemList<brawlerHitRouting::System>;
	// ⛔G-06  docs/ProjectileHitDetectionSystem-guards.md
	using Requires = SystemList<brawlerHitRouting::System>;

	// ⛔G-01  docs/ProjectileHitDetectionSystem-guards.md
	static constexpr SystemRoleAffinity kRoleAffinity = SystemRoleAffinity::AllRoles;

	// ⛔G-02  docs/ProjectileHitDetectionSystem-guards.md
	HitDetectionSystem(const PhysicsReaderType& physics, SpatialQueryAdapterType& queryAdapter)
		: m_physics(&physics)
		, m_queryAdapter(&queryAdapter)
	{}

	const PhysicsReaderType& physicsAdapter() const { return *m_physics; }
	SpatialQueryAdapterType& queryAdapter() const { return *m_queryAdapter; }

	void preIntegrate(const SimulationTimeStep& step,
	                  StorageView<SimulatableBrawler> view,
	                  const simulatableBrawler::StaticData& staticData)
	{
		// ⛔G-03  docs/ProjectileHitDetectionSystem-guards.md
		const auto ordered = view.sortedById<SimulatableBrawler>();

		std::vector<ProjectileShooter> shooters;
		shooters.reserve(ordered.size());
		for (const auto& [id, shooter] : ordered)
			shooters.push_back(projectileShooterOf(*shooter));
		// ⛔G-04  docs/ProjectileHitDetectionSystem-guards.md
		detectProjectileHits(step.getDeltaSeconds(), step.getTick(), staticData.m_projectileStaticData,
			shooters, *m_physics, *m_queryAdapter);

		const brawlerAttack::HitTargets targets(ordered);
		for (const auto& [id, shooter] : ordered)
			brawlerProjectile::reportHits(*shooter, targets, staticData,
				shooter->editAllState().editDerivedState().edit<brawlerAttack::ReportedHits>());
	}

	void postIntegrate(const SimulationTimeStep& /*step*/,
	                   StorageView<SimulatableBrawler> /*view*/,
	                   const simulatableBrawler::StaticData& /*staticData*/)
	{
	}

	void onCharacterRegistered(unsigned int /*id*/,
	                           StorageView<SimulatableBrawler> /*view*/,
	                           const simulatableBrawler::StaticData& /*staticData*/)
	{
	}

	void onCharacterUnregistered(unsigned int /*id*/,
	                             StorageView<SimulatableBrawler> /*view*/,
	                             const simulatableBrawler::StaticData& /*staticData*/)
	{
	}

private:
	const PhysicsReaderType* m_physics;
	SpatialQueryAdapterType* m_queryAdapter;
};

} // namespace brawlerProjectile

OGSIM_OPTIMIZE_ON
