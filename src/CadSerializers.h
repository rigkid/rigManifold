#pragma once

/**
 * @file
 * @brief Register @c rig.cad\.* codecs on a document serializer registry.
 */

namespace rigkit {
namespace project {
class ComponentSerializerRegistry;
}

namespace cad {

void registerProjectSerializers(project::ComponentSerializerRegistry& registry);

} // namespace cad
} // namespace rigkit
