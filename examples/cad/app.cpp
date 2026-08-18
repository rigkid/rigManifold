#include "app.h"

#include "rendering/U_gladGlfw.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <imgui.h>
#include <iostream>
#include <spdlog/spdlog.h>
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "packs/rigComponent/src/CCadBoolean.h"
#include "packs/rigComponent/src/CCadBox.h"
#include "packs/rigComponent/src/CCadCylinder.h"
#include "packs/rigComponent/src/CCadSphere.h"
#include "packs/rigComponent/src/CLight.h"
#include "packs/rigComponent/src/CMesh.h"
#include "packs/rigComponent/src/COrbitDrive.h"
#include "packs/rigComponent/src/CSelection.h"
#include "packs/rigComponent/src/CTransform.h"
#include "packs/rigComponent/src/rig.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigImGui/src/EntityPick.h"
#include "packs/rigImGui/src/ImGuiStyleKit.h"
#include "packs/rigImGui/src/Mui.h"
#include "packs/rigImGui/src/PropertiesWindow.h"
#include "packs/rigImGui/src/rigImGui.h"
#include "packs/rigManifold/src/rigManifold.h"
#include "packs/rigRender3D/src/rigRender3D.h"
#include "packs/rigSystems/src/rigSystems.h"

namespace {

uint64_t mix(uint64_t h, uint64_t v) {
	h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
	return h;
}

uint64_t mixf(uint64_t h, float v) {
	uint32_t bits = 0;
	std::memcpy(&bits, &v, sizeof(bits));
	return mix(h, bits);
}

uint64_t mixTransform(uint64_t h, const rigkit::ecs::CTransform& xf) {
	h = mixf(h, xf.position.x);
	h = mixf(h, xf.position.y);
	h = mixf(h, xf.position.z);
	h = mixf(h, xf.euler.x);
	h = mixf(h, xf.euler.y);
	h = mixf(h, xf.euler.z);
	h = mixf(h, xf.scale.x);
	h = mixf(h, xf.scale.y);
	h = mixf(h, xf.scale.z);
	return h;
}

void syncCadTransforms(rigkit::MEcs& ecs) {
	auto sync = [&](entt::entity e) {
		if (ecs.hasComponent<rigkit::ecs::CTransform>(e)) {
			ecs.getComponent<rigkit::ecs::CTransform>(e).syncRotationFromEuler();
		}
	};
	for (auto e : ecs.view<rigkit::ecs::CCadBox>()) {
		sync(e);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadCylinder>()) {
		sync(e);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadSphere>()) {
		sync(e);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadBoolean>()) {
		sync(e);
	}
}

uint64_t cadBakeKey(rigkit::MEcs& ecs) {
	uint64_t h = 0xcbf29ce484222325ULL;
	for (auto e : ecs.view<rigkit::ecs::CCadBox>()) {
		const auto& b = ecs.getComponent<rigkit::ecs::CCadBox>(e);
		h = mixf(h, b.sizeX);
		h = mixf(h, b.sizeY);
		h = mixf(h, b.sizeZ);
		h = mix(h, b.center ? 1u : 0u);
		if (ecs.hasComponent<rigkit::ecs::CTransform>(e)) {
			h = mixTransform(h, ecs.getComponent<rigkit::ecs::CTransform>(e));
		}
	}
	for (auto e : ecs.view<rigkit::ecs::CCadCylinder>()) {
		const auto& c = ecs.getComponent<rigkit::ecs::CCadCylinder>(e);
		h = mixf(h, c.radius);
		h = mixf(h, c.height);
		h = mix(h, static_cast<uint64_t>(c.circularSegments));
		h = mix(h, c.center ? 1u : 0u);
		if (ecs.hasComponent<rigkit::ecs::CTransform>(e)) {
			h = mixTransform(h, ecs.getComponent<rigkit::ecs::CTransform>(e));
		}
	}
	for (auto e : ecs.view<rigkit::ecs::CCadSphere>()) {
		const auto& s = ecs.getComponent<rigkit::ecs::CCadSphere>(e);
		h = mixf(h, s.radius);
		h = mix(h, static_cast<uint64_t>(s.circularSegments));
		if (ecs.hasComponent<rigkit::ecs::CTransform>(e)) {
			h = mixTransform(h, ecs.getComponent<rigkit::ecs::CTransform>(e));
		}
	}
	for (auto e : ecs.view<rigkit::ecs::CCadBoolean>()) {
		const auto& b = ecs.getComponent<rigkit::ecs::CCadBoolean>(e);
		h = mix(h, static_cast<uint64_t>(b.op));
		h = mix(h, static_cast<uint64_t>(b.operands.size()));
		for (const auto& name : b.operands) {
			for (unsigned char c : name) {
				h = mix(h, c);
			}
		}
		if (ecs.hasComponent<rigkit::ecs::CTransform>(e)) {
			h = mixTransform(h, ecs.getComponent<rigkit::ecs::CTransform>(e));
		}
	}
	return h;
}

} // namespace

void CadApp::parseCommandLineArgs(const rigkit::CommandLineArgs& args) {
	IApp::parseCommandLineArgs(args);
	if (args.hasFlag("show") || args.hasFlag("install")) {
		m_showMode = true;
	}
	if (args.hasFlag("author") || args.hasFlag("edit")) {
		m_showMode = false;
	}
	if (args.hasFlag("smoke")) {
		m_smoke = true;
		m_showMode = true;
	}
	if (args.hasFlag("help") || args.hasFlag("h")) {
		std::cout << "cad — CSG box minus cylinder (rigManifold bake)\n\n"
				  << "  --author / --edit     Author chrome (rigImGui) [default]\n"
				  << "  --show / --install    UI-light: orbit present, no docks\n"
				  << "  --smoke               Bake once and exit 0/1\n"
				  << "  --help\n";
		std::exit(0);
	}
}

void CadApp::setupAuthorUi() {
	auto* ui = m_engine->getUiManager();
	if (!ui) {
		spdlog::warn("cad — author mode but no IMui (rigImGui failed to attach)");
		return;
	}
	auto* mui = dynamic_cast<rigkit::Mui*>(ui);
	if (!mui) {
		return;
	}

	mui->setImGuiTheme(rigkit::ImGuiTheme::Dark);
	mui->uiPrefs().showStatusBar = true;
	mui->setDockPassthroughCentral(true);
	mui->setAboutIntro("cad — CSG box minus cylinder. Edit stock / cutter / part, "
					   "rebake on release. MMB orbit, Shift+MMB pan, wheel zoom.");

	mui->addHostPanel(rigkit::HostPanel::Scene);
	mui->addHostPanel(rigkit::HostPanel::Properties);
	mui->addHostPanel(rigkit::HostPanel::Log);
	mui->setFirstRunHostDockLayout();

	auto* ecs = m_engine->getECSManager();
	const auto part = ecs ? ecs->findEntity("part") : entt::null;
	if (ecs && part != entt::null) {
		rigkit::selectEntityOnly(*ecs, part);
	}
	if (auto* wm = mui->getWindowManager()) {
		if (auto props = wm->getWindow<rigkit::PropertiesWindow>("Properties")) {
			props->setOnEntitySelected([this](uint32_t id) {
				auto* e = m_engine->getECSManager();
				if (e) {
					rigkit::selectEntityOnly(*e, static_cast<entt::entity>(id));
				}
			});
			if (part != entt::null) {
				props->setSelectedEntity(static_cast<uint32_t>(part));
			}
		}
	}

	mui->showNotification(m_smokeOk ? "cad — bake ok" : "cad — bake failed (see Log)");
}

void CadApp::setup() {
	spdlog::info("cad — CSG box minus cylinder ({})", m_showMode ? "show" : "author");
	m_engine->setClearColor(0.08f, 0.09f, 0.12f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigSystems>();
	packs->registerPack<rigkit::rigRender3D>();
	packs->registerPack<rigkit::rigManifold>();
	if (!m_showMode) {
		packs->registerPack<rigkit::rigImGui>();
	}
	packs->initAll();
	packs->setupAll();

	auto* ecs = m_engine->getECSManager();
	auto man = packs->getPack<rigkit::rigManifold>();
	if (!ecs || !man) {
		return;
	}

	auto cam = rig::makeCamera(*ecs, {0.0f, 1.6f, 5.5f}, true, "cad-camera");
	rigkit::ecs::COrbitDrive orbit;
	orbit.enabled = true;
	orbit.radius = 5.6f;
	orbit.pitch = 0.36f;
	orbit.target = {0.f, 0.f, 0.f};
	ecs->addComponent(cam, orbit);

	auto light =
		rig::makeLight(*ecs, {2.5f, 3.2f, 2.2f}, rigkit::ecs::CLight::Type::Point, "cad-light");
	auto& ld = ecs->getComponent<rigkit::ecs::CLight>(light);
	ld.intensity = 1.2f;
	ld.ambient = 0.35f;

	auto stock = ecs->createEntity("stock");
	ecs->addComponent(stock, rigkit::ecs::CTransform{});
	rigkit::ecs::CCadBox box;
	box.sizeX = 2.0f;
	box.sizeY = 1.5f;
	box.sizeZ = 1.2f;
	box.center = true;
	ecs->addComponent(stock, box);

	auto cutter = ecs->createEntity("cutter");
	ecs->addComponent(cutter, rigkit::ecs::CTransform{});
	rigkit::ecs::CCadCylinder cyl;
	cyl.radius = 0.4f;
	cyl.height = 2.0f;
	cyl.center = true;
	ecs->addComponent(cutter, cyl);

	auto part = ecs->createEntity("part");
	ecs->addComponent(part, rigkit::ecs::CTransform{});
	ecs->addComponent(part, rig::fill(0.95f, 0.55f, 0.25f));
	rigkit::ecs::CCadBoolean diff;
	diff.op = rigkit::ecs::CCadBoolean::Op::Difference;
	diff.operands = {"stock", "cutter"};
	ecs->addComponent(part, std::move(diff));

	m_smokeOk = false;
	if (!man->available()) {
		spdlog::error("cad — Manifold not available ({})", man->lastError());
	} else if (!man->bakeToMesh(*ecs, part)) {
		spdlog::error("cad — bake failed: {}", man->lastError());
	} else {
		m_smokeOk = ecs->hasComponent<rigkit::ecs::CMesh>(part);
		spdlog::info("cad — bake ok (n-gon CSG mesh)");
	}
	m_bakeKey = cadBakeKey(*ecs);

	if (!m_showMode) {
		setupAuthorUi();
	}

	if (m_smoke) {
		if (auto* win = m_engine->getWindow()) {
			glfwSetWindowShouldClose(win, GLFW_TRUE);
		}
	}
}

void CadApp::maybeRebake() {
	if (m_smoke) {
		return;
	}
	auto* ecs = m_engine->getECSManager();
	auto* packs = m_engine->getPackManager();
	if (!ecs || !packs) {
		return;
	}
	auto man = packs->getPack<rigkit::rigManifold>();
	if (!man || !man->available()) {
		return;
	}
	const auto part = ecs->findEntity("part");
	if (part == entt::null) {
		return;
	}

	syncCadTransforms(*ecs);
	const uint64_t key = cadBakeKey(*ecs);
	if (key == m_bakeKey) {
		return;
	}
	// Wait until the property slider is released — CSG on every drag tick is a Pi hitch.
	if (ImGui::GetCurrentContext() && ImGui::IsAnyItemActive()) {
		return;
	}

	if (man->bakeToMesh(*ecs, part)) {
		spdlog::info("cad — rebake ok");
	} else {
		spdlog::warn("cad — rebake failed: {}", man->lastError());
	}
	m_bakeKey = key;
}

void CadApp::syncPropertiesFromSelection() {
	auto* mui = dynamic_cast<rigkit::Mui*>(m_engine->getUiManager());
	if (!mui) {
		return;
	}
	auto* wm = mui->getWindowManager();
	auto* ecs = m_engine->getECSManager();
	if (!wm || !ecs) {
		return;
	}
	auto props = wm->getWindow<rigkit::PropertiesWindow>("Properties");
	if (!props) {
		return;
	}
	for (auto e : ecs->view<rigkit::ecs::CSelection>()) {
		if (!ecs->getComponent<rigkit::ecs::CSelection>(e).isSelected) {
			continue;
		}
		const auto id = static_cast<uint32_t>(e);
		if (props->getSelectedEntity() != id) {
			props->setSelectedEntity(id);
		}
		break;
	}
}

void CadApp::handleViewportNav() {
	auto* ecs = m_engine->getECSManager();
	if (!ecs) {
		m_navDragging = false;
		return;
	}
	const auto cam = ecs->findEntity("cad-camera");
	if (cam == entt::null || !ecs->hasComponent<rigkit::ecs::COrbitDrive>(cam)) {
		m_navDragging = false;
		return;
	}
	GLFWwindow* win = m_engine->getWindow();
	if (!win) {
		m_navDragging = false;
		return;
	}

	float bedX = 0.f;
	float bedY = 0.f;
	float bedW = static_cast<float>(m_engine->getWindowWidth());
	float bedH = static_cast<float>(m_engine->getWindowHeight());
	bool haveBed = false;
	if (auto* ui = m_engine->getUiManager()) {
		float cx = 0.f, cy = 0.f, cw = 0.f, ch = 0.f;
		if (ui->centralViewRect(cx, cy, cw, ch) && cw > 1.f && ch > 1.f) {
			bedX = cx;
			bedY = cy;
			bedW = cw;
			bedH = ch;
			haveBed = true;
		}
	}

	double mx = 0.0, my = 0.0;
	glfwGetCursorPos(win, &mx, &my);
	const bool overBed = mx >= bedX && my >= bedY && mx < bedX + bedW && my < bedY + bedH;
	const bool uiBlocks =
		ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse && (!haveBed || !overBed);

	auto& orbit = ecs->getComponent<rigkit::ecs::COrbitDrive>(cam);
	constexpr float kPitchLimit = 1.4f;
	const bool mmb = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
	const bool shift = (glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ||
					   (glfwGetKey(win, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

	auto applyEye = [&]() {
		orbit.pitch = std::clamp(orbit.pitch, -kPitchLimit, kPitchLimit);
		orbit.radius = std::clamp(orbit.radius, 1.5f, 20.f);
		const float cp = std::cos(orbit.pitch);
		const float sp = std::sin(orbit.pitch);
		const float sy = std::sin(orbit.yaw);
		const float cy = std::cos(orbit.yaw);
		const glm::vec3 eye = orbit.target + glm::vec3{sy * cp * orbit.radius, sp * orbit.radius,
													   cy * cp * orbit.radius};
		orbit.height = sp * orbit.radius;
		rig::lookAt(ecs->getComponent<rigkit::ecs::CTransform>(cam), eye, orbit.target);
	};

	if (mmb && overBed && !uiBlocks) {
		if (!m_navDragging) {
			m_navDragging = true;
			m_navLastX = mx;
			m_navLastY = my;
			// First grab takes the wheel so auto-orbit does not fight MMB.
			orbit.enabled = false;
		} else {
			const float dx = static_cast<float>(mx - m_navLastX);
			const float dy = static_cast<float>(my - m_navLastY);
			m_navLastX = mx;
			m_navLastY = my;
			if (shift) {
				const float cp = std::cos(orbit.pitch);
				const float sp = std::sin(orbit.pitch);
				const float sy = std::sin(orbit.yaw);
				const float cy = std::cos(orbit.yaw);
				const glm::vec3 right{cy, 0.f, -sy};
				const glm::vec3 up{-sy * sp, cp, -cy * sp};
				const float scale = orbit.radius * 0.0025f;
				orbit.target += (-dx * right + dy * up) * scale;
			} else {
				orbit.yaw -= dx * 0.005f;
				orbit.pitch = std::clamp(orbit.pitch + dy * 0.005f, -kPitchLimit, kPitchLimit);
			}
			applyEye();
		}
	} else {
		m_navDragging = false;
	}

	if (overBed && !uiBlocks && ImGui::GetCurrentContext()) {
		const float wheel = ImGui::GetIO().MouseWheel;
		if (std::abs(wheel) > 1e-4f) {
			orbit.radius = std::clamp(orbit.radius * (wheel > 0.f ? 0.9f : 1.1f), 1.5f, 20.f);
			applyEye();
		}
	}
}

void CadApp::update(float) {
	if (m_smoke) {
		return;
	}
	handleViewportNav();
	if (!m_showMode) {
		syncPropertiesFromSelection();
		maybeRebake();
	}
}
