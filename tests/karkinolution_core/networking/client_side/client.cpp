#include "karkinolution/testing/brokers/client.hpp"

#include "karkinolution/networking/client_side/client/alias.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/scope/motor.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/testing/helpers/frame.hpp"
#include "karkinolution/world/events/event.hpp"
#include "shared/binary/byte_utils.hpp"
#include "shared/binary/serializer.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <gtest/gtest.h>
#include <karkinolution/testing/fixtures/networking.hpp>
#include <thread>
#include <vector>

namespace {
	std::vector<std::byte> make_death_event_frame(int                           tick_that_happened,
												  KShared::Core::Id::BaseIdType entity_id,
												  std::size_t                   creation_number = 0) {
		namespace WorldFrames = Karkinolution::Networking::Frames::World;
		namespace WorldParser = Karkinolution::Networking::Frames::World::Parser;

		const Karkinolution::World::Events::DeathEvent::Death death_event(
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

using Karkinolution::Networking::ClientSide::ClientError;
using Karkinolution::Testing::Networking::ClientTest;

TEST_F(ClientTest, ConnectSendsHandshakeAsItsFirstSystemCall) {
	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	server.connect_client(client);

	EXPECT_TRUE(server.first_request_was_handshake());
	EXPECT_EQ(client.get_connection_id(), 17);
	client.stop_new_async_operations();
	client.wait_until_zero_async_operations();
}

TEST_F(ClientTest, RepeatedHandshakeKeepsTheOriginalConnectionId) {
	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	server.connect_client(client);

	std::thread same_id_response([this] {
		server.respond_to_handshake(17);
	});
	EXPECT_NO_THROW((void)client.handshake_and_await());
	same_id_response.join();
	EXPECT_EQ(client.get_connection_id(), 17);

	std::thread different_id_response([this] {
		server.respond_to_handshake(18);
	});
	EXPECT_THROW((void)client.handshake_and_await(), ClientError);
	different_id_response.join();
	EXPECT_EQ(client.get_connection_id(), 17);

	client.stop_new_async_operations();
	client.wait_until_zero_async_operations();
}

TEST_F(ClientTest, PendingRequestFailsWhenServerDrops) {
	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	server.connect_client(client);

	const auto id =
		client.send_without_waiting_world_scope(Karkinolution::Testing::Frame::make_see_creature_request_data(45));
	server.drop_conection();
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
	bool       failed   = false;
	while (std::chrono::steady_clock::now() < deadline) {
		try {
			const auto output = client.pop_response_world_scope(id);
		} catch (const ClientError &error) {
			failed = true;
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	EXPECT_TRUE(failed);
}

TEST_F(ClientTest, take_event_receiver_returns_receiver_once_and_throws_on_second_call) {
	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};

	EXPECT_TRUE(client.has_event_receiver());
	(void)client.take_event_receiver();
	EXPECT_FALSE(client.has_event_receiver());
	EXPECT_THROW((void)client.take_event_receiver(), ClientError);
}

TEST(SendingState, reset_clears_prepared_and_finished_state) {
	Karkinolution::Networking::ClientSide::SendingState state;
	ASSERT_TRUE(state.prepare_sending_state(Karkinolution::Networking::Scope::Scope::WORLD));
	ASSERT_TRUE(state.enqueue_raw_bytes(std::array{std::byte{0x01}, std::byte{0x02}}));
	ASSERT_TRUE(state.mark_as_finished());
	ASSERT_TRUE(state.is_sending());
	ASSERT_TRUE(state.is_prepared());
	ASSERT_EQ(state.has_finished(), true);
	ASSERT_EQ(state.take_buffer().size(), 2U);

	state.reset();

	EXPECT_FALSE(state.is_sending());
	EXPECT_FALSE(state.is_prepared());
	EXPECT_FALSE(state.has_finished().has_value());
	EXPECT_EQ(state.take_buffer().size(), 0U);
	EXPECT_TRUE(state.prepare_sending_state(Karkinolution::Networking::Scope::Scope::SERVER));
}

TEST_F(ClientTest, client_reset_clears_transport_and_session_state_while_preserving_event_channel) {
	using Karkinolution::Testing::Brokers::Networking::ClientAccess;

	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	auto receiver = client.take_event_receiver();

	auto &sending = ClientAccess::sending_state(client);
	ASSERT_TRUE(sending.prepare_sending_state(Karkinolution::Networking::Scope::Scope::WORLD));
	ASSERT_TRUE(sending.enqueue_raw_bytes(std::array{std::byte{0xAA}}));

	auto &manager = ClientAccess::session(client);
	manager.register_world_request(7);
	manager.enqueue_world_request(std::array{std::byte{0x01}, std::byte{0x02}});
	manager.receive(
		std::array{static_cast<std::byte>(Karkinolution::Networking::Scope::Scope::WORLD), std::byte{0x05}});
	ClientAccess::connection_id(client) = 42;

	ClientAccess::reset(client);

	EXPECT_FALSE(sending.is_sending());
	EXPECT_FALSE(sending.is_prepared());
	EXPECT_FALSE(client.get_connection_id().has_value());
	EXPECT_TRUE(ClientAccess::receiving_frame_state(manager).is_reseted());

	auto &sessions      = ClientAccess::simulation_sessions(manager);
	auto &world_session = ClientAccess::world_session(sessions);
	EXPECT_TRUE(ClientAccess::incoming_responses_empty(world_session));
	EXPECT_TRUE(ClientAccess::request_queue_empty(world_session));
	EXPECT_TRUE(ClientAccess::has_pending_request(world_session, 7));

	EXPECT_THROW((void)client.pop_response_world_scope(7), ClientError);

	const auto scoped_event =
		Karkinolution::Networking::Scope::Motor::make_world_frame(make_death_event_frame(11, 222, 4));
	manager.receive(scoped_event);
	const auto event = receiver.try_pop();
	ASSERT_TRUE(event.has_value());
	EXPECT_EQ(event->creation_number(), 4);
}

TEST_F(ClientTest, client_disconnect_resets_all_internal_structures_and_keeps_event_channel_valid) {
	using Karkinolution::Testing::Brokers::Networking::ClientAccess;

	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	auto receiver = client.take_event_receiver();
	server.connect_client(client);

	const auto request_id =
		client.send_without_waiting_world_scope(Karkinolution::Testing::Frame::make_see_creature_request_data(45));

	client.disconnect();
	client.stop_new_async_operations();
	client.wait_until_zero_async_operations();

	EXPECT_FALSE(client.is_connected());
	EXPECT_FALSE(client.get_connection_id().has_value());
	EXPECT_FALSE(ClientAccess::sending_state(client).is_sending());

	auto &manager  = ClientAccess::session(client);
	auto &sessions = ClientAccess::simulation_sessions(manager);
	EXPECT_TRUE(ClientAccess::receiving_frame_state(manager).is_reseted());
	EXPECT_TRUE(ClientAccess::incoming_responses_empty(ClientAccess::world_session(sessions)));
	EXPECT_TRUE(ClientAccess::request_queue_empty(ClientAccess::world_session(sessions)));
	EXPECT_TRUE(ClientAccess::incoming_responses_empty(ClientAccess::system_session(sessions)));
	EXPECT_TRUE(ClientAccess::request_queue_empty(ClientAccess::system_session(sessions)));
	EXPECT_TRUE(ClientAccess::has_pending_request(ClientAccess::world_session(sessions), request_id));

	EXPECT_THROW((void)client.pop_response_world_scope(request_id), ClientError);

	const auto scoped_event =
		Karkinolution::Networking::Scope::Motor::make_world_frame(make_death_event_frame(33, 999, 7));
	manager.receive(scoped_event);
	const auto event = receiver.try_pop();
	ASSERT_TRUE(event.has_value());
	EXPECT_EQ(event->creation_number(), 7);
}
