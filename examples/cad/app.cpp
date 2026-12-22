#include "app.h"
#include "packs/rigImGui/src/OrthoViewWindow.h"

#include "rendering/U_gladGlfw.h"
#include "core/IMui.h"
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "packs/rig3D/src/rig3D.h"
#include "packs/rigCadComponent/src/CCadBoolean.h"
#include "packs/rigCadComponent/src/CCadCuboid.h"
#include "packs/rigCadComponent/src/CCadCylinder.h"
#include "packs/rigCadComponent/src/CCadSphere.h"
#include "packs/rigCadComponent/src/rig/cad.h"
#include "packs/rigCadComponent/src/rigCadComponent.h"
#include "packs/rigComponent/src/CCamera.h"
#include "packs/rigComponent/src/CDrawStyle.h"
#include "packs/rigComponent/src/CFaceSelection.h"
#include "packs/rigComponent/src/CLight.h"
#include "packs/rigComponent/src/CMesh.h"
#include "packs/rigComponent/src/COrbitDrive.h"
#include "packs/rigComponent/src/CSelection.h"
#include "packs/rigComponent/src/CTransform.h"
#include "packs/rigComponent/src/CVertexSelection.h"
#include "packs/rigComponent/src/rig.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigImGui/src/EntityPick.h"
#include "packs/rigImGui/src/ImGuiStyleKit.h"
#include "packs/rigImGui/src/Mui.h"
#include "packs/rigImGui/src/PropertiesWindow.h"
#include "packs/rigImGui/src/rigImGui.h"
#include "packs/rigManifold/src/rigManifold.h"
#include "packs/rigMeshEdit/src/MeshGizmo.h"
#include "packs/rigMeshEdit/src/MeshPick.h"
#include "packs/rigRender3D/src/rigRender3D.h"
#include "packs/rigSystems/src/OrbitNav.h"
#include "packs/rigSystems/src/SHierarchy.h"
#include "packs/rigSystems/src/rigSystems.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <ImGuizmo.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <imgui.h>
#include <iostream>
#include <spdlog/spdlog.h>
#include <string>
#include <unordered_set>
#include <vector>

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
	for (auto e : ecs.view<rigkit::ecs::CCadCuboid>()) {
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
	for (auto e : ecs.view<rigkit::ecs::CCadCuboid>()) {
		const auto& b = ecs.getComponent<rigkit::ecs::CCadCuboid>(e);
		h = mixf(h, b.sizeX);
		h = mixf(h, b.sizeY);
		h = mixf(h, b.sizeZ);
		h = mix(h, b.center ? 1u : 0u);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadCylinder>()) {
		const auto& c = ecs.getComponent<rigkit::ecs::CCadCylinder>(e);
		h = mixf(h, c.radius);
		h = mixf(h, c.height);
		h = mix(h, static_cast<uint64_t>(c.circularSegments));
		h = mix(h, c.center ? 1u : 0u);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadSphere>()) {
		const auto& s = ecs.getComponent<rigkit::ecs::CCadSphere>(e);
		h = mixf(h, s.radius);
		h = mix(h, static_cast<uint64_t>(s.circularSegments));
	}
	for (auto e : ecs.view<rigkit::ecs::CCadBoolean>()) {
		const auto& b = ecs.getComponent<rigkit::ecs::CCadBoolean>(e);
		h = mix(h, static_cast<uint64_t>(b.op));
		h = mix(h, static_cast<uint64_t>(b.operands.size()));
		for (const auto& name : b.operands) {
			for (unsigned char c : name) {
				h = mix(h, c);
			}
			const auto op = ecs.findEntity(name);
			if (op != entt::null && ecs.hasComponent<rigkit::ecs::CTransform>(op)) {
				h = mixTransform(h, ecs.getComponent<rigkit::ecs::CTransform>(op));
			}
		}
	}
	return h;
}

bool isCadSolid(rigkit::MEcs& ecs, entt::entity e) {
	return ecs.hasComponent<rigkit::ecs::CCadCuboid>(e) ||
		   ecs.hasComponent<rigkit::ecs::CCadCylinder>(e) ||
		   ecs.hasComponent<rigkit::ecs::CCadSphere>(e) ||
		   ecs.hasComponent<rigkit::ecs::CCadBoolean>(e);
}

bool isDeletable(rigkit::MEcs& ecs, entt::entity e) {
	const std::string name = ecs.entityName(e);
	if (name == "cad-camera" || name == "cad-light" || name == "cad-grid" || name == "axis-x" ||
		name == "axis-y" || name == "axis-z") {
		return false;
	}
	return isCadSolid(ecs, e) || ecs.hasComponent<rigkit::ecs::COrthoView>(e) ||
		   (ecs.hasComponent<rigkit::ecs::CMesh>(e) &&
			ecs.hasComponent<rigkit::ecs::CTransform>(e));
}

std::string uniqueName(rigkit::MEcs& ecs, const char* base) {
	if (ecs.findEntity(base) == entt::null) {
		return base;
	}
	for (int i = 2; i < 1000; ++i) {
		const std::string n = std::string(base) + "-" + std::to_string(i);
		if (ecs.findEntity(n) == entt::null) {
			return n;
		}
	}
	return std::string(base) + "-x";
}

entt::entity poseCadCuboid(rigkit::MEcs& ecs, float sx, float sy, float sz, const glm::vec3& pos,
						   const rigkit::ecs::CDrawStyle& style, const std::string& name) {
	auto e = rig::makeCadCuboid(ecs, sx, sy, sz, true, name);
	ecs.addComponent(e, style);
	ecs.getComponent<rigkit::ecs::CTransform>(e).position = pos;
	return e;
}

void makeSketchAxes(rigkit::MEcs& ecs, float len) {
	const glm::vec3 o{0.f, 0.002f, 0.f};
	(void)rig::makeMesh(ecs, {o, o + glm::vec3{len, 0.f, 0.f}}, {0u, 1u},
						rigkit::ecs::CMesh::Mode::Lines, rig::fill(0.86f, 0.22f, 0.18f), "axis-x");
	(void)rig::makeMesh(ecs, {o, o + glm::vec3{0.f, len, 0.f}}, {0u, 1u},
						rigkit::ecs::CMesh::Mode::Lines, rig::fill(0.28f, 0.72f, 0.32f), "axis-y");
	(void)rig::makeMesh(ecs, {o, o + glm::vec3{0.f, 0.f, len}}, {0u, 1u},
						rigkit::ecs::CMesh::Mode::Lines, rig::fill(0.24f, 0.46f, 0.88f), "axis-z");
}

entt::entity buildKidsBed(rigkit::MEcs& ecs) {
	// Kids single, meters, Y-up. Origin is the floor under the mattress center.
	const auto wood = rig::fill(0.72f, 0.52f, 0.32f);
	const auto woodDark = rig::fill(0.52f, 0.36f, 0.20f);
	const auto linen = rig::fill(0.91f, 0.88f, 0.82f);

	constexpr float L = 1.90f;
	constexpr float W = 0.90f;
	constexpr float matH = 0.14f;
	constexpr float leg = 0.07f;
	constexpr float legH = 0.28f;
	constexpr float platH = 0.04f;
	constexpr float railH = 0.12f;
	constexpr float railT = 0.04f;
	constexpr float headT = 0.05f;
	constexpr float headH = 0.90f;

	const float hx = L * 0.5f - leg * 0.5f;
	const float hz = W * 0.5f - leg * 0.5f;
	const float platY = legH + platH * 0.5f;
	const float matY = legH + platH + matH * 0.5f;
	const float railY = legH + platH + railH * 0.5f - 0.02f;
	const float railZ = W * 0.5f + railT * 0.5f;

	poseCadCuboid(ecs, leg, legH, leg, {-hx, legH * 0.5f, -hz}, woodDark, "leg-fl");
	poseCadCuboid(ecs, leg, legH, leg, {hx, legH * 0.5f, -hz}, woodDark, "leg-fr");
	poseCadCuboid(ecs, leg, legH, leg, {-hx, legH * 0.5f, hz}, woodDark, "leg-bl");
	poseCadCuboid(ecs, leg, legH, leg, {hx, legH * 0.5f, hz}, woodDark, "leg-br");
	poseCadCuboid(ecs, L, platH, W - 0.04f, {0.f, platY, 0.f}, wood, "platform");
	poseCadCuboid(ecs, L, railH, railT, {0.f, railY, -railZ}, wood, "rail-left");
	poseCadCuboid(ecs, L, railH, railT, {0.f, railY, railZ}, wood, "rail-right");
	poseCadCuboid(ecs, headT, headH, W + railT * 2.f,
				  {-(L * 0.5f + headT * 0.5f), headH * 0.5f, 0.f}, wood, "headboard");
	return poseCadCuboid(ecs, L - 0.02f, matH, W - 0.04f, {0.f, matY, 0.f}, linen, "mattress");
}

float keepSize(float v) {
	return std::max(1e-4f, std::fabs(v));
}

bool foldCadScale(rigkit::MEcs& ecs) {
	bool any = false;
	auto nearOne = [](const glm::vec3& s) {
		return std::fabs(s.x - 1.f) < 1e-4f && std::fabs(s.y - 1.f) < 1e-4f &&
			   std::fabs(s.z - 1.f) < 1e-4f;
	};
	auto take = [&](entt::entity e) -> glm::vec3 {
		auto& xf = ecs.getComponent<rigkit::ecs::CTransform>(e);
		if (nearOne(xf.scale)) {
			return {1.f, 1.f, 1.f};
		}
		const glm::vec3 s = xf.scale;
		xf.scale = {1.f, 1.f, 1.f};
		any = true;
		return s;
	};

	for (auto e : ecs.view<rigkit::ecs::CCadCuboid, rigkit::ecs::CTransform>()) {
		const glm::vec3 s = take(e);
		if (s.x == 1.f && s.y == 1.f && s.z == 1.f) {
			continue;
		}
		auto& b = ecs.getComponent<rigkit::ecs::CCadCuboid>(e);
		b.sizeX = keepSize(b.sizeX * s.x);
		b.sizeY = keepSize(b.sizeY * s.y);
		b.sizeZ = keepSize(b.sizeZ * s.z);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadCylinder, rigkit::ecs::CTransform>()) {
		const glm::vec3 s = take(e);
		if (s.x == 1.f && s.y == 1.f && s.z == 1.f) {
			continue;
		}
		auto& c = ecs.getComponent<rigkit::ecs::CCadCylinder>(e);
		c.radius = keepSize(c.radius * 0.5f * (std::fabs(s.x) + std::fabs(s.z)));
		c.height = keepSize(c.height * s.y);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadSphere, rigkit::ecs::CTransform>()) {
		const glm::vec3 s = take(e);
		if (s.x == 1.f && s.y == 1.f && s.z == 1.f) {
			continue;
		}
		auto& sph = ecs.getComponent<rigkit::ecs::CCadSphere>(e);
		sph.radius =
			keepSize(sph.radius * (std::fabs(s.x) + std::fabs(s.y) + std::fabs(s.z)) / 3.f);
	}
	return any;
}

void hideBooleanOperands(rigkit::MEcs& ecs) {
	for (auto e : ecs.view<rigkit::ecs::CCadBoolean>()) {
		if (!ecs.hasComponent<rigkit::ecs::CMesh>(e)) {
			continue;
		}
		const auto& b = ecs.getComponent<rigkit::ecs::CCadBoolean>(e);
		for (const auto& name : b.operands) {
			const auto op = ecs.findEntity(name);
			if (op != entt::null && ecs.hasComponent<rigkit::ecs::CMesh>(op)) {
				ecs.removeComponent<rigkit::ecs::CMesh>(op);
			}
		}
	}
}

bool bakeCadSolids(rigkit::rigManifold& man, rigkit::MEcs& ecs) {
	bool ok = true;
	auto bake = [&](entt::entity e) {
		if (!man.bakeToMesh(ecs, e)) {
			ok = false;
		}
	};
	for (auto e : ecs.view<rigkit::ecs::CCadCuboid>()) {
		bake(e);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadCylinder>()) {
		bake(e);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadSphere>()) {
		bake(e);
	}
	for (auto e : ecs.view<rigkit::ecs::CCadBoolean>()) {
		bake(e);
	}
	hideBooleanOperands(ecs);
	return ok;
}

entt::entity firstSelectedCad(rigkit::MEcs& ecs) {
	for (auto e : ecs.view<rigkit::ecs::CSelection, rigkit::ecs::CTransform>()) {
		const auto& sel = ecs.getComponent<rigkit::ecs::CSelection>(e);
		if ((sel.isSelected || sel.isMultiSelected) && isCadSolid(ecs, e)) {
			return e;
		}
	}
	return entt::null;
}

void clearSubSelections(rigkit::MEcs& ecs, entt::entity keep) {
	for (auto e : ecs.view<rigkit::ecs::CFaceSelection>()) {
		if (e != keep) {
			ecs.getComponent<rigkit::ecs::CFaceSelection>(e).clear();
		}
	}
	for (auto e : ecs.view<rigkit::ecs::CVertexSelection>()) {
		if (e != keep) {
			ecs.getComponent<rigkit::ecs::CVertexSelection>(e).clear();
		}
	}
}

const char* selectModeLabel(CadSelectMode mode) {
	switch (mode) {
	case CadSelectMode::Vertex:
		return "Vertex";
	case CadSelectMode::Face:
		return "Face";
	case CadSelectMode::Object:
	default:
		return "Object";
	}
}

void drawViewCube(rigkit::MEcs& ecs, float x, float y, float w, float h) {
	const auto cam = ecs.findEntity("cad-camera");
	if (cam == entt::null || !ecs.hasComponent<rigkit::ecs::COrbitDrive>(cam) ||
		!ecs.hasComponent<rigkit::ecs::CCamera>(cam) ||
		!ecs.hasComponent<rigkit::ecs::CTransform>(cam)) {
		return;
	}
	rigkit::ecs::SHierarchy(ecs);
	auto& orbit = ecs.getComponent<rigkit::ecs::COrbitDrive>(cam);
	auto& camXf = ecs.getComponent<rigkit::ecs::CTransform>(cam);
	glm::mat4 view = rigkit::ecs::CCamera::viewMatrix(camXf);

	constexpr float kCube = 96.f;
	ImGuizmo::ViewManipulate(glm::value_ptr(view), orbit.radius,
							 ImVec2(x + w - kCube - 12.f, y + 12.f), ImVec2(kCube, kCube),
							 0x80101010);
	if (ImGuizmo::IsUsingViewManipulate()) {
		rig::orbitFromView(orbit, view, camXf);
	}
}

float g_wheel = 0.f;
GLFWscrollfun g_prevScroll = nullptr;

void cadOnScroll(GLFWwindow* w, double x, double y) {
	g_wheel += static_cast<float>(y);
	if (g_prevScroll) {
		g_prevScroll(w, x, y);
	}
}

float takeWheel() {
	const float w = g_wheel;
	g_wheel = 0.f;
	return w;
}

struct CadPartSnap {
	std::string name;
	bool hasXf = false;
	rigkit::ecs::CTransform xf;
	bool hasStyle = false;
	rigkit::ecs::CDrawStyle style;
	bool hasMesh = false;
	rigkit::ecs::CMesh mesh;
	bool hasBox = false;
	rigkit::ecs::CCadCuboid box;
	bool hasCyl = false;
	rigkit::ecs::CCadCylinder cyl;
	bool hasSphere = false;
	rigkit::ecs::CCadSphere sphere;
	bool hasBool = false;
	rigkit::ecs::CCadBoolean boolean;
	bool hasView = false;
	rigkit::ecs::COrthoView view;
	bool hasCam = false;
	rigkit::ecs::CCamera camera;
};

template <typename T> void setComp(rigkit::MEcs& ecs, entt::entity e, bool has, const T& value) {
	if (has) {
		if (ecs.hasComponent<T>(e)) {
			ecs.getComponent<T>(e) = value;
		} else {
			ecs.addComponent(e, value);
		}
	} else if (ecs.hasComponent<T>(e)) {
		ecs.removeComponent<T>(e);
	}
}

CadPartSnap capturePart(rigkit::MEcs& ecs, entt::entity e) {
	CadPartSnap s;
	s.name = ecs.entityName(e);
	if (ecs.hasComponent<rigkit::ecs::CTransform>(e)) {
		s.hasXf = true;
		s.xf = ecs.getComponent<rigkit::ecs::CTransform>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::CDrawStyle>(e)) {
		s.hasStyle = true;
		s.style = ecs.getComponent<rigkit::ecs::CDrawStyle>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::CMesh>(e)) {
		s.hasMesh = true;
		s.mesh = ecs.getComponent<rigkit::ecs::CMesh>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::CCadCuboid>(e)) {
		s.hasBox = true;
		s.box = ecs.getComponent<rigkit::ecs::CCadCuboid>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::CCadCylinder>(e)) {
		s.hasCyl = true;
		s.cyl = ecs.getComponent<rigkit::ecs::CCadCylinder>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::CCadSphere>(e)) {
		s.hasSphere = true;
		s.sphere = ecs.getComponent<rigkit::ecs::CCadSphere>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::CCadBoolean>(e)) {
		s.hasBool = true;
		s.boolean = ecs.getComponent<rigkit::ecs::CCadBoolean>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::COrthoView>(e)) {
		s.hasView = true;
		s.view = ecs.getComponent<rigkit::ecs::COrthoView>(e);
	}
	if (ecs.hasComponent<rigkit::ecs::CCamera>(e)) {
		s.hasCam = true;
		s.camera = ecs.getComponent<rigkit::ecs::CCamera>(e);
	}
	return s;
}

std::vector<entt::entity> selectedDeletable(rigkit::MEcs& ecs) {
	std::vector<entt::entity> out;
	for (auto e : ecs.view<rigkit::ecs::CSelection>()) {
		const auto& sel = ecs.getComponent<rigkit::ecs::CSelection>(e);
		if ((sel.isSelected || sel.isMultiSelected) && isDeletable(ecs, e)) {
			out.push_back(e);
		}
	}
	return out;
}

std::vector<CadPartSnap> captureParts(rigkit::MEcs& ecs, const std::vector<entt::entity>& ents) {
	std::vector<CadPartSnap> out;
	out.reserve(ents.size());
	for (auto e : ents) {
		if (e != entt::null) {
			out.push_back(capturePart(ecs, e));
		}
	}
	return out;
}

std::vector<CadPartSnap> captureSelected(rigkit::MEcs& ecs) {
	return captureParts(ecs, selectedDeletable(ecs));
}

void destroyNamed(rigkit::MEcs& ecs, const std::string& name) {
	const auto e = ecs.findEntity(name);
	if (e != entt::null) {
		ecs.destroyEntity(e);
	}
}

entt::entity applyPart(rigkit::MEcs& ecs, const CadPartSnap& s) {
	entt::entity e = s.name.empty() ? entt::null : ecs.findEntity(s.name);
	if (e == entt::null) {
		e = ecs.createEntity(s.name);
	}
	setComp(ecs, e, s.hasXf, s.xf);
	setComp(ecs, e, s.hasStyle, s.style);
	setComp(ecs, e, s.hasMesh, s.mesh);
	setComp(ecs, e, s.hasBox, s.box);
	setComp(ecs, e, s.hasCyl, s.cyl);
	setComp(ecs, e, s.hasSphere, s.sphere);
	setComp(ecs, e, s.hasBool, s.boolean);
	setComp(ecs, e, s.hasView, s.view);
	setComp(ecs, e, s.hasCam, s.camera);
	return e;
}

bool samePart(const CadPartSnap& a, const CadPartSnap& b) {
	if (a.name != b.name || a.hasXf != b.hasXf || a.hasBox != b.hasBox || a.hasCyl != b.hasCyl ||
		a.hasSphere != b.hasSphere || a.hasBool != b.hasBool || a.hasView != b.hasView) {
		return false;
	}
	if (a.hasXf && (a.xf.position != b.xf.position || a.xf.rotation != b.xf.rotation ||
					a.xf.scale != b.xf.scale)) {
		return false;
	}
	if (a.hasBox && (a.box.sizeX != b.box.sizeX || a.box.sizeY != b.box.sizeY ||
					 a.box.sizeZ != b.box.sizeZ || a.box.center != b.box.center)) {
		return false;
	}
	if (a.hasCyl &&
		(a.cyl.radius != b.cyl.radius || a.cyl.height != b.cyl.height ||
		 a.cyl.circularSegments != b.cyl.circularSegments || a.cyl.center != b.cyl.center)) {
		return false;
	}
	if (a.hasSphere && (a.sphere.radius != b.sphere.radius ||
						a.sphere.circularSegments != b.sphere.circularSegments)) {
		return false;
	}
	if (a.hasBool && (a.boolean.op != b.boolean.op || a.boolean.operands != b.boolean.operands)) {
		return false;
	}
	if (a.hasView && (a.view.face != b.view.face || a.view.target != b.view.target)) {
		return false;
	}
	if (a.hasCam && a.camera.orthoHeight != b.camera.orthoHeight) {
		return false;
	}
	return true;
}

bool sameParts(const std::vector<CadPartSnap>& a, const std::vector<CadPartSnap>& b) {
	if (a.size() != b.size()) {
		return false;
	}
	for (size_t i = 0; i < a.size(); ++i) {
		if (!samePart(a[i], b[i])) {
			return false;
		}
	}
	return true;
}

std::unordered_set<std::string> namesOf(const std::vector<CadPartSnap>& parts) {
	std::unordered_set<std::string> out;
	for (const auto& p : parts) {
		if (!p.name.empty()) {
			out.insert(p.name);
		}
	}
	return out;
}

std::vector<CadPartSnap> g_propBefore;
std::vector<CadPartSnap> g_gizmoBefore;

} // namespace

struct CadHistory {
	static void restore(CadApp& app, const std::vector<CadPartSnap>& keep,
						const std::vector<CadPartSnap>& drop) {
		auto* ecs = app.m_engine ? app.m_engine->getECSManager() : nullptr;
		if (!ecs) {
			return;
		}
		const auto keepNames = namesOf(keep);
		for (const auto& d : drop) {
			if (!d.name.empty() && keepNames.find(d.name) == keepNames.end()) {
				destroyNamed(*ecs, d.name);
			}
		}
		std::vector<entt::entity> ents;
		ents.reserve(keep.size());
		for (const auto& k : keep) {
			ents.push_back(applyPart(*ecs, k));
		}
		app.syncAfterHistory();
		if (!ents.empty()) {
			app.selectInUi(ents.front());
		} else {
			app.selectInUi(entt::null);
		}
	}

	static void noteMorph(CadApp& app, std::string label, std::vector<CadPartSnap> before,
						  std::vector<CadPartSnap> after) {
		if (sameParts(before, after)) {
			return;
		}
		CadApp* self = &app;
		app.pushEdit(
			std::move(label), [self, before, after] { restore(*self, before, after); },
			[self, before, after] { restore(*self, after, before); });
	}
};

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
		std::cout << "cad - kids bed (box model, ImGuizmo)\n\n"
				  << "  --author / --edit     Author chrome (rigImGui) [default]\n"
				  << "  --show / --install    UI-light: orbit present, no docks\n"
				  << "  --smoke               Bake once and exit 0/1\n"
				  << "  --help\n";
		std::exit(0);
	}
}

void CadApp::pushEdit(std::string label, std::function<void()> undoFn,
					  std::function<void()> redoFn) {
	m_propUndoOpen = false;
	g_propBefore.clear();
	m_undo.push(std::move(label), std::move(undoFn), std::move(redoFn));
}

void CadApp::syncAfterHistory() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs) {
		return;
	}
	syncCadTransforms(*ecs);
	m_bakeKey = cadBakeKey(*ecs);
}

void CadApp::selectInUi(entt::entity e) {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs) {
		return;
	}
	rigkit::selectEntityOnly(*ecs, e);
	clearSubSelections(*ecs, e);
	auto* mui = dynamic_cast<rigkit::Mui*>(m_engine->getUiManager());
	if (!mui) {
		return;
	}
	if (auto* wm = mui->getWindowManager()) {
		if (auto props = wm->getWindow<rigkit::PropertiesWindow>("Properties")) {
			props->setSelectedEntity(e == entt::null ? rigkit::PropertiesWindow::kNoEntity
													 : static_cast<uint32_t>(e));
		}
	}
}

bool CadApp::canDelete() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	return ecs && !selectedDeletable(*ecs).empty();
}

void CadApp::deleteSelection() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs || !canDelete()) {
		return;
	}
	const auto targets = selectedDeletable(*ecs);
	auto before = captureParts(*ecs, targets);
	if (before.empty()) {
		return;
	}
	for (const auto& part : before) {
		destroyNamed(*ecs, part.name);
	}
	selectInUi(entt::null);
	CadHistory::noteMorph(*this, "Delete", std::move(before), {});
	syncAfterHistory();
}

void CadApp::closeOpenEdits() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs || !ImGui::GetCurrentContext()) {
		return;
	}
	const bool item = ImGui::IsAnyItemActive();
	if (!m_propUndoOpen && item) {
		g_propBefore = captureSelected(*ecs);
		m_propUndoOpen = true;
	}
	if (m_propUndoOpen && !item) {
		m_propUndoOpen = false;
		CadHistory::noteMorph(*this, "Edit", g_propBefore, captureSelected(*ecs));
		g_propBefore.clear();
	}
}

void CadApp::openView(rigkit::ecs::COrthoView::Face face) {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	auto* mui = dynamic_cast<rigkit::Mui*>(m_engine ? m_engine->getUiManager() : nullptr);
	if (!ecs || !mui) {
		return;
	}
	const auto e = rigkit::openOrthoView(*mui, face);
	if (e == entt::null) {
		return;
	}
	const char* base = "Top";
	switch (face) {
	case rigkit::ecs::COrthoView::Face::Bottom:
		base = "Bottom";
		break;
	case rigkit::ecs::COrthoView::Face::Left:
		base = "Left";
		break;
	case rigkit::ecs::COrthoView::Face::Right:
		base = "Right";
		break;
	case rigkit::ecs::COrthoView::Face::Top:
	default:
		break;
	}
	CadHistory::noteMorph(*this, std::string("Add ") + base, {}, {capturePart(*ecs, e)});
}

void CadApp::setupAuthorUi() {
	auto* ui = m_engine->getUiManager();
	if (!ui) {
		spdlog::warn("cad - author mode but no IMui (rigImGui failed to attach)");
		return;
	}
	auto* mui = dynamic_cast<rigkit::Mui*>(ui);
	if (!mui) {
		return;
	}

	mui->setImGuiTheme(rigkit::ImGuiTheme::Dark);
	mui->uiPrefs().showStatusBar = true;
	mui->setDockPassthroughCentral(true);
	mui->setUndoStack(&m_undo);
	mui->setAboutIntro("cad - kids bed in meters. 1/2/3 object/vertex/face, "
					   "Tab cycles. Click to pick. W/E/R move/rotate/scale. "
					   "cad > Add Cube for more boxes. "
					   "View > Camera opens Top / Left / Right / Bottom. "
					   "Del deletes, Ctrl+Z / Ctrl+Y undo redo. "
					   "MMB or Alt+LMB orbit, Shift+MMB pan, wheel zoom, F frame.");
	mui->setGizmoOp(rigkit::Mui::GizmoOp::Translate);
	mui->setHandles2DVisible(false);

	mui->addHostPanel(rigkit::HostPanel::Scene);
	mui->addHostPanel(rigkit::HostPanel::Properties);
	mui->addHostPanel(rigkit::HostPanel::Log);
	mui->setFirstRunHostDockLayout();

	mui->registerViewAction(
		"Top", [this] { openView(rigkit::ecs::COrthoView::Face::Top); }, {}, "Camera");
	mui->registerViewAction(
		"Bottom", [this] { openView(rigkit::ecs::COrthoView::Face::Bottom); }, {}, "Camera");
	mui->registerViewAction(
		"Left", [this] { openView(rigkit::ecs::COrthoView::Face::Left); }, {}, "Camera");
	mui->registerViewAction(
		"Right", [this] { openView(rigkit::ecs::COrthoView::Face::Right); }, {}, "Camera");
	mui->registerAppAction("Add Cube", [this] { addCube(); });
	mui->registerAppAction("Add Cylinder", [this] { addCylinder(); });
	mui->registerAppAction("Add Sphere", [this] { addSphere(); });
	mui->registerEditAction(
		"Delete", "Del", [this] { return canDelete(); }, [this] { deleteSelection(); });
	mui->setGizmoDrawer([this](float x, float y, float w, float h, rigkit::Mui::GizmoOp op) {
		m_gizmoX = x;
		m_gizmoY = y;
		m_gizmoW = w;
		m_gizmoH = h;
		m_gizmoRectValid = w > 1.f && h > 1.f;
		auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
		if (!ecs || !m_gizmoRectValid) {
			m_overGizmo = false;
			return;
		}
		if (op != rigkit::Mui::GizmoOp::Select) {
			auto& state = rigkit::meshEdit::defaultGizmoState();
			switch (op) {
			case rigkit::Mui::GizmoOp::Rotate:
				state.operation = rigkit::meshEdit::Operation::Rotate;
				break;
			case rigkit::Mui::GizmoOp::Scale:
				state.operation = rigkit::meshEdit::Operation::Scale;
				break;
			case rigkit::Mui::GizmoOp::Translate:
			default:
				state.operation = rigkit::meshEdit::Operation::Translate;
				break;
			}
			state.localSpace = (op != rigkit::Mui::GizmoOp::Translate);
			rigkit::meshEdit::drawSelected(*ecs, x, y, w, h, state);
		}
		// ViewManipulate rewrites ImGuizmo camera; snapshot hover first or
		// IsOver() stays true and blocks pick.
		m_overGizmo = ImGuizmo::IsOver();
		drawViewCube(*ecs, x, y, w, h);
	});
	mui->statusBar().setSlot(
		{"mode", [this] { return std::string(selectModeLabel(m_selectMode)); }, 80.f});
	mui->statusBar().setSlot(
		{"hint", [] { return std::string("1 object  2 vertex  3 face  Tab cycle  W/E/R gizmo"); },
		 0.f});
	mui->setMenuBarRightStatus(
		[this] { return std::string("cad - ") + selectModeLabel(m_selectMode); });
	mui->shortcuts().bind({"edit.delete", "Delete", ImGuiKey_Delete, false, false, false, [this] {
							   if (canDelete()) {
								   deleteSelection();
							   }
						   }});
	mui->shortcuts().bind(
		{"edit.delete.backspace", "Delete", ImGuiKey_Backspace, false, false, false, [this] {
			 if (canDelete()) {
				 deleteSelection();
			 }
		 }});
	mui->shortcuts().bind({"edit.redo.shiftz", "Redo", ImGuiKey_Z, true, true, false, [this] {
							   if (m_undo.canRedo()) {
								   m_undo.redo();
							   }
						   }});

	auto* ecs = m_engine->getECSManager();
	const auto mattress = ecs ? ecs->findEntity("mattress") : entt::null;
	if (ecs && mattress != entt::null) {
		rigkit::selectEntityOnly(*ecs, mattress);
	}
	if (auto* wm = mui->getWindowManager()) {
		if (auto props = wm->getWindow<rigkit::PropertiesWindow>("Properties")) {
			props->setOnEntitySelected([this](uint32_t id) {
				auto* e = m_engine->getECSManager();
				if (e) {
					rigkit::selectEntityOnly(*e, id == rigkit::PropertiesWindow::kNoEntity
													 ? entt::null
													 : static_cast<entt::entity>(id));
				}
			});
			if (mattress != entt::null) {
				props->setSelectedEntity(static_cast<uint32_t>(mattress));
			}
		}
	}

	mui->showNotification(m_smokeOk ? "cad - bake ok" : "cad - bake failed (see Log)");
}

void CadApp::setup() {
	spdlog::info("cad - kids bed ({})", m_showMode ? "show" : "author");
	m_engine->setClearColor(0.08f, 0.09f, 0.12f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigCadComponent>();
	packs->registerPack<rigkit::rigSystems>();
	packs->registerPack<rigkit::rig3D>();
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
	auto cam = rig::makeOrbitCamera(*ecs, {0.f, 0.38f, 0.f}, 4.8f, 0.36f, true, "cad-camera");
	ecs->getComponent<rigkit::ecs::COrbitDrive>(cam).enabled = m_showMode;

	auto light =
		rig::makeLight(*ecs, {2.5f, 3.2f, 2.2f}, rigkit::ecs::CLight::Type::Point, "cad-light");
	auto& ld = ecs->getComponent<rigkit::ecs::CLight>(light);
	ld.intensity = 1.2f;
	ld.ambient = 0.35f;

	rig::makeMeshGrid(*ecs, 4, 0.f, rig::fill(0.32f, 0.34f, 0.38f), "cad-grid");
	makeSketchAxes(*ecs, 0.45f);
	const auto mattress = buildKidsBed(*ecs);

	m_smokeOk = false;
	if (!man->available()) {
		spdlog::error("cad - Manifold not available ({})", man->lastError());
	} else if (!bakeCadSolids(*man, *ecs)) {
		spdlog::error("cad - bake failed: {}", man->lastError());
	} else {
		m_smokeOk = ecs->hasComponent<rigkit::ecs::CMesh>(mattress);
		spdlog::info("cad - bake ok (kids bed)");
	}
	m_bakeKey = cadBakeKey(*ecs);

	if (!m_showMode) {
		setupAuthorUi();
	}
	hookScroll();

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
	const bool gizmoBusy = ImGui::GetCurrentContext() && ImGuizmo::IsUsing();
	if (!gizmoBusy) {
		foldCadScale(*ecs);
	}
	syncCadTransforms(*ecs);
	const uint64_t key = cadBakeKey(*ecs);
	if (key == m_bakeKey) {
		return;
	}
	// Wait until the slider / gizmo is released - bake on every drag tick is a Pi hitch.
	if (ImGui::GetCurrentContext() && (ImGui::IsAnyItemActive() || gizmoBusy)) {
		return;
	}

	if (bakeCadSolids(*man, *ecs)) {
		spdlog::info("cad - rebake ok");
	} else {
		spdlog::warn("cad - rebake failed: {}", man->lastError());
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

bool CadApp::centralBedRect(float& outX, float& outY, float& outW, float& outH) const {
	outX = 0.f;
	outY = 0.f;
	outW = static_cast<float>(m_engine->getWindowWidth());
	outH = static_cast<float>(m_engine->getWindowHeight());
	if (auto* ui = m_engine->getUiManager()) {
		float cx = 0.f, cy = 0.f, cw = 0.f, ch = 0.f;
		if (ui->centralViewRect(cx, cy, cw, ch) && cw > 1.f && ch > 1.f) {
			outX = cx;
			outY = cy;
			outW = cw;
			outH = ch;
			return true;
		}
	}
	return false;
}

bool CadApp::gizmoBlocksNav() const {
	if (!ImGui::GetCurrentContext()) {
		return false;
	}
	return ImGuizmo::IsUsing() || ImGuizmo::IsUsingViewManipulate();
}

bool CadApp::bedMouse(float& outLocalX, float& outLocalY, float& outW, float& outH) const {
	outLocalX = 0.f;
	outLocalY = 0.f;
	outW = 0.f;
	outH = 0.f;
	if (m_gizmoRectValid && m_gizmoW > 1.f && m_gizmoH > 1.f && ImGui::GetCurrentContext()) {
		const ImVec2 mp = ImGui::GetIO().MousePos;
		outLocalX = mp.x - m_gizmoX;
		outLocalY = mp.y - m_gizmoY;
		outW = m_gizmoW;
		outH = m_gizmoH;
		return outLocalX >= 0.f && outLocalY >= 0.f && outLocalX < outW && outLocalY < outH;
	}
	float bedX = 0.f, bedY = 0.f;
	centralBedRect(bedX, bedY, outW, outH);
	GLFWwindow* win = m_engine ? m_engine->getWindow() : nullptr;
	if (!win) {
		return false;
	}
	double mx = 0.0, my = 0.0;
	glfwGetCursorPos(win, &mx, &my);
	outLocalX = static_cast<float>(mx) - bedX;
	outLocalY = static_cast<float>(my) - bedY;
	return outLocalX >= 0.f && outLocalY >= 0.f && outLocalX < outW && outLocalY < outH;
}

void CadApp::setSelectMode(CadSelectMode mode) {
	m_selectMode = mode;
	if (mode == CadSelectMode::Object) {
		if (auto* ecs = m_engine ? m_engine->getECSManager() : nullptr) {
			clearSubSelections(*ecs, firstSelectedCad(*ecs));
		}
	}
}

void CadApp::handleViewportNav() {
	auto* ecs = m_engine->getECSManager();
	if (!ecs) {
		return;
	}
	const auto cam = ecs->findEntity("cad-camera");
	if (cam == entt::null || !ecs->hasComponent<rigkit::ecs::COrbitDrive>(cam)) {
		return;
	}
	GLFWwindow* win = m_engine->getWindow();
	if (!win) {
		return;
	}

	float localX = 0.f, localY = 0.f, bedW = 0.f, bedH = 0.f;
	const bool overBed = bedMouse(localX, localY, bedW, bedH);
	const bool uiBlocks = ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse && !overBed;

	const bool mmb = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
	const bool lmb = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
	const bool rmb = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
	const bool shift = (glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ||
					   (glfwGetKey(win, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);
	const bool alt = (glfwGetKey(win, GLFW_KEY_LEFT_ALT) == GLFW_PRESS) ||
					 (glfwGetKey(win, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS);
	const float wheel = takeWheel();

	float mouseX = localX;
	float mouseY = localY;
	if (m_gizmoRectValid && ImGui::GetCurrentContext()) {
		mouseX = ImGui::GetIO().MousePos.x;
		mouseY = ImGui::GetIO().MousePos.y;
	} else {
		double mx = 0.0, my = 0.0;
		glfwGetCursorPos(win, &mx, &my);
		mouseX = static_cast<float>(mx);
		mouseY = static_cast<float>(my);
	}

	rig::OrbitNavFrame frame;
	frame.mouseX = mouseX;
	frame.mouseY = mouseY;
	frame.viewW = bedW;
	frame.viewH = bedH;
	frame.orbit = mmb || (alt && lmb);
	frame.pan = (mmb && shift) || (alt && mmb);
	frame.dolly = alt && rmb;
	frame.wheel = overBed ? wheel : 0.f;
	frame.blocked = gizmoBlocksNav() || uiBlocks || !overBed;
	if (overBed && bedW > 1.f && bedH > 1.f) {
		const float ndcX = (2.f * localX) / bedW - 1.f;
		const float ndcY = 1.f - (2.f * localY) / bedH;
		frame.pivot = rig::orbitPickPivot(*ecs, cam, ndcX, ndcY, bedW / bedH);
		frame.havePivot = true;
	}
	rig::orbitNavigate(*ecs, cam, frame, m_orbitNav);
}

void CadApp::handleViewportPick() {
	if (m_showMode || gizmoBlocksNav() || m_orbitNav.dragging) {
		m_pickWasDown = false;
		m_pickOnGizmo = false;
		return;
	}
	auto* ecs = m_engine->getECSManager();
	GLFWwindow* win = m_engine ? m_engine->getWindow() : nullptr;
	if (!ecs || !win) {
		m_pickWasDown = false;
		return;
	}
	float localX = 0.f, localY = 0.f, bedW = 0.f, bedH = 0.f;
	const bool overBed = bedMouse(localX, localY, bedW, bedH);
	const bool uiBlocks = ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse && !overBed;
	const bool alt = (glfwGetKey(win, GLFW_KEY_LEFT_ALT) == GLFW_PRESS) ||
					 (glfwGetKey(win, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS);
	const bool lmb = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
	if (!overBed || uiBlocks || alt) {
		m_pickWasDown = lmb;
		return;
	}
	if (lmb && !m_pickWasDown) {
		m_pickOnGizmo = m_overGizmo;
		if (!m_pickOnGizmo) {
			const bool toggle = (glfwGetKey(win, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) ||
								(glfwGetKey(win, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS);
			if (m_selectMode == CadSelectMode::Vertex) {
				rigkit::meshEdit::PickHit vhit;
				if (rigkit::meshEdit::pickVertex(*ecs, static_cast<int>(bedW), static_cast<int>(bedH),
											  localX, localY, vhit)) {
					rigkit::meshEdit::applyVertexPick(*ecs, vhit, toggle);
					syncPropertiesFromSelection();
				}
			} else {
				rigkit::meshEdit::PickHit hit;
				if (rigkit::meshEdit::pickFace(*ecs, static_cast<int>(bedW), static_cast<int>(bedH),
											localX, localY, hit)) {
					if (m_selectMode == CadSelectMode::Face || toggle) {
						rigkit::meshEdit::applyFacePick(*ecs, hit, toggle);
					} else {
						selectInUi(hit.entity);
					}
					syncPropertiesFromSelection();
				} else if (m_selectMode == CadSelectMode::Object && !toggle) {
					selectInUi(entt::null);
				}
			}
		}
	}
	m_pickWasDown = lmb;
}

void CadApp::hookScroll() {
	GLFWwindow* win = m_engine ? m_engine->getWindow() : nullptr;
	if (!win) {
		return;
	}
	g_prevScroll = glfwSetScrollCallback(win, cadOnScroll);
}

void CadApp::finishNewSolid(entt::entity e) {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	auto* packs = m_engine ? m_engine->getPackManager() : nullptr;
	if (!ecs || e == entt::null || !packs) {
		return;
	}
	if (auto man = packs->getPack<rigkit::rigManifold>()) {
		if (man->available()) {
			man->bakeToMesh(*ecs, e);
		}
	}
	selectInUi(e);
	CadHistory::noteMorph(*this, "Add", {}, {capturePart(*ecs, e)});
	syncAfterHistory();
}

void CadApp::addCube() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs) {
		return;
	}
	auto e = poseCadCuboid(*ecs, 0.20f, 0.20f, 0.20f, {0.f, 0.55f, 1.05f},
						   rig::fill(0.55f, 0.72f, 0.86f), uniqueName(*ecs, "cube"));
	finishNewSolid(e);
}

void CadApp::addCylinder() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs) {
		return;
	}
	auto e = rig::makeCadCylinder(*ecs, 0.08f, 0.22f, true, uniqueName(*ecs, "cylinder"));
	ecs->addComponent(e, rig::fill(0.86f, 0.62f, 0.42f));
	ecs->getComponent<rigkit::ecs::CTransform>(e).position = {0.35f, 0.55f, 1.05f};
	finishNewSolid(e);
}

void CadApp::addSphere() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs) {
		return;
	}
	auto e = rig::makeCadSphere(*ecs, 0.10f, uniqueName(*ecs, "sphere"));
	ecs->addComponent(e, rig::fill(0.72f, 0.58f, 0.86f));
	ecs->getComponent<rigkit::ecs::CTransform>(e).position = {-0.35f, 0.55f, 1.05f};
	finishNewSolid(e);
}

void CadApp::closeGizmoEdit() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs || !ImGui::GetCurrentContext()) {
		return;
	}
	const bool usingGizmo = ImGuizmo::IsUsing();
	if (!m_gizmoUndoOpen && usingGizmo) {
		g_gizmoBefore = captureSelected(*ecs);
		m_gizmoUndoOpen = true;
	}
	if (m_gizmoUndoOpen && !usingGizmo) {
		m_gizmoUndoOpen = false;
		foldCadScale(*ecs);
		syncCadTransforms(*ecs);
		const char* label = "Move";
		if (auto* mui = rigkit::rigImGui::mui(m_engine)) {
			switch (mui->gizmoOp()) {
			case rigkit::Mui::GizmoOp::Rotate:
				label = "Rotate";
				break;
			case rigkit::Mui::GizmoOp::Scale:
				label = "Scale";
				break;
			default:
				break;
			}
		}
		CadHistory::noteMorph(*this, label, g_gizmoBefore, captureSelected(*ecs));
		g_gizmoBefore.clear();
	}
}

void CadApp::update(float) {
	if (m_smoke) {
		return;
	}
	handleViewportNav();
	GLFWwindow* win = m_engine ? m_engine->getWindow() : nullptr;
	const bool frameDown = win && glfwGetKey(win, GLFW_KEY_F) == GLFW_PRESS &&
						   !(ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureKeyboard);
	if (frameDown && !m_frameWasDown) {
		if (auto* ecs = m_engine->getECSManager()) {
			const auto cam = ecs->findEntity("cad-camera");
			if (cam != entt::null) {
				rig::orbitFrameMeshes(*ecs, cam);
			}
		}
	}
	m_frameWasDown = frameDown;
	const bool kbFree = !ImGui::GetCurrentContext() || !ImGui::GetIO().WantCaptureKeyboard;
	const bool modeDown =
		win && kbFree &&
		(glfwGetKey(win, GLFW_KEY_TAB) == GLFW_PRESS || glfwGetKey(win, GLFW_KEY_1) == GLFW_PRESS ||
		 glfwGetKey(win, GLFW_KEY_2) == GLFW_PRESS || glfwGetKey(win, GLFW_KEY_3) == GLFW_PRESS);
	if (modeDown && !m_modeKeyWasDown && win) {
		if (glfwGetKey(win, GLFW_KEY_1) == GLFW_PRESS) {
			setSelectMode(CadSelectMode::Object);
		} else if (glfwGetKey(win, GLFW_KEY_2) == GLFW_PRESS) {
			setSelectMode(CadSelectMode::Vertex);
		} else if (glfwGetKey(win, GLFW_KEY_3) == GLFW_PRESS) {
			setSelectMode(CadSelectMode::Face);
		} else {
			setSelectMode(static_cast<CadSelectMode>((static_cast<int>(m_selectMode) + 1) % 3));
		}
	}
	m_modeKeyWasDown = modeDown;
	if (!m_showMode) {
		handleViewportPick();
		syncPropertiesFromSelection();
		closeGizmoEdit();
		maybeRebake();
		closeOpenEdits();
	}
}
