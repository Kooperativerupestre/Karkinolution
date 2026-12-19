#include "karkinolution/organism/entities/entities.hpp"

#include <karkinolution/organism/entities/physic/analyzer.hpp>
#include <karkinolution/organism/world_interface.hpp>

PhysicAnalyzer::CanBeOutput PhysicAnalyzer::can_be(const Entity &entity, const WorldInterface &world) {

	auto size     = EntityGetters::get_size(entity);
	auto position = EntityGetters::get_position(entity);


	if (!world.can_contain(size, position)) {
		return CanBeOutput::OUTSIDE_MAP;
	}

	const auto has_entity = world.if_find_one_entity_stop(size, position);

	if (has_entity) {
		return CanBeOutput::OVERLAP;
	}

	return CanBeOutput::OK;
}
