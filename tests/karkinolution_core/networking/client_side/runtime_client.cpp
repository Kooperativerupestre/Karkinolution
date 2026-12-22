#include "karkinolution/networking/client_side/client/alias.hpp"
#include "karkinolution/networking/client_side/error.hpp"

#include <chrono>
#include <gtest/gtest.h>
#include <karkinolution/testing/fixtures/networking.hpp>
#include <thread>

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
	EXPECT_THROW((void)client.has_event_receiver(), Karkinolution::Networking::ClientSide::ClientError);
	EXPECT_THROW((void)client.take_world_receiver(), Karkinolution::Networking::ClientSide::ClientError);
}
