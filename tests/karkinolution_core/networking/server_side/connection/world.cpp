#include "karkinolution/testing/helpers/world.hpp"

#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"
#include "karkinolution/networking/server_side/connection/world_slot.hpp"
#include "karkinolution/networking/server_side/simulation/simulation.hpp"
#include "karkinolution/world/world.hpp"
#include "karkinolution/world/world_storage.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <gtest/gtest.h>
#include <optional>
#include <utility>

TEST(ConnectionWorld, detach_world_from_connection_allows_other_connection_to_take_the_world) {
	Karkinolution::World::WorldStorage storage;
	ASSERT_TRUE(storage.add(Karkinolution::Testing::World::make_small_world()));
	const auto world_id = storage.get_all_world_ids().front();

	Karkinolution::Networking::ServerSide::Simulation::Simulation                           simulation{storage};
	Karkinolution::Networking::ServerSide::Connection::SimulationAdapter::SimulationAdapter adapter_a{simulation, 1};
	Karkinolution::Networking::ServerSide::Connection::SimulationAdapter::SimulationAdapter adapter_b{simulation, 2};

	Karkinolution::Networking::ServerSide::WorldSlot                       slot_a{};
	Karkinolution::Networking::ServerSide::Connection::WorldLeaseInterface iface_a{slot_a};
	ASSERT_TRUE(adapter_a.config(world_id, iface_a).could_connect);
	ASSERT_TRUE(iface_a.has_world());

	// Detach removes the lease from connection A without releasing it back to WorldStorage yet.
	auto detached_world = iface_a.detach();
	EXPECT_FALSE(iface_a.has_world());
	EXPECT_TRUE(detached_world.has_value());

	// Connection B must fail to acquire the world while detached_world is still alive.
	Karkinolution::Networking::ServerSide::WorldSlot                       slot_b{};
	Karkinolution::Networking::ServerSide::Connection::WorldLeaseInterface iface_b{slot_b};
	EXPECT_FALSE(adapter_b.config(world_id, iface_b).could_connect);
	EXPECT_FALSE(iface_b.has_world());

	// Once the detached world is released through Simulation, connection B can take it.
	EXPECT_TRUE(simulation.release_world(1, std::move(detached_world)));
	EXPECT_TRUE(adapter_b.config(world_id, iface_b).could_connect);
	EXPECT_TRUE(iface_b.has_world());
}
