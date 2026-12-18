#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/ProjectileHitDetectionSystem-rationale.md · docs/ProjectileHitDetectionSystem-guards.md

#include <utility>
#include <vector>

#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/SubSimulationList.h"
#include "OGSimulation/SystemDependencies.h"
#include "OGSimulation/SystemRoleAffinity.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileHitDetection.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileSimulation.h"
#include "OGBrawler/Attacks/Projectile/ProjectileHitReport.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
#include "OGBrawler/Attack/HitRoutingDerivedState.h"
#include "OGBrawler/Attack/HitTargets.h"
#include "OGBrawler/Attack/BrawlerHitRoutingSystem.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerProjectile
{

struct HitDetectionPreIntegrateDependencies
{
	using Owned               = OwnedDeps<>;
	using External            = ExternalDeps<const brawlerProjectileSimulation::State&,
	                                         const dAttackMachineSimulation::State&>;
	using OwnedDerived        = OwnedDeps<>;
	using ExternalDerived     = ExternalDeps<brawlerProjectileSimulation::DerivedState&, brawlerHitRouting::derivedState::ReportedHits&>;
	using PhysicsDeclarations = PhysicsDeclarationList<brawlerProjectileSimulation::PhysicsDeclaration<0>,
	                                                   brawlerProjectileSimulation::PhysicsDeclaration<1>,
	                                                   brawlerProjectileSimulation::PhysicsDeclaration<2>>;
	using Constants           = SimulatableConstants<simulatableBrawler::CharacterBindings>;
	Owned owned; External external; OwnedDerived ownedDerived; ExternalDerived externalDerived;
};
using HitDetectionPreIntegrate =
	SystemDependencies<SimulatableDependencies<SimulatableBrawler, HitDetectionPreIntegrateDependencies>>;

// ∴D-01  docs/ProjectileHitDetectionSystem-rationale.md
template <typename PhysicsReaderType, typename SpatialQueryAdapterType>
class HitDetectionSystem
{
public:
	// ⛔G-01  docs/ProjectileHitDetectionSystem-guards.md
	static constexpr SystemRoleAffinity kRoleAffinity = SystemRoleAffinity::AllRoles;

	using PreIntegrate = HitDetectionPreIntegrate;

	// ⛔G-02  docs/ProjectileHitDetectionSystem-guards.md
	HitDetectionSystem(const PhysicsReaderType& physics, SpatialQueryAdapterType& queryAdapter)
		: m_physics(&physics)
		, m_queryAdapter(&queryAdapter)
	{}

	const PhysicsReaderType& physicsAdapter() const { return *m_physics; }
	SpatialQueryAdapterType& queryAdapter() const { return *m_queryAdapter; }

	void preIntegrate(const SimulationTimeStep& step,
	                  SystemView<PreIntegrate> view,
	                  const simulatableBrawler::StaticData& staticData)
	{
		// ⛔G-03  docs/ProjectileHitDetectionSystem-guards.md
		auto ordered = view.of<SimulatableBrawler>().sortedById();

		std::vector<ProjectileShooter> shooters;
		shooters.reserve(ordered.size());
		for (auto& shooter : ordered)
			shooters.push_back(projectileShooterOf(shooter));
		// ⛔G-04  docs/ProjectileHitDetectionSystem-guards.md
		detectProjectileHits(step.getDeltaSeconds(), step.getTick(), staticData.m_projectileStaticData,
			shooters, *m_physics, *m_queryAdapter);

		const brawlerAttack::HitTargets targets(ordered);
		for (auto& shooter : ordered)
			brawlerProjectile::reportHits(shooter, targets, staticData,
				shooter.deps.externalDerived.edit<brawlerHitRouting::derivedState::ReportedHits>());
	}

private:
	const PhysicsReaderType* m_physics;
	SpatialQueryAdapterType* m_queryAdapter;
};

} // namespace brawlerProjectile

OGSIM_OPTIMIZE_ON
