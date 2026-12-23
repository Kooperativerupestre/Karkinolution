#include "karkinolution/organism/entities/physic/analyzer.hpp"

#include "karkinolution/organism/world_interface.hpp"
#include "karkinolution/testing/helpers/world.hpp"
#include "shared/math/units.hpp"

#include <gtest/gtest.h>
#include <optional>
#include <utility>

using Karkinolution::Organisms::WorldInterface;
using namespace Karkinolution::Organisms::Entities;

using KShared::Math::Units::Size;

TEST(EntitiesPhysicsAnalyzer, entity_outside_of_world_cannot_be) {
	auto world = Karkinolution::Testing::World::make_small_world();

	const auto world_size = world.territory().size();
	auto       interface  = WorldInterface{world};

	Physics::Analyzer analyzer{interface};


	const auto position = Vec2{0.0, 0.0};
	const auto size     = KShared::Math::Units::Size{world_size.width.value * 100, world_size.height.value * 100};

	const auto can_be_output = analyzer.can_be(position, size, std::nullopt);

	EXPECT_EQ(can_be_output, Physics::Analyzer::CanBeOutput::OUTSIDE_MAP);
}

TEST(EntitiesPhysicsAnalyzer, overlapping_entity_cannot_be) {
	auto world = Karkinolution::Testing::World::make_small_world();

	WorldInterface interface{world};
	const auto     a_position = Vec2{0.0, 0.0};
	const Vec2     b_position = {1.0, 0.0};

	const Size a_size{5.0, 10.0};
	const Size b_size{10.0, 15.0};

	auto creature_a = Karkinolution::Testing::World::make_random_creature();

	creature_a.position             = a_position;
	creature_a.body.morphology.size = a_size;

	world.add(std::move(creature_a));

	Physics::Analyzer analyzer{interface};

	const auto can_be_output = analyzer.can_be(b_position, b_size, std::nullopt);
	EXPECT_EQ(can_be_output, Physics::Analyzer::CanBeOutput::OVERLAP);
}