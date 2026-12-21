#include "karkinolution/networking/asio_types.hpp"
#include "karkinolution/networking/frame/base/layout.hpp"
#include "karkinolution/networking/frame/base/parser.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/interpreter.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/system/motor.hpp"
#include "karkinolution/networking/frame/system/parser/parser.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/networking/scope/motor.hpp"
#include "karkinolution/networking/scope/parser.hpp"
#include "karkinolution/networking/server_side/connection/connection.hpp"
#include "karkinolution/networking/server_side/simulation/simulation.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/testing/brokers/connection.hpp"
#include "karkinolution/testing/fixtures/networking.hpp"
#include "karkinolution/testing/helpers/world.hpp"
#include "karkinolution/world/preset.hpp"
#include "karkinolution/world/world.hpp"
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
	using Karkinolution::World::WorldId;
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

	std::vector<std::byte> make_config_frame(Karkinolution::Networking::Frames::Base::RequestId id,
											 std::optional<WorldId>                             world_id) {
		const auto payload =
			Karkinolution::Networking::Frames::System::MessageInterpreters::Request::SRI::make_config(world_id);
		return Karkinolution::Networking::Scope::Motor::make_system_frame(
			Karkinolution::Networking::Frames::System::Motor::make_raw_system_call(
				Karkinolution::Networking::Frames::System::SystemCallSubTypes::CONFIG,
				id,
				payload));
	}
} // namespace

// OS TESTES FORAM DESCARTADOS DE SEREM FEITOS POR ENQUANTO PORQUE A ORDEM DE EVENTOS TEREM PRIORIDADE MÁXIMA NO
// ENVIO, IMPOSSIBILITA QUE O REQUEST DE DESCONECTAR E SE CONECTAR, CHEGUE ANTES DELES SEREM PROCESSADOS E ENVIADOS,
// FAZENDO UM TESTE DO CLEAR IMPOSSÍVEL. SERIA BOM SE ESSA DECISÃO DE PRIORIDADE FOSSE REVISADA, PARA O TESTE PODER
// EXISTIR. PORÉM, FOI FEITO UMA MODIFICAÇÃO TEMPORÁRIA LOCAL, E GARANTIMOS QUE O TESTE PASSA, ENTÃO MESMO QUE ELE
// NÃO POSSA EXISTIR NO REPOSITÓRIO, ELE FOI VALIDADO, FAZENDO UMA MUTAÇÃO LOCAL.
#if 0
TEST(Connection, clears_pending_events_when_disconnecting_and_reconnecting_to_same_world) {
	WorldStorage storage;
	auto         world_a    = Karkinolution::Testing::World::make_small_world();
	const auto   world_a_id = world_a.get_id();
	ASSERT_TRUE(storage.add(std::move(world_a)));

	Simulation     simulation{storage};
	IoContext      server_io;
	ServerIoRunner io_runner{server_io};
	Acceptor       acceptor{server_io, EndPoint(asio::ip::address_v4::loopback(), 0)};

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
	ASSERT_EQ(read_scoped_frame(client).scope, Scope::SERVER);

	client.send_bytes(make_config_frame(2, world_a_id));
	const auto connect_response = read_scoped_frame(client);
	ASSERT_EQ(connect_response.scope, Scope::SERVER);

	// Stop io_context so drained events remain pending in the connection without being sent yet.
	io_runner.stop();

	//
	// This world will be created so we can preserve the entry creation process. We cannot add events
	// directly to the connection's world because the callback will automatically schedule posts,
	// which will be prioritized by send_next.
	Karkinolution::World::World temporary_world = Karkinolution::Testing::World::make_small_world();
	temporary_world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(1));
	temporary_world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(2));


	// Add both events to the pending events without invoking the callback.
	ConnectionAccess::get_pending_events(*connection).push_back(temporary_world.pop_event().value());
	ConnectionAccess::get_pending_events(*connection).push_back(temporary_world.pop_event().value());

	ASSERT_EQ(ConnectionAccess::get_pending_events(*connection).size(), 2U);

	// Disconnect from world A and reconnect to the same world A before sending those pending events.
	auto       disconnect_and_reconnect_raw_bytes = make_config_frame(3, std::nullopt);
	const auto reconnect_raw_bytes                = make_config_frame(4, world_a_id);
	disconnect_and_reconnect_raw_bytes.insert(disconnect_and_reconnect_raw_bytes.end(),
											  reconnect_raw_bytes.begin(),
											  reconnect_raw_bytes.end());
	client.send_bytes(disconnect_and_reconnect_raw_bytes);

	io_runner.start();

	const auto first_config_response = read_scoped_frame(client);

	const auto second_config_response = read_scoped_frame(client);

	io_runner.stop();
	EXPECT_TRUE(ConnectionAccess::get_pending_events(*connection).empty());
}

TEST(Connection, clears_pending_events_when_disconnecting_and_connecting_to_another_world) {
	WorldStorage storage;
	auto         world_a    = Karkinolution::Testing::World::make_small_world();
	const auto   world_a_id = world_a.get_id();
	auto         world_b    = Karkinolution::Testing::World::make_small_world();
	const auto   world_b_id = world_b.get_id();
	ASSERT_TRUE(storage.add(std::move(world_a)));
	ASSERT_TRUE(storage.add(std::move(world_b)));

	Simulation     simulation{storage};
	IoContext      server_io;
	ServerIoRunner io_runner{server_io};
	Acceptor       acceptor{server_io, EndPoint(asio::ip::address_v4::loopback(), 0)};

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
	ASSERT_EQ(read_scoped_frame(client).scope, Scope::SERVER);

	client.send_bytes(make_config_frame(2, world_a_id));
	const auto connect_response = read_scoped_frame(client);
	ASSERT_EQ(connect_response.scope, Scope::SERVER);

	// Stop io_context so drained events remain pending in the connection without being sent yet.
	io_runner.stop();

	auto &attached_world = ConnectionAccess::get_world(*connection);
	attached_world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(10));
	attached_world.push_death_event(Karkinolution::Organisms::Entities::create_creature_id(20));
	ConnectionAccess::drain_world_events(*connection);
	ASSERT_EQ(ConnectionAccess::get_pending_events(*connection).size(), 2U);

	// Disconnect from world A and connect to world B before sending those pending events.
	auto       disconnect_and_switch = make_config_frame(3, std::nullopt);
	const auto connect_b             = make_config_frame(4, world_b_id);
	disconnect_and_switch.insert(disconnect_and_switch.end(), connect_b.begin(), connect_b.end());
	client.send_bytes(disconnect_and_switch);

	io_runner.start();

	const auto first_config_response = read_scoped_frame(client);
	ASSERT_EQ(first_config_response.scope, Scope::SERVER);
	const auto first_output =
		Karkinolution::Networking::Frames::System::Parser::parse_system_output_frame(first_config_response.frame);
	EXPECT_EQ(first_output.get_call_id(), 3U);

	const auto second_config_response = read_scoped_frame(client);
	ASSERT_EQ(second_config_response.scope, Scope::SERVER);
	const auto second_output =
		Karkinolution::Networking::Frames::System::Parser::parse_system_output_frame(second_config_response.frame);
	EXPECT_EQ(second_output.get_call_id(), 4U);

	io_runner.stop();
	EXPECT_TRUE(ConnectionAccess::get_pending_events(*connection).empty());
}
#endif
