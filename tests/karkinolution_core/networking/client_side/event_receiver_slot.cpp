#include "karkinolution/networking/client_side/client/protocol/event_receiver_slot.hpp"

#include "karkinolution/networking/client_side/client/protocol/events_queue.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/world/events/event.hpp"
#include "shared/binary/byte_utils.hpp"
#include "shared/binary/serializer.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <utility>
#include <variant>
#include <vector>

namespace {
	namespace ClientEvents = Karkinolution::Networking::Frames::World::Interpreters::Models::Events;
	namespace Protocol     = Karkinolution::Networking::ClientSide::Protocol;
	namespace WorldFrames  = Karkinolution::Networking::Frames::World;
	namespace WorldParser  = Karkinolution::Networking::Frames::World::Parser;
	namespace WorldEvents  = Karkinolution::World::Events;

	using Karkinolution::Networking::ClientSide::ClientError;

	std::vector<std::byte> make_death_event_frame(int tick, KShared::Core::Id::BaseIdType entity_id) {
		const WorldEvents::DeathEvent::Death death_event(
			Karkinolution::Organisms::Entities::create_creature_id(entity_id),
			tick);
		const auto payload = EventSRI::serialize(death_event, 0);

		const auto declared_size = WorldParser::calculate_declared_size(
			static_cast<std::uint32_t>(payload.size()),
			WorldFrames::BinaryTypes::Event,
			WorldFrames::Detail::SubTypeVariant{WorldFrames::EventSubTypes::DeathEvent});

		std::vector<std::byte> raw_frame;
		KShared::Binary::Utils::append_bytes(raw_frame,
											 KShared::Binary::Serializer::Core::convert_4_bytes(declared_size));
		raw_frame.push_back(static_cast<std::byte>(WorldFrames::BinaryTypes::Event));
		raw_frame.push_back(static_cast<std::byte>(WorldFrames::EventSubTypes::DeathEvent));
		KShared::Binary::Utils::append_bytes(raw_frame, payload);
		return raw_frame;
	}
} // namespace

TEST(EventReceiverSlot, default_constructed_rejects_has_value_and_take_before_construct) {
	Protocol::EventReceiverSlot slot;

	EXPECT_THROW((void)slot.has_value(), ClientError);
	EXPECT_THROW((void)slot.take(), ClientError);
}

TEST(EventReceiverSlot, construct_populates_slot_and_rejects_second_construct) {
	Protocol::EventReceiverSlot slot;
	auto [sender_a, receiver_a] = Protocol::make_event_channel();
	auto [sender_b, receiver_b] = Protocol::make_event_channel();

	slot.construct(std::move(receiver_a));
	EXPECT_TRUE(slot.has_value());
	EXPECT_THROW(slot.construct(std::move(receiver_b)), ClientError);

	auto taken = slot.take();
	EXPECT_FALSE(slot.has_value());

	auto [sender_c, receiver_c] = Protocol::make_event_channel();
	EXPECT_THROW(slot.construct(std::move(receiver_c)), ClientError);

	sender_a.push(make_death_event_frame(7, 11));
	const auto event = taken.try_pop();
	ASSERT_TRUE(event.has_value());
	const auto &death = std::get<ClientEvents::DeathEvent::Death>(event->value());
	EXPECT_EQ(death.tick_that_happened, 7);
	EXPECT_EQ(death.id, 11);
}

TEST(EventReceiverSlot, value_constructed_starts_with_value_and_rejects_construct) {
	auto [sender_a, receiver_a] = Protocol::make_event_channel();
	auto [sender_b, receiver_b] = Protocol::make_event_channel();

	Protocol::EventReceiverSlot slot(std::move(receiver_a));
	EXPECT_TRUE(slot.has_value());
	EXPECT_THROW(slot.construct(std::move(receiver_b)), ClientError);
}

TEST(EventReceiverSlot, take_transfers_working_receiver_once_and_throws_on_second_call) {
	auto [sender, receiver] = Protocol::make_event_channel();
	Protocol::EventReceiverSlot slot(std::move(receiver));

	sender.push(make_death_event_frame(15, 99));

	auto taken = slot.take();
	EXPECT_FALSE(slot.has_value());
	EXPECT_THROW((void)slot.take(), ClientError);

	const auto event = taken.try_pop();
	ASSERT_TRUE(event.has_value());
	const auto &death = std::get<ClientEvents::DeathEvent::Death>(event->value());
	EXPECT_EQ(death.tick_that_happened, 15);
	EXPECT_EQ(death.id, 99);
}
