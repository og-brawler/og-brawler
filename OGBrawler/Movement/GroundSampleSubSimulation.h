#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/GroundSampleSubSimulation-rationale.md

#include "OGBrawler/BrawlerGroundFrame.h"
#include "OGBrawler/BrawlerSyncedPlayerInput.h"
#include "OGBrawler/Movement/BrawlerMovementSimulation.h"
#include "OGBrawler/Movement/MovementQueries.h"
#include "OGSimulation/PhysicsDeclaration.h"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SubSimulationList.h"

#include "glm/geometric.hpp"
#include "glm/vec3.hpp"

#include <cstdint>
#include <optional>

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerGround
{

inline constexpr float kLeastNormalChange = 1.745e-3f;

inline std::optional<float> rootHeightAbove(const GroundSample& ground, const glm::vec3& root,
	const brawlerMovementSimulation::StaticData& sd)
{
	if (!ground.contactPoint)
		return std::nullopt;
	const float height = glm::dot(root - *ground.contactPoint, ground.normal) / ground.normal.y;
	const float reach = sd.capsuleHalfHeight + sd.rideHeight + sd.snapDistance + sd.capsuleRadius * (1.f / ground.normal.y - 1.f);
	return height > 0.f && height <= reach ? std::optional<float>(height) : std::nullopt;
}

inline GroundSample withChangesSince(GroundSample previous, const GroundSample& now, const glm::vec3& root,
	const brawlerMovementSimulation::StaticData& sd, std::uint32_t tick)
{
	std::optional<float> heightBefore = rootHeightAbove(previous, root, sd);
	std::optional<glm::vec3> pointBefore = heightBefore ? previous.contactPoint : std::nullopt;
	while (previous.lastChange && previous.lastChange->tick >= tick)
	{
		previous.normal = previous.lastChange->normalBefore;
		heightBefore = previous.lastChange->rootHeightBefore;
		pointBefore = previous.lastChange->contactPointBefore;
		previous.lastChange = previous.changeBeforeLast;
		previous.changeBeforeLast.reset();
	}
	const glm::vec3 turn = now.normal - previous.normal;
	if (glm::dot(turn, turn) <= kLeastNormalChange * kLeastNormalChange)
		return GroundSample{now.normal, now.contactPoint, previous.lastChange, previous.changeBeforeLast};
	return GroundSample{now.normal, now.contactPoint, NormalChange{tick, previous.normal, heightBefore, pointBefore}, previous.lastChange};
}

struct PlayerInputView
{
	static PlayerInputView from(const simulatableBrawler::SyncedPlayerInput&)
	{
		return PlayerInputView{};
	}
};

struct Dependencies
{
	using Owned           = OwnedDeps<>;
	using External        = ExternalDeps<const brawlerMovementSimulation::State&>;
	using OwnedDerived    = OwnedDeps<GroundSample>;
	using ExternalDerived = ExternalDeps<>;
	using InputType       = brawlerGround::PlayerInputView;
	Owned owned;
	External external;
	OwnedDerived ownedDerived;
	ExternalDerived externalDerived;
};

struct SubSimulation
{
	using Dependencies        = brawlerGround::Dependencies;
	using PhysicsDeclarations = PhysicsDeclarationList<brawlerMovementSimulation::PhysicsDeclaration>;
	using IntegratesBefore    = SubSimulationList<brawlerMovementSimulation::SubSimulation>;

	template <typename CtxT>
	static void integrate(CtxT& ctx)
	{
		const brawlerMovementSimulation::State& movement =
			ctx.deps.external.template get<brawlerMovementSimulation::State>();
		GroundSample& sample = ctx.deps.ownedDerived.template edit<GroundSample>();
		sample = withChangesSince(sample,
			brawlerMovement::attackGroundOf(movement, ctx.staticData(), ctx.bindings(), ctx.game.query),
			movement.bodyState.position, ctx.staticData(), ctx.game.tick);
	}
};

} // namespace brawlerGround

OGSIM_OPTIMIZE_ON
