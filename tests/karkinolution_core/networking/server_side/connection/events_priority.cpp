#include "karkinolution/networking/asio_types.hpp"
#include "karkinolution/networking/frame/base/layout.hpp"
#include "karkinolution/networking/frame/base/parser.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/system/motor.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/networking/scope/motor.hpp"
#include "karkinolution/networking/scope/parser.hpp"
#include "karkinolution/networking/server_side/connection/connection.hpp"
#include "karkinolution/networking/server_side/simulation/simulation.hpp"
#include "karkinolution/testing/brokers/connection.hpp"
#include "karkinolution/testing/fixtures/networking.hpp"
#include "karkinolution/testing/helpers/frame.hpp"
#include "karkinolution/world/preset.hpp"
#include "karkinolution/world/world_storage.hpp"

#include <array>
#include <asio/executor_work_guard.hpp>
#include <asio/post.hpp>
#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

namespace {
	using Karkinolution::Networking::Acceptor;
	using Karkinolution::Networking::EndPoint;
	using Karkinolution::Networking::IoContext;
	using Karkinolution::Networking::Socket;
	using Karkinolution::Networking::Scope::Scope;
	using Karkinolution::Networking::ServerSide::Connection::Connection;
	using Karkinolution::Networking::ServerSide::Simulation::Simulation;
	using Karkinolution::Testing::Brokers::Networking::ConnectionAccess;
	using Karkinolution::Testing::Networking::RawClient;
	using Karkinolution::World::WorldPreset;
	using Karkinolution::World::WorldStorage;

	struct ServerIoRunner {
			IoContext                                                                &io;
			std::optional<asio::executor_work_guard<asio::io_context::executor_type>> guard;
			std::thread                                                               thread;

			explicit ServerIoRunner(IoContext &io_context)
				: io(io_context) {
				start();
			}

			~ServerIoRunner() {
				stop();
			}

			void start() {
				if (thread.joinable()) {
					return;
				}
				io.restart();
				guard.emplace(io.get_executor());
				thread = std::thread{[this] {
					io.run();
				}};
			}

			void stop() {
				guard.reset();
				io.stop();
				if (thread.joinable()) {
					thread.join();
				}
			}
	};

	struct ScopedFrame {
			Scope                  scope;
			std::vector<std::byte> frame;
	};

	ScopedFrame read_scoped_frame(RawClient &client) {
		std::array<std::byte, 1> scope_byte{};
		client.read_exact(scope_byte);
		const auto scope = Karkinolution::Networking::Scope::Parser::get_type(scope_byte[0]);

		constexpr auto declared_size_bytes = Karkinolution::Networking::Frames::Base::Layout::DeclaredSize::SIZE;
		std::vector<std::byte> frame(declared_size_bytes);
		client.read_exact(frame);

		const auto declared_size = Karkinolution::Networking::Frames::Base::Parser::get_declared_size(frame);
		frame.resize(declared_size_bytes + declared_size);
		client.read_exact(std::span<std::byte>(frame).subspan(declared_size_bytes));

		return {.scope = scope, .frame = std::move(frame)};
	}
} // namespace

TEST(ConnectionEventsPriorityTest, DeliversPendingWorldEventsBeforeRequestResponse) {
	WorldStorage storage;
	Simulation   simulation{storage};

	IoContext server_io;
	// 0 -> Start io_context running.
	ServerIoRunner io_runner{server_io};
	Acceptor       acceptor{server_io, EndPoint(asio::ip::address_v4::loopback(), 0)};

	// 1 -> Create connection, connect raw client, and send create_world with auto_connect.
	RawClient client{acceptor.local_endpoint().port()};
	Socket    server_socket{server_io};
	acceptor.accept(server_socket);

	auto connection = std::make_shared<Connection>(std::move(server_socket),
												   simulation,
												   1,
												   [](Karkinolution::Networking::ConnectionId) {});
	asio::post(server_io, [connection] {
		connection->start();
	});

	client.send_bytes(RawClient::make_handshake_burst(1, 1, 17));
	const auto handshake_response = read_scoped_frame(client);
	ASSERT_EQ(handshake_response.scope, Scope::SERVER);

	const auto create_payload =
		Karkinolution::Networking::Frames::System::MessageInterpreters::Request::SRI::make_create_world(
			WorldPreset{.seed = 123, .size = {16, 16}, .epsilon = 1.0f});
	const auto create_frame = Karkinolution::Networking::Scope::Motor::make_system_frame(
		Karkinolution::Networking::Frames::System::Motor::make_raw_system_call(
			Karkinolution::Networking::Frames::System::SystemCallSubTypes::CREATE_WORLD,
			2,
			create_payload,
			Karkinolution::Networking::Frames::System::Models::Request::CreateWorldExtra{true}));
	client.send_bytes(create_frame);
	const auto create_response = read_scoped_frame(client);
	ASSERT_EQ(create_response.scope, Scope::SERVER);

	// 2 -> Stop io_context.
	io_runner.stop();

	// 3 -> Client sends a world request while io_context is stopped.
	constexpr Karkinolution::Networking::Frames::World::RequestId request_id = 100;
	const auto world_request_frame = Karkinolution::Networking::Scope::Motor::make_world_frame(
		Karkinolution::Testing::Frame::make_see_creature_frame(request_id, 45));
	client.send_bytes(world_request_frame);

	// 4 -> Publish 3 events on the world while io_context is stopped.
	auto &world = ConnectionAccess::get_world(*connection);
	world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(1));
	world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(2));
	world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(3));

	// 5 -> Start io_context running again.
	io_runner.start();

	// 6 -> Guarantee that the 3 events arrive first, followed by the request response.
	for (KShared::Core::Id::BaseIdType expected_creature_id = 1; expected_creature_id <= 3; ++expected_creature_id) {
		const auto frame = read_scoped_frame(client);
		ASSERT_EQ(frame.scope, Scope::WORLD);
		const auto event = Karkinolution::Networking::Frames::World::Parser::parse_event_frame(frame.frame);
		EXPECT_EQ(event.get_sub_type(), Karkinolution::Networking::Frames::World::EventSubTypes::DeathEvent);
		const auto death_event = EventDSI::deserialize_death_event(event.get_payload());
		EXPECT_EQ(death_event.id, expected_creature_id);
	}

	const auto response_frame = read_scoped_frame(client);
	ASSERT_EQ(response_frame.scope, Scope::WORLD);
	const auto response = Karkinolution::Networking::Frames::World::Parser::parse_response_frame(response_frame.frame);
	EXPECT_EQ(response.get_request_id(), request_id);

	connection->close();
	io_runner.stop();
}
