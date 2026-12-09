#pragma once

#include <string>

#include "CMesh.h"
#include "core/pack/IPack.h"
#include "ecs/MEcs.h"

namespace rigkit {

/**
 * @brief Manifold CSG kernel pack - solids export to `CMesh`.
 * @details When CMake finds/fetches Manifold, `available()` is true and cube /
 * cylinder / sphere / boolean helpers fill meshes (n-gon `loops` via
 * `meshFinishFaces`). Default ON so Pi and desktop both get a real kernel.
 * `bakeToMesh` walks `CCadCuboid` / `CCadCylinder` / `CCadSphere` / `CCadBoolean`.
 * Extrude, revolve, and per-edge fillet are authored data - not evaluated here.
 * Bake in Setup, not every frame.
 */
class rigManifold : public IPack {
  public:
	rigManifold();
	bool init() override;
	void setup() override;

	/** @brief True when Manifold is linked into this pack. */
	bool available() const { return m_available; }

	const std::string& lastError() const { return m_lastError; }

	/** @brief Axis-aligned cube to `CMesh`. */
	bool makeCube(ecs::CMesh& out, float sx, float sy, float sz, bool center = true);

	/** @brief Cylinder (height along +Y) to `CMesh`. `circularSegments` 0 = kernel default. */
	bool makeCylinder(ecs::CMesh& out, float radius, float height, int circularSegments = 0,
					  bool center = true);

	/** @brief Sphere at the origin to `CMesh`. `circularSegments` 0 = kernel default. */
	bool makeSphere(ecs::CMesh& out, float radius, int circularSegments = 0);

	/** @brief Boolean difference of two triangle meshes to `out`. */
	bool makeDifference(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b);

	/** @brief Boolean union of two triangle meshes to `out`. */
	bool makeUnion(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b);

	/** @brief Boolean intersection of two triangle meshes to `out`. */
	bool makeIntersection(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b);

	/**
	 * @brief Evaluate @c rig\.cad\.* on `e` into `CMesh` (source of truth stays CAD).
	 * @details Recurses boolean operands. Applies each operand's local TRS.
	 * Fillet / chamfer are left as authored intent. Extrude / revolve return false.
	 */
	bool bakeToMesh(MEcs& ecs, entt::entity e);

  private:
	bool bakeToMeshDepth(MEcs& ecs, entt::entity e, int depth);
	bool m_available = false;
	std::string m_lastError;
};

} // namespace rigkit
