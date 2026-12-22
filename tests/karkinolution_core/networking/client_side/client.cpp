#include "karkinolution/networking/client_side/client/alias.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/testing/helpers/frame.hpp"

#include <chrono>
#include <gtest/gtest.h>
#include <karkinolution/testing/fixtures/networking.hpp>
#include <thread>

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
