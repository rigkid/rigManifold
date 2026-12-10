#include "app.h"

#include "rendering/U_gladGlfw.h"
#include "CLight.h"
#include "CMesh.h"
#include "CTransform.h"
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "packs/rig3D/src/rig3D.h"
#include "packs/rigComponent/src/rig.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigManifold/src/rigManifold.h"
#include "packs/rigRender3D/src/rigRender3D.h"
#include "packs/rigSystems/src/rigSystems.h"

#include <spdlog/spdlog.h>

void ManifoldApp::parseCommandLineArgs(const rigkit::CommandLineArgs& args) {
	IApp::parseCommandLineArgs(args);
	if (args.hasFlag("smoke")) {
		m_smoke = true;
	}
}

void ManifoldApp::setup() {
	spdlog::info("manifold - Manifold CSG to CMesh");
	m_engine->setClearColor(0.08f, 0.09f, 0.12f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack(std::make_shared<rigkit::rigComponent>());
	packs->registerPack(std::make_shared<rigkit::rigSystems>());
	packs->registerPack(std::make_shared<rigkit::rig3D>());
	packs->registerPack(std::make_shared<rigkit::rigRender3D>());
	auto man = std::make_shared<rigkit::rigManifold>();
	packs->registerPack(man);
	packs->initAll();
	packs->setupAll();

	auto* ecs = m_engine->getECSManager();
	if (!ecs) {
		return;
	}

	auto cam = rig::makeCamera(*ecs, {0.0f, 1.6f, 5.5f}, true, "manifold-camera");
	rig::lookAt(ecs->getComponent<rigkit::ecs::CTransform>(cam), {0.0f, 1.6f, 5.5f},
				{0.0f, 0.0f, 0.0f});
	auto light = rig::makeLight(*ecs, {2.5f, 3.2f, 2.2f}, rigkit::ecs::CLight::Type::Point,
								"manifold-light");
	auto& ld = ecs->getComponent<rigkit::ecs::CLight>(light);
	ld.intensity = 1.2f;
	ld.ambient = 0.35f;

	m_smokeOk = false;
	if (!man->available()) {
		spdlog::error("manifold - available()=false ({})", man->lastError());
	} else {
		rigkit::ecs::CMesh outer;
		rigkit::ecs::CMesh inner;
		rigkit::ecs::CMesh result;
		if (!man->makeCube(outer, 2.0f, 1.5f, 1.2f, true) ||
			!man->makeCube(inner, 1.0f, 0.7f, 1.4f, true) ||
			!man->makeDifference(result, outer, inner)) {
			spdlog::error("manifold - CSG failed: {}", man->lastError());
		} else {
			rig::makeMesh(*ecs, std::move(result.positions), std::move(result.indices), result.mode,
						  rig::fill(0.95f, 0.55f, 0.25f), "manifold-diff");
			m_smokeOk = true;
			spdlog::info("manifold - CSG difference ok (available=true)");
		}
	}

	if (m_smoke) {
		if (auto* win = m_engine->getWindow()) {
			glfwSetWindowShouldClose(win, GLFW_TRUE);
		}
	}
}
