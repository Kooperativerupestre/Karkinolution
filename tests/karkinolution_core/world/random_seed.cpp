#include <gtest/gtest.h>
#include <karkinolution/world/world.hpp>
#include <shared/math/units.hpp>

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
	ASSERT_EQ(first.see_territory().registry().size(), second.see_territory().registry().size());

	for (const auto &[id, piece] : first.see_territory().registry()) {
		const auto found = second.see_territory().registry().find(id);
		ASSERT_NE(found, second.see_territory().registry().end());
		EXPECT_DOUBLE_EQ(piece.position.x, found->second.position.x);
		EXPECT_DOUBLE_EQ(piece.position.y, found->second.position.y);
		EXPECT_DOUBLE_EQ(piece.radius.value, found->second.radius.value);
		EXPECT_EQ(piece.type, found->second.type);
	}
}
