#include "karkinolution/networking/client_side/client/protocol_session.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/world/events/event.hpp"
#include "shared/binary/byte_utils.hpp"
#include "shared/binary/serializer.hpp"
#include "shared/core/error.hpp"
#include "shared/core/id.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <span>
#include <variant>
#include <vector>

namespace {
	namespace ClientEvents = Karkinolution::Networking::Frames::World::Interpreters::Models::Events;
	namespace Protocol     = Karkinolution::Networking::ClientSide::Protocol;
	namespace Scope        = Karkinolution::Networking::Scope;
	namespace WorldFrames  = Karkinolution::Networking::Frames::World;
	namespace WorldParser  = Karkinolution::Networking::Frames::World::Parser;
	namespace WorldEvents  = Karkinolution::World::Events;

	std::vector<std::byte> make_death_event_frame(int                           tick_that_happened,
												  KShared::Core::Id::BaseIdType entity_id,
												  std::size_t                   creation_number = 0) {
		const WorldEvents::DeathEvent::Death death_event(
			Karkinolution::Organisms::Entities::create_creature_id(entity_id),
			tick_that_happened);
		const auto payload = EventSRI::serialize(death_event, creation_number);

		const auto declared_size = WorldParser::calculate_declared_size(
			static_cast<std::uint32_t>(payload.size()),
			WorldFrames::BinaryTypes::Event,
			WorldFrames::Detail::SubTypeVariant{WorldFrames::EventSubTypes::DeathEvent});

		std::vector<std::byte> raw_frame;
		KShared::Binary::Utils::append_bytes(raw_frame,
											 KShared::Binary::Serializer::Core::convert_4_bytes(declared_size));
		raw_frame.push_back(static_cast<std::byte>(WorldFrames::BinaryTypes::Event));
		raw_frame.push_back(static_cast<std::byte>(WorldFrames::EventSubTypes::DeathEvent));
		KShared::Binary::Utils::append_bytes(raw_frame, payload);
		return raw_frame;
	}
} // namespace

TEST(SimulationSessions, receiving_complete_event_automatically_enqueues_it) {
	Protocol::SimulationSessions     sessions;
	const auto                       raw_frame = make_death_event_frame(42, 777, 5);
	const std::span<const std::byte> bytes{raw_frame};

	const std::size_t split = bytes.size() / 2;
	sessions.receive<Scope::Scope::WORLD>(bytes.first(split));
	EXPECT_FALSE(sessions.pop_event().has_value());

	sessions.receive<Scope::Scope::WORLD>(bytes.subspan(split));
	const auto event = sessions.pop_event();
	ASSERT_TRUE(event.has_value());
	EXPECT_TRUE(event->kind_is(ClientEvents::Kind::DEATH));
	EXPECT_EQ(event->creation_number(), 5);

	const auto &death = std::get<ClientEvents::DeathEvent::Death>(event->value());
	EXPECT_EQ(death.tick_that_happened, 42);
	EXPECT_EQ(death.id, 777);
	EXPECT_FALSE(sessions.pop_event().has_value());
}

TEST(SimulationSessions, events_queue_preserves_fifo_order) {
	Protocol::SimulationSessions sessions;

	std::vector<std::byte> batch;
	KShared::Binary::Utils::append_bytes(batch, make_death_event_frame(10, 101));
	KShared::Binary::Utils::append_bytes(batch, make_death_event_frame(20, 202));
	KShared::Binary::Utils::append_bytes(batch, make_death_event_frame(30, 303));

	sessions.receive<Scope::Scope::WORLD>(batch);

	const auto first = sessions.pop_event();
	ASSERT_TRUE(first.has_value());
	const auto &first_death = std::get<ClientEvents::DeathEvent::Death>(first->value());
	EXPECT_EQ(first_death.tick_that_happened, 10);
	EXPECT_EQ(first_death.id, 101);

	const auto second = sessions.pop_event();
	ASSERT_TRUE(second.has_value());
	const auto &second_death = std::get<ClientEvents::DeathEvent::Death>(second->value());
	EXPECT_EQ(second_death.tick_that_happened, 20);
	EXPECT_EQ(second_death.id, 202);

	const auto third = sessions.pop_event();
	ASSERT_TRUE(third.has_value());
	const auto &third_death = std::get<ClientEvents::DeathEvent::Death>(third->value());
	EXPECT_EQ(third_death.tick_that_happened, 30);
	EXPECT_EQ(third_death.id, 303);

	EXPECT_FALSE(sessions.pop_event().has_value());
}

TEST(SimulationSessions, pushing_beyond_events_queue_limit_throws_overflow_error) {
	Protocol::SimulationSessions sessions;
	const auto                   raw_frame = make_death_event_frame(1, 1);

	const std::size_t max_queue_size = sessions.max_events_size();
	for (std::size_t i = 0; i < max_queue_size; ++i) {
		ASSERT_NO_THROW(sessions.receive<Scope::Scope::WORLD>(raw_frame));
	}

	EXPECT_THROW(sessions.receive<Scope::Scope::WORLD>(raw_frame), KShared::Errors::OverflowError);
}
