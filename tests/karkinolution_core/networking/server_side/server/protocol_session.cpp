#include "karkinolution/networking/server_side/connection/protocol_sessions/protocol_session.hpp"

#include "karkinolution/networking/frame/world/motor.hpp"
#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"
#include "karkinolution/networking/server_side/connection/world_slot.hpp"
#include "karkinolution/world/world.hpp"

#include <gtest/gtest.h>
#include <karkinolution/networking/frame/world/interpreters/creature.hpp>
#include <karkinolution/testing/helpers/frame.hpp>
#include <karkinolution/testing/helpers/world.hpp>
#include <optional>
#include <shared/ownership/unique_gift.hpp>
#include <utility>

using Karkinolution::Networking::ServerSide::Connection::WorldSession;

TEST(ProtocolSessionTest, OneCompleteFrameProducesExactlyOneResponse) {
	KShared::Ownership::UniqueGift<Karkinolution::World::World> world_owner{
		Karkinolution::Testing::World::make_small_world()};
	Karkinolution::Networking::ServerSide::WorldSlot world_slot{.world = world_owner.take(), .generation_id = 0};
	Karkinolution::Networking::ServerSide::Connection::WorldLeaseInterface lease_interface{world_slot};
	WorldSession                                                           session{std::move(lease_interface)};

	const auto frame = Karkinolution::Testing::Frame::make_see_creature_frame(7, 45);
	ASSERT_TRUE(session.receive(frame));

	ASSERT_TRUE(session.has_response());
	const auto response = session.pop_response();
	EXPECT_EQ(response->get_request_id(), 7);
	EXPECT_FALSE(session.has_response());
}

TEST(ProtocolSessionTest, FrameSplitAcrossTwoReceivesProducesOneResponse) {
	KShared::Ownership::UniqueGift<Karkinolution::World::World> world_owner{
		Karkinolution::Testing::World::make_small_world()};
	Karkinolution::Networking::ServerSide::WorldSlot world_slot{.world = world_owner.take(), .generation_id = 0};
	Karkinolution::Networking::ServerSide::Connection::WorldLeaseInterface lease_interface{world_slot};
	WorldSession                                                           session{std::move(lease_interface)};

	const auto frame = Karkinolution::Testing::Frame::make_see_creature_frame(8, 45);
	const auto half  = frame.size() / 2;
	std::span  all{frame};

	session.receive(all.first(half));
	EXPECT_FALSE(session.has_response());

	session.receive(all.subspan(half));
	ASSERT_TRUE(session.has_response());
	EXPECT_EQ(session.pop_response()->get_request_id(), 8);
}
