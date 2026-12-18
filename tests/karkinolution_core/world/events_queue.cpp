#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/world/events/event.hpp"
#include "karkinolution/world/events/queue.hpp"
#include "shared/core/error.hpp"

#include <cassert>
#include <gtest/gtest.h>
#include <optional>
#include <utility>
#include <vector>

using namespace Karkinolution::World;

using Karkinolution::Organisms::Entities::EntityId;
using Karkinolution::Organisms::Entities::EntityTypes;

namespace {
	EntityId make_creature_id() {
		return {.value = 232, .type = EntityTypes::CREATURE};
	}

	Events::Event make_death_event(int tick_that_happened) {
		return Events::Event{Events::DeathEvent::Death{make_creature_id(), tick_that_happened}};
	}
} // namespace

TEST(WorldEventsQueue, it_really_has_fifo_behavior) {
	Events::EventsQueue events;

	int FIRST_EVENT_TICK  = 1;
	int SECOND_EVENT_TICK = 2342;
	int THIRD_EVENT_TICK  = 2343;

	events.push_back(make_death_event(FIRST_EVENT_TICK));

	events.push_back(make_death_event(SECOND_EVENT_TICK));
	events.push_back(make_death_event(THIRD_EVENT_TICK));

	auto first_event = events.pop_front();
	EXPECT_TRUE(first_event);
	EXPECT_EQ(std::get<Events::DeathEvent::Death>(first_event->event.value()).tick_that_happened(), FIRST_EVENT_TICK);

	auto second_event = events.pop_front();
	EXPECT_TRUE(second_event);
	EXPECT_EQ(std::get<Events::DeathEvent::Death>(second_event->event.value()).tick_that_happened(), SECOND_EVENT_TICK);

	auto third_event = events.pop_front();
	EXPECT_TRUE(third_event);
	EXPECT_EQ(std::get<Events::DeathEvent::Death>(third_event->event.value()).tick_that_happened(), THIRD_EVENT_TICK);
}

TEST(WorldEventsQueue, handles_overflow_correctly) {
	Events::EventsQueue events;


	// success = added and didn't cleaned
	// fail = added and cleaned
	constexpr std::size_t EXPECTED_SUCCESFUL_ONES = events.max_size();
	constexpr std::size_t NUMBER_AFTER_MAX        = 3;
	constexpr std::size_t EXPECTED_FAILED_ONES    = NUMBER_AFTER_MAX;

	std::size_t successful_ones = 0;
	std::size_t failed_ones     = 0;
	for (std::size_t i = 0; i < events.max_size() + NUMBER_AFTER_MAX; i++) {
		const auto output = events.push_back(make_death_event(i));

		if (output == Events::QueuePushOutput::ADDED_AND_CLEANED) {
			failed_ones++;
		} else if (output == Events::QueuePushOutput::ADDED) {
			successful_ones++;
		} else {
			std::unreachable();
		}
	}

	EXPECT_EQ(events.size(),
			  events.max_size()); // it should have removed the oldest ones, and the size should be equal to the maximum

	// testing whether all elements now start from a creation_number offset (NUMBER_AFTER_MAX), because if
	// clear_first removes the oldest ones, this should be the behavior

	const std::size_t events_size = events.size();
	for (std::size_t i = 0; i < events_size; i++) {
		EXPECT_EQ(events.pop_front()->creation_number, NUMBER_AFTER_MAX + i);
	}


	EXPECT_EQ(EXPECTED_SUCCESFUL_ONES, successful_ones);
	EXPECT_EQ(EXPECTED_FAILED_ONES, failed_ones);
}

TEST(WorldEventsQueue, refuses_one_regressing_event) {
	Events::EventsQueue events;

	events.push_back(make_death_event(10));
	EXPECT_THROW(events.push_back(make_death_event(4)), KShared::Errors::SimulationError);
}

TEST(WorldEventsQueue, refuses_many_regressing_events) {
	Events::EventsQueue events;

	events.push_back(make_death_event(10));

	// checks whether even with several valid events after the first regressing event, it still rejects

	std::vector<Events::Event> new_events_1;
	new_events_1.push_back(make_death_event(5));
	new_events_1.push_back(make_death_event(11));
	new_events_1.push_back(make_death_event(11));
	new_events_1.push_back(make_death_event(11));

	EXPECT_THROW(events.push_back(new_events_1), KShared::Errors::SimulationError);


	// checks whether even with the first event valid, and all subsequent ones regressing, it still rejects

	std::vector<Events::Event> new_events_2;

	new_events_2.push_back(make_death_event(11));

	new_events_2.push_back(make_death_event(5));
	new_events_2.push_back(make_death_event(5));

	EXPECT_THROW(events.push_back(new_events_2), KShared::Errors::SimulationError);

	// checks whether with all events invalid, it rejects

	std::vector<Events::Event> new_events_3;

	new_events_3.push_back(make_death_event(5));
	new_events_3.push_back(make_death_event(6));
	new_events_3.push_back(make_death_event(7));

	EXPECT_THROW(events.push_back(new_events_3), KShared::Errors::SimulationError);
}

TEST(WorldEventsQueue, emptying_a_queue_with_an_event_of_tick_greater_than_the_event_added_after_gives_error) {
	Events::EventsQueue events;

	events.push_back(make_death_event(10));
	events.pop_front();
	EXPECT_THROW(events.push_back(make_death_event(5)), KShared::Errors::SimulationError);
}

TEST(WorldEventsQueue, add_events_with_same_tick_does_not_throw) {
	Events::EventsQueue events;

	events.push_back(make_death_event(10));
	events.push_back(make_death_event(10));
	events.push_back(make_death_event(10));
}

TEST(WorldEventsQueue, first_add_makes_last_tick_not_nullopt_and_emptying_does_not_make_last_tick_nullopt) {
	Events::EventsQueue events;

	EXPECT_EQ(events.last_tick(), std::nullopt);
	events.push_back(make_death_event(10));
	EXPECT_TRUE(events.last_tick());
	EXPECT_EQ(events.last_tick().value(), 10);
	events.pop_front();
	EXPECT_TRUE(events.last_tick());
	EXPECT_EQ(events.last_tick().value(), 10);
}

TEST(WorldEventsQueue, invalid_add_that_throws_keeps_the_state_intact) {
	{
		Events::EventsQueue events;

		events.push_back(make_death_event(10));
		// it will give throw because of regressive push

		try {
			EXPECT_THROW(events.push_back(make_death_event(5)), KShared::Errors::SimulationError);
		} catch (...) {}


		EXPECT_EQ(events.size(), 1);

		EXPECT_EQ(events.last_tick(), 10);
		auto first_event = events.pop_front();

		EXPECT_EQ(first_event->creation_number, 0);
		EXPECT_EQ(first_event.value().event.tick_that_happened(), 10);
	}

	{
		Events::EventsQueue events;

		events.push_back(make_death_event(10));
		events.push_back(make_death_event(10));

		// it must throw even if the first event is valid but all the after ones are invalid

		try {
			std::vector<Events::Event> new_events;

			new_events.push_back(make_death_event(11)); // valid
			new_events.push_back(make_death_event(10)); // invalid
			new_events.push_back(make_death_event(5));  // invalid
			new_events.push_back(make_death_event(7));  // invalid

			EXPECT_THROW(events.push_back(new_events), KShared::Errors::SimulationError);
		} catch (...) {}

		EXPECT_EQ(events.size(), 2);
		EXPECT_EQ(events.last_tick(), 10);
		auto first_event  = events.pop_front();
		auto second_event = events.pop_front();

		EXPECT_TRUE(first_event);
		EXPECT_TRUE(second_event);

		EXPECT_EQ(first_event->creation_number, 0);
		EXPECT_EQ(second_event->creation_number, 1);

		EXPECT_EQ(first_event->event.tick_that_happened(), 10);
		EXPECT_EQ(second_event->event.tick_that_happened(), 10);

		events.push_back(make_death_event(15));
		auto third_event = events.pop_front();

		EXPECT_TRUE(third_event);
		EXPECT_EQ(third_event->creation_number, 2);
	}

	// it must throw even if all the elements is valid, less the last
	{
		Events::EventsQueue events;

		events.push_back(make_death_event(1));
		try {
			std::vector<Events::Event> new_events;

			new_events.push_back(make_death_event(2)); // valid
			new_events.push_back(make_death_event(2)); // valid
			new_events.push_back(make_death_event(3)); // valid
			new_events.push_back(make_death_event(4)); // valid
			new_events.push_back(make_death_event(1)); // invalid
			EXPECT_THROW(events.push_back(new_events), KShared::Errors::SimulationError);
		} catch (...) {}


		EXPECT_EQ(events.size(), 1);

		EXPECT_EQ(events.last_tick(), 1);
		auto first_event = events.pop_front();

		EXPECT_EQ(first_event->creation_number, 0);
		EXPECT_EQ(first_event.value().event.tick_that_happened(), 1);

		// Ensuring that the creation number is equal 1

		events.push_back(make_death_event(2));
		auto second_event = events.pop_front();
		EXPECT_TRUE(second_event);
		EXPECT_EQ(second_event->creation_number, 1);
	}
}
