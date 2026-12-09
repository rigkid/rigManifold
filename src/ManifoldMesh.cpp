#include "ManifoldMesh.h"

#include <cstdint>
#include "MeshFaces.h"

namespace rigkit {
namespace manifold {

#if defined(RIGMANIFOLD_HAS_KERNEL)

bool toCMesh(const ::manifold::Manifold& solid, ecs::CMesh& out, std::string* err) {
	out = {};
	out.mode = ecs::CMesh::Mode::Triangles;
	if (solid.IsEmpty()) {
		if (err) {
			const auto status = solid.Status();
			*err = status != ::manifold::Manifold::Error::NoError ? ::manifold::ToString(status)
																  : "empty manifold";
		}
		return false;
	}
	const ::manifold::MeshGL gl = solid.GetMeshGL();
	if (gl.numProp < 3 || gl.vertProperties.empty() || gl.triVerts.empty()) {
		if (err) {
			*err = "MeshGL missing position props or triangles";
		}
		return false;
	}
	const uint32_t stride = gl.numProp;
	const size_t vertCount = gl.vertProperties.size() / stride;
	out.positions.reserve(vertCount);
	for (size_t i = 0; i < vertCount; ++i) {
		const size_t o = i * stride;
		out.positions.emplace_back(gl.vertProperties[o + 0], gl.vertProperties[o + 1],
								   gl.vertProperties[o + 2]);
	}
	out.indices.assign(gl.triVerts.begin(), gl.triVerts.end());
	ecs::meshFinishFaces(out);
	return !out.positions.empty() && !out.indices.empty();
}

::manifold::Manifold cube(double sx, double sy, double sz, bool center) {
	return ::manifold::Manifold::Cube({sx, sy, sz}, center);
}

::manifold::Manifold difference(const ::manifold::Manifold& a, const ::manifold::Manifold& b) {
	return a - b;
}

::manifold::Manifold unite(const ::manifold::Manifold& a, const ::manifold::Manifold& b) {
	return a + b;
}

::manifold::Manifold intersect(const ::manifold::Manifold& a, const ::manifold::Manifold& b) {
	return a ^ b;
}

::manifold::Manifold cylinder(double height, double radius, int circularSegments, bool center) {
	const ::manifold::CircularQuality quality{circularSegments > 0 ? circularSegments : 0};
	return ::manifold::Manifold::Cylinder(height, radius, radius, quality, center);
}

::manifold::Manifold sphere(double radius, int circularSegments) {
	const ::manifold::CircularQuality quality{circularSegments > 0 ? circularSegments : 0};
	return ::manifold::Manifold::Sphere(radius, quality);
}

::manifold::Manifold fromCMesh(const ecs::CMesh& mesh, std::string* err) {
	if (mesh.mode != ecs::CMesh::Mode::Triangles || mesh.positions.empty()) {
		if (err) {
			*err = "CMesh must be non-empty triangles";
		}
		return {};
	}
	::manifold::MeshGL gl;
	gl.numProp = 3;
	gl.vertProperties.reserve(mesh.positions.size() * 3);
	for (const auto& p : mesh.positions) {
		gl.vertProperties.push_back(p.x);
		gl.vertProperties.push_back(p.y);
		gl.vertProperties.push_back(p.z);
	}
	if (mesh.indices.empty()) {
		gl.triVerts.reserve(mesh.positions.size());
		for (uint32_t i = 0; i < static_cast<uint32_t>(mesh.positions.size()); ++i) {
			gl.triVerts.push_back(i);
		}
	} else {
		gl.triVerts.assign(mesh.indices.begin(), mesh.indices.end());
	}
	::manifold::Manifold solid(gl);
	if (solid.IsEmpty()) {
		if (err) {
			const auto status = solid.Status();
			*err = status != ::manifold::Manifold::Error::NoError
					   ? ::manifold::ToString(status)
					   : "Manifold rejected mesh (not a solid 2-manifold?)";
		}
		return solid;
	}
	return solid.RemoveDegenerates();
}

#else

bool toCMesh(const void*, ecs::CMesh&, std::string* err) {
	if (err) {
		*err = "Manifold kernel not linked";
	}
	return false;
}

#endif

} // namespace manifold
} // namespace rigkit
