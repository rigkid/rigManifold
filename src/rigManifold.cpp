#include "rigManifold.h"

#include <memory>
#include <spdlog/spdlog.h>
#include "ManifoldMesh.h"
#include "core/pack/PackRegistry.h"

namespace rigkit {

rigManifold::rigManifold() : IPack("rigManifold") {
	setDescription("Manifold CSG kernel → CMesh");
	addDependency("rigComponent");
}

bool rigManifold::init() {
#if defined(RIGMANIFOLD_HAS_KERNEL)
	m_available = true;
	m_lastError.clear();
	spdlog::info("[rigManifold] init — Manifold kernel linked");
#else
	m_available = false;
	m_lastError = "Manifold kernel not linked (configure with RIGMANIFOLD_FETCH_KERNEL=ON)";
	spdlog::info("[rigManifold] init — {}", m_lastError);
#endif
	return true;
}

void rigManifold::setup() {
	spdlog::info("[rigManifold] setup — available={}", m_available);
}

bool rigManifold::makeCube(ecs::CMesh& out, float sx, float sy, float sz, bool center) {
	m_lastError.clear();
	if (!m_available) {
		m_lastError = "Manifold not available";
		return false;
	}
#if defined(RIGMANIFOLD_HAS_KERNEL)
	return manifold::toCMesh(manifold::cube(sx, sy, sz, center), out, &m_lastError);
#else
	(void)out;
	(void)sx;
	(void)sy;
	(void)sz;
	(void)center;
	return false;
#endif
}

bool rigManifold::makeDifference(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b) {
	m_lastError.clear();
	if (!m_available) {
		m_lastError = "Manifold not available";
		return false;
	}
#if defined(RIGMANIFOLD_HAS_KERNEL)
	std::string errA;
	std::string errB;
	auto ma = manifold::fromCMesh(a, &errA);
	auto mb = manifold::fromCMesh(b, &errB);
	if (ma.IsEmpty()) {
		m_lastError = errA.empty() ? "left mesh not a solid" : errA;
		return false;
	}
	if (mb.IsEmpty()) {
		m_lastError = errB.empty() ? "right mesh not a solid" : errB;
		return false;
	}
	return manifold::toCMesh(manifold::difference(ma, mb), out, &m_lastError);
#else
	(void)out;
	(void)a;
	(void)b;
	return false;
#endif
}

bool rigManifold::makeUnion(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b) {
	m_lastError.clear();
	if (!m_available) {
		m_lastError = "Manifold not available";
		return false;
	}
#if defined(RIGMANIFOLD_HAS_KERNEL)
	std::string errA;
	std::string errB;
	auto ma = manifold::fromCMesh(a, &errA);
	auto mb = manifold::fromCMesh(b, &errB);
	if (ma.IsEmpty()) {
		m_lastError = errA.empty() ? "left mesh not a solid" : errA;
		return false;
	}
	if (mb.IsEmpty()) {
		m_lastError = errB.empty() ? "right mesh not a solid" : errB;
		return false;
	}
	return manifold::toCMesh(manifold::unite(ma, mb), out, &m_lastError);
#else
	(void)out;
	(void)a;
	(void)b;
	return false;
#endif
}

} // namespace rigkit

namespace {
struct rigManifoldRegistrar {
	rigManifoldRegistrar() {
		rigkit::PackRegistry::instance().addFactory("rigManifold", []() {
			return std::shared_ptr<rigkit::IPack>(std::make_shared<rigkit::rigManifold>());
		});
	}
};
static rigManifoldRegistrar rigManifold_auto_reg;
} // namespace
