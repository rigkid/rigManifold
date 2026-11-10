#include "CadSerializers.h"

#include "AddSerializer.h"
#include "CCadBoolean.h"
#include "CCadCuboid.h"
#include "CCadChamfer.h"
#include "CCadCylinder.h"
#include "CCadDimension.h"
#include "CCadExtrude.h"
#include "CCadFillet.h"
#include "CCadRevolve.h"
#include "CCadSphere.h"
#include "MeshEdge.h"
#include "core/TypeJson.h"

#include <string>
#include <unordered_map>

namespace rigkit {
namespace {
using project::ordered_json;

void writeMeshEdges(ordered_json& j, const std::vector<ecs::MeshEdge>& edges) {
	if (edges.empty()) {
		return;
	}
	j["edges"] = ordered_json::array();
	for (const auto& e : edges) {
		const ecs::MeshEdge n = ecs::meshEdge(e.a, e.b);
		j["edges"].push_back(ordered_json{{"a", n.a}, {"b", n.b}});
	}
}

void readMeshEdges(const ordered_json& j, std::vector<ecs::MeshEdge>& edges) {
	edges.clear();
	if (!j.contains("edges") || !j["edges"].is_array()) {
		return;
	}
	for (const auto& item : j["edges"]) {
		if (!item.is_object()) {
			continue;
		}
		edges.push_back(ecs::meshEdge(item.value("a", 0u), item.value("b", 0u)));
	}
}

bool serializeCadCuboid(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadCuboid>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadCuboid>(e);
	j["sizeX"] = s.sizeX;
	j["sizeY"] = s.sizeY;
	j["sizeZ"] = s.sizeZ;
	if (!s.center) {
		j["center"] = false;
	}
	return true;
}

bool deserializeCadCuboid(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadCuboid s;
	s.sizeX = j.value("sizeX", s.sizeX);
	s.sizeY = j.value("sizeY", s.sizeY);
	s.sizeZ = j.value("sizeZ", s.sizeZ);
	s.center = j.value("center", s.center);
	reg.emplace_or_replace<ecs::CCadCuboid>(e, s);
	return true;
}

bool serializeCadCylinder(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadCylinder>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadCylinder>(e);
	j["radius"] = s.radius;
	j["height"] = s.height;
	if (s.circularSegments >= 3) {
		j["circularSegments"] = s.circularSegments;
	}
	if (!s.center) {
		j["center"] = false;
	}
	return true;
}

bool deserializeCadCylinder(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadCylinder s;
	s.radius = j.value("radius", s.radius);
	s.height = j.value("height", s.height);
	s.circularSegments = j.value("circularSegments", s.circularSegments);
	s.center = j.value("center", s.center);
	reg.emplace_or_replace<ecs::CCadCylinder>(e, s);
	return true;
}

bool serializeCadSphere(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadSphere>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadSphere>(e);
	j["radius"] = s.radius;
	if (s.circularSegments >= 3) {
		j["circularSegments"] = s.circularSegments;
	}
	return true;
}

bool deserializeCadSphere(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadSphere s;
	s.radius = j.value("radius", s.radius);
	s.circularSegments = j.value("circularSegments", s.circularSegments);
	reg.emplace_or_replace<ecs::CCadSphere>(e, s);
	return true;
}

bool serializeCadExtrude(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadExtrude>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadExtrude>(e);
	j["profile"] = s.profile.empty() ? ordered_json(nullptr) : ordered_json(s.profile);
	j["height"] = s.height;
	if (s.nDivisions >= 1) {
		j["nDivisions"] = s.nDivisions;
	}
	if (s.twistDegrees != 0.f) {
		j["twistDegrees"] = s.twistDegrees;
	}
	if (s.scaleTop != 1.f) {
		j["scaleTop"] = s.scaleTop;
	}
	return true;
}

bool deserializeCadExtrude(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadExtrude s;
	if (j.contains("profile") && j["profile"].is_string()) {
		s.profile = j["profile"].get<std::string>();
	}
	s.height = j.value("height", s.height);
	s.nDivisions = j.value("nDivisions", s.nDivisions);
	s.twistDegrees = j.value("twistDegrees", s.twistDegrees);
	s.scaleTop = j.value("scaleTop", s.scaleTop);
	reg.emplace_or_replace<ecs::CCadExtrude>(e, s);
	return true;
}

bool serializeCadRevolve(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadRevolve>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadRevolve>(e);
	j["profile"] = s.profile.empty() ? ordered_json(nullptr) : ordered_json(s.profile);
	if (s.revolveDegrees != 360.f) {
		j["revolveDegrees"] = s.revolveDegrees;
	}
	if (s.circularSegments >= 3) {
		j["circularSegments"] = s.circularSegments;
	}
	return true;
}

bool deserializeCadRevolve(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadRevolve s;
	if (j.contains("profile") && j["profile"].is_string()) {
		s.profile = j["profile"].get<std::string>();
	}
	s.revolveDegrees = j.value("revolveDegrees", s.revolveDegrees);
	s.circularSegments = j.value("circularSegments", s.circularSegments);
	reg.emplace_or_replace<ecs::CCadRevolve>(e, s);
	return true;
}

const char* cadBooleanOpName(ecs::CCadBoolean::Op op) {
	switch (op) {
	case ecs::CCadBoolean::Op::Union:
		return "union";
	case ecs::CCadBoolean::Op::Difference:
		return "difference";
	case ecs::CCadBoolean::Op::Intersection:
		return "intersection";
	}
	return "difference";
}

ecs::CCadBoolean::Op cadBooleanOpFromName(const std::string& name) {
	if (name == "union") {
		return ecs::CCadBoolean::Op::Union;
	}
	if (name == "intersection") {
		return ecs::CCadBoolean::Op::Intersection;
	}
	return ecs::CCadBoolean::Op::Difference;
}

bool serializeCadBoolean(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadBoolean>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadBoolean>(e);
	j["op"] = cadBooleanOpName(s.op);
	j["operands"] = ordered_json::array();
	for (const auto& id : s.operands) {
		j["operands"].push_back(id);
	}
	return true;
}

bool deserializeCadBoolean(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadBoolean s;
	s.op = cadBooleanOpFromName(j.value("op", std::string("difference")));
	if (j.contains("operands") && j["operands"].is_array()) {
		for (const auto& id : j["operands"]) {
			if (id.is_string()) {
				s.operands.push_back(id.get<std::string>());
			}
		}
	}
	reg.emplace_or_replace<ecs::CCadBoolean>(e, std::move(s));
	return true;
}

bool serializeCadFillet(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadFillet>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadFillet>(e);
	j["radius"] = s.radius;
	if (s.allEdges) {
		j["allEdges"] = true;
	} else {
		writeMeshEdges(j, s.edges);
	}
	return true;
}

bool deserializeCadFillet(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadFillet s;
	s.radius = j.value("radius", s.radius);
	s.allEdges = j.value("allEdges", s.allEdges);
	if (!s.allEdges) {
		readMeshEdges(j, s.edges);
	}
	reg.emplace_or_replace<ecs::CCadFillet>(e, std::move(s));
	return true;
}

bool serializeCadChamfer(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadChamfer>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadChamfer>(e);
	j["distance"] = s.distance;
	if (s.allEdges) {
		j["allEdges"] = true;
	} else {
		writeMeshEdges(j, s.edges);
	}
	return true;
}

bool deserializeCadChamfer(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadChamfer s;
	s.distance = j.value("distance", s.distance);
	s.allEdges = j.value("allEdges", s.allEdges);
	if (!s.allEdges) {
		readMeshEdges(j, s.edges);
	}
	reg.emplace_or_replace<ecs::CCadChamfer>(e, std::move(s));
	return true;
}

const char* cadDimensionKindName(ecs::CCadDimension::Kind kind) {
	switch (kind) {
	case ecs::CCadDimension::Kind::Linear:
		return "linear";
	case ecs::CCadDimension::Kind::Aligned:
		return "aligned";
	case ecs::CCadDimension::Kind::Horizontal:
		return "horizontal";
	case ecs::CCadDimension::Kind::Vertical:
		return "vertical";
	case ecs::CCadDimension::Kind::Diameter:
		return "diameter";
	case ecs::CCadDimension::Kind::Angle:
		return "angle";
	}
	return "linear";
}

ecs::CCadDimension::Kind cadDimensionKindFromName(const std::string& name) {
	if (name == "aligned") {
		return ecs::CCadDimension::Kind::Aligned;
	}
	if (name == "horizontal") {
		return ecs::CCadDimension::Kind::Horizontal;
	}
	if (name == "vertical") {
		return ecs::CCadDimension::Kind::Vertical;
	}
	if (name == "diameter") {
		return ecs::CCadDimension::Kind::Diameter;
	}
	if (name == "angle") {
		return ecs::CCadDimension::Kind::Angle;
	}
	return ecs::CCadDimension::Kind::Linear;
}

bool serializeCadDimension(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCadDimension>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CCadDimension>(e);
	j["kind"] = cadDimensionKindName(s.kind);
	j["a"] = s.a;
	if (!s.b.empty()) {
		j["b"] = s.b;
	}
	j["value"] = s.value;
	if (s.measurement) {
		j["measurement"] = true;
	}
	if (s.offset != glm::vec3{0.f, 0.f, 0.f}) {
		j["offset"] = vec3ToJson(s.offset);
	}
	return true;
}

bool deserializeCadDimension(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCadDimension s;
	s.kind = cadDimensionKindFromName(j.value("kind", std::string("linear")));
	s.a = j.value("a", s.a);
	s.b = j.value("b", s.b);
	s.value = j.value("value", s.value);
	s.measurement = j.value("measurement", s.measurement);
	if (j.contains("offset")) {
		s.offset = vec3FromJson(j["offset"], s.offset);
	}
	reg.emplace_or_replace<ecs::CCadDimension>(e, std::move(s));
	return true;
}

void remapName(std::string& value,
			   const std::unordered_map<std::string, std::string>& nameByDocumentId) {
	const auto it = nameByDocumentId.find(value);
	if (it != nameByDocumentId.end()) {
		value = it->second;
	}
}

void remapExtrudeContractRefs(entt::registry& reg,
							  const std::unordered_map<std::string, std::string>& nameByDocumentId) {
	for (auto e : reg.view<ecs::CCadExtrude>()) {
		remapName(reg.get<ecs::CCadExtrude>(e).profile, nameByDocumentId);
	}
}

void remapRevolveContractRefs(entt::registry& reg,
							  const std::unordered_map<std::string, std::string>& nameByDocumentId) {
	for (auto e : reg.view<ecs::CCadRevolve>()) {
		remapName(reg.get<ecs::CCadRevolve>(e).profile, nameByDocumentId);
	}
}

void remapBooleanContractRefs(entt::registry& reg,
							  const std::unordered_map<std::string, std::string>& nameByDocumentId) {
	for (auto e : reg.view<ecs::CCadBoolean>()) {
		for (auto& id : reg.get<ecs::CCadBoolean>(e).operands) {
			remapName(id, nameByDocumentId);
		}
	}
}

void remapDimensionContractRefs(
	entt::registry& reg, const std::unordered_map<std::string, std::string>& nameByDocumentId) {
	for (auto e : reg.view<ecs::CCadDimension>()) {
		auto& s = reg.get<ecs::CCadDimension>(e);
		remapName(s.a, nameByDocumentId);
		remapName(s.b, nameByDocumentId);
	}
}

} // namespace

namespace cad {

void registerProjectSerializers(project::ComponentSerializerRegistry& registry) {
	project::addSerializer<ecs::CCadCuboid>(registry, "CadCuboid", "rig.cad.cuboid",
											serializeCadCuboid, deserializeCadCuboid);
	project::addSerializer<ecs::CCadCylinder>(registry, "CadCylinder", "rig.cad.cylinder",
											  serializeCadCylinder, deserializeCadCylinder);
	project::addSerializer<ecs::CCadSphere>(registry, "CadSphere", "rig.cad.sphere",
											serializeCadSphere, deserializeCadSphere);
	project::addSerializer<ecs::CCadExtrude>(registry, "CadExtrude", "rig.cad.extrude",
											 serializeCadExtrude, deserializeCadExtrude, {},
											 remapExtrudeContractRefs);
	project::addSerializer<ecs::CCadRevolve>(registry, "CadRevolve", "rig.cad.revolve",
											 serializeCadRevolve, deserializeCadRevolve, {},
											 remapRevolveContractRefs);
	project::addSerializer<ecs::CCadBoolean>(registry, "CadBoolean", "rig.cad.boolean",
											 serializeCadBoolean, deserializeCadBoolean, {},
											 remapBooleanContractRefs);
	project::addSerializer<ecs::CCadFillet>(registry, "CadFillet", "rig.cad.fillet",
											serializeCadFillet, deserializeCadFillet);
	project::addSerializer<ecs::CCadChamfer>(registry, "CadChamfer", "rig.cad.chamfer",
											 serializeCadChamfer, deserializeCadChamfer);
	project::addSerializer<ecs::CCadDimension>(registry, "CadDimension", "rig.cad.dimension",
											   serializeCadDimension, deserializeCadDimension, {},
											   remapDimensionContractRefs);
}

} // namespace cad
} // namespace rigkit
