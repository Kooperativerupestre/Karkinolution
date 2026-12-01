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
