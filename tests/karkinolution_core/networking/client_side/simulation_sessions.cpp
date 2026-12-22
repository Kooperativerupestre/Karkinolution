#include "karkinolution/networking/client_side/client/protocol_session.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/testing/brokers/client.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/networking/scope/motor.hpp"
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
	auto [sender, receiver] = Protocol::make_event_channel();
	Protocol::SimulationSessions     sessions(std::move(sender));
	const auto                       raw_frame = make_death_event_frame(42, 777, 5);
	const std::span<const std::byte> bytes{raw_frame};

	const std::size_t split = bytes.size() / 2;
	sessions.receive<Scope::Scope::WORLD>(bytes.first(split));
	EXPECT_FALSE(receiver.try_pop().has_value());

	sessions.receive<Scope::Scope::WORLD>(bytes.subspan(split));
	const auto event = receiver.try_pop();
	ASSERT_TRUE(event.has_value());
	EXPECT_TRUE(event->kind_is(ClientEvents::Kind::DEATH));
	EXPECT_EQ(event->creation_number(), 5);

	const auto &death = std::get<ClientEvents::DeathEvent::Death>(event->value());
	EXPECT_EQ(death.tick_that_happened, 42);
	EXPECT_EQ(death.id, 777);
	EXPECT_FALSE(receiver.try_pop().has_value());
}

TEST(SimulationSessions, events_queue_preserves_fifo_order) {
	auto [sender, receiver] = Protocol::make_event_channel();
	Protocol::SimulationSessions sessions(std::move(sender));

	std::vector<std::byte> batch;
	KShared::Binary::Utils::append_bytes(batch, make_death_event_frame(10, 101));
	KShared::Binary::Utils::append_bytes(batch, make_death_event_frame(20, 202));
	KShared::Binary::Utils::append_bytes(batch, make_death_event_frame(30, 303));

	sessions.receive<Scope::Scope::WORLD>(batch);

	const auto first = receiver.try_pop();
	ASSERT_TRUE(first.has_value());
	const auto &first_death = std::get<ClientEvents::DeathEvent::Death>(first->value());
	EXPECT_EQ(first_death.tick_that_happened, 10);
	EXPECT_EQ(first_death.id, 101);

	const auto second = receiver.try_pop();
	ASSERT_TRUE(second.has_value());
	const auto &second_death = std::get<ClientEvents::DeathEvent::Death>(second->value());
	EXPECT_EQ(second_death.tick_that_happened, 20);
	EXPECT_EQ(second_death.id, 202);

	const auto third = receiver.try_pop();
	ASSERT_TRUE(third.has_value());
	const auto &third_death = std::get<ClientEvents::DeathEvent::Death>(third->value());
	EXPECT_EQ(third_death.tick_that_happened, 30);
	EXPECT_EQ(third_death.id, 303);

	EXPECT_FALSE(receiver.try_pop().has_value());
}

TEST(SimulationSessions, pushing_beyond_events_queue_limit_throws_client_error) {
	auto [sender, receiver] = Protocol::make_event_channel();
	Protocol::SimulationSessions sessions(std::move(sender));
	const auto                   raw_frame = make_death_event_frame(1, 1);

	for (std::size_t i = 0; i <= Protocol::EventSender::MAX_SIZE; ++i) {
		ASSERT_NO_THROW(sessions.receive<Scope::Scope::WORLD>(raw_frame));
	}

	EXPECT_THROW(sessions.receive<Scope::Scope::WORLD>(raw_frame), Karkinolution::Networking::ClientSide::ClientError);
}

TEST(SessionManager, initializes_with_event_receiver_and_delivers_world_events) {
	Protocol::SessionManager manager;
	EXPECT_TRUE(manager.has_event_receiver());

	auto receiver = manager.take_event_receiver();
	EXPECT_FALSE(manager.has_event_receiver());

	const auto scoped_event = Scope::Motor::make_world_frame(make_death_event_frame(99, 123, 3));
	manager.receive(scoped_event);

	const auto event = receiver.try_pop();
	ASSERT_TRUE(event.has_value());
	EXPECT_EQ(event->creation_number(), 3);
	const auto &death = std::get<ClientEvents::DeathEvent::Death>(event->value());
	EXPECT_EQ(death.tick_that_happened, 99);
	EXPECT_EQ(death.id, 123);
}

TEST(SessionManager, take_event_receiver_throws_on_second_call) {
	Protocol::SessionManager manager;
	EXPECT_TRUE(manager.has_event_receiver());

	(void)manager.take_event_receiver();
	EXPECT_FALSE(manager.has_event_receiver());
	EXPECT_THROW((void)manager.take_event_receiver(), Karkinolution::Networking::ClientSide::ClientError);
}

TEST(AbstractSession, reset_fails_pending_requests_without_clearing_them_and_clears_buffers) {
	using Karkinolution::Testing::Brokers::Networking::ClientAccess;

	Protocol::WorldSession session;
	session.register_request(1);
	session.register_request(2);
	session.enqueue_request(std::array{std::byte{0x01}, std::byte{0x02}});
	session.receive(std::array{std::byte{0x10}, std::byte{0x00}});

	ASSERT_FALSE(ClientAccess::incoming_responses_empty(session));
	ASSERT_FALSE(ClientAccess::request_queue_empty(session));
	ASSERT_TRUE(ClientAccess::has_pending_request(session, 1));
	ASSERT_TRUE(ClientAccess::has_pending_request(session, 2));

	session.reset();

	EXPECT_TRUE(ClientAccess::incoming_responses_empty(session));
	EXPECT_TRUE(ClientAccess::request_queue_empty(session));
	EXPECT_TRUE(ClientAccess::has_pending_request(session, 1));
	EXPECT_TRUE(ClientAccess::has_pending_request(session, 2));

	const auto first_result = session.pop_response(1);
	ASSERT_FALSE(first_result.has_value());
	EXPECT_EQ(first_result.error(), Protocol::RequestFailure::DISCONNECTION);

	const auto second_result = session.pop_response(2);
	ASSERT_FALSE(second_result.has_value());
	EXPECT_EQ(second_result.error(), Protocol::RequestFailure::DISCONNECTION);
}

TEST(SimulationSessions, reset_clears_both_sessions_and_preserves_event_channel) {
	using Karkinolution::Testing::Brokers::Networking::ClientAccess;

	auto [sender, receiver] = Protocol::make_event_channel();
	Protocol::SimulationSessions sessions(std::move(sender));

	sessions.register_world_request(10);
	sessions.register_system_request(20);
	sessions.enqueue_world_request(std::array{std::byte{0x01}});
	sessions.enqueue_system_request(std::array{std::byte{0x02}});

	const auto partial_event = make_death_event_frame(12, 34);
	sessions.receive<Scope::Scope::WORLD>(std::span{partial_event}.first(3));
	sessions.receive<Scope::Scope::SERVER>(std::array{std::byte{0x01}, std::byte{0x02}});

	sessions.reset();

	const auto &world_session  = ClientAccess::world_session(sessions);
	const auto &system_session = ClientAccess::system_session(sessions);
	EXPECT_TRUE(ClientAccess::incoming_responses_empty(world_session));
	EXPECT_TRUE(ClientAccess::request_queue_empty(world_session));
	EXPECT_TRUE(ClientAccess::has_pending_request(world_session, 10));

	EXPECT_TRUE(ClientAccess::incoming_responses_empty(system_session));
	EXPECT_TRUE(ClientAccess::request_queue_empty(system_session));
	EXPECT_TRUE(ClientAccess::has_pending_request(system_session, 20));

	const auto world_res = sessions.pop_world_response(10);
	ASSERT_FALSE(world_res.has_value());
	EXPECT_EQ(world_res.error(), Protocol::RequestFailure::DISCONNECTION);

	const auto system_res = sessions.pop_system_response(20);
	ASSERT_FALSE(system_res.has_value());
	EXPECT_EQ(system_res.error(), Protocol::RequestFailure::DISCONNECTION);

	sessions.receive<Scope::Scope::WORLD>(make_death_event_frame(77, 888, 9));
	const auto event = receiver.try_pop();
	ASSERT_TRUE(event.has_value());
	const auto &death = std::get<ClientEvents::DeathEvent::Death>(event->value());
	EXPECT_EQ(death.tick_that_happened, 77);
	EXPECT_EQ(death.id, 888);
}

TEST(SessionManager, reset_clears_frame_scope_state_and_sessions_while_preserving_event_channel) {
	using Karkinolution::Testing::Brokers::Networking::ClientAccess;

	Protocol::SessionManager manager;
	auto                     receiver = manager.take_event_receiver();

	manager.register_world_request(1);
	manager.register_system_request(2);
	manager.enqueue_world_request(std::array{std::byte{0x01}});
	manager.enqueue_system_request(std::array{std::byte{0x02}});

	const auto partial_scoped_event = Scope::Motor::make_world_frame(make_death_event_frame(15, 25));
	manager.receive(std::span{partial_scoped_event}.first(3));
	ASSERT_FALSE(ClientAccess::receiving_frame_state(manager).is_reseted());

	manager.reset();

	EXPECT_TRUE(ClientAccess::receiving_frame_state(manager).is_reseted());
	auto &sessions = ClientAccess::simulation_sessions(manager);
	EXPECT_TRUE(ClientAccess::incoming_responses_empty(ClientAccess::world_session(sessions)));
	EXPECT_TRUE(ClientAccess::request_queue_empty(ClientAccess::world_session(sessions)));
	EXPECT_TRUE(ClientAccess::has_pending_request(ClientAccess::world_session(sessions), 1));
	EXPECT_TRUE(ClientAccess::incoming_responses_empty(ClientAccess::system_session(sessions)));
	EXPECT_TRUE(ClientAccess::request_queue_empty(ClientAccess::system_session(sessions)));
	EXPECT_TRUE(ClientAccess::has_pending_request(ClientAccess::system_session(sessions), 2));

	const auto world_res = manager.pop_world_response(1);
	ASSERT_FALSE(world_res.has_value());
	EXPECT_EQ(world_res.error(), Protocol::RequestFailure::DISCONNECTION);

	const auto system_res = manager.pop_system_response(2);
	ASSERT_FALSE(system_res.has_value());
	EXPECT_EQ(system_res.error(), Protocol::RequestFailure::DISCONNECTION);

	manager.receive(Scope::Motor::make_world_frame(make_death_event_frame(55, 444, 2)));
	const auto event = receiver.try_pop();
	ASSERT_TRUE(event.has_value());
	EXPECT_EQ(event->creation_number(), 2);
	const auto &death = std::get<ClientEvents::DeathEvent::Death>(event->value());
	EXPECT_EQ(death.tick_that_happened, 55);
	EXPECT_EQ(death.id, 444);
}
