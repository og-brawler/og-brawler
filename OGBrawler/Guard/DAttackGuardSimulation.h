#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/DAttackGuardSimulation-rationale.md · docs/DAttackGuardSimulation-guards.md

#include "OGSimulation/OGTypes.h"
#include <algorithm>
#include <vector>
#include <limits>
#include "glm/vec3.hpp"
#include <glm/gtc/quaternion.hpp>
#include "OGBrawler/Attacks/Radial/DAttackRadialSequence.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
#include "OGBrawler/Guard/HoldGuard.h"
#include "OGBrawler/BrawlerGroundFrame.h"
#include "OGBrawler/BrawlerSyncedPlayerInput.h"
#include "OGSimulation/SimulationDependencies.h"
#include "OGSimulation/SubSimulationList.h"
#include "OGSimulation/SimulationComparisonGlm.h"
#include "OGSimulation/SimulationFieldDescriptors.h"
#include "OGSimulation/PhysicsBodyState.h"
#include "OGSimulation/PhysicsDeclaration.h"
#include "OGSimulation/QueryGeometry.h"
#include "OGBrawler/CollisionCategoryConstants.h"
#include "OGSimulation/SimulationFrame.h"
#include "OGSimulation/SurfaceFrame.h"
#include "OGSimulation/SimTrig.h"

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF


class DAttackRadialSequence;
namespace brawlerMovementSimulation { struct SubSimulation; }

namespace dAttackGuardSimulation
{

class StaticData
{
};

struct PhysicsSetup
{
	static inline const PhysicalObjectDescriptor body{
		BodyDescriptor{
			.simulatePhysics = true,
			.enableGravity = false
		},
		{   /*shapes*/
			ShapeDescriptor{
				SphereGeometry{0.4f},
				CollisionCategories::single(collisionCategory::guard)
			}
		}
	};
};

using RuntimeBindings = PhysicsRuntimeBindings;

class DerivedState
{
public:
};

struct PlayerInputView
{
	glm::vec3 aimDirection{};

	static PlayerInputView from(const simulatableBrawler::SyncedPlayerInput& in)
	{
		return PlayerInputView{ .aimDirection = in.aimDirection };
	}
};

template <typename PhysicsBodyAdapterType, typename SpatialQueryAdapterType>
class IntegrationUtils
{
public:
	IntegrationUtils(float deltaTime,
		PhysicsBodyAdapterType& physicsBodyAdapter,
		SpatialQueryAdapterType& queryAdapter)
		: m_deltaTime(deltaTime)
		, m_physicsBodyAdapter(physicsBodyAdapter)
		, m_queryAdapter(queryAdapter)
	{}

	float getDeltaTime() const { return m_deltaTime; }
	PhysicsBodyAdapterType& getPhysicsAdapter() const { return m_physicsBodyAdapter; }
	SpatialQueryAdapterType& getQueryAdapter() const { return m_queryAdapter; }

private:
	float m_deltaTime;
	PhysicsBodyAdapterType& m_physicsBodyAdapter;
	SpatialQueryAdapterType& m_queryAdapter;
};

template <typename PhysicsBodyAdapterType, typename SpatialQueryAdapterType>
using AllInput = SimulationAllInput<PlayerInputView, IntegrationUtils<PhysicsBodyAdapterType, SpatialQueryAdapterType>>;


class InitialConditions
{
public:
	InitialConditions()
	{}

private:
};

class State
{
public:
	PhysicsBodyState bodyState;
};

struct PhysicsDeclaration
{
	static const PhysicalObjectDescriptor& descriptor() { return PhysicsSetup::body; }
	static constexpr const char* name = "GuardAxis";
	static constexpr RenderCorrectionMode renderCorrection = RenderCorrectionMode::SnapInRootFrame;

	template <typename GameStaticDataType>
	static const StaticData& staticDataOf(const GameStaticDataType& gsd) { return gsd.m_guardSimulationStaticData; }

	static std::vector<QueryVolumeDescriptor> queryVolumes(const StaticData& /*sd*/) {
		return std::vector<QueryVolumeDescriptor>{};
	}
	static glm::vec3 attachmentOffset(const StaticData& sd) {
		(void)sd;
		constexpr glm::vec3 offset = simFrame::kUp * 0.3f;
		return offset;
	}

	using StateType = dAttackGuardSimulation::State;
	static       PhysicsBodyState& bodyStateOf(      StateType& s) { return s.bodyState; }
	static const PhysicsBodyState& bodyStateOf(const StateType& s) { return s.bodyState; }

	RuntimeBindings bindings;
};

static_assert(renderCorrectionModeOf<PhysicsDeclaration>() == RenderCorrectionMode::SnapInRootFrame,
	"dAttackGuardSimulation::PhysicsDeclaration must declare renderCorrection = RenderCorrectionMode::SnapInRootFrame, "
	"spelt exactly: a misspelt member reads as Smooth. With it, the render drops the guard's own correction error and "
	"draws it at its corrected pose in the capsule's smoothed frame. Smooth would blend a corrected guard facing in over "
	"the smoothing time, and the block-prediction predicate (wouldGuardBlock on the guard transform the render poses write "
	"into a worker client's shadow world) would read that stale facing.");

struct Dependencies {
	using Owned = OwnedDeps<
		dAttackGuardSimulation::InitialConditions,
		dAttackGuardSimulation::State>;
	using External = ExternalDeps<
		const dAttackMachineSimulation::State&>;
	using OwnedDerived = OwnedDeps<dAttackGuardSimulation::DerivedState>;
	using ExternalDerived = ExternalDeps<const brawlerGround::GroundSample&>;
	using InputType = dAttackGuardSimulation::PlayerInputView;
	Owned owned;
	External external;
	OwnedDerived ownedDerived;
	ExternalDerived externalDerived;
};

namespace
{

} //anonymous namespace
template <typename PhysicsBodyAdapterType, typename SpatialQueryAdapterType>
void integrate(float deltaSeconds,
	const AllInput<PhysicsBodyAdapterType, SpatialQueryAdapterType>& input,
	const StaticData& staticData,
	Dependencies deps,
	const RuntimeBindings& bindings)
{
	DerivedState& derivedState = deps.ownedDerived.edit<DerivedState>();
	const brawlerGround::GroundSample& ground = deps.externalDerived.get<brawlerGround::GroundSample>();
	const InitialConditions& initialConditions = deps.owned.get<InitialConditions>();
	State& state = deps.owned.edit<State>();
	const dAttackMachineSimulation::State& attackMachineSimulation = deps.external.get<dAttackMachineSimulation::State>();

	auto& physics = input.getIntegrationUtils().getPhysicsAdapter();
	auto& queryAdapter = input.getIntegrationUtils().getQueryAdapter();

	const glm::mat4 parentTransform = physics.getBodyTransform(bindings.parentBodyId);
	const glm::vec3 rootTranslation = glm::vec3(parentTransform[3]) + bindings.attachmentOffset;

	const glm::vec3 rawAim = simFrame::flatten(surfaceFrame::tiltFromSurface(ground.normal, input.getPlayerInput().aimDirection));
	const float aimLen = glm::length(rawAim);
	constexpr glm::vec3 defaultForward = simFrame::kForward;
	constexpr glm::vec3 aimFallbackAxis = simFrame::withHeight(glm::vec3(0.f), -1.f);
	static_assert(simFrameDetail::sameBits(aimFallbackAxis, glm::vec3(0.f, -1.f, 0.f)),
	    "aimFallbackAxis must stay (0,-1,0) with +0 zeros: it is the guard pose's rotation axis inside the near-pole band. "
	    "Not simFrame::kTurnAxis or kUp: they are +Y since og-sim-metres-yup task 26, and rotate(a, +Y) is rotate(-a, -Y), a turned guard body. "
	    "Not -simFrame::kUp or kUp * -1.f: their -0 zeros differ from this axis. "
	    "Was the chart-P simFrame::kTurnAxis.");

	const glm::vec3 aimDirection = (aimLen > 0.0001f) ? (rawAim / aimLen) : defaultForward;
	const float aimDot = glm::clamp(glm::dot(aimDirection, defaultForward), -1.f, 1.f);
	const float aimAngle = simTrig::acos(aimDot);

	// ⛔G-01  docs/DAttackGuardSimulation-guards.md
	const bool aimEqualsForward = glm::abs(glm::abs(aimDot) - 1.f) < 0.0001f;
	const glm::vec3 aimRotationAxis = [&aimEqualsForward, &aimFallbackAxis, &defaultForward, &aimDirection]() {
		if (aimEqualsForward)
			return aimFallbackAxis;
		else
			return glm::normalize(glm::cross(defaultForward, aimDirection));
		}();

	glm::mat4 guardTransform = simTrig::rotate(glm::mat4(1.f), aimAngle, aimRotationAxis);
	guardTransform = glm::mat4(surfaceFrame::tiltMatrix(ground.normal)) * guardTransform;
	guardTransform[3] = glm::vec4(rootTranslation, 1.f);
	physics.setBodyTransform(bindings.ownBodyId, guardTransform);

	state.bodyState.position = rootTranslation;
	state.bodyState.rotation = glm::quat_cast(guardTransform);

	if (!brawlerGuard::raised(attackMachineSimulation.m_currentState))
	{
		for (const auto& shapeId : bindings.shapeIds)
			queryAdapter.disableShape(shapeId);
	}
	else
	{
		for (const auto& shapeId : bindings.shapeIds)
			queryAdapter.enableShape(shapeId);
	}
}

struct SubSimulation
{
	using Dependencies        = dAttackGuardSimulation::Dependencies;
	using PhysicsDeclarations = PhysicsDeclarationList<dAttackGuardSimulation::PhysicsDeclaration>;
	// ⛔G-02  docs/DAttackGuardSimulation-guards.md
	using IntegratesBefore    = SubSimulationList<brawlerMovementSimulation::SubSimulation>;

	template <typename CtxT>
	static void integrate(CtxT& ctx)
	{
		const IntegrationUtils<typename CtxT::Game::PhysicsAdapter, typename CtxT::Game::QueryAdapter> utils(ctx.game.dt,
			ctx.game.physics, ctx.game.query);
		dAttackGuardSimulation::integrate(ctx.game.dt,
			AllInput<typename CtxT::Game::PhysicsAdapter, typename CtxT::Game::QueryAdapter>(ctx.input, utils),
			ctx.staticData(), ctx.deps, ctx.bindings());
	}
};

}

template <>
struct SerializableFields<dAttackGuardSimulation::InitialConditions>
{
	static constexpr auto get() { return std::make_tuple(); }
};

template <>
struct SerializableFields<dAttackGuardSimulation::State>
{
	static constexpr auto get() { return std::make_tuple(); }
};

static_assert(SimulationState<dAttackGuardSimulation::State>);
static_assert(SimulationInitialConditions<dAttackGuardSimulation::InitialConditions>);

OGSIM_OPTIMIZE_ON



