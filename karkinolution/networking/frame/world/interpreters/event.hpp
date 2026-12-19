#pragma once

#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/world/events/event.hpp"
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
					From here [4], it can be any serialized event, depending on Kind.

					*/

					namespace Layout {
						// Base field from which all fields of every event layout must start.
						using TickThatHappened = KShared::Binary::Field<0, sizeof(int)>;

						// Since each event has a different layout, each event layout becomes its own namespace.
						namespace Death {
							// Future research/review should analyze whether it is really safe to send an id without
							// the entity type, because death may be revised to allow more than one entity type to die,
							// or whether only the value is sufficient to find the entity type on the client-side. For
							// now, it is not worth the cost; the client-side world can easily look up by id and then
							// verify the entity type.
							using Id = KShared::Binary::Next<TickThatHappened, sizeof(int64_t)>;

							inline constexpr std::size_t TOTAL_SIZE = Id::END;
						} // namespace Death
					} // namespace Layout

					// Every serialization of a specific event must have the tick_that_happened field at the
					// beginning.
					std::array<std::byte, Layout::Death::TOTAL_SIZE>
					serialize(const Karkinolution::World::Events::DeathEvent::Death &death_event);

					std::vector<std::byte> serialize(const Karkinolution::World::Events::Event &event);

				} // namespace Event
			} // namespace SRI

			namespace DSI {
				namespace Event {
					// Deserializes into the client-side model (Models::Events::DeathEvent::Death) to avoid coupling
					// the client-side to the internal world model. Reuses offsets from SRI::Event::Layout.
					Models::Events::DeathEvent::Death deserialize_death_event(const std::vector<std::byte> &bytes,
																			  std::size_t                   offset = 0);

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