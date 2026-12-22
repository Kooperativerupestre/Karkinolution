#include "app/event_formatter.hpp"

#include "app/world_types.hpp"

#include <gtest/gtest.h>
#include <string>
#include <unordered_map>

namespace {
	namespace DeathEvent = Karkinolution::Networking::Frames::World::Interpreters::Models::Events::DeathEvent;

	TEST(EventFormatter, uses_creature_name_when_present) {
		const KApp::Event event{DeathEvent::Death{.id = 42, .tick_that_happened = 7}, 1};
		const std::unordered_map<KApp::OrganismId, std::string> names{{42, "Nemo"}};

		EXPECT_EQ(KApp::format_event(event, names), "[Tick 7] Death: creature #Nemo");
	}

	TEST(EventFormatter, falls_back_to_creature_id_when_name_is_missing_or_empty) {
		const KApp::Event event{DeathEvent::Death{.id = 99, .tick_that_happened = 12}, 2};
		const std::unordered_map<KApp::OrganismId, std::string> empty_map;
		const std::unordered_map<KApp::OrganismId, std::string> blank_name{{99, ""}};

		EXPECT_EQ(KApp::format_event(event, empty_map), "[Tick 12] Death: creature #99");
		EXPECT_EQ(KApp::format_event(event, blank_name), "[Tick 12] Death: creature #99");
	}
} // namespace
