#include "karkinolution/networking/frame/world/interpreters/event.hpp"

#include "shared/binary/byte_utils.hpp"
#include "shared/binary/deserializer.hpp"
#include "shared/binary/errors.hpp"
#include "shared/binary/serializer.hpp"
#include "shared/core/id.hpp"

#include <format>
#include <variant>

// SRI implementations
std::array<std::byte, EventSRI::Layout::Death::TOTAL_SIZE>
EventSRI::serialize(const Karkinolution::World::Events::DeathEvent::Death &death_event, std::size_t creation_number) {
	std::array<std::byte, Layout::Death::TOTAL_SIZE> bytes;

	KShared::Binary::Utils::append_bytes(bytes,
										 KShared::Binary::Serializer::convert_int(death_event.tick_that_happened()),
										 Layout::TickThatHappened::OFFSET);

	KShared::Binary::Utils::append_bytes(
		bytes,
		KShared::Binary::Serializer::convert_uint64_t(static_cast<std::uint64_t>(creation_number)),
		Layout::CreationNumber::OFFSET);

	KShared::Binary::Utils::append_bytes(bytes,
										 KShared::Binary::Serializer::serialize(death_event.creature_id.value),
										 Layout::Death::Id::OFFSET);
	return bytes;
}

std::array<std::byte, EventSRI::Layout::Attack::TOTAL_SIZE>
EventSRI::serialize(const Karkinolution::World::Events::AttackEvent::Attack &attack_event,
					std::size_t                                              creation_number) {
	std::array<std::byte, Layout::Attack::TOTAL_SIZE> bytes;
	KShared::Binary::Utils::append_bytes(bytes,
										 KShared::Binary::Serializer::convert_int(attack_event.tick_that_happened()),
										 Layout::TickThatHappened::OFFSET);
	KShared::Binary::Utils::append_bytes(
		bytes,
		KShared::Binary::Serializer::convert_uint64_t(static_cast<std::uint64_t>(creation_number)),
		Layout::CreationNumber::OFFSET);
	KShared::Binary::Utils::append_bytes(bytes,
										 KShared::Binary::Serializer::serialize(attack_event.attacker_id.value),
										 Layout::Attack::AttackerId::OFFSET);
	KShared::Binary::Utils::append_bytes(bytes,
										 KShared::Binary::Serializer::serialize(attack_event.attacked_id.value),
										 Layout::Attack::AttackedId::OFFSET);
	KShared::Binary::Utils::append_bytes(bytes,
										 KShared::Binary::Serializer::convert_float(attack_event.effective_damage),
										 Layout::Attack::EffectiveDamage::OFFSET);
	return bytes;
}

std::vector<std::byte> EventSRI::serialize(const Karkinolution::World::Events::Event &event,
										   std::size_t                                creation_number) {
	std::vector<std::byte> bytes;

	if (event.kind_is(Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Kind::DEATH)) {
		KShared::Binary::Utils::append_bytes(
			bytes,
			serialize(std::get<Karkinolution::World::Events::DeathEvent::Death>(event.value()), creation_number));
	}
	if (event.kind_is(Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Kind::ATTACK)) {
		KShared::Binary::Utils::append_bytes(
			bytes,
			serialize(std::get<Karkinolution::World::Events::AttackEvent::Attack>(event.value()), creation_number));
	}

	return bytes;
}

std::vector<std::byte> EventSRI::serialize(const Karkinolution::World::Events::Entry &entry) {
	return serialize(entry.event, entry.creation_number);
}

// DSI implementations
std::size_t EventDSI::deserialize_creation_number(const std::vector<std::byte> &bytes, std::size_t offset) {
	return static_cast<std::size_t>(
		KShared::Binary::Deserializer::deserialize<std::uint64_t>(bytes,
																  offset + EventSRI::Layout::CreationNumber::OFFSET));
}

Karkinolution::Networking::Frames::World::Interpreters::Models::Events::DeathEvent::Death
EventDSI::deserialize_death_event(const std::vector<std::byte> &bytes, std::size_t offset) {
	const int tick_that_happened =
		KShared::Binary::Deserializer::read_int(bytes, offset + EventSRI::Layout::TickThatHappened::OFFSET);

	const KShared::Core::Id::BaseIdType id = KShared::Binary::Deserializer::deserialize<KShared::Core::Id::BaseIdType>(
		bytes,
		offset + EventSRI::Layout::Death::Id::OFFSET);

	return Karkinolution::Networking::Frames::World::Interpreters::Models::Events::DeathEvent::Death{
		.id                 = id,
		.tick_that_happened = tick_that_happened,
	};
}

Karkinolution::Networking::Frames::World::Interpreters::Models::Events::AttackEvent::Attack
EventDSI::deserialize_attack_event(const std::vector<std::byte> &bytes, std::size_t offset) {
	return Karkinolution::Networking::Frames::World::Interpreters::Models::Events::AttackEvent::Attack{
		.attacker_id = KShared::Binary::Deserializer::deserialize<KShared::Core::Id::BaseIdType>(
			bytes,
			offset + EventSRI::Layout::Attack::AttackerId::OFFSET),
		.attacked_id = KShared::Binary::Deserializer::deserialize<KShared::Core::Id::BaseIdType>(
			bytes,
			offset + EventSRI::Layout::Attack::AttackedId::OFFSET),
		.effective_damage =
			KShared::Binary::Deserializer::read_float(bytes,
													  offset + EventSRI::Layout::Attack::EffectiveDamage::OFFSET),
		.tick_that_happened =
			KShared::Binary::Deserializer::read_int(bytes, offset + EventSRI::Layout::TickThatHappened::OFFSET),
	};
}

Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Event
EventDSI::deserialize(Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Kind kind,
					  const std::vector<std::byte>                                                &bytes,
					  std::size_t                                                                  offset) {
	switch (kind) {
		case Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Kind::DEATH:
			return Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Event(
				deserialize_death_event(bytes, offset),
				deserialize_creation_number(bytes, offset));
		case Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Kind::ATTACK:
			return Karkinolution::Networking::Frames::World::Interpreters::Models::Events::Event(
				deserialize_attack_event(bytes, offset),
				deserialize_creation_number(bytes, offset));
		default:
			throw KShared::Binary::ByteError(std::format("Unknown event kind: {}", static_cast<uint8_t>(kind)));
	}
}
