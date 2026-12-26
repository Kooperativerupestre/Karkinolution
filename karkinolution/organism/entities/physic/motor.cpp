#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/physic/analyzer.hpp"
#include "karkinolution/organism/world_interface.hpp"
#include "karkinolution/terrain/terrain.hpp"

#include <karkinolution/logger.hpp>
#include <karkinolution/organism/entities/physic/motor.hpp>
#include <magic_enum/magic_enum.hpp>

namespace Karkinolution::Organisms::Entities::Physics {
	Analyzer::CanBeOutput Motor::move(EntityId id, const Vec2 &new_position, const Analyzer &analyzer) {
		auto &entity = world.at_entity(id);

		const auto entity_id    = EntityGetters::get_id(entity);
		const auto size         = EntityGetters::get_size(entity);
		const auto old_position = EntityGetters::get_position(entity);

		logger.log<LogLevel::Debug>(
			std::format("[Motor::move] Attempting movement. Entity: {}, From: ({}, {}), To: ({}, {}), Size: {}",
						entity_id.value,
						old_position.x,
						old_position.y,
						new_position.x,
						new_position.y,
						size.area().value));

		const auto can_be = analyzer.can_be(new_position, size, entity_id);

		if (can_be != Analyzer::CanBeOutput::OK) {
			logger.log<LogLevel::Debug>(std::format("[Motor::move] Movement rejected. Entity: {}, Result: {}",
													entity_id.value,
													magic_enum::enum_name(can_be)));

			return can_be;
		}

		world.move(entity_id, new_position);

		logger.log<LogLevel::Debug>(std::format("[Motor::move] Movement successful. Entity: {}, New position: ({}, {})",
												entity_id.value,
												new_position.x,
												new_position.y));

		return Analyzer::CanBeOutput::OK;
	}
} // namespace Karkinolution::Organisms::Entities::Physics
