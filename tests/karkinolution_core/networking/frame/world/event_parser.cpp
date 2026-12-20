#include "karkinolution/networking/frame/base/parser.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/networking/frame/world/layout.hpp"
#include "karkinolution/networking/frame/world/models.hpp"
#include "karkinolution/networking/frame/world/parser/event/parser.hpp"
#include "karkinolution/networking/frame/world/parser/internal.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/world/events/event.hpp"
#include "shared/binary/byte_utils.hpp"
#include "shared/binary/errors.hpp"
#include "shared/binary/serializer.hpp"
#include "shared/core/id.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <variant>
#include <vector>

namespace {
	namespace BaseParser   = Karkinolution::Networking::Frames::Base::Parser;
	namespace WorldFrames  = Karkinolution::Networking::Frames::World;
	namespace WorldParser  = Karkinolution::Networking::Frames::World::Parser;
	namespace ClientEvents = Karkinolution::Networking::Frames::World::Interpreters::Models::Events;
	namespace WorldEvents  = Karkinolution::World::Events;

	std::vector<std::byte>
	make_raw_event_frame(std::uint32_t declared_size, std::uint8_t sub_type, const std::vector<std::byte> &payload) {
		std::vector<std::byte> bytes;
		KShared::Binary::Utils::append_bytes(bytes, KShared::Binary::Serializer::Core::convert_4_bytes(declared_size));
		bytes.push_back(static_cast<std::byte>(WorldFrames::BinaryTypes::Event));
		bytes.push_back(static_cast<std::byte>(sub_type));
		KShared::Binary::Utils::append_bytes(bytes, payload);
		return bytes;
	}

	std::vector<std::byte> make_raw_event_frame(WorldFrames::EventSubTypes    sub_type,
												const std::vector<std::byte> &payload) {
		const auto declared_size = WorldParser::calculate_declared_size(static_cast<std::uint32_t>(payload.size()),
																		WorldFrames::BinaryTypes::Event,
																		WorldFrames::Detail::SubTypeVariant{sub_type});
		return make_raw_event_frame(declared_size, static_cast<std::uint8_t>(sub_type), payload);
	}
} // namespace

TEST(WorldEventParser, parses_world_event_type_and_subtype_in_base_parser) {
	const auto raw =
		make_raw_event_frame(WorldFrames::EventSubTypes::DeathEvent, std::vector<std::byte>{std::byte{0x01}});

	const auto type     = BaseParser::get_type<WorldFrames::Type>(raw);
	const auto sub_type = BaseParser::get_sub_type<WorldFrames::Type>(raw);

	ASSERT_TRUE(std::holds_alternative<WorldFrames::Type>(type));
	EXPECT_EQ(std::get<WorldFrames::Type>(type), WorldFrames::Type::Event);
	ASSERT_TRUE(std::holds_alternative<WorldFrames::Detail::SubTypeVariant>(sub_type));

	const auto &world_sub_type = std::get<WorldFrames::Detail::SubTypeVariant>(sub_type);
	ASSERT_TRUE(std::holds_alternative<WorldFrames::EventSubTypes>(world_sub_type));
	EXPECT_EQ(std::get<WorldFrames::EventSubTypes>(world_sub_type), WorldFrames::EventSubTypes::DeathEvent);
}

TEST(WorldEventParser, calculates_declared_size_and_payload_size_round_trip) {
	const WorldFrames::Detail::SubTypeVariant sub_type{WorldFrames::EventSubTypes::DeathEvent};

	for (const std::uint32_t payload_size : {0u, static_cast<std::uint32_t>(EventSRI::Layout::Death::TOTAL_SIZE)}) {
		const auto declared_size =
			WorldParser::calculate_declared_size(payload_size, WorldFrames::BinaryTypes::Event, sub_type);
		const auto computed_payload_size =
			WorldParser::calculate_payload_size(declared_size, WorldFrames::BinaryTypes::Event, sub_type);

		EXPECT_EQ(computed_payload_size, payload_size);
		EXPECT_EQ(WorldParser::Event::calculate_declared_size(payload_size), declared_size);
		EXPECT_EQ(WorldParser::Event::calculate_payload_size(declared_size), payload_size);
	}
}

TEST(WorldEventParser, rejects_invalid_declared_size_and_mismatched_subtype_variant) {
	const WorldFrames::Detail::SubTypeVariant valid_sub_type{WorldFrames::EventSubTypes::DeathEvent};
	const WorldFrames::Detail::SubTypeVariant mismatched_sub_type{WorldFrames::RequestSubTypes::SEE};
	constexpr std::uint32_t                   minimum_declared_size =
		WorldFrames::Layout::Event::FIXED_HEADER_SIZE - WorldFrames::Layout::DeclaredSize::SIZE;

	EXPECT_THROW(
		WorldParser::calculate_payload_size(minimum_declared_size - 1, WorldFrames::BinaryTypes::Event, valid_sub_type),
		KShared::Binary::ByteError);

	EXPECT_THROW(WorldParser::calculate_payload_size(minimum_declared_size,
													 WorldFrames::BinaryTypes::Event,
													 mismatched_sub_type),
				 KShared::Binary::ByteError);
}

TEST(WorldEventParser, detects_frame_completeness_states) {
	using FrameExistence = WorldParser::Internal::FrameExistence;

	const std::vector<std::byte> payload(EventSRI::Layout::Death::TOTAL_SIZE, std::byte{0xAA});
	const auto                   full_frame = make_raw_event_frame(WorldFrames::EventSubTypes::DeathEvent, payload);

	EXPECT_EQ(WorldParser::has_frame(std::vector<std::byte>{}), FrameExistence::NO);
	EXPECT_EQ(WorldParser::has_frame(std::vector<std::byte>{full_frame[0]}), FrameExistence::DECLARED_SIZE_INCOMPLETE);
	EXPECT_EQ(
		WorldParser::has_frame(
			std::vector<std::byte>(full_frame.begin(), full_frame.begin() + WorldFrames::Layout::DeclaredSize::END)),
		FrameExistence::DECLARED_SIZE_COMPLETE);
	EXPECT_EQ(WorldParser::has_frame(std::vector<std::byte>(full_frame.begin(), full_frame.end() - 1)),
			  FrameExistence::INCOMPLETE);
	EXPECT_EQ(WorldParser::has_frame(full_frame), FrameExistence::YES);
	EXPECT_EQ(WorldParser::Event::has_frame(full_frame), FrameExistence::YES);

	const auto invalid_size_frame = make_raw_event_frame(1, static_cast<std::uint8_t>(0), {});
	EXPECT_THROW(WorldParser::has_frame(invalid_size_frame), KShared::Binary::ByteError);
	EXPECT_THROW(WorldParser::Event::has_frame(invalid_size_frame), KShared::Binary::ByteError);
}

TEST(WorldEventParser, parses_event_frame_and_deserializes_death_event_payload) {
	constexpr KShared::Core::Id::BaseIdType expected_id              = 555123456;
	constexpr int                           expected_tick            = 84;
	constexpr std::size_t                   expected_creation_number = 12;

	const WorldEvents::Event world_event(
		WorldEvents::DeathEvent::Death(Karkinolution::Organisms::Entities::create_creature_id(expected_id),
									   expected_tick));
	const auto expected_payload = EventSRI::serialize(world_event, expected_creation_number);
	const auto raw              = make_raw_event_frame(WorldFrames::EventSubTypes::DeathEvent, expected_payload);

	ASSERT_EQ(WorldParser::has_frame(raw), WorldParser::Internal::FrameExistence::YES);
	EXPECT_EQ(WorldParser::get_payload(raw), expected_payload);
	EXPECT_EQ(WorldParser::Event::calculate_payload_size(raw), expected_payload.size());

	const auto parsed_event = WorldParser::parse_event_frame(raw);
	EXPECT_EQ(parsed_event.get_declared_size(), WorldParser::Internal::get_declared_size(raw));
	EXPECT_EQ(parsed_event.get_sub_type(), WorldFrames::EventSubTypes::DeathEvent);
	EXPECT_EQ(parsed_event.get_payload(), expected_payload);

	const auto generic_frame = WorldParser::parse_frame(raw);
	EXPECT_EQ(generic_frame.get_type(), WorldFrames::BinaryTypes::Event);
	EXPECT_EQ(generic_frame.get_declared_size(), parsed_event.get_declared_size());
	ASSERT_TRUE(std::holds_alternative<WorldFrames::Models::Event::Event>(generic_frame.get_data()));

	const auto &frame_event = std::get<WorldFrames::Models::Event::Event>(generic_frame.get_data());
	const auto  decoded     = EventDSI::deserialize(ClientEvents::Kind::DEATH, frame_event.get_payload());
	EXPECT_EQ(decoded.kind(), ClientEvents::Kind::DEATH);
	EXPECT_EQ(decoded.tick_that_happened(), expected_tick);
	EXPECT_EQ(decoded.creation_number(), expected_creation_number);
	ASSERT_TRUE(std::holds_alternative<ClientEvents::DeathEvent::Death>(decoded.value()));
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(decoded.value()).id, expected_id);
}

TEST(WorldEventParser, rejects_invalid_event_subtype) {
	constexpr std::uint8_t       invalid_sub_type = 255;
	const std::vector<std::byte> payload(EventSRI::Layout::Death::TOTAL_SIZE, std::byte{0x00});
	const auto declared_size = static_cast<std::uint32_t>(WorldFrames::Layout::Event::FIXED_HEADER_SIZE
														  - WorldFrames::Layout::DeclaredSize::SIZE + payload.size());
	const auto raw           = make_raw_event_frame(declared_size, invalid_sub_type, payload);

	EXPECT_THROW(WorldParser::Internal::get_sub_type(raw), KShared::Binary::ByteError);
	EXPECT_THROW(WorldParser::parse_frame(raw), KShared::Binary::ByteError);
}
