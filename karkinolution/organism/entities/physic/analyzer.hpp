#pragma once
#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/terrain/entity_map.hpp"
#include "karkinolution/terrain/terrain.hpp"
#include "shared/math/physic/vec/model.hpp"

#include <karkinolution/organism/world_interface.hpp>

namespace Karkinolution {
	namespace Organisms {
		namespace Entities {
			namespace Physic {
				namespace Analyzer {
					enum class CanBeOutput : uint8_t {
						OVERLAP     = 1,
						OUTSIDE_MAP = 2,
						OK          = 3
					};

					CanBeOutput
					can_be(const Vec2 &position, const Size &size, EntityId exclude_id, const WorldInterface &world);
					CanBeOutput can_be(const Entity &entity, const WorldInterface &world);
				} // namespace Analyzer
			} // namespace Physic
		} // namespace Entities
	} // namespace Organisms
} // namespace Karkinolution
namespace PhysicAnalyzer = Karkinolution::Organisms::Entities::Physic::Analyzer;