#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "shared/math/physic/vec/model.hpp"
#include "shared/math/units.hpp"

#include <karkinolution/organism/entities/physic/analyzer.hpp>
#include <karkinolution/organism/world_interface.hpp>
#include <optional>

namespace Karkinolution::Organisms::Entities::Physics {

	Analyzer::CanBeOutput
	Analyzer::can_be(const Vec2 &position, const Size &size, std::optional<EntityId> exclude_id) const {
		if (!world.can_contain(size, position)) {
			return CanBeOutput::OUTSIDE_MAP;
		}

		std::optional<EntityId> has_entity = std::nullopt;

		if (exclude_id) {
			has_entity = world.if_find_one_entity_stop(size, position, exclude_id.value());
		} else {
			has_entity = world.if_find_one_entity_stop(size, position);
		}
		if (has_entity) {
			return CanBeOutput::OVERLAP;
		}
		return CanBeOutput::OK;
	}

	Analyzer::CanBeOutput Analyzer::can_be(const Entity &entity) const {
		return can_be(EntityGetters::get_position(entity),
					  EntityGetters::get_size(entity),
					  EntityGetters::get_id(entity));
	}
} // namespace Karkinolution::Organisms::Entities::Physics
