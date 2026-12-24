#pragma once

#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/world/events/event.hpp"
#include "karkinolution/world/events/queue.hpp"
#include "shared/binary/fields.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Karkinolution {
	namespace Networking {
		namespace Frames::World::Interpreters {
			namespace SRI {
				namespace Event {
					/*
					EVENT PROTOCOL

					Repeating Kind here is unnecessary because it is already the Event sub_type.

					[0 - Tick that happened - sizeof() = 4 - int]
					[4 - Creation number - sizeof() = 8 - uint64_t]
					From here [12], it can be any serialized event, depending on Kind.
					Attack payload after the common fields: attacker ID (int64), attacked ID (int64), effective life
					lost (float). The event records the target's actual life decrease so consumers do not mistake
					requested damage for damage that was applied. The event frame subtype selects this layout:
					DeathEvent = 0 and AttackEvent = 1.

					*/

					namespace Layout {
						// Base fields from which all fields of every event layout must start.
						using TickThatHappened = KShared::Binary::Field<0, sizeof(int)>;
						using CreationNumber   = KShared::Binary::Next<TickThatHappened, sizeof(std::uint64_t)>;

						// Since each event has a different layout, each event layout becomes its own namespace.
						namespace Death {
							// Future research/review should analyze whether it is really safe to send an id without
							// the entity type, because death may be revised to allow more than one entity type to die,
							// or whether only the value is sufficient to find the entity type on the client-side. For
							// now, it is not worth the cost; the client-side world can easily look up by id and then
							// verify the entity type.
							using Id = KShared::Binary::Next<CreationNumber, sizeof(int64_t)>;

							inline constexpr std::size_t TOTAL_SIZE = Id::END;
						} // namespace Death

						namespace Attack {
							using AttackerId      = KShared::Binary::Next<CreationNumber, sizeof(std::int64_t)>;
							using AttackedId      = KShared::Binary::Next<AttackerId, sizeof(std::int64_t)>;
							using EffectiveDamage = KShared::Binary::Next<AttackedId, sizeof(float)>;
							inline constexpr std::size_t TOTAL_SIZE = EffectiveDamage::END;
						} // namespace Attack
					} // namespace Layout

					// Every serialization of a specific event must have the tick_that_happened and creation_number
					// fields at the beginning.
					std::array<std::byte, Layout::Death::TOTAL_SIZE>
					serialize(const Karkinolution::World::Events::DeathEvent::Death &death_event,
							  std::size_t                                            creation_number);

					std::array<std::byte, Layout::Attack::TOTAL_SIZE>
					serialize(const Karkinolution::World::Events::AttackEvent::Attack &attack_event,
							  std::size_t                                              creation_number);

					std::vector<std::byte> serialize(const Karkinolution::World::Events::Event &event,
													 std::size_t                                creation_number);

					std::vector<std::byte> serialize(const Karkinolution::World::Events::Entry &entry);

				} // namespace Event
			} // namespace SRI

			namespace DSI {
				namespace Event {
					std::size_t deserialize_creation_number(const std::vector<std::byte> &bytes,
															std::size_t                   offset = 0);

					// Deserializes into the client-side model (Models::Events::DeathEvent::Death) to avoid coupling
					// the client-side to the internal world model. Reuses offsets from SRI::Event::Layout.
					Models::Events::DeathEvent::Death deserialize_death_event(const std::vector<std::byte> &bytes,
																			  std::size_t                   offset = 0);

					Models::Events::AttackEvent::Attack deserialize_attack_event(const std::vector<std::byte> &bytes,
																				 std::size_t offset = 0);

					// Kind is passed externally because it is not serialized in the event payload (it already comes in
					// the frame sub_type), allowing selection of the specific deserializer and returning
					// Models::Events::Event.
					Models::Events::Event
					deserialize(Models::Events::Kind kind, const std::vector<std::byte> &bytes, std::size_t offset = 0);
				} // namespace Event
			} // namespace DSI
		} // namespace Frames::World::Interpreters
	} // namespace Networking
} // namespace Karkinolution

namespace EventSRI = Karkinolution::Networking::Frames::World::Interpreters::SRI::Event;
namespace EventDSI = Karkinolution::Networking::Frames::World::Interpreters::DSI::Event;
