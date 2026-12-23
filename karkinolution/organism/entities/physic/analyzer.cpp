#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "shared/math/physic/vec/model.hpp"
#include "shared/math/units.hpp"

#include <karkinolution/organism/entities/physic/analyzer.hpp>
#include <karkinolution/organism/world_interface.hpp>

PhysicAnalyzer::CanBeOutput
PhysicAnalyzer::can_be(const Vec2 &position, const Size &size, EntityId exclude_id, const WorldInterface &world) {
	if (!world.can_contain(size, position)) {
		return CanBeOutput::OUTSIDE_MAP;
	}

	const auto has_entity = world.if_find_one_entity_stop(size, position);

	if (has_entity && has_entity.value() != exclude_id) {
		return CanBeOutput::OVERLAP;
	}
	return CanBeOutput::OK;
}

PhysicAnalyzer::CanBeOutput PhysicAnalyzer::can_be(const Entity &entity, const WorldInterface &world) {
	return can_be(EntityGetters::get_position(entity),
				  EntityGetters::get_size(entity),
				  EntityGetters::get_id(entity),
				  world);
}
