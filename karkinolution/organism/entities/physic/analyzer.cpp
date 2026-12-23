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
	// The ID must be different from the creature's ID, so that the entry is retained even when picking up the creature
	// itself. This was discovered through a bug.
	// TODO: Add a regression test for this bug.
	if (has_entity && has_entity.value() != EntityGetters::get_id(entity)) {
		return CanBeOutput::OVERLAP;
	}

	return CanBeOutput::OK;
}
