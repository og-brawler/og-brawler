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

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

namespace brawlerGround
{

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
		ctx.deps.ownedDerived.template edit<GroundSample>() = brawlerMovement::attackGroundOf(
			ctx.deps.external.template get<brawlerMovementSimulation::State>(), ctx.staticData(), ctx.bindings(),
			ctx.game.query);
	}
};

} // namespace brawlerGround

OGSIM_OPTIMIZE_ON
