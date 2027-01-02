#include "app/tabs/creatures/creature_details.hpp"

#include "app/aliases.hpp"
#include "karkinolution/organism/entities/creature/brain/intents.hpp"

#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {
	KApp::Creature make_creature() {
		namespace Model   = Karkinolution::Networking::Frames::World::Interpreters::Models::Creature;
		namespace Species = Karkinolution::Organisms::Entities::Creature;
		return KApp::Creature{
			Species::Gender::MALE,
			Species::CreatureSpecies::FISH,
			KShared::Math::Vec::Vec2{1.25, -2.5},
			"Nemo",
			42,
			Model::MorphologyData{
				KShared::Math::Units::Size{KShared::Math::Units::Width{1.5}, KShared::Math::Units::Height{2.25}},
				KShared::Math::Units::Mass{7.5}},
			Model::VitalData{Model::StatValue{0.75F, 0.0F, 1.0F}, Model::StatValue{0.5F, 0.0F, 1.0F}},
			Model::MetabolismData{Model::StatValue{0.8F, 0.0F, 1.0F}, Model::StatValue{0.2F, 0.0F, 1.0F}},
			Model::BrainData{Model::IntentData{13, Species::Brain::Intents::Types::FIND_FOOD}},
			4.25F};
	}

	TEST(CreatureDetails, ShowsEveryModelFieldForAnIdInTheCurrentWorld) {
		KApp::World world{23};
		ASSERT_TRUE(world.add(make_creature()));

		const auto rows = KApp::Tabs::Creatures::make_creature_details_rows(world.get_creatures(), "42");

		ASSERT_EQ(rows.size(), 15);
		EXPECT_EQ(rows[0], (std::vector<std::string>{"🆔 ID", "42"}));
		EXPECT_EQ(rows[1][1], "MALE");
		EXPECT_EQ(rows[2][1], "FISH");
		EXPECT_EQ(rows[3][1], "(1.25, -2.5)");
		EXPECT_EQ(rows[4][1], "Nemo");
		EXPECT_EQ(rows[5][1], "1.5 m");
		EXPECT_EQ(rows[6][1], "2.25 m");
		EXPECT_EQ(rows[7][1], "7.5 kg");
		EXPECT_EQ(rows[8][1], "0.75 (min 0, max 1)");
		EXPECT_EQ(rows[9][1], "0.5 (min 0, max 1)");
		EXPECT_EQ(rows[10][1], "0.8 (min 0, max 1)");
		EXPECT_EQ(rows[11][1], "0.2 (min 0, max 1)");
		EXPECT_EQ(rows[12][1], "13");
		EXPECT_EQ(rows[13][1], "FIND_FOOD");
		EXPECT_EQ(rows[14][1], "4.25");
	}

	TEST(CreatureDetails, DoesNotReturnModelsThatAreAbsentFromTheCurrentWorld) {
		const std::vector<KApp::Creature> creatures{make_creature()};

		EXPECT_EQ(KApp::Tabs::Creatures::make_creature_details_rows(creatures, "99"),
				  (std::vector<std::vector<std::string>>{{"ID", "Not found in the current world."}}));
	}

	TEST(CreatureDetails, RejectsInvalidIdsWithoutSearching) {
		const std::vector<KApp::Creature> creatures{make_creature()};

		EXPECT_EQ(KApp::Tabs::Creatures::make_creature_details_rows(creatures, "42x"),
				  (std::vector<std::vector<std::string>>{{"⚠ ID", "Enter a valid creature ID."}}));
		EXPECT_EQ(KApp::Tabs::Creatures::make_creature_details_rows(creatures, "1"),
				  (std::vector<std::vector<std::string>>{{"⚠ ID", "Enter a valid creature ID."}}));
	}
} // namespace
