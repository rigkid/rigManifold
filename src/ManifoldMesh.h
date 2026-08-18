#pragma once

#include <string>

#include "CMesh.h"

#if defined(RIGMANIFOLD_HAS_KERNEL)
#include <manifold/manifold.h>
#endif

namespace rigkit {
namespace manifold {

/**
 * @brief Convert Manifold MeshGL (xyz props) into a triangle `CMesh`.
 * @return false when the solid is empty or conversion fails.
 */
bool toCMesh(
#if defined(RIGMANIFOLD_HAS_KERNEL)
	const ::manifold::Manifold& solid,
#else
	const void* /*solid*/,
#endif
	ecs::CMesh& out, std::string* err = nullptr);

#if defined(RIGMANIFOLD_HAS_KERNEL)
/** @brief Axis-aligned cube (Manifold::Cube). */
::manifold::Manifold cube(double sx, double sy, double sz, bool center = true);

/** @brief Boolean difference `a - b`. */
::manifold::Manifold difference(const ::manifold::Manifold& a, const ::manifold::Manifold& b);

/** @brief Boolean union `a + b`. */
::manifold::Manifold unite(const ::manifold::Manifold& a, const ::manifold::Manifold& b);

/** @brief Build a Manifold from a triangle `CMesh` (positions + indices). */
::manifold::Manifold fromCMesh(const ecs::CMesh& mesh, std::string* err = nullptr);

/** @brief Circular cylinder, height along +Y (Manifold::Cylinder). */
::manifold::Manifold cylinder(double height, double radius, int circularSegments = 0,
							  bool center = true);

/** @brief Sphere at the origin (Manifold::Sphere). */
::manifold::Manifold sphere(double radius, int circularSegments = 0);

/** @brief Boolean intersection `a ∩ b`. */
::manifold::Manifold intersect(const ::manifold::Manifold& a, const ::manifold::Manifold& b);
#endif

} // namespace manifold
} // namespace rigkit
