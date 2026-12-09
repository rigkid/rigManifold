#include "rigManifold.h"

#include "CCadBoolean.h"
#include "CCadCuboid.h"
#include "CCadCylinder.h"
#include "CCadExtrude.h"
#include "CCadRevolve.h"
#include "CCadSphere.h"
#include "CTransform.h"
#include "CadSerializers.h"
#include "ManifoldMesh.h"
#include "core/pack/PackRegistry.h"
#include "rigProject.h"

#include <glm/gtc/matrix_inverse.hpp>
#include <memory>
#include <spdlog/spdlog.h>

namespace rigkit {
namespace {

void applyMatrix(ecs::CMesh& mesh, const glm::mat4& m) {
	for (auto& p : mesh.positions) {
		const glm::vec4 w = m * glm::vec4(p, 1.f);
		p = glm::vec3(w);
	}
}

glm::mat4 operandIntoResult(MEcs& ecs, entt::entity operand, entt::entity result) {
	const glm::mat4 op = ecs.hasComponent<ecs::CTransform>(operand)
							 ? ecs.getComponent<ecs::CTransform>(operand).localMatrix()
							 : glm::mat4(1.f);
	const glm::mat4 res = ecs.hasComponent<ecs::CTransform>(result)
							  ? ecs.getComponent<ecs::CTransform>(result).localMatrix()
							  : glm::mat4(1.f);
	return glm::inverse(res) * op;
}

void writeMesh(MEcs& ecs, entt::entity e, ecs::CMesh mesh) {
	if (ecs.hasComponent<ecs::CMesh>(e)) {
		ecs.getComponent<ecs::CMesh>(e) = std::move(mesh);
	} else {
		ecs.addComponent(e, mesh);
	}
}

} // namespace

rigManifold::rigManifold() : IPack("rigManifold") {}

bool rigManifold::init() {
#if defined(RIGMANIFOLD_HAS_KERNEL)
	m_available = true;
	m_lastError.clear();
	const auto ver = ::manifold::Version();
	spdlog::info("[rigManifold] init - Manifold {}.{}.{} kernel linked", ver[0], ver[1], ver[2]);
#else
	m_available = false;
	m_lastError = "Manifold kernel not linked (configure with RIGMANIFOLD_FETCH_KERNEL=ON)";
	spdlog::info("[rigManifold] init - {}", m_lastError);
#endif
	return true;
}

void rigManifold::setup() {
	if (auto* doc = getPack<rigProject>("rigProject")) {
		cad::registerProjectSerializers(doc->serializer().registry());
		spdlog::info("[rigManifold] filed CAD .rig codecs");
	} else {
		spdlog::warn("[rigManifold] rigProject not loaded - CAD .rig codecs skipped");
	}
	spdlog::info("[rigManifold] setup - available={}", m_available);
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

bool rigManifold::makeCylinder(ecs::CMesh& out, float radius, float height, int circularSegments,
							   bool center) {
	m_lastError.clear();
	if (!m_available) {
		m_lastError = "Manifold not available";
		return false;
	}
#if defined(RIGMANIFOLD_HAS_KERNEL)
	return manifold::toCMesh(manifold::cylinder(height, radius, circularSegments, center), out,
							 &m_lastError);
#else
	(void)out;
	(void)radius;
	(void)height;
	(void)circularSegments;
	(void)center;
	return false;
#endif
}

bool rigManifold::makeSphere(ecs::CMesh& out, float radius, int circularSegments) {
	m_lastError.clear();
	if (!m_available) {
		m_lastError = "Manifold not available";
		return false;
	}
#if defined(RIGMANIFOLD_HAS_KERNEL)
	return manifold::toCMesh(manifold::sphere(radius, circularSegments), out, &m_lastError);
#else
	(void)out;
	(void)radius;
	(void)circularSegments;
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

bool rigManifold::makeIntersection(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b) {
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
	return manifold::toCMesh(manifold::intersect(ma, mb), out, &m_lastError);
#else
	(void)out;
	(void)a;
	(void)b;
	return false;
#endif
}

bool rigManifold::bakeToMesh(MEcs& ecs, entt::entity e) {
	m_lastError.clear();
	return bakeToMeshDepth(ecs, e, 0);
}

bool rigManifold::bakeToMeshDepth(MEcs& ecs, entt::entity e, int depth) {
	if (depth > 16) {
		m_lastError = "CAD boolean nest too deep";
		return false;
	}
	if (!m_available) {
		m_lastError = "Manifold not available";
		return false;
	}

	if (ecs.hasComponent<ecs::CCadBoolean>(e)) {
		const auto& b = ecs.getComponent<ecs::CCadBoolean>(e);
		if (b.operands.size() < 2) {
			m_lastError = "boolean needs at least two operands";
			return false;
		}
		ecs::CMesh acc;
		bool haveAcc = false;
		for (const auto& name : b.operands) {
			const entt::entity op = ecs.findEntity(name);
			if (op == entt::null) {
				m_lastError = "boolean operand not found: " + name;
				return false;
			}
			if (!bakeToMeshDepth(ecs, op, depth + 1)) {
				return false;
			}
			if (!ecs.hasComponent<ecs::CMesh>(op)) {
				m_lastError = "boolean operand has no mesh: " + name;
				return false;
			}
			ecs::CMesh piece = ecs.getComponent<ecs::CMesh>(op);
			applyMatrix(piece, operandIntoResult(ecs, op, e));
			if (!haveAcc) {
				acc = std::move(piece);
				haveAcc = true;
				continue;
			}
			ecs::CMesh next;
			bool ok = false;
			switch (b.op) {
			case ecs::CCadBoolean::Op::Union:
				ok = makeUnion(next, acc, piece);
				break;
			case ecs::CCadBoolean::Op::Intersection:
				ok = makeIntersection(next, acc, piece);
				break;
			case ecs::CCadBoolean::Op::Difference:
			default:
				ok = makeDifference(next, acc, piece);
				break;
			}
			if (!ok) {
				return false;
			}
			acc = std::move(next);
		}
		writeMesh(ecs, e, std::move(acc));
		return true;
	}

	if (ecs.hasComponent<ecs::CCadExtrude>(e) || ecs.hasComponent<ecs::CCadRevolve>(e)) {
		m_lastError = "extrude/revolve bake is not evaluated yet";
		return false;
	}

	ecs::CMesh out;
	if (ecs.hasComponent<ecs::CCadCuboid>(e)) {
		const auto& s = ecs.getComponent<ecs::CCadCuboid>(e);
		if (!makeCube(out, s.sizeX, s.sizeY, s.sizeZ, s.center)) {
			return false;
		}
		writeMesh(ecs, e, std::move(out));
		return true;
	}
	if (ecs.hasComponent<ecs::CCadCylinder>(e)) {
		const auto& s = ecs.getComponent<ecs::CCadCylinder>(e);
		if (!makeCylinder(out, s.radius, s.height, s.circularSegments, s.center)) {
			return false;
		}
		writeMesh(ecs, e, std::move(out));
		return true;
	}
	if (ecs.hasComponent<ecs::CCadSphere>(e)) {
		const auto& s = ecs.getComponent<ecs::CCadSphere>(e);
		if (!makeSphere(out, s.radius, s.circularSegments)) {
			return false;
		}
		writeMesh(ecs, e, std::move(out));
		return true;
	}
	if (ecs.hasComponent<ecs::CMesh>(e)) {
		return true;
	}
	m_lastError = "entity has no CAD solid or mesh to bake";
	return false;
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
