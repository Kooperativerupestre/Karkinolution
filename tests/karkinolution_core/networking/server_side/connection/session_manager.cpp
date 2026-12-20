#include "karkinolution/networking/frame/system/interpreter.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/system/motor.hpp"
#include "karkinolution/networking/scope/motor.hpp"
#include "karkinolution/networking/server_side/connection/protocol_sessions/protocol_session.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"
#include "karkinolution/networking/server_side/simulation/simulation.hpp"
#include "karkinolution/testing/fixtures/networking.hpp"
#include "karkinolution/testing/helpers/frame.hpp"
#include "karkinolution/testing/helpers/world.hpp"
#include "karkinolution/world/world_storage.hpp"

#include <gtest/gtest.h>
#include <optional>
#include <shared/ownership/unique_gift.hpp>
#include <variant>

namespace {
	using ::ResponseFrame;
	using Karkinolution::Networking::Frames::System::SystemCallSubTypes;
	using Karkinolution::Networking::Frames::System::SystemOutputSubTypes;
	using Karkinolution::Networking::Frames::System::MessageInterpreters::Request::SRI::make_handshake;
	using Karkinolution::Networking::Frames::System::Motor::make_raw_system_call;
	using Karkinolution::Networking::Scope::Motor::make_system_frame;
	using Karkinolution::Networking::Scope::Motor::make_world_frame;
	using Karkinolution::Networking::ServerSide::Connection::SessionManager;
	using Karkinolution::Networking::ServerSide::Connection::SimulationAdapter::SimulationAdapter;
	using Karkinolution::Networking::ServerSide::Simulation::Simulation;
	using Karkinolution::Testing::Networking::RawClient;
	using Karkinolution::World::WorldStorage;

} // namespace

TEST(SessionManager, RoutesSystemFramesAndWorldFramesWithoutForwardingScope) {
	WorldStorage storage;
	ASSERT_TRUE(storage.add(Karkinolution::Testing::World::make_small_world()));
	const auto        world_id = storage.get_all_world_ids().front();
	Simulation        simulation{storage};
	SimulationAdapter adapter{simulation, 17};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> world_lease;
	SessionManager                                                            manager{adapter, world_lease};

	manager.receive(make_system_frame(make_raw_system_call(SystemCallSubTypes::HANDSHAKE, 1, make_handshake(17))));
	ASSERT_TRUE(manager.has_response());
	const auto handshake_response =
		std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
	EXPECT_EQ(handshake_response.get_call_id(), 1);
	EXPECT_EQ(handshake_response.get_sub_type(), SystemOutputSubTypes::None);

	const auto world_list_call =
		make_system_frame(make_raw_system_call(SystemCallSubTypes::GET_ALL_WORLD_IDS, 2, std::vector<std::byte>{}));
	manager.receive(world_list_call);
	ASSERT_TRUE(manager.has_response());
	const auto world_list_response =
		std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
	EXPECT_EQ(world_list_response.get_call_id(), 2);
	EXPECT_EQ(world_list_response.get_sub_type(), SystemOutputSubTypes::AllWorldIds);

	const auto config_payload =
		Karkinolution::Networking::Frames::System::MessageInterpreters::Request::SRI::make_config(world_id);
	auto       combined_frames = make_system_frame(make_raw_system_call(SystemCallSubTypes::CONFIG, 3, config_payload));
	const auto world_request   = make_world_frame(Karkinolution::Testing::Frame::make_see_creature_frame(4, 45));
	combined_frames.insert(combined_frames.end(), world_request.begin(), world_request.end());
	manager.receive(combined_frames);
	ASSERT_TRUE(manager.has_response());
	const auto config_response =
		std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
	EXPECT_EQ(config_response.get_sub_type(), SystemOutputSubTypes::ConfigOutput);
	EXPECT_TRUE(
		Karkinolution::Networking::Frames::System::Interpreter::DSI::get_config_output(config_response.get_payload())
			.could_connect);

	ASSERT_TRUE(manager.has_response());
	const auto world_response = std::get<ResponseFrame>(manager.pop_response());
	EXPECT_EQ(world_response.get_request_id(), 4);

	const auto reset_payload =
		Karkinolution::Networking::Frames::System::MessageInterpreters::Request::SRI::make_config(std::nullopt);
	manager.receive(make_system_frame(make_raw_system_call(SystemCallSubTypes::CONFIG, 5, reset_payload)));
	ASSERT_TRUE(manager.has_response());
	const auto reset_response =
		std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
	EXPECT_TRUE(
		Karkinolution::Networking::Frames::System::Interpreter::DSI::get_config_output(reset_response.get_payload())
			.could_connect);
	EXPECT_FALSE(world_lease.has_value());

	SimulationAdapter                                                         next_adapter{simulation, 18};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> next_world_lease;
	Karkinolution::Networking::ServerSide::Connection::WorldLeaseInterface    next_lease_interface{next_world_lease};
	EXPECT_TRUE(next_adapter.config(world_id, next_lease_interface).could_connect);
	EXPECT_TRUE(next_world_lease.has_value());
}

TEST(SessionManager, RejectsWorldFramesBeforeWorldAcquisition) {
	WorldStorage storage;
	ASSERT_TRUE(storage.add(Karkinolution::Testing::World::make_small_world()));
	Simulation                                                                simulation{storage};
	SimulationAdapter                                                         adapter{simulation, 17};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> world_lease;
	SessionManager                                                            manager{adapter, world_lease};

	manager.receive(make_system_frame(make_raw_system_call(SystemCallSubTypes::HANDSHAKE, 1, make_handshake(17))));
	ASSERT_TRUE(manager.has_response());
	manager.pop_response();

	EXPECT_THROW(manager.receive(make_world_frame(Karkinolution::Testing::Frame::make_see_creature_frame(1, 45))),
				 std::runtime_error);
}

TEST(SessionManager, RequiresHandshakeBeforeAnyOtherSystemCall) {
	WorldStorage                                                              storage;
	Simulation                                                                simulation{storage};
	SimulationAdapter                                                         adapter{simulation, 17};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> world_lease;
	SessionManager                                                            manager{adapter, world_lease};

	const auto world_list_call =
		make_system_frame(make_raw_system_call(SystemCallSubTypes::GET_ALL_WORLD_IDS, 1, std::vector<std::byte>{}));
	EXPECT_THROW(manager.receive(world_list_call), std::runtime_error);
}

TEST(SessionManager, AcknowledgesRepeatedHandshakeRequests) {
	WorldStorage                                                              storage;
	Simulation                                                                simulation{storage};
	SimulationAdapter                                                         adapter{simulation, 17};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> world_lease;
	SessionManager                                                            manager{adapter, world_lease};

	for (const auto call_id : {1, 2}) {
		manager.receive(
			make_system_frame(make_raw_system_call(SystemCallSubTypes::HANDSHAKE, call_id, make_handshake(17))));
		ASSERT_TRUE(manager.has_response());
		const auto response =
			std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
		EXPECT_EQ(response.get_call_id(), call_id);
		EXPECT_EQ(response.get_sub_type(), SystemOutputSubTypes::None);
	}
}

TEST(SessionManager, RejectsHandshakeFromDifferentClientId) {
	WorldStorage                                                              storage;
	Simulation                                                                simulation{storage};
	SimulationAdapter                                                         adapter{simulation, 17};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> world_lease;
	SessionManager                                                            manager{adapter, world_lease};

	auto       handshakes                 = RawClient::make_handshake_burst(1, 1, 17);
	const auto different_client_handshake = RawClient::make_handshake_burst(1, 2, 18);
	handshakes.insert(handshakes.end(), different_client_handshake.begin(), different_client_handshake.end());

	EXPECT_THROW(manager.receive(handshakes), KShared::Errors::SimulationError);
	ASSERT_TRUE(manager.get_client_id().has_value());
	EXPECT_EQ(manager.get_client_id().value(), 17);
}

TEST(SessionManager, CreateWorldCallReturnsItsResultAndAcquiresTheWorldWhenRequested) {
	WorldStorage                                                              storage;
	Simulation                                                                simulation{storage};
	SimulationAdapter                                                         adapter{simulation, 17};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> world_lease;
	SessionManager                                                            manager{adapter, world_lease};

	manager.receive(make_system_frame(make_raw_system_call(SystemCallSubTypes::HANDSHAKE, 1, make_handshake(17))));
	ASSERT_TRUE(manager.has_response());
	manager.pop_response();

	const auto payload =
		Karkinolution::Networking::Frames::System::MessageInterpreters::Request::SRI::make_create_world(
			Karkinolution::Testing::World::make_small_world_preset());
	const auto extra =
		Karkinolution::Networking::Frames::System::Models::Request::CreateWorldExtra{.auto_connect = true};
	manager.receive(make_system_frame(make_raw_system_call(SystemCallSubTypes::CREATE_WORLD, 2, payload, extra)));

	ASSERT_TRUE(manager.has_response());
	const auto response =
		std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
	EXPECT_EQ(response.get_sub_type(), SystemOutputSubTypes::WorldCreated);
	const auto created_world_id =
		Karkinolution::Networking::Frames::System::MessageInterpreters::DSI::get_world_created(response.get_payload())
			.world_id;
	ASSERT_TRUE(created_world_id.has_value());
	EXPECT_EQ(storage.get_all_world_ids().front(), *created_world_id);

	manager.receive(make_world_frame(Karkinolution::Testing::Frame::make_see_creature_frame(3, 45)));
	ASSERT_TRUE(manager.has_response());
	const auto world_response = std::get<ResponseFrame>(manager.pop_response());
	EXPECT_EQ(world_response.get_request_id(), 3);
}

TEST(SessionManager, RoutesFragmentedScopeAndConcatenatedFrames) {
	WorldStorage                                                              storage;
	Simulation                                                                simulation{storage};
	SimulationAdapter                                                         adapter{simulation, 17};
	std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> world_lease;
	SessionManager                                                            manager{adapter, world_lease};

	auto       frames = make_system_frame(make_raw_system_call(SystemCallSubTypes::HANDSHAKE, 1, make_handshake(17)));
	const auto second_frame =
		make_system_frame(make_raw_system_call(SystemCallSubTypes::GET_ALL_WORLD_IDS, 2, std::vector<std::byte>{}));
	frames.insert(frames.end(), second_frame.begin(), second_frame.end());

	manager.receive(std::span<const std::byte>{frames}.first(1));
	manager.receive(std::span<const std::byte>{frames}.subspan(1, 2));
	manager.receive(std::span<const std::byte>{frames}.subspan(3));

	ASSERT_TRUE(manager.has_response());
	const auto handshake_response =
		std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
	EXPECT_EQ(handshake_response.get_call_id(), 1);
	ASSERT_TRUE(manager.has_response());
	const auto world_list_response =
		std::get<Karkinolution::Networking::Frames::System::Models::Response::Response>(manager.pop_response());
	EXPECT_EQ(world_list_response.get_call_id(), 2);
}
