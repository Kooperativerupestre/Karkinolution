#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/frame/frame_accumulator.hpp"
#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/frame/world/motor.hpp"
#include "karkinolution/networking/scope/motor.hpp"
#include "karkinolution/testing/helpers/frame.hpp"

#include <array>
#include <chrono>
#include <cstddef>
#include <gtest/gtest.h>
#include <karkinolution/testing/fixtures/networking.hpp>
#include <span>
#include <thread>
#include <vector>

using Karkinolution::Networking::ClientSide::ClientError;
using Karkinolution::Testing::Networking::ClientTest;

TEST_F(ClientTest, MalformedReceivedBytesReleaseOperationAndFailPendingRequest) {
	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	server.connect_client(client);

	const auto request_id =
		client.send_without_waiting_world_scope(Karkinolution::Testing::Frame::make_see_creature_request_data(45));
	const std::array invalid_scope{std::byte{0xff}};
	server.send_bytes(invalid_scope);

	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
	bool       failed   = false;
	while (std::chrono::steady_clock::now() < deadline) {
		try {
			(void)client.pop_response_world_scope(request_id);
		} catch (const ClientError &) {
			failed = true;
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}

	EXPECT_TRUE(failed);
	client.stop_new_async_operations();
	client.wait_until_zero_async_operations();
	EXPECT_EQ(client.get_current_async_operations_running(), 0);
}

TEST_F(ClientTest, ResponseBufferOverflowDisconnectsClientAndFailsPendingRequest) {
	namespace Networking = Karkinolution::Networking;

	constexpr auto        WORLD_SCOPE  = Networking::Scope::Scope::WORLD;
	constexpr std::size_t BUFFER_LIMIT = Networking::Frames::FrameAccumulator<WORLD_SCOPE>::MAX_BYTES;

	KarkinolutionClient client{
		io,
		Karkinolution::Networking::ClientSide::Client::Config{.host = "127.0.0.1", .port = server.port()}};
	server.connect_client(client);

	const auto request_id =
		client.send_without_waiting_world_scope(Karkinolution::Testing::Frame::make_see_creature_request_data(45));

	// A valid response whose declared size is larger than the whole buffer, so it can never complete
	// and the accumulator is forced to hold more bytes than it allows.
	const std::vector<std::byte> payload(BUFFER_LIMIT, std::byte{0});
	const auto                   frame = Networking::Scope::Motor::make_world_frame(
        Networking::Frames::World::Motor::make_raw_response(Networking::Frames::World::ResponseCardinality::ONE,
                                                            Networking::Frames::World::ResponseSubTypes::CREATURE,
                                                            request_id,
                                                            payload));

	// The first byte is the scope byte, which is not stored in the accumulator.
	const std::span<const std::byte> all_bytes{frame};
	ASSERT_GT(all_bytes.size(), 1 + BUFFER_LIMIT);

	// Fill the buffer exactly up to its limit: this must still be accepted.
	server.send_bytes(all_bytes.first(1 + BUFFER_LIMIT));
	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	EXPECT_TRUE(client.is_connected());
	EXPECT_NO_THROW((void)client.pop_response_world_scope(request_id));

	// One more byte exceeds the limit and the client must report the failure.
	server.send_bytes(all_bytes.subspan(1 + BUFFER_LIMIT, 1));

	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
	bool       failed   = false;
	while (std::chrono::steady_clock::now() < deadline) {
		try {
			(void)client.pop_response_world_scope(request_id);
		} catch (const ClientError &) {
			failed = true;
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}

	EXPECT_TRUE(failed);
	EXPECT_FALSE(client.is_connected());
	client.stop_new_async_operations();
	client.wait_until_zero_async_operations();
	EXPECT_EQ(client.get_current_async_operations_running(), 0);
}
