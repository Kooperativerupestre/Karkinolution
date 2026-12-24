#include "karkinolution/networking/frame/world/interpreters/event.hpp"

#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/world/events/event.hpp"
#include "karkinolution/world/events/queue.hpp"
#include "shared/binary/errors.hpp"
#include "shared/core/id.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <variant>
#include <vector>

namespace {
	namespace ClientEvents = Karkinolution::Networking::Frames::World::Interpreters::Models::Events;
	namespace WorldEvents  = Karkinolution::World::Events;
} // namespace

TEST(WorldEventInterpreters, DeathEventRoundTripPreservesIdAndTick) {
	constexpr KShared::Core::Id::BaseIdType expected_id              = 9876543210123;
	constexpr int                           expected_tick            = 42;
	constexpr std::size_t                   expected_creation_number = 7;

	const WorldEvents::DeathEvent::Death world_death(
		Karkinolution::Organisms::Entities::create_creature_id(expected_id),
		expected_tick);

	const auto                   encoded = EventSRI::serialize(world_death, expected_creation_number);
	const std::vector<std::byte> payload(encoded.begin(), encoded.end());

	const auto decoded                 = EventDSI::deserialize_death_event(payload);
	const auto decoded_creation_number = EventDSI::deserialize_creation_number(payload);

	EXPECT_EQ(decoded.id, expected_id);
	EXPECT_EQ(decoded.tick_that_happened, expected_tick);
	EXPECT_EQ(decoded_creation_number, expected_creation_number);
}

TEST(WorldEventInterpreters, GenericEventRoundTripPreservesKindIdTickAndCreationNumber) {
	constexpr KShared::Core::Id::BaseIdType expected_id              = 123456789;
	constexpr int                           expected_tick            = 1024;
	constexpr std::size_t                   expected_creation_number = 99;

	const WorldEvents::Entry world_entry{
		.event = WorldEvents::Event(
			WorldEvents::DeathEvent::Death(Karkinolution::Organisms::Entities::create_creature_id(expected_id),
										   expected_tick)),
		.creation_number = expected_creation_number,
	};

	const std::vector<std::byte> payload = EventSRI::serialize(world_entry);
	const ClientEvents::Event    decoded = EventDSI::deserialize(ClientEvents::Kind::DEATH, payload);

	EXPECT_EQ(decoded.kind(), ClientEvents::Kind::DEATH);
	EXPECT_TRUE(decoded.kind_is(ClientEvents::Kind::DEATH));
	EXPECT_EQ(decoded.tick_that_happened(), expected_tick);
	EXPECT_EQ(decoded.creation_number(), expected_creation_number);
	ASSERT_TRUE(std::holds_alternative<ClientEvents::DeathEvent::Death>(decoded.value()));

	const auto &death = std::get<ClientEvents::DeathEvent::Death>(decoded.value());
	EXPECT_EQ(death.id, expected_id);
	EXPECT_EQ(death.tick_that_happened, expected_tick);
}

TEST(WorldEventInterpreters, attack_event_round_trip_preserves_ids_effective_damage_tick_and_creation_number) {
	constexpr KShared::Core::Id::BaseIdType attacker_id              = 123456789;
	constexpr KShared::Core::Id::BaseIdType attacked_id              = 987654321;
	constexpr float                         expected_damage          = 2.75F;
	constexpr int                           expected_tick            = 13;
	constexpr std::size_t                   expected_creation_number = 22;

	const WorldEvents::Entry entry{
		.event = WorldEvents::AttackEvent::Attack(Karkinolution::Organisms::Entities::create_creature_id(attacker_id),
												  Karkinolution::Organisms::Entities::create_creature_id(attacked_id),
												  expected_damage,
												  expected_tick),
		.creation_number = expected_creation_number,
	};

	const auto payload = EventSRI::serialize(entry);
	const auto decoded = EventDSI::deserialize(ClientEvents::Kind::ATTACK, payload);

	EXPECT_EQ(decoded.kind(), ClientEvents::Kind::ATTACK);
	EXPECT_EQ(decoded.tick_that_happened(), expected_tick);
	EXPECT_EQ(decoded.creation_number(), expected_creation_number);
	ASSERT_TRUE(std::holds_alternative<ClientEvents::AttackEvent::Attack>(decoded.value()));
	const auto &attack = std::get<ClientEvents::AttackEvent::Attack>(decoded.value());
	EXPECT_EQ(attack.attacker_id, attacker_id);
	EXPECT_EQ(attack.attacked_id, attacked_id);
	EXPECT_FLOAT_EQ(attack.effective_damage, expected_damage);
}

TEST(WorldEventInterpreters, attack_event_deserializes_from_nonzero_offset) {
	constexpr std::size_t    offset = 6;
	const WorldEvents::Event event{
		WorldEvents::AttackEvent::Attack(Karkinolution::Organisms::Entities::create_creature_id(111),
										 Karkinolution::Organisms::Entities::create_creature_id(222),
										 1.25F,
										 9)};
	const auto             encoded = EventSRI::serialize(event, 5);
	std::vector<std::byte> payload(offset, std::byte{0xA5});
	payload.insert(payload.end(), encoded.begin(), encoded.end());

	const auto decoded = EventDSI::deserialize(ClientEvents::Kind::ATTACK, payload, offset);
	ASSERT_TRUE(std::holds_alternative<ClientEvents::AttackEvent::Attack>(decoded.value()));
	const auto &attack = std::get<ClientEvents::AttackEvent::Attack>(decoded.value());
	EXPECT_EQ(attack.attacker_id, 111);
	EXPECT_EQ(attack.attacked_id, 222);
	EXPECT_FLOAT_EQ(attack.effective_damage, 1.25F);
	EXPECT_EQ(attack.tick_that_happened, 9);
	EXPECT_EQ(decoded.creation_number(), 5);
}

TEST(WorldEventInterpreters, DeserializesCorrectlyWithNonZeroOffset) {
	constexpr KShared::Core::Id::BaseIdType expected_id              = 777;
	constexpr int                           expected_tick            = 15;
	constexpr std::size_t                   expected_creation_number = 12345;
	constexpr std::size_t                   offset                   = 5;

	const WorldEvents::Event world_event(
		WorldEvents::DeathEvent::Death(Karkinolution::Organisms::Entities::create_creature_id(expected_id),
									   expected_tick));
	const auto encoded = EventSRI::serialize(world_event, expected_creation_number);

	std::vector<std::byte> payload(offset, std::byte{0xFF});
	payload.insert(payload.end(), encoded.begin(), encoded.end());

	const auto decoded_death = EventDSI::deserialize_death_event(payload, offset);
	EXPECT_EQ(decoded_death.id, expected_id);
	EXPECT_EQ(decoded_death.tick_that_happened, expected_tick);
	EXPECT_EQ(EventDSI::deserialize_creation_number(payload, offset), expected_creation_number);

	const auto decoded_event = EventDSI::deserialize(ClientEvents::Kind::DEATH, payload, offset);
	EXPECT_EQ(decoded_event.kind(), ClientEvents::Kind::DEATH);
	EXPECT_EQ(decoded_event.tick_that_happened(), expected_tick);
	EXPECT_EQ(decoded_event.creation_number(), expected_creation_number);
	ASSERT_TRUE(std::holds_alternative<ClientEvents::DeathEvent::Death>(decoded_event.value()));
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(decoded_event.value()).id, expected_id);
}

TEST(WorldEventInterpreters, DeserializeThrowsOnUnknownKind) {
	const std::vector<std::byte> payload(EventSRI::Layout::Death::TOTAL_SIZE, std::byte{0x00});
	const auto                   invalid_kind = static_cast<ClientEvents::Kind>(255);

	EXPECT_THROW(EventDSI::deserialize(invalid_kind, payload), KShared::Binary::ByteError);
}

TEST(WorldEventInterpreters, DeserializeThrowsOnTruncatedPayload) {
	const std::vector<std::byte> short_payload(EventSRI::Layout::Death::TOTAL_SIZE - 1, std::byte{0x00});

	EXPECT_THROW(EventDSI::deserialize_death_event(short_payload), KShared::Binary::ByteError);
	EXPECT_THROW(EventDSI::deserialize(ClientEvents::Kind::DEATH, short_payload), KShared::Binary::ByteError);
}
