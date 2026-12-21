#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"

#include "karkinolution/networking/server_side/connection/world_slot.hpp"
#include "karkinolution/testing/helpers/world.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <optional>
#include <utility>

using Karkinolution::Networking::ServerSide::WorldSlot;
using Karkinolution::Networking::ServerSide::Connection::WorldLeaseInterface;

TEST(WorldLeaseInterfaceTest, attach_increments_count_and_updates_generation_id) {
	KShared::Ownership::UniqueGift<Karkinolution::World::World> world_owner{
		Karkinolution::Testing::World::make_small_world()};

	constexpr std::uint64_t initial_sentinel = std::numeric_limits<std::uint64_t>::max();
	WorldSlot               slot{.world = std::nullopt, .generation_id = initial_sentinel};
	WorldLeaseInterface     lease_interface{slot};

	EXPECT_EQ(lease_interface.count(), 0);
	EXPECT_EQ(slot.generation_id, initial_sentinel);

	lease_interface.attach(world_owner.take());

	EXPECT_TRUE(lease_interface.has_world());
	EXPECT_EQ(lease_interface.count(), 1);
	EXPECT_EQ(slot.generation_id, 1);
}

TEST(WorldLeaseInterfaceTest, detach_increments_count_and_clears_generation_id) {
	KShared::Ownership::UniqueGift<Karkinolution::World::World> world_owner{
		Karkinolution::Testing::World::make_small_world()};

	WorldSlot           slot{.world = std::nullopt, .generation_id = 0};
	WorldLeaseInterface lease_interface{slot};

	lease_interface.attach(world_owner.take());
	const auto generation_after_attach = slot.generation_id;

	auto detached = lease_interface.detach();

	EXPECT_FALSE(lease_interface.has_world());
	EXPECT_TRUE(detached.has_value());
	EXPECT_EQ(lease_interface.count(), 2);
	EXPECT_TRUE(generation_after_attach.has_value());
	EXPECT_EQ(slot.generation_id, std::nullopt);
}

TEST(WorldLeaseInterfaceTest, reattaching_same_world_produces_new_generation_id) {
	KShared::Ownership::UniqueGift<Karkinolution::World::World> world_owner{
		Karkinolution::Testing::World::make_small_world()};

	WorldSlot           slot{.world = std::nullopt, .generation_id = 0};
	WorldLeaseInterface lease_interface{slot};

	lease_interface.attach(world_owner.take());
	auto previous_generation = slot.generation_id;
	EXPECT_EQ(lease_interface.count(), 1);

	for (std::uint64_t cycle = 1; cycle <= 5; ++cycle) {
		auto detached = lease_interface.detach();
		ASSERT_TRUE(detached.has_value());
		EXPECT_EQ(lease_interface.count(), cycle * 2);
		EXPECT_EQ(slot.generation_id, std::nullopt);

		lease_interface.attach(std::move(*detached));
		EXPECT_EQ(lease_interface.count(), cycle * 2 + 1);
		EXPECT_NE(slot.generation_id, previous_generation);
		EXPECT_EQ(slot.generation_id, cycle * 2 + 1);

		previous_generation = slot.generation_id;
	}
}
