#include "karkinolution/organism/entities/creature/brain/intents.hpp"
#include "karkinolution/organism/world_interface.hpp"

#include <gtest/gtest.h>
#include <karkinolution/organism/entities/creature/brain/motor.hpp>
#include <karkinolution/organism/entities/creature/motor.hpp>
#include <karkinolution/testing/helpers/world.hpp>
#include <utility>

namespace CreatureMotor = Karkinolution::Organisms::Entities::Creature::Motor;
using Karkinolution::Organisms::WorldInterface;

TEST(CreatureMotor, age_increases_one_every_tick) {
	auto world    = Karkinolution::Testing::World::make_small_world();
	auto creature = Karkinolution::Testing::World::make_random_creature();
	auto id       = creature.build_id();
	EXPECT_TRUE(world.add(std::move(creature)));

	WorldInterface interface{world};

	auto &stored_creature = world.at_creature(id);
	CreatureMotor::CreatureMotor::run(stored_creature, interface);

	EXPECT_EQ(stored_creature.body.age.value, 1);
}

TEST(CreatureMotor, intent_time_increases_one_every_tick) {
	auto world    = Karkinolution::Testing::World::make_small_world();
	auto creature = Karkinolution::Testing::World::make_random_creature();
	auto id       = creature.build_id();
	EXPECT_TRUE(world.add(std::move(creature)));

	WorldInterface interface{world};
	auto          &stored_creature = world.at_creature(id);
	CreatureMotor::CreatureMotor::run(stored_creature, interface);
	EXPECT_EQ(stored_creature.brain.intent.time, 1);
}

TEST(BrainMotor, switch_intent_is_idempotent) {
	auto world    = Karkinolution::Testing::World::make_small_world();
	auto creature = Karkinolution::Testing::World::make_random_creature();
	auto id       = creature.build_id();

	EXPECT_TRUE(world.add(std::move(creature)));

	WorldInterface interface{world};
	auto          &stored_creature = world.at_creature(id);

	stored_creature.brain.intent.time += 3;

	stored_creature.brain.intent.type = Karkinolution::Organisms::Entities::Creature::Brain::Intents::Types::NOTHING;
	EXPECT_FALSE(Karkinolution::Organisms::Entities::Creature::Brain::Motor::switch_intent(
		stored_creature.brain,
		Karkinolution::Organisms::Entities::Creature::Brain::Intents::Extras::Nothing{}));
	EXPECT_EQ(stored_creature.brain.intent.time, 3);
}