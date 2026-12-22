#include "karkinolution/networking/client_side/client/alias.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/scope/motor.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/world/events/event.hpp"
#include "shared/binary/byte_utils.hpp"
#include "shared/binary/serializer.hpp"

#include <chrono>
#include <cstdint>
#include <gtest/gtest.h>
#include <karkinolution/testing/fixtures/networking.hpp>
#include <thread>
#include <variant>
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

using Karkinolution::Testing::Networking::ClientTest;

TEST(RuntimeClientLifecycle, DestructorCleansUpWithoutHanging) {
	KarkinolutionRuntimeClient client{
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = 65534}};
	EXPECT_FALSE(client.is_connected());
}

TEST(RuntimeClientLifecycle, ConnectFailsGracefullyWhenServerIsOffline) {
	KarkinolutionRuntimeClient client{
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = 65534}};
	EXPECT_FALSE(client.connect());
	EXPECT_FALSE(client.is_connected());
	EXPECT_TRUE(client.disconnect());
}

TEST_F(ClientTest, RuntimeClientConnectsAndDisconnectsSafelyWithServer) {
	KarkinolutionRuntimeClient client{
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	EXPECT_FALSE(client.is_connected());
	server.connect_client(client);
	EXPECT_TRUE(client.is_connected());

	EXPECT_TRUE(client.disconnect());
	EXPECT_FALSE(client.is_connected());
}

TEST_F(ClientTest, runtime_client_take_world_receiver_works_once_while_connected_and_rejects_after_disconnect) {
	KarkinolutionRuntimeClient client{
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	server.connect_client(client);
	ASSERT_TRUE(client.is_connected());

	EXPECT_TRUE(client.has_event_receiver());
	(void)client.take_world_receiver();
	EXPECT_FALSE(client.has_event_receiver());
	EXPECT_THROW((void)client.take_world_receiver(), Karkinolution::Networking::ClientSide::ClientError);

	EXPECT_TRUE(client.disconnect());
	EXPECT_FALSE(client.has_event_receiver());
	EXPECT_THROW((void)client.take_world_receiver(), Karkinolution::Networking::ClientSide::ClientError);
}

TEST_F(ClientTest, runtime_client_event_channel_remains_valid_across_disconnect_and_reconnect) {
	KarkinolutionRuntimeClient client{
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	server.connect_client(client);
	ASSERT_TRUE(client.is_connected());

	auto receiver = client.take_world_receiver();

	ASSERT_TRUE(client.disconnect());
	ASSERT_FALSE(client.is_connected());

	server.connect_client(client);
	ASSERT_TRUE(client.is_connected());

	const auto scoped_event =
		Karkinolution::Networking::Scope::Motor::make_world_frame(make_death_event_frame(88, 321, 5));
	server.send_bytes(scoped_event);

	const auto events = receiver.pop_n_for(1, std::chrono::milliseconds(500));
	ASSERT_EQ(events.size(), 1U);
	EXPECT_EQ(events[0].creation_number(), 5);
	const auto &death =
		std::get<Karkinolution::Networking::Frames::World::Interpreters::Models::Events::DeathEvent::Death>(
			events[0].value());
	EXPECT_EQ(death.tick_that_happened, 88);
	EXPECT_EQ(death.id, 321);
}
