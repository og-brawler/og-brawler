#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/RadialHitDetectionSystem-rationale.md · docs/RadialHitDetectionSystem-guards.md

#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include "OGSimulation/SimulatableList.h"
#include "OGSimulation/StorageView.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/SystemRoleAffinity.h"
#include "OGSimulation/SpatialQueryResult.h"
#include "OGSimulation/OGAssert.h"
#include "OGBrawler/SimulatableBrawler.h"
#include "OGBrawler/Attacks/Radial/RadialHitDetection.h"
#include "OGBrawler/Attacks/Radial/RadialHitReport.h"
#include "OGBrawler/Attack/HitEvent.h"
#include "OGBrawler/Attack/HitTargets.h"
#include "OGBrawler/Attack/BrawlerHitRoutingSystem.h"
#include "OGBrawler/SimCharacterId.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerRadial
{

// ∴D-01  docs/RadialHitDetectionSystem-rationale.md
template <typename PhysicsReaderType, typename SpatialQueryAdapterType>
class HitDetectionSystem
{
public:
	using RequiredSimulatables = SimulatableList<SimulatableBrawler>;
	// ⛔G-06  docs/RadialHitDetectionSystem-guards.md
	using FiresBefore = SystemList<brawlerHitRouting::System>;
	// ⛔G-07  docs/RadialHitDetectionSystem-guards.md
	using Requires = SystemList<brawlerHitRouting::System>;

	// ⛔G-01  docs/RadialHitDetectionSystem-guards.md
	static constexpr SystemRoleAffinity kRoleAffinity = SystemRoleAffinity::AllRoles;

	// ⛔G-02  docs/RadialHitDetectionSystem-guards.md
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
		// ⛔G-03  docs/RadialHitDetectionSystem-guards.md
		const auto ordered = view.sortedById<SimulatableBrawler>();

		// ⛔G-04  docs/RadialHitDetectionSystem-guards.md
		const auto resolveTargetId = [this](BodyId rootBodyId) {
			const auto found = m_targetIdByRootBodyId.find(rootBodyId.value);
			return found == m_targetIdByRootBodyId.end() ? SimCharacterId::None : found->second;
		};
		for (const auto& [id, attacker] : ordered)
			brawlerHitDetection::detectRadialHits(step.getDeltaSeconds(), *attacker, staticData, *m_physics, *m_queryAdapter,
				resolveTargetId);

		const brawlerAttack::HitTargets targets(ordered);
		for (const auto& [id, attacker] : ordered)
			brawlerRadial::reportHits(*attacker, targets, staticData,
				attacker->editAllState().editDerivedState().edit<brawlerAttack::ReportedHits>());
	}

	void postIntegrate(const SimulationTimeStep& /*step*/,
	                   StorageView<SimulatableBrawler> /*view*/,
	                   const simulatableBrawler::StaticData& /*staticData*/)
	{
	}

	void onCharacterRegistered(unsigned int id,
	                           StorageView<SimulatableBrawler> view,
	                           const simulatableBrawler::StaticData& /*staticData*/)
	{
		OG_CHECK(id <= SimCharacterIdAllocator::kLastAssignable,
			"brawlerRadial::HitDetectionSystem::onCharacterRegistered - the storage key is not a SimCharacterId. "
			"The hit ledger records this key as a 1-byte peer-stable id (og-netcode-v2-field-defects task 27).");
		const std::uint32_t rootBodyId = view.get<SimulatableBrawler>(id).getCharacterBindings().capsuleBodyId.value;
		// ⛔G-05  docs/RadialHitDetectionSystem-guards.md
		m_targetIdByRootBodyId[rootBodyId] = static_cast<SimCharacterId>(id);
	}

	void onCharacterUnregistered(unsigned int id,
	                             StorageView<SimulatableBrawler> /*view*/,
	                             const simulatableBrawler::StaticData& /*staticData*/)
	{
		for (auto it = m_targetIdByRootBodyId.begin(); it != m_targetIdByRootBodyId.end(); )
		{
			if (it->second == static_cast<SimCharacterId>(id))
				it = m_targetIdByRootBodyId.erase(it);
			else
				++it;
		}
	}

private:
	const PhysicsReaderType* m_physics;
	SpatialQueryAdapterType* m_queryAdapter;
	std::unordered_map<std::uint32_t, SimCharacterId> m_targetIdByRootBodyId;
};

} // namespace brawlerRadial

OGSIM_OPTIMIZE_ON
