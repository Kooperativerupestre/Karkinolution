#include <gtest/gtest.h>
#include <karkinolution/organism/entities/creature/constructor.hpp>
#include <karkinolution/organism/entities/creature/motor.hpp>
#include <karkinolution/organism/reproduction/state/physiology.hpp>
#include <karkinolution/world/world.hpp>
#include <shared/math/units.hpp>
#include <string>

TEST(WorldRandomSeed, ExplicitSeedReproducesTerritoryAndRandomEngineSeed) {
	const Karkinolution::World::WorldPreset preset{
		.seed    = 42,
		.size    = {.width = KShared::Math::Units::Width{100.0}, .height = KShared::Math::Units::Height{100.0}},
		.epsilon = 5.0f};

	const Karkinolution::World::World first{preset};
	const Karkinolution::World::World second{preset};

	EXPECT_EQ(first.random_seed(), 42);
	EXPECT_EQ(second.random_seed(), 42);
	EXPECT_NE(first.get_id(), second.get_id());
	ASSERT_EQ(first.territory().registry().size(), second.territory().registry().size());

	for (const auto &[id, piece] : first.territory().registry()) {
		const auto found = second.territory().registry().find(id);
		ASSERT_NE(found, second.territory().registry().end());
		EXPECT_DOUBLE_EQ(piece.position.x, found->second.position.x);
		EXPECT_DOUBLE_EQ(piece.position.y, found->second.position.y);
		EXPECT_DOUBLE_EQ(piece.radius.value, found->second.radius.value);
		EXPECT_EQ(piece.type, found->second.type);
	}
}

TEST(WorldRandomSeed, ExplicitSeedReproducesGeneticsReproductionAndBrainChoices) {
	const Karkinolution::World::WorldPreset preset{
		.seed    = 43,
		.size    = {.width = KShared::Math::Units::Width{100.0}, .height = KShared::Math::Units::Height{100.0}},
		.epsilon = 5.0f};

	Karkinolution::World::World first{preset};
	Karkinolution::World::World second{preset};

	using namespace Karkinolution::Organisms::Entities::Creature;
	const auto female_blueprint = Constructor::CreatureBlueprint{.specie   = CreatureSpecies::CRAB,
																 .name     = std::string{"female"},
																 .gender   = Gender::FEMALE,
																 .position = KShared::Math::Vec::Vec2{0.0, 0.0}};
	const auto male_blueprint   = Constructor::CreatureBlueprint{.specie   = CreatureSpecies::CRAB,
																 .name     = std::string{"male"},
																 .gender   = Gender::MALE,
																 .position = KShared::Math::Vec::Vec2{2.0, 0.0}};

	auto       first_female     = Constructor::CreatureConstructor::from_blueprint(female_blueprint);
	auto       first_male       = Constructor::CreatureConstructor::from_blueprint(male_blueprint);
	auto       second_female    = Constructor::CreatureConstructor::from_blueprint(female_blueprint);
	auto       second_male      = Constructor::CreatureConstructor::from_blueprint(male_blueprint);
	const auto first_female_id  = first_female.build_id();
	const auto first_male_id    = first_male.build_id();
	const auto second_female_id = second_female.build_id();
	const auto second_male_id   = second_male.build_id();

	ASSERT_TRUE(first.add(std::move(first_female)));
	ASSERT_TRUE(first.add(std::move(first_male)));
	ASSERT_TRUE(second.add(std::move(second_female)));
	ASSERT_TRUE(second.add(std::move(second_male)));

	const auto first_children = Karkinolution::Organisms::Entities::Reproduction::State::Physiology::get_children_count(
		first.random_engine_ref(),
		first.at_creature(first_female_id));
	const auto second_children =
		Karkinolution::Organisms::Entities::Reproduction::State::Physiology::get_children_count(
			second.random_engine_ref(),
			second.at_creature(second_female_id));
	EXPECT_EQ(first_children, second_children);

	const auto first_embryo = Karkinolution::Organisms::Entities::Reproduction::State::Physiology::generate_embryo(
		first.random_engine_ref(),
		first.at_creature(first_female_id),
		first.at_creature(first_male_id));
	const auto second_embryo = Karkinolution::Organisms::Entities::Reproduction::State::Physiology::generate_embryo(
		second.random_engine_ref(),
		second.at_creature(second_female_id),
		second.at_creature(second_male_id));
	EXPECT_FLOAT_EQ(first_embryo.genome.creature_genome.morphology.average_width.value,
					second_embryo.genome.creature_genome.morphology.average_width.value);
	EXPECT_FLOAT_EQ(first_embryo.genome.embryo_genome.body.average_health.value(),
					second_embryo.genome.embryo_genome.body.average_health.value());
	EXPECT_EQ(first_embryo.genome.core_genome.temperament, second_embryo.genome.core_genome.temperament);

	Karkinolution::Organisms::WorldInterface first_interface{first};
	Karkinolution::Organisms::WorldInterface second_interface{second};
	Motor::CreatureMotor::run(first.at_creature(first_female_id), first_interface);
	Motor::CreatureMotor::run(second.at_creature(second_female_id), second_interface);
	EXPECT_DOUBLE_EQ(first.at_creature(first_female_id).position.x, second.at_creature(second_female_id).position.x);
	EXPECT_DOUBLE_EQ(first.at_creature(first_female_id).position.y, second.at_creature(second_female_id).position.y);
	EXPECT_EQ(first.at_creature(first_female_id).body.age.value, second.at_creature(second_female_id).body.age.value);
}
