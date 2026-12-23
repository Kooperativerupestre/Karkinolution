#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/physic/analyzer.hpp"
#include "karkinolution/organism/world_interface.hpp"
#include "karkinolution/terrain/terrain.hpp"

#include <karkinolution/organism/entities/physic/motor.hpp>

namespace Karkinolution::Organisms::Entities::Physics {
	Analyzer::CanBeOutput Motor::move(EntityId id, const Vec2 &new_position, const Analyzer &analyzer) {
		auto &entity = world.at_entity(id);

		const auto can_be =
			analyzer.can_be(new_position, EntityGetters::get_size(entity), EntityGetters::get_id(entity));

		if (can_be != Analyzer::CanBeOutput::OK) {
			return can_be;
		}


		world.move(EntityGetters::get_id(entity), new_position);
		return Analyzer::CanBeOutput::OK;
	}
} // namespace Karkinolution::Organisms::Entities::Physics
