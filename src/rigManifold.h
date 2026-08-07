#pragma once

#include <string>

#include "CMesh.h"
#include "core/pack/IPack.h"

namespace rigkit {

/**
 * @brief Manifold CSG kernel pack — solids export to `CMesh`.
 * @details When CMake finds/fetches Manifold, `available()` is true and cube /
 * boolean helpers fill triangle meshes. Opt-in / desktop-first on Pi until arm64
 * is verified.
 */
class rigManifold : public IPack {
  public:
	rigManifold();
	bool init() override;
	void setup() override;

	/** @brief True when Manifold is linked into this pack. */
	bool available() const { return m_available; }

	const std::string& lastError() const { return m_lastError; }

	/** @brief Axis-aligned cube → triangle `CMesh`. */
	bool makeCube(ecs::CMesh& out, float sx, float sy, float sz, bool center = true);

	/** @brief Boolean difference of two triangle meshes → `out`. */
	bool makeDifference(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b);

	/** @brief Boolean union of two triangle meshes → `out`. */
	bool makeUnion(ecs::CMesh& out, const ecs::CMesh& a, const ecs::CMesh& b);

  private:
	bool m_available = false;
	std::string m_lastError;
};

} // namespace rigkit
