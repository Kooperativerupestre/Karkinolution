#include "karkinolution/testing/helpers/world.hpp"
#include "karkinolution/world/world.hpp"

#include <gtest/gtest.h>

TEST(WorldEventsCallbackTest, initially_has_no_event_push_callback) {
	auto world = Karkinolution::Testing::World::make_small_world();

	EXPECT_FALSE(world.has_event_push_callback());
}

TEST(WorldEventsCallbackTest, on_event_push_do_sets_callback_only_when_empty_and_invokes_on_push) {
	auto world = Karkinolution::Testing::World::make_small_world();

	int first_calls  = 0;
	int second_calls = 0;

	EXPECT_TRUE(world.on_event_push_do([&] {
		++first_calls;
	}));
	EXPECT_TRUE(world.has_event_push_callback());

	// Setting a second callback while one is already present must do nothing and return false.
	EXPECT_FALSE(world.on_event_push_do([&] {
		++second_calls;
	}));
	EXPECT_TRUE(world.has_event_push_callback());

	world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(42));
	EXPECT_EQ(first_calls, 1);
	EXPECT_EQ(second_calls, 0);
}

TEST(WorldEventsCallbackTest, on_event_push_do_nothing_resets_only_when_callback_is_set) {
	auto world = Karkinolution::Testing::World::make_small_world();

	// Resetting when no callback is set must return false.
	EXPECT_FALSE(world.on_event_push_do_nothing());
	EXPECT_FALSE(world.has_event_push_callback());

	int first_calls  = 0;
	int second_calls = 0;

	EXPECT_TRUE(world.on_event_push_do([&] {
		++first_calls;
	}));
	EXPECT_TRUE(world.has_event_push_callback());

	EXPECT_TRUE(world.on_event_push_do_nothing());
	EXPECT_FALSE(world.has_event_push_callback());
	EXPECT_FALSE(world.on_event_push_do_nothing());

	// Pushing an event after reset must not invoke the previous callback.
	world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(7));
	EXPECT_EQ(first_calls, 0);

	// After resetting, a new callback can be installed.
	EXPECT_TRUE(world.on_event_push_do([&] {
		++second_calls;
	}));
	EXPECT_TRUE(world.has_event_push_callback());

	world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(8));
	EXPECT_EQ(first_calls, 0);
	EXPECT_EQ(second_calls, 1);
}
